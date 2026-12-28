#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterFeedbackComponent.generated.h"

/**
 * Emotional / situational feedback mood for subterranean characters.
 */
UENUM(BlueprintType)
enum class ECharacterMood : uint8
{
    Neutral   UMETA(DisplayName = "Neutral"),
    Satisfied UMETA(DisplayName = "Satisfied"),
    Approving UMETA(DisplayName = "Approving"),
    Annoyed   UMETA(DisplayName = "Annoyed"),
    Angry     UMETA(DisplayName = "Angry"),
    Warning   UMETA(DisplayName = "Warning"),
    Hungry    UMETA(DisplayName = "Hungry"),
    Exhausted UMETA(DisplayName = "Exhausted")
};

/**
 * Cooldown-gated personality & diegetic feedback component.
 * Enforces per-unit cooldowns (8-20s) and a global cooldown (4s) with
 * shuffle-bag anti-repetition so character cues stay legible and non-spammy.
 */
UCLASS(ClassGroup = (DevilApproaches), meta = (BlueprintSpawnableComponent))
class DEVILAPPROACHES_API UCharacterFeedbackComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCharacterFeedbackComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    /** Set the character archetype identifier (e.g. "C02", "C03", "C04", "C05", "C06"). */
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Feedback")
    void SetArchetypeId(const FString& InArchetypeId);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Feedback")
    FString GetArchetypeId() const { return ArchetypeId; }

    /**
     * Attempt to dispatch a mood/feedback event.
     * Respects per-unit cooldown (clamped 8..20s) and global cooldown (4s).
     * Returns true if the event fired and updated the active mood/cue.
     */
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Feedback")
    bool TriggerFeedbackEvent(ECharacterMood NewMood, const TArray<FString>& CandidateCues, bool bBypassGlobalCooldown = false);

    /** Convenience overload for a single cue line. */
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Feedback")
    bool TriggerMood(ECharacterMood NewMood, const FString& CueLine = TEXT(""));

    /** Reset mood back to Neutral immediately. */
    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Feedback")
    void ClearMood();

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Feedback")
    ECharacterMood GetCurrentMood() const { return CurrentMood; }

    /** Human-readable label for the current mood state. */
    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Feedback")
    FString GetCurrentMoodLabel() const;

    /** Icon identifier tag corresponding to the active mood state. */
    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Feedback")
    FString GetActiveIconTag() const;

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Feedback")
    FString GetLastCueText() const { return LastCueText; }

    /** Per-unit cooldown duration in seconds (clamped to [8.0, 20.0]). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Feedback", meta = (ClampMin = "8.0", ClampMax = "20.0"))
    float PerUnitCooldownSeconds = 12.0f;

    /** Duration before a non-Neutral mood decays back to Neutral. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Feedback", meta = (ClampMin = "2.0", ClampMax = "60.0"))
    float MoodDecaySeconds = 12.0f;

    /** Minimum spacing in seconds between any two feedback dispatches globally. */
    static constexpr float GlobalCooldownSeconds = 4.0f;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DevilApproaches|Feedback")
    FString ArchetypeId = TEXT("C04");

private:
    FString SelectNextCueWithShuffle(const TArray<FString>& CandidateCues);

    ECharacterMood CurrentMood = ECharacterMood::Neutral;
    FString LastCueText;
    float LastUnitDispatchTime = -1000.0f;
    float MoodExpireTime = 0.0f;

    /** Shuffle bag of remaining cue indices to prevent immediate repetition. */
    TArray<int32> ShuffleBag;
    int32 LastCueCount = 0;
    int32 LastSelectedIndex = INDEX_NONE;
};
