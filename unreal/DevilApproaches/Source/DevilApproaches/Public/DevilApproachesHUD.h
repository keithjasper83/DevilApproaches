#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/RosterUtils.hpp"
#include "UI/DevilUIStyle.h"
#include "DevilApproachesHUD.generated.h"

class UFont;
class UMaterialInstanceDynamic;
class UTexture2D;
class SDevilApproachesRootWidget;

/**
 * Top-level HUD presentation state for menu, intro animatic, live play, and end screens.
 * Defaults to Playing so launching the current build stays immediately playable.
 */
UENUM(BlueprintType)
enum class EHUDFlowState : uint8
{
    MainMenu      UMETA(DisplayName = "Main Menu"),
    IntroAnimatic UMETA(DisplayName = "Intro Animatic"),
    Playing       UMETA(DisplayName = "Playing"),
    Victory       UMETA(DisplayName = "Victory"),
    Defeat        UMETA(DisplayName = "Defeat")
};

UENUM(BlueprintType)
enum class ERosterTab : uint8
{
    CrewAndInspector UMETA(DisplayName = "Crew Roster & Inspector"),
    Glossary         UMETA(DisplayName = "Units & Rooms Glossary")
};

/**
 * Physical-pixel HUD bounding-box snapshot measured via FGeometry::GetRenderBoundingRect()
 * and converted to unscaled viewport client pixels (0..ResX, 0..ResY).
 */
struct FDevilHUDLayoutSnapshot
{
    int32 ViewportWidth = 0;
    int32 ViewportHeight = 0;
    float DpiScale = 1.0f;
    FString SidebarState = TEXT("Expanded");
    FVector4f TopBarRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f SidebarRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f HeaderToggleRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f CrewRosterToggleRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f CrewScrollRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f MinimapRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f CrewEyesRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f OptionsRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f FpsCounterRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    FVector4f NewGameRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    TArray<FVector4f> CrewMedallionRects;
    TArray<FVector4f> BuildOrderRects;
    TArray<FVector4f> SessionButtonRects;
    FVector4f ObjectivesRect = FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    float CrewScrollOffset = 0.0f;
    int32 CrewCatalogCount = 15;
    int32 ClippedLabelCount = 0;
    TArray<FString> ClippedLabels;
    int32 OverlapCount = 0;
};

/**
 * Pure C++ Slate HUD for Devil Approaches:
 * - Mounted directly onto UGameViewportClient (no duplicate SDPIScaler)
 * - Continuous obsidian/bronze Top Bar (68u), 7 resource slots + Gold glimmer,
 *   iron-capped Blood-Vial Heart bar, toggleable animated Blood Drips
 * - 3-state collapsible Dungeon Command right sidebar (392u) with Deep map dynamic minimap,
 *   2x3 Build Orders (M_UI_BuildPlaque), 15-unit CREW carousel with 2.5D medallions, and Session row
 * - Bottom-left Objectives card + non-overlapping Hover Tile Pill
 * - Crew Roster & 15+15 Glossary modal [C], Pausing Options [O], Debug Console [F12], Queue Overlay [G]
 */
UCLASS()
class DEVILAPPROACHES_API ADevilApproachesHUD : public AHUD
{
    GENERATED_BODY()

public:
    ADevilApproachesHUD();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;

    void ShowToast(const FString& Message, float DurationSeconds = 3.0f);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|HUD")
    void SetFlowState(EHUDFlowState NewState);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|HUD")
    EHUDFlowState GetFlowState() const { return FlowState; }

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|HUD")
    void SetIntroShotIndex(int32 NewShotIndex);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|HUD")
    void AdvanceIntroShot();

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|HUD")
    void SetObjectiveText(const FString& InObjectiveText);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|HUD")
    void ToggleCrewRoster();

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|HUD")
    bool IsCrewRosterOpen() const;

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|HUD")
    void ToggleDebugQueueOverlay();

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|HUD")
    bool IsDebugQueueOverlayOpen() const;

