// USoundverseCloudSubsystem  sounds made to order by the Soundverse API, and songs and playlists, inside Unreal. Optional: until you
//                            say where your relay is, nothing is ever asked of anybody. In DefaultGame.ini:
//
//                                [/Script/SoundverseCloud.SoundverseCloudSubsystem]
//                                Relay=https://sounds.yourgame.example
//
//                            The relay is tools/relay.py on a server of yours. It holds the API key; the game never does. On your own
//                            computer: Relay=http://127.0.0.1:8787, or start the game with -SoundverseRelay=http://127.0.0.1:8787
//
//                                USoundverseCloudSubsystem* Cloud = USoundverseCloudSubsystem::Get(this);      // may be nullptr
//                                Door = Cloud->MakeSound(TEXT("a heavy wooden door slams shut"), 2.f);         // while the level loads
//                                Cloud->PlaySoundAt(Door, TEXT("Thud"), GetActorLocation());                   // the moment it slams
//
//                            The rest is plain C++ (soundverse/cloud.h): GetCloud(), GetRadio().
#pragma once

#include "CoreMinimal.h"
#include "SoundverseSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "soundverse/cloud.h"
#include "SoundverseCloudSubsystem.generated.h"

/** A song, as your players should see it. */
USTRUCT(BlueprintType)
struct FSoundverseSong
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Soundverse") FString Title;
	UPROPERTY(BlueprintReadOnly, Category = "Soundverse") FString By;
	UPROPERTY(BlueprintReadOnly, Category = "Soundverse") FString Licence;
	UPROPERTY(BlueprintReadOnly, Category = "Soundverse") FString Link;
};

UCLASS(Config = Game)
class SOUNDVERSECLOUD_API USoundverseCloudSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The one of this world; nullptr where there is no sound either. */
	static USoundverseCloudSubsystem* Get(const UObject* WorldContext);

	/** Where your relay is. Empty: nowhere, and nothing goes out. https, or http on this computer. */
	UPROPERTY(Config) FString Relay;

	soundverse::cloud::Cloud& GetCloud() { return *Cloud; }
	soundverse::cloud::Radio& GetRadio() { return *Radio; }
	/** Starts afresh with another way to reach the relay. For tests, and for games with a network of their own. */
	void Use(soundverse::cloud::Fetch Net);
	/** Whether a relay may be there: https anywhere, plain http only on this computer. */
	static bool MayBeRelay(const FString& Address);

	// ---- for Blueprints
	/** Asks for a sound in words and gives you its number at once. It takes from seconds to minutes, so ask while the level loads. The same words are made only once. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") int32 MakeSound(const FString& Description, float Seconds = 2.f, int32 Variant = 1);
	/** Asks for a piece of music in words. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") int32 MakeMusic(const FString& Description, float Seconds = 60.f, int32 Variant = 1);
	UFUNCTION(BlueprintPure, Category = "Soundverse|Cloud") bool IsReady(int32 Sound) const;
	/** Why it could not be made. Empty as long as it still can. */
	UFUNCTION(BlueprintPure, Category = "Soundverse|Cloud") FString WhyNot(int32 Sound) const;
	/** Now, at a place: the made sound if it is here, otherwise Instead, a made sound of the engine (Click, Thud ...). Never later. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") bool PlaySoundAt(int32 Sound, FName Instead, FVector Location, float Volume = 1.f, float NearCm = 400.f, float FarCm = 8000.f);
	/** The same for something that has no place: music, a sound of the screen. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") bool PlaySound(int32 Sound, FName Instead, float Volume = 1.f, bool bMusic = false);
	/** Plays a playlist of your relay, one song fading into the next. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") void PlayPlaylist(const FString& PlaylistId, float Volume = 1.f, bool bShuffle = false);
	/** The same out of a place in the world: a shop, a radio on a table. */
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") void PlayPlaylistAt(const FString& PlaylistId, FVector Location, float Volume = 1.f, bool bShuffle = false, float NearCm = 400.f, float FarCm = 4000.f);
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") void NextSong();
	UFUNCTION(BlueprintCallable, Category = "Soundverse|Cloud") void StopPlaylist(float FadeSeconds = 1.f);
	/** What is on now, for your players to see. False: nothing is. */
	UFUNCTION(BlueprintPure, Category = "Soundverse|Cloud") bool GetSong(FSoundverseSong& Song) const;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	void PlayList(const FString& PlaylistId, const soundverse::How& Way, bool bShuffle);

	TSharedPtr<FSoundverseHome, ESPMode::ThreadSafe> Home;      // the engine stays for as long as these two need it
	TUniquePtr<soundverse::cloud::Cloud> Cloud;
	TUniquePtr<soundverse::cloud::Radio> Radio;
	int32 Wanted = 0;      // the playlist asked for last wins
};
