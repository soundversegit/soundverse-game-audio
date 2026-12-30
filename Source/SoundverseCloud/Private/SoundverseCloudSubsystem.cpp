// Sounds made to order, songs and playlists inside Unreal. See SoundverseCloudSubsystem.h for the overview, soundverse/cloud.h for how it works.
#include "SoundverseCloudSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, SoundverseCloud)

namespace SoundverseCloudPrivate
{
	std::string Plain(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }
	FString Text(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }

	soundverse::cloud::Reply No(const char* Why)
	{
		const std::string Body = "{\"error\":\"NoRelay\",\"message\":" + soundverse::Json::Quote(Why) + "}";
		soundverse::cloud::Reply R; R.Code = 501; R.Body.assign(Body.begin(), Body.end()); return R;
	}

	/** Unreal's own way over the network. The answer comes, and a sound is unpacked, on its network thread; the picture never waits. */
	soundverse::cloud::Fetch ByHttp(FString Relay)
	{
		Relay.RemoveFromEnd(TEXT("/"));
		return [Relay](const soundverse::cloud::Request& R, soundverse::cloud::Answer Then)
		{
			const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Q = FHttpModule::Get().CreateRequest();
			Q->SetURL(Relay + Text(R.Path));
			Q->SetVerb(Text(R.Method));
			if (!R.Body.empty()) { Q->SetHeader(TEXT("Content-Type"), TEXT("application/json")); Q->SetContentAsString(Text(R.Body)); }
			Q->SetTimeout(120.f);
			Q->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnHttpThread);
			Q->OnProcessRequestComplete().BindLambda([Then](FHttpRequestPtr, FHttpResponsePtr Response, bool bCame)
			{
				soundverse::cloud::Reply A;
				if (bCame && Response) { A.Code = Response->GetResponseCode(); const TArray<uint8>& B = Response->GetContent(); A.Body.assign(B.GetData(), B.GetData() + B.Num()); }
				Then(MoveTemp(A));
			});
			Q->ProcessRequest();
		};
	}
}
using namespace SoundverseCloudPrivate;

USoundverseCloudSubsystem* USoundverseCloudSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	USoundverseCloudSubsystem* Mine = World && World->GetNetMode() != NM_DedicatedServer ? World->GetSubsystem<USoundverseCloudSubsystem>() : nullptr;
	return Mine && Mine->Cloud ? Mine : nullptr;
}

bool USoundverseCloudSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }
bool USoundverseCloudSubsystem::ShouldCreateSubsystem(UObject* Outer) const { return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer); }
TStatId USoundverseCloudSubsystem::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(USoundverseCloudSubsystem, STATGROUP_Tickables); }

bool USoundverseCloudSubsystem::MayBeRelay(const FString& Address)
{
	if (Address.StartsWith(TEXT("https://")) && Address.Len() > 8) { return true; }
	for (const TCHAR* Here : { TEXT("http://127.0.0.1"), TEXT("http://localhost") })
	{
		if (Address.StartsWith(Here)) { const FString Rest = Address.Mid(FCString::Strlen(Here)); return Rest.IsEmpty() || Rest[0] == TEXT('/') || (Rest[0] == TEXT(':') && !Rest.Contains(TEXT("@"))); }
	}
	return false;
}

void USoundverseCloudSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const USoundverseSubsystem* Sound = Collection.InitializeDependency<USoundverseSubsystem>();
	Home = Sound ? Sound->GetHome() : nullptr;
	FString Where = Relay;
#if !UE_BUILD_SHIPPING
	FParse::Value(FCommandLine::Get(), TEXT("SoundverseRelay="), Where);
#endif
	Where.TrimStartAndEndInline();
	if (Where.IsEmpty()) { Use([](const soundverse::cloud::Request&, soundverse::cloud::Answer Then) { Then(No("no relay is set for this game")); }); }
	else if (!MayBeRelay(Where)) { Use([](const soundverse::cloud::Request&, soundverse::cloud::Answer Then) { Then(No("a relay needs https, or has to be on this computer")); }); }
	else { Use(ByHttp(Where)); }
}

void USoundverseCloudSubsystem::Use(soundverse::cloud::Fetch Net)
{
	if (Radio) { Radio->Stop(); }
	Radio.Reset(); Cloud.Reset(); ++Wanted;
	if (!Home) { return; }
	Cloud = MakeUnique<soundverse::cloud::Cloud>(Home->Engine, MoveTemp(Net));
	Radio = MakeUnique<soundverse::cloud::Radio>(*Cloud, Home->Engine);
}

