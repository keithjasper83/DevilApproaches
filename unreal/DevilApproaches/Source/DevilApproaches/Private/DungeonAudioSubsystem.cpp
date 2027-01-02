#include "DungeonAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"

void UDungeonAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    InitDefaultSpecs();

    // Defaults synchronized with data/manifests/audio_catalog.json
    MasterVolume = 1.0f;
    BusVolumes.Add(EDungeonAudioBus::SFX, 0.85f);
    BusVolumes.Add(EDungeonAudioBus::Ambience, 0.70f);
    BusVolumes.Add(EDungeonAudioBus::Music, 0.75f);
    BusVolumes.Add(EDungeonAudioBus::VO, 1.00f);
    BusVolumes.Add(EDungeonAudioBus::UI, 0.80f);

    BusMuted.Add(EDungeonAudioBus::SFX, false);
    BusMuted.Add(EDungeonAudioBus::Ambience, false);
    BusMuted.Add(EDungeonAudioBus::Music, false);
    BusMuted.Add(EDungeonAudioBus::VO, false);
    BusMuted.Add(EDungeonAudioBus::UI, false);

    CurrentMusicState = EDungeonMusicState::MainMenu;
    PreviousMusicState = EDungeonMusicState::MainMenu;
    bIsCrossfading = false;
    CrossfadeDuration = 0.0f;
    CrossfadeElapsed = 0.0f;
    CrossfadeAlpha = 1.0f;

    CurrentMusicDuckMultiplier = 1.0f;
    CurrentAmbienceDuckMultiplier = 1.0f;
    ActiveVOLines.Reset();
}

void UDungeonAudioSubsystem::Deinitialize()
{
    if (ActiveMusicComponent)
    {
        ActiveMusicComponent->Stop();
        ActiveMusicComponent = nullptr;
    }
    if (FadingOutMusicComponent)
    {
        FadingOutMusicComponent->Stop();
        FadingOutMusicComponent = nullptr;
    }
    MusicSounds.Reset();
    SfxWaveCache.Reset();
    ActiveVOLines.Reset();
    Super::Deinitialize();
}

void UDungeonAudioSubsystem::InitDefaultSpecs()
{
    MusicStateSpecs.Reset();
    MusicStateSpecs.Add(EDungeonMusicState::MainMenu, { FName(TEXT("MUS_MAIN_MENU_01")), true, 2.0f });
    MusicStateSpecs.Add(EDungeonMusicState::Intro,    { FName(TEXT("MUS_INTRO_01")),     false, 1.5f });
    MusicStateSpecs.Add(EDungeonMusicState::Calm,     { FName(TEXT("MUS_PILOT_CALM_01")), true, 2.5f });
    MusicStateSpecs.Add(EDungeonMusicState::Explore,  { FName(TEXT("MUS_EXPLORE_01")),   true, 2.0f });
    MusicStateSpecs.Add(EDungeonMusicState::Tension,  { FName(TEXT("MUS_TENSION_01")),   true, 1.25f });
    MusicStateSpecs.Add(EDungeonMusicState::Combat,   { FName(TEXT("MUS_COMBAT_01")),    true, 0.75f });
    MusicStateSpecs.Add(EDungeonMusicState::Victory,  { FName(TEXT("MUS_VICTORY_01")),   false, 1.0f });
    MusicStateSpecs.Add(EDungeonMusicState::Defeat,   { FName(TEXT("MUS_DEFEAT_01")),    false, 1.5f });
}

