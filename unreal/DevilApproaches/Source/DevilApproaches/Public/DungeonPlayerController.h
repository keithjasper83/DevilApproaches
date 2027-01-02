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
    Stockpile,
    Workshop,
    Door,
    Trap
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
public:
    // Main Menu 3D Gallery Stage (off-map pedestal + SceneCapture2D + mouse-rotate + anim cycle + boss smoke)
    void OpenGalleryStage(const FString& CharacterFolder, bool bIsBoss);
    void CloseGalleryStage();
    void RotateGalleryCharacter(float DeltaYaw);
    void CycleGalleryAnimation(int32 Dir);
    void TickGalleryStage(float DeltaTime);
    UTextureRenderTarget2D* GetGalleryRenderTarget() const { return GalleryRenderTarget; }
    FString GetGalleryAnimCaption() const { return GalleryAnimCaption; }

private:
    void SyncUnitActors(float SimDelta);
    void SyncHUDAndAudio(float DeltaTime);
    void BroadcastUnitMood(ECharacterMood Mood, const FString& CueLine);
    void PlaySfx(const FString& CueId);
    void PlaySfxVaried(const FString& BasePrefix, int32 VariantCount, float PitchMin = 0.94f, float PitchMax = 1.06f);
    void PlayCharacterSfx(const FString& CharacterFolder);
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

    UPROPERTY(Transient)
    class UTextureRenderTarget2D* GalleryRenderTarget = nullptr;

    UPROPERTY(Transient)
    class USceneCaptureComponent2D* GalleryCaptureComp = nullptr;

    UPROPERTY(Transient)
    AActor* GalleryStageActor = nullptr;

    UPROPERTY(Transient)
    ASkeletalMeshActor* GalleryPreviewActor = nullptr;

    UPROPERTY(Transient)
    TArray<AActor*> GallerySceneActors;

    UPROPERTY(Transient)
    TArray<AActor*> GalleryHeroLights;

    TWeakObjectPtr<class AExponentialHeightFog> SavedGalleryFogActor;
    FVector SavedFogLocation = FVector::ZeroVector;
    float SavedFogDensity = 0.16f;
    float SavedFogFalloff = 1.45f;
    float SavedFogStartDist = 520.0f;
    float SavedFogMaxOpacity = 0.55f;
    float SavedVolumetricDist = 4200.0f;
    float SavedVolumetricExtinction = 3.6f;
    float SavedVolumetricScattering = 0.76f;
    FLinearColor SavedFogInscatter = FLinearColor(0.08f, 0.11f, 0.18f, 1.0f);
    FColor SavedVolumetricAlbedo = FColor(195, 208, 228);
    bool bGalleryFogSaved = false;

    TArray<TWeakObjectPtr<UPointLightComponent>> GalleryFlickerLights;
    float GalleryFlickerTimeSec = 0.0f;

    UPROPERTY(Transient)
    TArray<class UStaticMeshComponent*> GallerySmokePuffs;

    void EnsureGalleryChamberSpawned(UWorld* World, const FVector& StageOrigin);
    void DestroyGalleryChamber();

    FString GalleryCharFolder;
    bool bGalleryIsBoss = false;
    int32 GalleryAnimIndex = 0;
    float GalleryAnimTimerSec = 0.0f;
    float GallerySmokeElapsedSec = 0.0f;
    float GalleryYawDeg = 180.0f;
    FString GalleryAnimCaption = TEXT("Animation: Idle");

    bool bGlideInitialized = false;
    float GlideElapsedSec = 0.0f;
    FVector GlideStartLoc = FVector::ZeroVector;
    FRotator GlideStartRot = FRotator::ZeroRotator;
    TMap<uint64, devil::core::SpeciesId> UnitSpecies;
    TMap<uint64, FVector> UnitWanderTargets;
    TMap<uint64, float> UnitWanderWait;
    TMap<uint64, float> UnitWaterSloshCooldown;
    TMap<uint64, float> UnitDigSfxCooldown;
    TMap<uint64, float> UnitCombatSfxCooldown;
    TMap<uint64, bool> UnitWasCarryingGold;
    TMap<uint64, devil::core::TileCoord> UnitLastDoorTile;
    TMap<uint64, float> SpatialEnemyWaterCooldown;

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