void USoundverseCloudSubsystem::Deinitialize()
{
	Radio.Reset(); Cloud.Reset(); Home.Reset();      // answers still under way find nobody, and that is fine
	Super::Deinitialize();
}

void USoundverseCloudSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Cloud) { Cloud->Tick(DeltaTime); Radio->Tick(DeltaTime); }
}

int32 USoundverseCloudSubsystem::MakeSound(const FString& Description, float Seconds, int32 Variant)
{
	soundverse::cloud::Wish W; W.Text = Plain(Description); W.Seconds = Seconds; W.Variant = Variant;
	return Cloud ? Cloud->Make(W) : -1;
}

int32 USoundverseCloudSubsystem::MakeMusic(const FString& Description, float Seconds, int32 Variant)
{
	soundverse::cloud::Wish W; W.Kind = soundverse::cloud::What::Music; W.Text = Plain(Description); W.Seconds = Seconds; W.Variant = Variant;
	return Cloud ? Cloud->Make(W) : -1;
}

bool USoundverseCloudSubsystem::IsReady(int32 Sound) const { return Cloud && Cloud->Look(Sound) == soundverse::cloud::State::Ready; }
FString USoundverseCloudSubsystem::WhyNot(int32 Sound) const { return Cloud ? Text(Cloud->Why(Sound)) : FString(); }

bool USoundverseCloudSubsystem::PlaySoundAt(int32 Sound, FName Instead, FVector Location, float Volume, float NearCm, float FarCm)
{
	soundverse::How H; H.Gain = Volume; H.bPlaced = true; H.At = USoundverseSubsystem::Metres(Location); H.Near = NearCm / 100.f; H.Far = FarCm / 100.f;
	return Cloud && Cloud->Play(Sound, H, Home->Engine.Named(TCHAR_TO_UTF8(*Instead.ToString()))) != 0;
}

bool USoundverseCloudSubsystem::PlaySound(int32 Sound, FName Instead, float Volume, bool bMusic)
{
	soundverse::How H; H.Gain = Volume; H.On = bMusic ? soundverse::Bus::Music : soundverse::Bus::Effects;
	return Cloud && Cloud->Play(Sound, H, Home->Engine.Named(TCHAR_TO_UTF8(*Instead.ToString()))) != 0;
}

void USoundverseCloudSubsystem::PlayPlaylist(const FString& PlaylistId, float Volume, bool bShuffle)
{
	soundverse::How H; H.Gain = Volume; H.On = soundverse::Bus::Music;
	PlayList(PlaylistId, H, bShuffle);
}

void USoundverseCloudSubsystem::PlayPlaylistAt(const FString& PlaylistId, FVector Location, float Volume, bool bShuffle, float NearCm, float FarCm)
{
	soundverse::How H; H.Gain = Volume; H.On = soundverse::Bus::Music; H.bPlaced = true; H.At = USoundverseSubsystem::Metres(Location); H.Near = NearCm / 100.f; H.Far = FarCm / 100.f;
	PlayList(PlaylistId, H, bShuffle);
}

void USoundverseCloudSubsystem::PlayList(const FString& PlaylistId, const soundverse::How& Way, bool bShuffle)
{
	if (!Cloud) { return; }
	const int32 Mine = ++Wanted; const uint32 Seed = bShuffle ? FMath::Rand() | 1 : 0;
	Cloud->Open(Plain(PlaylistId), [this, Mine, Way, Seed](const soundverse::cloud::Playlist& P, const std::string& Why)
	{
		if (Mine != Wanted) { return; }
		if (Why.empty()) { Radio->Play(P.Songs, Way, Seed); }
		else { UE_LOG(LogAudio, Warning, TEXT("Soundverse: no playlist: %s"), *Text(Why)); }
	});
}

void USoundverseCloudSubsystem::NextSong() { if (Radio) { Radio->Next(); } }
void USoundverseCloudSubsystem::StopPlaylist(float FadeSeconds) { ++Wanted; if (Radio) { Radio->Stop(FadeSeconds); } }

bool USoundverseCloudSubsystem::GetSong(FSoundverseSong& Song) const
{
	Song = FSoundverseSong();
	if (!Radio || !Radio->IsPlaying()) { return false; }
	const soundverse::cloud::Song& S = Radio->Now();
	Song.Title = Text(S.Title); Song.By = Text(S.By); Song.Licence = Text(S.Licence); Song.Link = Text(S.Link);
	return true;
}