void UDungeonAudioSubsystem::UpdateAudio(float DeltaSeconds)
{
    const float ClampedDt = FMath::Max(0.0f, DeltaSeconds);
    if (ClampedDt <= 0.0f)
    {
        return;
    }

    // 1. Crossfade state machine progression
    if (bIsCrossfading)
    {
        if (CrossfadeDuration <= KINDA_SMALL_NUMBER)
        {
            CrossfadeAlpha = 1.0f;
            bIsCrossfading = false;
        }
        else
        {
            CrossfadeElapsed += ClampedDt;
            CrossfadeAlpha = FMath::Clamp(CrossfadeElapsed / CrossfadeDuration, 0.0f, 1.0f);
            if (CrossfadeAlpha >= 1.0f)
            {
                bIsCrossfading = false;
            }
        }

        if (!bIsCrossfading && FadingOutMusicComponent)
        {
            FadingOutMusicComponent->Stop();
            FadingOutMusicComponent = nullptr;
        }
    }

    // 2. VO ducking ramp
    const bool bShouldDuck = IsVODuckingActive();
    const float TargetMusicDuck = bShouldDuck ? FMath::Clamp(VODuckingPolicy.MusicDuckGainLinear, 0.0f, 1.0f) : 1.0f;
    const float TargetAmbDuck = bShouldDuck ? FMath::Clamp(VODuckingPolicy.AmbienceDuckGainLinear, 0.0f, 1.0f) : 1.0f;

    const float RampSeconds = bShouldDuck ? VODuckingPolicy.FadeDownSeconds : VODuckingPolicy.FadeUpSeconds;
    if (RampSeconds <= KINDA_SMALL_NUMBER)
    {
        CurrentMusicDuckMultiplier = TargetMusicDuck;
        CurrentAmbienceDuckMultiplier = TargetAmbDuck;
    }
    else
    {
        const float MusicRate = FMath::Abs(1.0f - VODuckingPolicy.MusicDuckGainLinear) / RampSeconds;
        const float AmbRate = FMath::Abs(1.0f - VODuckingPolicy.AmbienceDuckGainLinear) / RampSeconds;
        CurrentMusicDuckMultiplier = MoveTowards(CurrentMusicDuckMultiplier, TargetMusicDuck, MusicRate * ClampedDt);
        CurrentAmbienceDuckMultiplier = MoveTowards(CurrentAmbienceDuckMultiplier, TargetAmbDuck, AmbRate * ClampedDt);
    }

    ApplyAudioComponentVolumes();
}

void UDungeonAudioSubsystem::TransitionToMusicState(EDungeonMusicState NewState, float CrossfadeSecondsOverride)
{
    if (NewState == CurrentMusicState && !bIsCrossfading)
    {
        return;
    }

    const EDungeonMusicState OldState = CurrentMusicState;
    PreviousMusicState = OldState;
    CurrentMusicState = NewState;

    const FDungeonMusicStateSpec Spec = GetMusicStateSpec(NewState);
    CrossfadeDuration = (CrossfadeSecondsOverride >= 0.0f) ? CrossfadeSecondsOverride : Spec.DefaultCrossfadeSeconds;
    CrossfadeElapsed = 0.0f;

    if (FadingOutMusicComponent)
    {
        FadingOutMusicComponent->Stop();
        FadingOutMusicComponent = nullptr;
    }
    FadingOutMusicComponent = ActiveMusicComponent;
    ActiveMusicComponent = nullptr;

    if (CrossfadeDuration <= KINDA_SMALL_NUMBER)
    {
        bIsCrossfading = false;
        CrossfadeAlpha = 1.0f;
        if (FadingOutMusicComponent)
        {
            FadingOutMusicComponent->Stop();
            FadingOutMusicComponent = nullptr;
        }
    }
    else
    {
        bIsCrossfading = true;
        CrossfadeAlpha = 0.0f;
    }

    // Spawn AudioComponent if a SoundBase asset has been registered for this state
    if (TObjectPtr<USoundBase>* FoundSound = MusicSounds.Find(NewState))
    {
        if (FoundSound && FoundSound->Get() && GetGameInstance())
        {
            if (UWorld* World = GetGameInstance()->GetWorld())
            {
                const float InitialGain = bIsCrossfading ? 0.0f : GetEffectiveBusVolume(EDungeonAudioBus::Music);
                ActiveMusicComponent = UGameplayStatics::SpawnSound2D(
                    World,
                    FoundSound->Get(),
                    InitialGain,
                    1.0f,
                    0.0f,
                    nullptr,
                    /*bPersistAcrossLevelTransition=*/true,
                    /*bAutoDestroy=*/false
                );
            }
        }
    }

    ApplyAudioComponentVolumes();
    OnMusicStateChanged.Broadcast(OldState, NewState);
}

FDungeonMusicStateSpec UDungeonAudioSubsystem::GetMusicStateSpec(EDungeonMusicState State) const
{
    if (const FDungeonMusicStateSpec* Found = MusicStateSpecs.Find(State))
    {
        return *Found;
    }
    return FDungeonMusicStateSpec{};
}

void UDungeonAudioSubsystem::RegisterMusicSound(EDungeonMusicState State, USoundBase* Sound)
{
    if (Sound)
    {
        MusicSounds.Add(State, Sound);
    }
    else
    {
        MusicSounds.Remove(State);
    }
}