    bool IsPointInHUDChrome(float ScreenX, float ScreenY) const;

    // Cross-workstream WS2 <-> WS4 bridge
    FDevilHUDLayoutSnapshot GetHUDLayoutSnapshot() const;
    bool IsPointOverCrewScroll(float ScreenX, float ScreenY) const;
    void SetWorldGridDimensions(int32 Width, int32 Height, float TileCm);
    void SetMinimapPanHandler(TFunction<void(const FVector&)> Handler);
    void SetHireSpeciesHandler(TFunction<void(devil::core::SpeciesId)> Handler);

    // Slate root action handlers
    void HandleSelectToolIndex(int32 ToolIndex);
    void InvokeHireSpecies(devil::core::SpeciesId Species);
    void InvokeMinimapPan(const FVector& WorldPos);
    void HandleToggleRosterFromUI();
    void HandleToggleSidebarFromUI();
    void HandleToggleMenuFromUI();
    void HandleOpenOptionsFromUI();
    void HandleCloseOptionsFromUI();
    void HandleToggleBloodFromUI();
    void HandleSelectResumeSpeedFromUI(int32 Speed);
    void HandleAdjustVolumeFromUI(float Delta);
    void HandleToggleMuteFromUI();
    void HandleToggleDebugFromUI();
    void HandleCloseDebugFromUI();
    void HandleRunDebugCommandFromUI();
    void HandleFocusDebugInputFromUI();
    void HandleSessionAction(int32 ActionIndex);
    void HandleGlossarySelectRoom(devil::core::RoomType RoomType);
    bool TriggerMainMenuAction(bool bContinue);
    void OpenGalleryFromDebug(int32 TabIdx, int32 ItemIdx);
    void CloseGalleryFromDebug();

private:
    void EnsureResourcesLoaded();
    void UpdateMinimapTexture(float DeltaSeconds);
    void PlayClickSfx() const;

    EHUDFlowState FlowState = EHUDFlowState::Playing;
    int32 IntroShotIndex = 0;
    FString ObjectiveText = TEXT("Dig and claim 0/3 | Build rooms 0/2 | Recruit crew 0/1 | Survive waves 0/3");
    bool bShowCrewRoster = false;
    bool bShowDebugQueueOverlay = false;

    float SidebarReveal = 1.0f;
    int32 WorldGridWidth = 64;
    int32 WorldGridHeight = 64;
    float WorldTileCm = 200.0f;

    float HeartSimTimeAccum = 0.0f;
    float HeartFlowPhaseAccum = 0.0f;
    float MinimapRefreshAccum = 1.0f;

    FString ToastMessage;
    float ToastExpireTime = 0.0f;

    TFunction<void(const FVector&)> MinimapPanHandler;
    TFunction<void(devil::core::SpeciesId)> HireSpeciesHandler;

    TSharedPtr<SDevilApproachesRootWidget> RootWidget;
    bool bViewportWidgetAdded = false;
    bool bResourcesLoaded = false;

    FDevilUIResources UIResources;
    TArray<uint8> MinimapPixelBuffer;

    // GC-Retained Fonts, Materials, and Textures referenced by Slate brushes
    UPROPERTY(Transient)
    TObjectPtr<UFont> GothicSerifFont = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UFont> GothicTabularFont = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TopBarFrameMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> SidebarFrameMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> ObjectivesFrameMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> ModalFrameMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TooltipFrameMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> GoldGlimmerMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> BloodVialMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TopBarBloodDripMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> SidebarBloodDripMID = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> ModalBloodDripMID = nullptr;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> BuildPlaqueMIDs;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> SessionButtonMIDs;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MenuPlaqueMID;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TilesPlaqueMID;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> MedallionPortraitMIDs;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> MinimapTexture = nullptr;

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UTexture2D>> CachedTextures;
};
