#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DungeonAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;
class USoundWave;

/**
 * Dynamic soundtrack states matching data/manifests/audio_catalog.json.
 */
UENUM(BlueprintType)
enum class EDungeonMusicState : uint8
{
    MainMenu UMETA(DisplayName = "Main Menu"),
    Intro    UMETA(DisplayName = "Intro"),
    Calm     UMETA(DisplayName = "Calm"),
    Explore  UMETA(DisplayName = "Explore"),
    Tension  UMETA(DisplayName = "Tension"),
    Combat   UMETA(DisplayName = "Combat"),
    Victory  UMETA(DisplayName = "Victory"),
    Defeat   UMETA(DisplayName = "Defeat")
};

/**
 * Independent mix buses exposed to game logic and options UI.
 */
UENUM(BlueprintType)
enum class EDungeonAudioBus : uint8
{
    SFX      UMETA(DisplayName = "SFX"),
    Ambience UMETA(DisplayName = "Ambience"),
    Music    UMETA(DisplayName = "Music"),
    VO       UMETA(DisplayName = "VO"),
    UI       UMETA(DisplayName = "UI")
};

/**
 * Policy controlling how Music and Ambience duck while dialogue/VO lines are active.
 */
USTRUCT(BlueprintType)
struct DEVILAPPROACHES_API FDungeonVODuckingPolicy
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio")
    bool bEnabled = true;

    /** Linear gain multiplier applied to Music during active VO (~-9 dB default). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float MusicDuckGainLinear = 0.35f;

    /** Linear gain multiplier applied to Ambience during active VO (~-3.7 dB default). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float AmbienceDuckGainLinear = 0.65f;

    /** Ramp-down duration in seconds when VO begins. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio", meta = (ClampMin = "0.0", ClampMax = "5.0"))
    float FadeDownSeconds = 0.15f;

    /** Ramp-up duration in seconds after the last active VO line ends. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio", meta = (ClampMin = "0.0", ClampMax = "5.0"))
    float FadeUpSeconds = 0.60f;
};

/**
 * Per-state crossfade metadata for the dynamic music state machine.
 */
USTRUCT(BlueprintType)
struct DEVILAPPROACHES_API FDungeonMusicStateSpec
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio")
    FName CueId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio")
    bool bLoop = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Audio", meta = (ClampMin = "0.0", ClampMax = "10.0"))
    float DefaultCrossfadeSeconds = 2.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDungeonMusicStateChanged, EDungeonMusicState, OldState, EDungeonMusicState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDungeonAudioBusVolumeChanged, EDungeonAudioBus, Bus, float, NewVolume);

/**
 * UE 5.9 GameInstanceSubsystem managing dynamic music crossfades, VO ducking policy,
 * and per-bus (SFX / Ambience / Music / VO / UI) volume and mute controls.
 *
 * Designed to operate deterministically even before cooked SoundWave assets are assigned.
 */