void UDungeonAudioSubsystem::SetVODuckingPolicy(const FDungeonVODuckingPolicy& NewPolicy)
{
    VODuckingPolicy = NewPolicy;
    VODuckingPolicy.MusicDuckGainLinear = FMath::Clamp(VODuckingPolicy.MusicDuckGainLinear, 0.0f, 1.0f);
    VODuckingPolicy.AmbienceDuckGainLinear = FMath::Clamp(VODuckingPolicy.AmbienceDuckGainLinear, 0.0f, 1.0f);
    VODuckingPolicy.FadeDownSeconds = FMath::Max(0.0f, VODuckingPolicy.FadeDownSeconds);
    VODuckingPolicy.FadeUpSeconds = FMath::Max(0.0f, VODuckingPolicy.FadeUpSeconds);
}

void UDungeonAudioSubsystem::BeginVOPlayback(FName LineId)
{
    if (!LineId.IsNone())
    {
        ActiveVOLines.Add(LineId);
    }
}

void UDungeonAudioSubsystem::EndVOPlayback(FName LineId)
{
    ActiveVOLines.Remove(LineId);
}

void UDungeonAudioSubsystem::ClearAllActiveVO()
{
    ActiveVOLines.Reset();
}

void UDungeonAudioSubsystem::SetMasterVolume(float Volume)
{
    MasterVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
    ApplyAudioComponentVolumes();
}

void UDungeonAudioSubsystem::SetBusVolume(EDungeonAudioBus Bus, float Volume)
{
    const float Clamped = FMath::Clamp(Volume, 0.0f, 1.0f);
    BusVolumes.Add(Bus, Clamped);
    ApplyAudioComponentVolumes();
    OnBusVolumeChanged.Broadcast(Bus, Clamped);
}

float UDungeonAudioSubsystem::GetBusVolume(EDungeonAudioBus Bus) const
{
    if (const float* Found = BusVolumes.Find(Bus))
    {
        return *Found;
    }
    return 1.0f;
}

void UDungeonAudioSubsystem::SetBusMuted(EDungeonAudioBus Bus, bool bMuted)
{
    BusMuted.Add(Bus, bMuted);
    ApplyAudioComponentVolumes();
}

bool UDungeonAudioSubsystem::IsBusMuted(EDungeonAudioBus Bus) const
{
    if (const bool* Found = BusMuted.Find(Bus))
    {
        return *Found;
    }
    return false;
}

float UDungeonAudioSubsystem::GetEffectiveBusVolume(EDungeonAudioBus Bus) const
{
    if (IsBusMuted(Bus))
    {
        return 0.0f;
    }

    float Effective = MasterVolume * GetBusVolume(Bus);
    if (Bus == EDungeonAudioBus::Music)
    {
        Effective *= CurrentMusicDuckMultiplier;
    }
    else if (Bus == EDungeonAudioBus::Ambience)
    {
        Effective *= CurrentAmbienceDuckMultiplier;
    }
    return FMath::Clamp(Effective, 0.0f, 1.0f);
}

