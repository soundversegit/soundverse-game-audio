// The Soundverse audio engine inside Unreal. See SoundverseSubsystem.h for the overview, soundverse/engine.h for the engine.
#include "SoundverseSubsystem.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Sound/SoundGenerator.h"

namespace SoundverseSubsystemPrivate
{
	constexpr double FastestCms = 9000.0;      // a camera that moves faster than this was cut to another place
	constexpr int32 MostFrames = 2400;

	/** What Unreal's sound thread asks for the next moment. It keeps the engine alive for as long as it is asked. */
	class FGenerator final : public ISoundGenerator
	{
	public:
		explicit FGenerator(TSharedRef<FSoundverseHome, ESPMode::ThreadSafe> InHome) : Home(InHome) {}
		virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override { Home->Render(OutAudio, NumSamples / 2); return NumSamples; }
		virtual int32 GetNumChannels() const override { return 2; }
	private:
		TSharedRef<FSoundverseHome, ESPMode::ThreadSafe> Home;
	};
}

// ---------------------------------------------------------------- USoundverseSynth
USoundverseSynth::USoundverseSynth(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NumChannels = 2;
	bAllowSpatialization = false;      // sides and distance are already in it
	bAlwaysPlay = true;
}

bool USoundverseSynth::Init(int32& SampleRate)
{
	NumChannels = 2;
	SampleRate = Home ? static_cast<int32>(Home->Engine.GetRate()) : SampleRate;
	return Home.IsValid();
}

ISoundGeneratorPtr USoundverseSynth::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	if (!Home) { return nullptr; }
	return MakeShared<SoundverseSubsystemPrivate::FGenerator, ESPMode::ThreadSafe>(Home.ToSharedRef());
}

// ---------------------------------------------------------------- USoundverseSubsystem
USoundverseSubsystem* USoundverseSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	USoundverseSubsystem* Mine = World && World->GetNetMode() != NM_DedicatedServer ? World->GetSubsystem<USoundverseSubsystem>() : nullptr;
	return Mine && Mine->Home ? Mine : nullptr;
}

bool USoundverseSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }
bool USoundverseSubsystem::ShouldCreateSubsystem(UObject* Outer) const { return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer); }
TStatId USoundverseSubsystem::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(USoundverseSubsystem, STATGROUP_Tickables); }

void USoundverseSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Home = MakeShared<FSoundverseHome, ESPMode::ThreadSafe>();
}

void USoundverseSubsystem::Deinitialize()
{
	if (Synth) { Synth->Stop(); Synth->DestroyComponent(); Synth = nullptr; }
	Home.Reset();      // the sound thread lets go of its own hold when it is done
	Super::Deinitialize();
}

void USoundverseSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!Home || !World || !World->AreActorsInitialized() || World->GetNetMode() == NM_DedicatedServer) { return; }
	Listen(DeltaTime);
	if (!Synth && !bNoDevice)
	{
		bNoDevice = !World->GetAudioDeviceRaw();
		if (!bNoDevice)
		{
			Synth = NewObject<USoundverseSynth>(World->GetWorldSettings(), NAME_None, RF_Transient);
			Synth->Home = Home;
			Synth->RegisterComponentWithWorld(World);
			Synth->Start();
		}
	}
	if (bNoDevice)
	{
		// The time that went by, but never more than a twentieth of a second at once.
		const int32 Frames = FMath::Clamp(static_cast<int32>(DeltaTime * Home->Engine.GetRate()), 0, SoundverseSubsystemPrivate::MostFrames);
		Nowhere.SetNumUninitialized(2 * SoundverseSubsystemPrivate::MostFrames, EAllowShrinking::No);
		if (Frames > 0) { Home->Render(Nowhere.GetData(), Frames); }
	}
	else if (Synth && !Synth->IsPlaying())
	{
		// Unreal stops every sound when a device is swapped or a level streams; ours goes on.
		Owed += DeltaTime;
		if (Owed > 0.5f) { Owed = 0.f; Synth->Stop(); Synth->Start(); }
	}
	Home->Engine.Tick();
	Loudest = FMath::Max(Loudest, Home->Engine.Peak());
}

void USoundverseSubsystem::Listen(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APlayerCameraManager* Cam = PC && PC->IsLocalController() ? PC->PlayerCameraManager : nullptr;
	if (!Cam) { bWasThere = false; return; }
	const FVector At = Cam->GetCameraLocation(), Moved = (At - WasAt) / FMath::Max(Dt, 0.001f);
	soundverse::Ears E;
	E.At = Metres(At);
	const FVector Right = FRotationMatrix(Cam->GetCameraRotation()).GetUnitAxis(EAxis::Y);
	E.Right = { Right.X, Right.Y, Right.Z };
	if (bWasThere && Moved.SizeSquared() < FMath::Square(SoundverseSubsystemPrivate::FastestCms)) { E.Vel = Metres(Moved); }
	WasAt = At; bWasThere = true;
	Home->Engine.SetEars(E);
}

bool USoundverseSubsystem::PlayMade(FName Sound, float Volume, float Pitch)
{
	soundverse::How H; H.Gain = Volume; H.Pitch = Pitch;
	return Home && Home->Engine.Play(Home->Engine.Named(TCHAR_TO_UTF8(*Sound.ToString())), H) != 0;
}

bool USoundverseSubsystem::PlayMadeAt(FName Sound, FVector Location, float Volume, float Pitch, float NearCm, float FarCm)
{
	soundverse::How H; H.Gain = Volume; H.Pitch = Pitch; H.bPlaced = true; H.At = Metres(Location); H.Near = NearCm / 100.f; H.Far = FarCm / 100.f;
	return Home && Home->Engine.Play(Home->Engine.Named(TCHAR_TO_UTF8(*Sound.ToString())), H) != 0;
}

void USoundverseSubsystem::SetGroupVolume(int32 Group, float Volume)
{
	if (Home && Group >= 0 && Group < static_cast<int32>(soundverse::Bus::Count)) { Home->Engine.SetVolume(static_cast<soundverse::Bus>(Group), Volume); }
}