UCLASS()
class DEVILAPPROACHES_API UDungeonAudioSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // --- Tick / Update ---
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void UpdateAudio(float DeltaSeconds);

    // --- Music state machine ---
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void TransitionToMusicState(EDungeonMusicState NewState, float CrossfadeSecondsOverride = -1.0f);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    EDungeonMusicState GetCurrentMusicState() const { return CurrentMusicState; }

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    EDungeonMusicState GetPreviousMusicState() const { return PreviousMusicState; }

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    bool IsCrossfading() const { return bIsCrossfading; }

    /** Linear crossfade blend [0..1] where 0 = PreviousMusicState, 1 = CurrentMusicState. */
    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    float GetCrossfadeAlpha() const { return CrossfadeAlpha; }

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    FDungeonMusicStateSpec GetMusicStateSpec(EDungeonMusicState State) const;

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void RegisterMusicSound(EDungeonMusicState State, USoundBase* Sound);

    // --- VO Ducking ---
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void SetVODuckingPolicy(const FDungeonVODuckingPolicy& NewPolicy);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    FDungeonVODuckingPolicy GetVODuckingPolicy() const { return VODuckingPolicy; }

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void BeginVOPlayback(FName LineId);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void EndVOPlayback(FName LineId);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void ClearAllActiveVO();

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    bool IsVODuckingActive() const { return VODuckingPolicy.bEnabled && ActiveVOLines.Num() > 0; }

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    float GetCurrentMusicDuckMultiplier() const { return CurrentMusicDuckMultiplier; }

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    float GetCurrentAmbienceDuckMultiplier() const { return CurrentAmbienceDuckMultiplier; }

    // --- Volume / Mute Controls ---
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void SetMasterVolume(float Volume);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    float GetMasterVolume() const { return MasterVolume; }

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void SetBusVolume(EDungeonAudioBus Bus, float Volume);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    float GetBusVolume(EDungeonAudioBus Bus) const;

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void SetBusMuted(EDungeonAudioBus Bus, bool bMuted);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    bool IsBusMuted(EDungeonAudioBus Bus) const;

    /** Effective linear gain including master volume, mute state, and VO ducking. */
    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    float GetEffectiveBusVolume(EDungeonAudioBus Bus) const;

    // --- SFX Playback ---
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void PlaySfxCue(const FString& CueId);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void PlaySfxCueVaried(const FString& BaseCuePrefix, int32 VariantCount, float PitchMin = 0.94f, float PitchMax = 1.06f, float VolumeScale = 1.0f);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void PlayCharacterClickSfx(const FString& CharacterFolder);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Audio")
    void PlaySfxAtLocation(const FString& CueId, FVector WorldLocation);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    int32 GetTotalSfxPlayedCount() const { return TotalSfxPlayedCount; }

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Audio")
    TArray<FString> GetRecentPlayedSfx() const { return RecentPlayedSfx; }

    // --- Events ---
    UPROPERTY(BlueprintAssignable, Category = "DevilApproaches|Audio")
    FOnDungeonMusicStateChanged OnMusicStateChanged;

    UPROPERTY(BlueprintAssignable, Category = "DevilApproaches|Audio")
    FOnDungeonAudioBusVolumeChanged OnBusVolumeChanged;

private:
    void InitDefaultSpecs();
    void ApplyAudioComponentVolumes();
    USoundWave* LoadAndCacheSfxWave(const FString& CueId);
    void RecordPlayedSfx(const FString& CueId, USoundWave* Wave, float Volume, float Pitch);
    EDungeonAudioBus ResolveSfxBus(const FString& CueId) const;
    static float MoveTowards(float Current, float Target, float MaxDelta);

    EDungeonMusicState CurrentMusicState = EDungeonMusicState::MainMenu;
    EDungeonMusicState PreviousMusicState = EDungeonMusicState::MainMenu;
    bool bIsCrossfading = false;
    float CrossfadeDuration = 0.0f;
    float CrossfadeElapsed = 0.0f;
    float CrossfadeAlpha = 1.0f;

    float MasterVolume = 1.0f;
    TMap<EDungeonAudioBus, float> BusVolumes;
    TMap<EDungeonAudioBus, bool> BusMuted;

    FDungeonVODuckingPolicy VODuckingPolicy;
    TSet<FName> ActiveVOLines;
    float CurrentMusicDuckMultiplier = 1.0f;
    float CurrentAmbienceDuckMultiplier = 1.0f;

    TMap<EDungeonMusicState, FDungeonMusicStateSpec> MusicStateSpecs;

    UPROPERTY(Transient)
    TMap<EDungeonMusicState, TObjectPtr<USoundBase>> MusicSounds;

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<USoundWave>> SfxWaveCache;

    TMap<FName, int32> LastVariantIndex;
    TArray<FString> RecentPlayedSfx;
    int32 TotalSfxPlayedCount = 0;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> ActiveMusicComponent;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> FadingOutMusicComponent;
};
