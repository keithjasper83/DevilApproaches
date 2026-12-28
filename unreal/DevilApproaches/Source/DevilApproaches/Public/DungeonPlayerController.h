#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/CoreTypes.hpp"
#include "Core/SaveSerializer.hpp"
#include "CharacterFeedbackComponent.h"
#include "DungeonPlayerController.generated.h"

class AChunkVisualBuilder;
class ACameraActor;
class ADevilApproachesHUD;
class ASkeletalMeshActor;
class UPointLightComponent;
class UStaticMeshComponent;

enum class EUnitAnimState : uint8
{
    None = 0,
    Idle,
    Walk,
    Dig,
    Celebrate,
    Attack
};

enum class ECombatAnimPhase : uint8
{
    None = 0,
    Alert,
    Approach,
    ReadyStance,
    MeleeWindUp,
    MeleeContact,
    MeleeRecovery,
    RangedAim,
    RangedRelease,
    RangedReload,
    HitReact,
    Stagger,
    Retreat,
    Death,
    ReturnToIdle
};

struct FUnitCombatAnimRuntime
{
    ECombatAnimPhase Phase = ECombatAnimPhase::None;
    float PhaseTimer = 0.0f;
    int32 LastObservedHP = -1;
    bool bContactMarkerFired = false;
};

enum class EBuildTool : uint8
{
    DigClaim = 0,
    Treasury,
    Lair,
    AnimalPen,
    TrainingChamber,
    Archive,
    Stockpile
};

/**
 * Playable strategy controller:
 * - WASD / Arrows pan, Q/E rotate, Scroll zoom
 * - Left-click crew to pick up, right-click owned floor to drop
 * - Left-click or drag on terrain to queue Dig/Claim or paint rooms
 * - [1]-[6] active tool (Dig/Claim, Treasury, Lair, Animal Pen, Training, Archive)
 * - [R] hire Delver, [T] hire Ironclad Brute, [C] Crew Roster & Glossary
 * - [B] trigger test raid wave, [Enter] restart on Victory/Defeat
 * - [Space] pause/resume, [-]/[=] speed multiplier, [O] Options, [F12] Debug, [TAB] Sidebar
 * - [F5] Quick Save, [F9] Quick Load
 * - Drives live 20 Hz CampaignSim tick, skeletal playback, and R1 speed-0 freeze.
 */
UCLASS()
class DEVILAPPROACHES_API ADungeonPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ADungeonPlayerController();

    void SetStrategyCamera(ACameraActor* InCam, const FVector& InFocusPoint);
    void SetCameraFocusPoint(const FVector& NewFocusPoint);
    void SetChunkBuilder(AChunkVisualBuilder* InBuilder);

    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;

    FString GetActiveToolName() const;
    EBuildTool GetActiveTool() const { return ActiveTool; }
    bool HasHoveredTile() const { return bHasHoveredTile; }
    FString GetHoveredTileInfo() const { return HoveredTileInfo; }
    uint64 GetHoveredUnitId() const { return HoveredUnitId; }
    uint64 GetSelectedCrewId() const { return SelectedCrewId; }
    bool IsInCreatureView() const;
    void EnterCreatureView();
    void ExitCreatureView();
    bool GetUnitWorldLocation(uint64 UnitId, FVector& Location) const;
    bool GetHoverHighlightCenter(FVector& Center, int32& WallFaces) const;
    FVector GetCameraFocusPoint() const { return FocusPoint; }

    bool IsDragSelecting() const { return bIsDragSelecting; }
    void GetDragRect(devil::core::TileCoord& OutMin, devil::core::TileCoord& OutMax) const;
    devil::core::RoomId GetSelectedRoomId() const { return SelectedRoomId; }

    // Public UI/command hooks (used by both hotkeys and clickable HUD sidebar HitBoxes)
    void SelectTool(EBuildTool Tool);
    void HireSpecies(devil::core::SpeciesId Species);
    void HireDelver();
    void HireBrute();
    void ToggleCrewRoster();
    void ToggleDebugQueueOverlay();
    void TriggerTestRaid();
    void RestartAfterOutcome();
    void TogglePause();
    void AdjustSpeed(bool bFaster);
    void QuickSave();
    void QuickLoad();

protected:
    virtual void SetupInputComponent() override;