void UDungeonAudioSubsystem::PlaySfxCue(const FString& CueId)
{
    const EDungeonAudioBus Bus = ResolveSfxBus(CueId);
    const float Volume = GetEffectiveBusVolume(Bus);
    if (Volume <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
    if (!World)
    {
        return;
    }

    if (USoundWave* Wave = LoadAndCacheSfxWave(CueId))
    {
        UGameplayStatics::PlaySound2D(World, Wave, Volume);
        RecordPlayedSfx(CueId, Wave, Volume, 1.0f);
    }
}

void UDungeonAudioSubsystem::PlaySfxCueVaried(const FString& BaseCuePrefix, int32 VariantCount, float PitchMin, float PitchMax, float VolumeScale)
{
    if (BaseCuePrefix.IsEmpty() || VariantCount <= 0)
    {
        return;
    }

    const FName PrefixKey(*BaseCuePrefix);
    int32 Chosen = 1;
    if (VariantCount > 1)
    {
        const int32 Prev = LastVariantIndex.FindRef(PrefixKey);
        Chosen = FMath::RandRange(1, VariantCount);
        if (Chosen == Prev)
        {
            Chosen = (Chosen % VariantCount) + 1;
        }
        LastVariantIndex.Add(PrefixKey, Chosen);
    }

    const FString CueId = FString::Printf(TEXT("%s_%02d"), *BaseCuePrefix, Chosen);
    const EDungeonAudioBus Bus = ResolveSfxBus(CueId);
    const float Volume = GetEffectiveBusVolume(Bus) * FMath::Clamp(VolumeScale, 0.0f, 1.5f);
    if (Volume <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
    if (!World)
    {
        return;
    }

    if (USoundWave* Wave = LoadAndCacheSfxWave(CueId))
    {
        const float Pitch = FMath::FRandRange(FMath::Min(PitchMin, PitchMax), FMath::Max(PitchMin, PitchMax));
        UGameplayStatics::PlaySound2D(World, Wave, Volume, Pitch);
        RecordPlayedSfx(CueId, Wave, Volume, Pitch);
    }
}

void UDungeonAudioSubsystem::PlayCharacterClickSfx(const FString& CharacterFolder)
{
    if (CharacterFolder.IsEmpty())
    {
        return;
    }
    PlaySfxCueVaried(FString::Printf(TEXT("SFX_CHAR_%s"), *CharacterFolder), 5, 0.95f, 1.05f, 1.0f);
}

void UDungeonAudioSubsystem::PlaySfxAtLocation(const FString& CueId, FVector WorldLocation)
{
    const EDungeonAudioBus Bus = ResolveSfxBus(CueId);
    const float Volume = GetEffectiveBusVolume(Bus);
    if (Volume <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
    if (!World)
    {
        return;
    }

    if (USoundWave* Wave = LoadAndCacheSfxWave(CueId))
    {
        float Atten = 1.0f;
        if (APlayerController* PC = World->GetFirstPlayerController())
        {
            FVector CamLoc;
            FRotator CamRot;
            PC->GetPlayerViewPoint(CamLoc, CamRot);
            const float Dist = FVector::Dist(CamLoc, WorldLocation);
            Atten = FMath::Clamp(1.0f - (Dist - 1200.0f) / 4200.0f, 0.28f, 1.0f);
        }
        const float Pitch = FMath::FRandRange(0.95f, 1.05f);
        UGameplayStatics::PlaySound2D(World, Wave, Volume * Atten, Pitch);
        RecordPlayedSfx(CueId, Wave, Volume * Atten, Pitch);
    }
}

void UDungeonAudioSubsystem::RecordPlayedSfx(const FString& CueId, USoundWave* Wave, float Volume, float Pitch)
{
    ++TotalSfxPlayedCount;
    const float Dur = Wave ? Wave->Duration : 0.0f;
    RecentPlayedSfx.Add(FString::Printf(TEXT("%s (dur=%.2fs vol=%.2f pitch=%.2f)"), *CueId, Dur, Volume, Pitch));
    if (RecentPlayedSfx.Num() > 64)
    {
        RecentPlayedSfx.RemoveAt(0, RecentPlayedSfx.Num() - 64);
    }
}

USoundWave* UDungeonAudioSubsystem::LoadAndCacheSfxWave(const FString& CueId)
{
    if (CueId.IsEmpty())
    {
        return nullptr;
    }

    const FName CueKey(*CueId);
    if (const TObjectPtr<USoundWave>* Cached = SfxWaveCache.Find(CueKey))
    {
        if (Cached->Get())
        {
            return Cached->Get();
        }
    }

    const FString ObjectPath = FString::Printf(TEXT("/Game/DevilApproaches/Audio/SFX/%s.%s"), *CueId, *CueId);
    USoundWave* LoadedWave = LoadObject<USoundWave>(nullptr, *ObjectPath);
    if (LoadedWave)
    {
        SfxWaveCache.Add(CueKey, LoadedWave);
    }
    return LoadedWave;
}

EDungeonAudioBus UDungeonAudioSubsystem::ResolveSfxBus(const FString& CueId) const
{
    if (CueId.StartsWith(TEXT("SFX_UI_"), ESearchCase::IgnoreCase)
        || CueId.StartsWith(TEXT("UI_"), ESearchCase::IgnoreCase))
    {
        return EDungeonAudioBus::UI;
    }
    return EDungeonAudioBus::SFX;
}

void UDungeonAudioSubsystem::ApplyAudioComponentVolumes()
{
    const float EffectiveMusic = GetEffectiveBusVolume(EDungeonAudioBus::Music);
    if (ActiveMusicComponent)
    {
        ActiveMusicComponent->SetVolumeMultiplier(EffectiveMusic * CrossfadeAlpha);
    }
    if (FadingOutMusicComponent)
    {
        FadingOutMusicComponent->SetVolumeMultiplier(EffectiveMusic * (1.0f - CrossfadeAlpha));
    }
}

float UDungeonAudioSubsystem::MoveTowards(float Current, float Target, float MaxDelta)
{
    if (FMath::Abs(Target - Current) <= MaxDelta)
    {
        return Target;
    }
    return Current + FMath::Sign(Target - Current) * MaxDelta;
}
