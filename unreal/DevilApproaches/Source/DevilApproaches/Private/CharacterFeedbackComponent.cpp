#include "CharacterFeedbackComponent.h"
#include "Engine/World.h"

namespace
{
    // Track global feedback dispatch time per World so PIE restarts never inherit stale timestamps.
    TMap<TWeakObjectPtr<const UWorld>, float>& GetGlobalDispatchMap()
    {
        static TMap<TWeakObjectPtr<const UWorld>, float> DispatchMap;
        return DispatchMap;
    }

    float GetWorldTimeSafe(const UWorld* World)
    {
        return World ? World->GetTimeSeconds() : 0.0f;
    }

    void PruneStaleWorlds(TMap<TWeakObjectPtr<const UWorld>, float>& Map)
    {
        for (auto It = Map.CreateIterator(); It; ++It)
        {
            if (!It.Key().IsValid())
            {
                It.RemoveCurrent();
            }
        }
    }
}

UCharacterFeedbackComponent::UCharacterFeedbackComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.25f;
}

void UCharacterFeedbackComponent::BeginPlay()
{
    Super::BeginPlay();
    PerUnitCooldownSeconds = FMath::Clamp(PerUnitCooldownSeconds, 8.0f, 20.0f);
    LastUnitDispatchTime = -PerUnitCooldownSeconds;
    MoodExpireTime = 0.0f;
    CurrentMood = ECharacterMood::Neutral;
    LastCueText.Reset();
    ShuffleBag.Reset();
    LastCueCount = 0;
    LastSelectedIndex = INDEX_NONE;
}

void UCharacterFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (CurrentMood != ECharacterMood::Neutral)
    {
        const float Now = GetWorldTimeSafe(GetWorld());
        if (Now >= MoodExpireTime)
        {
            ClearMood();
        }
    }
}

void UCharacterFeedbackComponent::SetArchetypeId(const FString& InArchetypeId)
{
    ArchetypeId = InArchetypeId;
    ShuffleBag.Reset();
    LastCueCount = 0;
    LastSelectedIndex = INDEX_NONE;

    if (ArchetypeId.Contains(TEXT("C02")))
    {
        PerUnitCooldownSeconds = 12.0f;
    }
    else if (ArchetypeId.Contains(TEXT("C03")))
    {
        PerUnitCooldownSeconds = 15.0f;
    }
    else if (ArchetypeId.Contains(TEXT("C04")))
    {
        PerUnitCooldownSeconds = 10.0f;
    }
    else if (ArchetypeId.Contains(TEXT("C05")))
    {
        PerUnitCooldownSeconds = 18.0f;
    }
    else if (ArchetypeId.Contains(TEXT("C06")))
    {
        PerUnitCooldownSeconds = 20.0f;
    }
    else
    {
        PerUnitCooldownSeconds = FMath::Clamp(PerUnitCooldownSeconds, 8.0f, 20.0f);
    }
}

bool UCharacterFeedbackComponent::TriggerFeedbackEvent(ECharacterMood NewMood, const TArray<FString>& CandidateCues, bool bBypassGlobalCooldown)
{
    UWorld* World = GetWorld();
    const float Now = GetWorldTimeSafe(World);
    const float EffectivePerUnitCooldown = FMath::Clamp(PerUnitCooldownSeconds, 8.0f, 20.0f);

    // Per-unit cooldown gate (handle world time reset cleanly)
    if (Now >= LastUnitDispatchTime && (Now - LastUnitDispatchTime) < EffectivePerUnitCooldown)
    {
        return false;
    }

    // Global cooldown gate (4s across all characters in the same world)
    auto& GlobalMap = GetGlobalDispatchMap();
    PruneStaleWorlds(GlobalMap);
    if (!bBypassGlobalCooldown && World)
    {
        if (const float* LastGlobal = GlobalMap.Find(World))
        {
            if (Now >= *LastGlobal && (Now - *LastGlobal) < GlobalCooldownSeconds)
            {
                return false;
            }
        }
    }

    CurrentMood = NewMood;
    LastCueText = SelectNextCueWithShuffle(CandidateCues);
    LastUnitDispatchTime = Now;
    MoodExpireTime = Now + FMath::Max(2.0f, MoodDecaySeconds);

    if (World)
    {
        GlobalMap.Add(World, Now);
    }

    return true;
}

