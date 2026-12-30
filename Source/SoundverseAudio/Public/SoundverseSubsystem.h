// USoundverseSubsystem  the Soundverse audio engine inside Unreal: one engine for each game world, heard through the first
//                       local player's camera. Everything that makes a sound in the game asks it:
//
//                           if (USoundverseSubsystem* Sound = USoundverseSubsystem::Get(this))
//                           {
//                               Sound->GetEngine().Play(Sound->GetEngine().Named("Horn"));
//                           }
//
//                       A dedicated server has none, so Get may give nullptr. The engine itself is plain C++ (soundverse/engine.h)
//                       and works in metres; Unreal works in centimetres: Metres() turns one into the other.
// USoundverseSynth      the one Unreal sound it all comes out of. Nobody else needs it.
#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "soundverse/engine.h"
#include "SoundverseSubsystem.generated.h"

/** The engine, and who is just now drawing sound from it: never two at once, not even for a moment while a level changes. */
struct FSoundverseHome
{
	soundverse::Engine Engine { 48000.f };      // what the instruments are tuned and tested at; Unreal converts to the machine's own rate
	void Render(float* Out, int32 Frames)
	{
		if (bBusy.exchange(true, std::memory_order_acquire)) { FMemory::Memzero(Out, sizeof(float) * 2 * Frames); return; }
		Engine.Render(Out, Frames);
		bBusy.store(false, std::memory_order_release);
	}
private:
	std::atomic<bool> bBusy { false };
};

UCLASS(ClassGroup = (Soundverse), NotBlueprintable, Transient)
class SOUNDVERSEAUDIO_API USoundverseSynth : public USynthComponent
{
	GENERATED_BODY()

public:
	USoundverseSynth(const FObjectInitializer& ObjectInitializer);
	TSharedPtr<FSoundverseHome, ESPMode::ThreadSafe> Home;

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;
};

UCLASS()
class SOUNDVERSEAUDIO_API USoundverseSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The one of this world; nullptr on a dedicated server and in worlds nobody plays in. */
	static USoundverseSubsystem* Get(const UObject* WorldContext);

	soundverse::Engine& GetEngine() { return Home->Engine; }
	const soundverse::Engine& GetEngine() const { return Home->Engine; }
	/** For whoever has to keep the engine for longer than this world lasts. */
	TSharedPtr<FSoundverseHome, ESPMode::ThreadSafe> GetHome() const { return Home; }
	static soundverse::Vec Metres(const FVector& Cm) { return { Cm.X / 100.0, Cm.Y / 100.0, Cm.Z / 100.0 }; }

	/** Nothing to play it on (tests, -nosound): the engine then runs all the same, into nothing. */
	bool IsSilent() const { return bNoDevice; }
	/** The loudest it has been since the last time you asked, 0 .. 1. For tests and meters. */
	float TakeLoudest() { const float Was = Loudest; Loudest = 0.f; return Was; }

	// ---- for Blueprints
	/** A ready-made sound: Rain, Wind, Waves, Crickets, Crowd, Engine, Train, Helicopter, Horn, Crash. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse", meta = (DisplayName = "Play Made Sound")) bool PlayMade(FName Sound, float Volume = 1.f, float Pitch = 1.f);
	/** The same, at a place in the world. Full loudness up to Near Cm away, nothing from Far Cm on. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse", meta = (DisplayName = "Play Made Sound At")) bool PlayMadeAt(FName Sound, FVector Location, float Volume = 1.f, float Pitch = 1.f, float NearCm = 400.f, float FarCm = 8000.f);
	/** 0 = the world around, 1 = music, 2 = effects, 3 = speech. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse") void SetGroupVolume(int32 Group, float Volume);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	void Listen(float Dt);

	TSharedPtr<FSoundverseHome, ESPMode::ThreadSafe> Home;
	UPROPERTY(Transient) TObjectPtr<USoundverseSynth> Synth;
	TArray<float> Nowhere;
	FVector WasAt = FVector::ZeroVector;
	float Loudest = 0.f, Owed = 0.f;
	bool bNoDevice = false, bWasThere = false;
};