private:
    void HandleLeftPress();
    void HandleLeftRelease();
    void HandleRightPress();
    void HandleMouseWheelAxis(float Value);
    void UpdateCreatureView(float DeltaTime, float SimDelta);
    void RestoreStrategyInput();
    void CommitDragSelection(const devil::core::TileCoord& MinTile, const devil::core::TileCoord& MaxTile);
    void HireCreature(devil::core::SpeciesId Species, int64 CostGold, const FString& Label);

    void UpdateCameraTransform();
    void UpdateHoveredTile();
    void BindHUDCallbacks();
    void ClearSelectedRoom();
    void ClearUnitActors();
    void SyncDelverLanternVisibility(uint64 UnitId, bool bVisible);
    void SyncUnitActors(float SimDelta);
    void SyncHUDAndAudio(float DeltaTime);
    void BroadcastUnitMood(ECharacterMood Mood, const FString& CueLine);
    void PlaySfx(const FString& CueId);
    void Toast(const FString& Message);

    UPROPERTY()
    ACameraActor* StrategyCam = nullptr;

    UPROPERTY()
    AChunkVisualBuilder* ChunkBuilder = nullptr;

    UPROPERTY()
    TMap<uint64, ASkeletalMeshActor*> UnitActors;

    TMap<uint64, float> UnitBaseZ;
    TMap<uint64, EUnitAnimState> UnitAnimStates;
    TMap<uint64, FUnitCombatAnimRuntime> UnitCombatAnimRuntime;
    TMap<uint64, TWeakObjectPtr<UStaticMeshComponent>> DelverLanternMeshes;
    TMap<uint64, TWeakObjectPtr<UPointLightComponent>> DelverLanternLights;
    TMap<uint64, TWeakObjectPtr<UStaticMeshComponent>> UnitCarryGoldMeshes;
    TMap<uint64, float> UnitEmergenceTimers;
    UPROPERTY(Transient)
    TMap<uint64, ASkeletalMeshActor*> SpatialEnemyActors;
    UPROPERTY(Transient)
    ASkeletalMeshActor* ActiveBossActor = nullptr;

    bool bGlideInitialized = false;
    float GlideElapsedSec = 0.0f;
    FVector GlideStartLoc = FVector::ZeroVector;
    FRotator GlideStartRot = FRotator::ZeroRotator;
    TMap<uint64, devil::core::SpeciesId> UnitSpecies;
    TMap<uint64, FVector> UnitWanderTargets;
    TMap<uint64, float> UnitWanderWait;

    TWeakObjectPtr<ADevilApproachesHUD> BoundHUD;

    FVector FocusPoint = FVector(6400.0f, 6400.0f, 0.0f);
    float CameraDistance = 3600.0f;
    float TargetCameraDistance = 3600.0f;
    float CameraPitchDeg = -48.0f;
    float CameraYawDeg = 45.0f;
    float PanSpeed = 2400.0f;

    EBuildTool ActiveTool = EBuildTool::DigClaim;
    bool bHasHoveredTile = false;
    devil::core::TileCoord HoveredTile{0, 0};
    uint64 HoveredUnitId = 0;
    uint64 SelectedCrewId = 0;
    UPROPERTY(Transient)
    TObjectPtr<ACameraActor> CreatureCamera;
    FRotator CreatureViewRotation = FRotator::ZeroRotator;
    devil::core::RoomId SelectedRoomId = 0;
    FString HoveredTileInfo;

    bool bIsDragSelecting = false;
    devil::core::TileCoord DragStartTile{0, 0};
    devil::core::TileCoord DragCurrentTile{0, 0};

    double LastSyncedSimTimeSec = 0.0;
    int32 LastSavedSpeed = 1;
    uint64 LastCompletedJobsSeen = 0;
    size_t LastDigCompletedSeen = 0;
    size_t LastClaimCompletedSeen = 0;
    size_t LastFortifyCompletedSeen = 0;
    size_t LastDepositCompletedSeen = 0;
    int64 LastFloorGoldTotal = 0;
    bool bFloorGoldBaselineSet = false;
    size_t LastActiveJobCount = 0;
    int64 LastGoldMilliSeen = 0;
    bool bGoldBaselineSet = false;
    devil::core::CampaignOutcome LastOutcomeSeen = devil::core::CampaignOutcome::InProgress;
    bool bWasRaidActive = false;
    bool bMusicInitialized = false;
};
