#pragma once

#include "CoreMinimal.h"
#include "UI/DevilUIStyle.h"
#include "UI/SDevilCommandSidebar.h"
#include "UI/SDevilModals.h"
#include "UI/SDevilObjectivesCard.h"
#include "UI/SDevilTopBar.h"
#include "Widgets/SCompoundWidget.h"

class ADevilApproachesHUD;
class ADungeonPlayerController;
class UDebugRuntimeApiSubsystem;
class UDungeonSimSubsystem;
class SDevilMinimapWidget;
struct FDevilHUDLayoutSnapshot;

class SDevilApproachesRootWidget : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilApproachesRootWidget)
        : _OwnerHUD(nullptr)
        , _Resources(nullptr)
    {}
        SLATE_ARGUMENT(ADevilApproachesHUD*, OwnerHUD)
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void UpdateFromHUD(
        ADevilApproachesHUD* HUD,
        UDungeonSimSubsystem* SimSub,
        UDebugRuntimeApiSubsystem* ApiSub,
        ADungeonPlayerController* PC,
        uint8 FlowStateByte,
        int32 IntroShotIdx,
        const FString& ObjectiveText,
        const FString& ToastText,
        bool bShowToast,
        float SidebarReveal,
        float HeartFlowPhase,
        float LubDubPulse,
        int32 ActiveToolIndex,
        int32 WorldGridW,
        int32 WorldGridH,
        float TileCm,
        float WorldDt,
        float WorldTimeSec);

    void OpenGlossaryForSpecies(devil::core::SpeciesId Species);
    bool TriggerMainMenuAction(bool bContinue);

    bool IsPointInHUDChrome(float ScreenX, float ScreenY, uint8 FlowStateByte, const UDungeonSimSubsystem* SimSub) const;
    bool IsPointOverCrewScroll(float ScreenX, float ScreenY, const UDungeonSimSubsystem* SimSub, float SidebarReveal) const;
    FDevilHUDLayoutSnapshot BuildLayoutSnapshot(const UDungeonSimSubsystem* SimSub, float SidebarReveal) const;

private:
    void HandleTooltipHover(const FDevilTooltipData& TipData, bool bHovered);
    void UpdateTooltipLayout();
    void UpdateDebugQueueOverlay(const UDungeonSimSubsystem* SimSub, ADungeonPlayerController* PC);

    FVector4f AbsRectToClientPixels(const FSlateRect& AbsRect) const;
    bool IsWidgetVisibleAndOnScreen(const TSharedPtr<SWidget>& Widget) const;

    TWeakObjectPtr<ADevilApproachesHUD> OwnerHUD;
    const FDevilUIResources* Resources = nullptr;

    TArray<TWeakPtr<STextBlock>> TrackedLabels;

    // Layers
    TSharedPtr<SOverlay> DebugQueueCanvas;
    TSharedPtr<SDevilObjectivesCard> ObjectivesCard;
    TSharedPtr<SWidget> DrawerClipWrapper;
    TSharedPtr<SWidget> SidebarMotionContainer;
    TSharedPtr<SDevilCommandSidebar> CommandSidebar;
    TSharedPtr<SDevilMinimapWidget> MinimapWidget;
    TSharedPtr<SWidget> SelectedCrewPanel;
    TSharedPtr<SWidget> CrewEyesButton;
    TSharedPtr<SWidget> CrewTrainButton;
    TSharedPtr<SWidget> CrewSpecRow;
    TSharedPtr<STextBlock> CrewSpecAText;
    TSharedPtr<STextBlock> CrewSpecBText;
    TSharedPtr<STextBlock> SelectedCrewName;
    TSharedPtr<STextBlock> SelectedCrewDetails;
    TSharedPtr<SWidget> LoadingOverlay;
    TSharedPtr<SBorder> LoadingBackdropBorder;
    TSharedPtr<SImage> LoadingSplashImage;
    TSharedPtr<STextBlock> LoadingQuipText;
    TSharedPtr<STextBlock> LoadingStatusText;
    TSharedPtr<SBox> LoadingBarFill;
    TSharedPtr<FSlateBrush> LoadingSplashBrush;
    float LoadingElapsedSec = 0.0f;
    float LoadingQuipTimerSec = 0.0f;
    int32 LoadingQuipIndex = 0;
    bool bLoadingDismissed = false;
    TSharedPtr<SWidget> MainMenuOverlay;
    TSharedPtr<SButton> NewGameButton;
    TSharedPtr<SButton> GalleryButton;
    TSharedPtr<SWidget> GalleryModalOverlay;
    TSharedPtr<SImage> GalleryPreviewImage;
    TSharedPtr<STextBlock> GalleryTitleText;
    TSharedPtr<STextBlock> GalleryDescText;
    TSharedPtr<STextBlock> GalleryAnimCaptionText;
    TSharedPtr<FSlateBrush> GalleryRTBrush;
    TSharedPtr<FSlateBrush> GalleryConceptBrush;
    TArray<TStrongObjectPtr<class UTexture2D>> GalleryConceptTextures;
    TSharedPtr<FSlateBrush> MainMenuCrestBrush;
    TSharedPtr<FSlateBrush> MainMenuRibbonBrush;
    int32 HoveredMenuIndex = 0;
    int32 GalleryTabIndex = 0; // 0=Player, 1=Bosses, 2=Dungeon Dwellers, 3=Concepts
    int32 GalleryItemIndex = 0;
    bool bGalleryOpen = false;
    bool bGalleryDragging = false;
public:
    void OpenGalleryModal(int32 TabIdx, int32 ItemIdx);
    void CloseGalleryModal();

private:
    void RefreshGalleryEntry();
    TSharedPtr<SWidget> CreditsModal;
    TSharedPtr<STextBlock> MenuEasterEggText;
    TSharedPtr<STextBlock> SelectedMissionText;
    int32 SelectedMissionNumber = 1;
    bool bMainMenuActive = true;
    bool bCreditsOpen = false;
    float MenuAmbienceTimerSec = 6.0f;
    float TransitionLoadSec = 0.0f;
    int32 MenuEasterEggClicks = 0;
    TSharedPtr<SWidget> CreatureViewHint;
    TSharedPtr<SWidget> FpsCounter;
    float CrewAnimationSeconds = 0.0f;
    TSharedPtr<SDevilTopBar> TopBar;
    TSharedPtr<SDevilMenuDropdown> MenuDropdown;
    TSharedPtr<SDevilCrewRosterModal> CrewRosterModal;
    TSharedPtr<SDevilDebugPanel> DebugPanel;
    TSharedPtr<SDevilOptionsModal> OptionsModal;
    TSharedPtr<SDevilFlowOverlay> FlowOverlay;

    // Tooltip & Toast (Z=40)
    TSharedPtr<SWidget> TooltipBox;
    TSharedPtr<STextBlock> TooltipTitleText;
    TSharedPtr<STextBlock> TooltipCostText;
    TSharedPtr<STextBlock> TooltipStatsText;
    TSharedPtr<STextBlock> TooltipDescText;
    TSharedPtr<SBorder> TooltipAccentRule;
    FDevilTooltipData ActiveTooltip;

    TSharedPtr<SWidget> ToastBox;
    TSharedPtr<STextBlock> ToastLabelText;

    uint8 CachedFlowStateByte = 2;
    float CachedSidebarReveal = 1.0f;
    uint64 LastQueueOverlayTick = MAX_uint64;
    bool bLastQueueOverlayOpen = false;
};