bool UCharacterFeedbackComponent::TriggerMood(ECharacterMood NewMood, const FString& CueLine)
{
    TArray<FString> Candidates;
    if (!CueLine.IsEmpty())
    {
        Candidates.Add(CueLine);
    }
    return TriggerFeedbackEvent(NewMood, Candidates, false);
}

void UCharacterFeedbackComponent::ClearMood()
{
    CurrentMood = ECharacterMood::Neutral;
    LastCueText.Reset();
    MoodExpireTime = 0.0f;
}

FString UCharacterFeedbackComponent::GetCurrentMoodLabel() const
{
    switch (CurrentMood)
    {
    case ECharacterMood::Satisfied: return TEXT("Satisfied");
    case ECharacterMood::Approving: return TEXT("Approving");
    case ECharacterMood::Annoyed:   return TEXT("Annoyed");
    case ECharacterMood::Angry:     return TEXT("Furious");
    case ECharacterMood::Warning:   return TEXT("Alert");
    case ECharacterMood::Hungry:    return TEXT("Hungry");
    case ECharacterMood::Exhausted: return TEXT("Exhausted");
    case ECharacterMood::Neutral:
    default:                        return TEXT("Steady");
    }
}

FString UCharacterFeedbackComponent::GetActiveIconTag() const
{
    // C06 uses silent dread icon tags instead of standard crew mood icons.
    if (ArchetypeId.Contains(TEXT("C06")) && CurrentMood == ECharacterMood::Warning)
    {
        return TEXT("icon_dread_tremor");
    }

    switch (CurrentMood)
    {
    case ECharacterMood::Satisfied: return TEXT("icon_mood_satisfied");
    case ECharacterMood::Approving: return TEXT("icon_mood_approving");
    case ECharacterMood::Annoyed:   return TEXT("icon_mood_annoyed");
    case ECharacterMood::Angry:     return TEXT("icon_mood_angry");
    case ECharacterMood::Warning:   return TEXT("icon_mood_warning");
    case ECharacterMood::Hungry:    return TEXT("icon_mood_hungry");
    case ECharacterMood::Exhausted: return TEXT("icon_mood_exhausted");
    case ECharacterMood::Neutral:
    default:                        return TEXT("icon_mood_neutral");
    }
}

FString UCharacterFeedbackComponent::SelectNextCueWithShuffle(const TArray<FString>& CandidateCues)
{
    const int32 Count = CandidateCues.Num();
    if (Count == 0)
    {
        return FString();
    }
    if (Count == 1)
    {
        LastSelectedIndex = 0;
        LastCueCount = 1;
        return CandidateCues[0];
    }

    if (LastCueCount != Count || ShuffleBag.Num() == 0)
    {
        ShuffleBag.Reset(Count);
        for (int32 i = 0; i < Count; ++i)
        {
            ShuffleBag.Add(i);
        }
        // Fisher-Yates shuffle
        for (int32 i = Count - 1; i > 0; --i)
        {
            const int32 SwapIdx = FMath::RandRange(0, i);
            ShuffleBag.Swap(i, SwapIdx);
        }
        // Avoid immediate repeat across bag refills
        if (ShuffleBag.Last() == LastSelectedIndex && ShuffleBag.Num() > 1)
        {
            ShuffleBag.Swap(0, ShuffleBag.Num() - 1);
        }
        LastCueCount = Count;
    }

    const int32 ChosenIndex = ShuffleBag.Pop(EAllowShrinking::No);
    LastSelectedIndex = ChosenIndex;
    return CandidateCues.IsValidIndex(ChosenIndex) ? CandidateCues[ChosenIndex] : FString();
}
