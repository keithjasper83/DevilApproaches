#include "UI/SDevilApproachesRootWidget.h"
#include "DungeonPlayerController.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DungeonAudioSubsystem.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "SDevilMinimapWidget.h"
#include "DebugRuntimeApiSubsystem.h"
#include "DevilApproachesHUD.h"
#include "DungeonAudioSubsystem.h"
#include "DungeonPlayerController.h"
#include "DungeonSimSubsystem.h"
#include "UI/DevilUnitCatalog.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

extern ENGINE_API float GAverageFPS;

namespace
{
    bool PointInVec4Rect(float X, float Y, const FVector4f& R)
    {
        return (R.Z > 0.0f && R.W > 0.0f) &&
               (X >= R.X && X <= R.X + R.Z && Y >= R.Y && Y <= R.Y + R.W);
    }

    bool RectsOverlapStrict(const FVector4f& A, const FVector4f& B, float Tol = 2.0f)
    {
        if (A.Z <= 0.0f || A.W <= 0.0f || B.Z <= 0.0f || B.W <= 0.0f) return false;
        const float Left = FMath::Max(A.X, B.X);
        const float Top = FMath::Max(A.Y, B.Y);
        const float Right = FMath::Min(A.X + A.Z, B.X + B.Z);
        const float Bottom = FMath::Min(A.Y + A.W, B.Y + B.W);
        return (Right - Left) > Tol && (Bottom - Top) > Tol;
    }
}

void SDevilApproachesRootWidget::Construct(const FArguments& InArgs)
{
    OwnerHUD = InArgs._OwnerHUD;
    Resources = InArgs._Resources;

    const FSlateFontInfo TipTitleFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontPlaqueTitle) : FCoreStyle::GetDefaultFontStyle("Bold", 17);
    const FSlateFontInfo TipBodyFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontResourceLabel) : FCoreStyle::GetDefaultFontStyle("Regular", 14);
    const FSlateFontInfo ToastFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontPlaqueTitle) : FCoreStyle::GetDefaultFontStyle("Bold", 17);

    const FSlateBrush* TipFrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->TooltipFrameMID, Resources->TooltipFrameBrush)
        : nullptr;

    auto GetHUD = [this]() -> ADevilApproachesHUD* { return OwnerHUD.Get(); };

    // Build Tooltip Card (Z=40)
    TSharedRef<SWidget> TipContent = SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
        [
            SAssignNew(TooltipTitleText, STextBlock).Font(TipTitleFont).ColorAndOpacity(DevilUI::ColGold).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
        [
            SNew(SBox).HeightOverride(DevilUI::ClampStrokePx(1.0f))
            [
                SAssignNew(TooltipAccentRule, SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColGold)
            ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
        [
            SAssignNew(TooltipCostText, STextBlock).Font(TipBodyFont).ColorAndOpacity(DevilUI::ColGold).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
        [
            SAssignNew(TooltipStatsText, STextBlock).Font(TipBodyFont).ColorAndOpacity(DevilUI::ColArcane).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f, 0.0f, 0.0f))
        [
            SAssignNew(TooltipDescText, STextBlock).Font(TipBodyFont).ColorAndOpacity(DevilUI::ColText).AutoWrapText(true)
        ];

    if (UTexture2D* CrestTex = FImageUtils::ImportFileAsTexture2D(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Content/DevilApproaches/UI/MainMenu/UI_MainMenu_CrestPanel.png"))))
    {
        GalleryConceptTextures.Add(TStrongObjectPtr<UTexture2D>(CrestTex));
        MainMenuCrestBrush = MakeShared<FSlateBrush>();
        MainMenuCrestBrush->SetResourceObject(CrestTex);
        MainMenuCrestBrush->ImageSize = FVector2D(450.0f, 630.0f);
    }
    if (UTexture2D* RibbonTex = FImageUtils::ImportFileAsTexture2D(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Content/DevilApproaches/UI/MainMenu/UI_MainMenu_HoverRibbon.png"))))
    {
        GalleryConceptTextures.Add(TStrongObjectPtr<UTexture2D>(RibbonTex));
        MainMenuRibbonBrush = MakeShared<FSlateBrush>();
        MainMenuRibbonBrush->SetResourceObject(RibbonTex);
        MainMenuRibbonBrush->ImageSize = FVector2D(360.0f, 56.0f);
    }
    ChildSlot
    [
        SNew(SOverlay)

        // Z=0: Debug Queue Overlay [G]
        + SOverlay::Slot()
        [
            SAssignNew(DebugQueueCanvas, SOverlay)
            .Visibility(EVisibility::Collapsed)
        ]

        // Z=1: Bottom-Left Objectives Card & Hover Tile Pill
        + SOverlay::Slot()
        [
            SAssignNew(ObjectivesCard, SDevilObjectivesCard)
            .Resources(Resources)
            .TrackedLabels(&TrackedLabels)
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        .Padding(FMargin(36.0f, DevilUI::kTopBarBottom + 12.0f, 0.0f, 0.0f))
        [
            SAssignNew(MinimapWidget, SDevilMinimapWidget)
            .Resources(Resources)
            .OnMinimapPan_Lambda([GetHUD](const FVector& WorldPos)
            {
                if (ADevilApproachesHUD* H = GetHUD())
                {
                    H->InvokeMinimapPan(WorldPos);
                }
            })
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        .Padding(FMargin(36.0f, DevilUI::kTopBarBottom + DevilUI::kMinimapSize + 25.0f, 0.0f, 0.0f))
        [
            SAssignNew(SelectedCrewPanel, SBox)
            .WidthOverride(270.0f)
            .Visibility(EVisibility::Collapsed)
            [
                SNew(SBorder)
                .BorderImage(Resources->GetObsidianFrameBrush(Resources->ObjectivesFrameMID, Resources->ObjectivesFrameBrush))
                .Padding(FMargin(14.0f, 11.0f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SAssignNew(SelectedCrewName, STextBlock)
                        .Font(TipTitleFont)
                        .ColorAndOpacity(DevilUI::ColParchment)
                        .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 8.0f))
                    [
                        SAssignNew(SelectedCrewDetails, STextBlock)
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
                        .ColorAndOpacity(DevilUI::ColMuted)
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 6.0f, 0.0f)
                        [
                            SAssignNew(CrewEyesButton, SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .ContentPadding(FMargin(0.0f))
                            .ToolTipText(FText::FromString(TEXT("Take control of this creature")))
                            .OnClicked_Lambda([GetHUD]()
                            {
                                if (ADevilApproachesHUD* H = GetHUD())
                                {
                                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                    {
                                        PC->EnterCreatureView();
                                    }
                                }
                                return FReply::Handled();
                            })
                            [
                                SNew(SBorder)
                                .BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles")))
                                .Padding(FMargin(16.0f, 6.0f))
                                [
                                    SNew(STextBlock)
                                    .Text(FText::FromString(TEXT("Eyes")))
                                    .Font(FCoreStyle::GetDefaultFontStyle("Medium", 14))
                                    .ColorAndOpacity(DevilUI::ColGold)
                                ]
                            ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SAssignNew(CrewTrainButton, SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .ContentPadding(FMargin(0.0f))
                            .ToolTipText(FText::FromString(TEXT("Train or study in an eligible room")))
                            .OnClicked_Lambda([GetHUD]()
                            {
                                if (ADevilApproachesHUD* H = GetHUD())
                                {
                                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                    {
                                        if (UDungeonSimSubsystem* SS = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>())
                                        {
                                            SS->TrainCreatureInEligibleRoom(PC->GetSelectedCrewId());
                                        }
                                    }
                                }
                                return FReply::Handled();
                            })
                            [
                                SNew(SBorder)
                                .BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles")))
                                .Padding(FMargin(14.0f, 6.0f))
                                [
                                    SNew(STextBlock)
                                    .Text(FText::FromString(TEXT("Train")))
                                    .Font(FCoreStyle::GetDefaultFontStyle("Medium", 14))
                                    .ColorAndOpacity(DevilUI::ColGold)
                                ]
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
                    [
                        SAssignNew(CrewSpecRow, SHorizontalBox)
                        .Visibility(EVisibility::Collapsed)
                        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 6.0f, 0.0f)
                        [
                            SNew(SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .ContentPadding(FMargin(0.0f))
                            .OnClicked_Lambda([GetHUD]()
                            {
                                if (ADevilApproachesHUD* H = GetHUD())
                                {
                                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                    {
                                        if (UDungeonSimSubsystem* SS = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>())
                                        {
                                            const auto It = SS->GetSim().creatures().find(PC->GetSelectedCrewId());
                                            if (It != SS->GetSim().creatures().end())
                                            {
                                                const FString SpecId = (It->second.species() == devil::core::SpeciesId::Delver) ? TEXT("spec_delver_excavator")
                                                    : (It->second.species() == devil::core::SpeciesId::IroncladBrute) ? TEXT("spec_ironclad_juggernaut")
                                                    : (It->second.species() == devil::core::SpeciesId::GlyphScribe) ? TEXT("spec_scribe_archivist")
                                                    : TEXT("spec_branch_a");
                                                SS->ChooseCreatureSpecialization(PC->GetSelectedCrewId(), SpecId);
                                            }
                                        }
                                    }
                                }
                                return FReply::Handled();
                            })
                            [
                                SNew(SBorder)
                                .BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles")))
                                .Padding(FMargin(10.0f, 4.0f))
                                [
                                    SAssignNew(CrewSpecAText, STextBlock)
                                    .Text(FText::FromString(TEXT("Spec A")))
                                    .Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
                                    .ColorAndOpacity(DevilUI::ColParchment)
                                ]
                            ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .ContentPadding(FMargin(0.0f))
                            .OnClicked_Lambda([GetHUD]()
                            {
                                if (ADevilApproachesHUD* H = GetHUD())
                                {
                                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                    {
                                        if (UDungeonSimSubsystem* SS = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>())
                                        {
                                            const auto It = SS->GetSim().creatures().find(PC->GetSelectedCrewId());
                                            if (It != SS->GetSim().creatures().end())
                                            {
                                                const FString SpecId = (It->second.species() == devil::core::SpeciesId::Delver) ? TEXT("spec_delver_quartermaster")
                                                    : (It->second.species() == devil::core::SpeciesId::IroncladBrute) ? TEXT("spec_ironclad_vanguard")
                                                    : (It->second.species() == devil::core::SpeciesId::GlyphScribe) ? TEXT("spec_scribe_warder")
                                                    : TEXT("spec_branch_b");
                                                SS->ChooseCreatureSpecialization(PC->GetSelectedCrewId(), SpecId);
                                            }
                                        }
                                    }
                                }
                                return FReply::Handled();
                            })
                            [
                                SNew(SBorder)
                                .BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles")))
                                .Padding(FMargin(10.0f, 4.0f))
                                [
                                    SAssignNew(CrewSpecBText, STextBlock)
                                    .Text(FText::FromString(TEXT("Spec B")))
                                    .Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
                                    .ColorAndOpacity(DevilUI::ColParchment)
                                ]
                            ]
                        ]
                    ]
                ]
            ]
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(0.0f, 0.0f, 0.0f, 24.0f))
        [
            SAssignNew(CreatureViewHint, SBorder)
            .Visibility(EVisibility::Collapsed)
            .BorderImage(TipFrameBrush)
            .Padding(FMargin(14.0f, 7.0f))
            [
                SNew(STextBlock)
                .Text(FText::FromString(TEXT("WASD  Move     Mouse  Look     Esc  Return")))
                .Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
                .ColorAndOpacity(DevilUI::ColParchment)
            ]
        ]

        // Z=5: Playfield Drawer Wrapper (ClipToBounds crops drawer cleanly below TopBarH)
        // SDevilCommandSidebar inside keeps ClipToBounds=false so ±18% medallion breakouts never clip
        + SOverlay::Slot()
        .Padding(FMargin(0.0f, DevilUI::kTopBarBottom, 0.0f, 0.0f))
        [
            SAssignNew(DrawerClipWrapper, SBox)
            .Clipping(EWidgetClipping::ClipToBounds)
            .HAlign(HAlign_Right)
            .VAlign(VAlign_Top)
            [
                SAssignNew(SidebarMotionContainer, SBox)
                .Clipping(EWidgetClipping::Inherit)
                .Padding(FMargin(0.0f, 8.0f, 40.0f, 0.0f))
                [
                    SAssignNew(CommandSidebar, SDevilCommandSidebar)
                    .Resources(Resources)
                    .TrackedLabels(&TrackedLabels)
                    .OnSelectTool_Lambda([GetHUD](int32 ToolIdx)
                    {
                        if (ADevilApproachesHUD* H = GetHUD())
                        {
                            H->HandleSelectToolIndex(ToolIdx);
                        }
                    })
                    .OnHireSpecies_Lambda([GetHUD](devil::core::SpeciesId Sp)
                    {
                        if (ADevilApproachesHUD* H = GetHUD())
                        {
                            H->InvokeHireSpecies(Sp);
                        }
                    })
                    .OnOpenGlossaryForSpecies_Lambda([this, GetHUD](devil::core::SpeciesId Sp)
                    {
                        OpenGlossaryForSpecies(Sp);
                        if (ADevilApproachesHUD* H = GetHUD())
                        {
                            if (!H->IsCrewRosterOpen())
                            {
                                H->ToggleCrewRoster();
                            }
                        }
                    })
                    .OnToggleRoster_Lambda([GetHUD]()
                    {
                        if (ADevilApproachesHUD* H = GetHUD())
                        {
                            H->HandleToggleRosterFromUI();
                        }
                    })
                    .OnSessionAction_Lambda([GetHUD](int32 ActionIdx)
                    {
                        if (ADevilApproachesHUD* H = GetHUD())
                        {
                            H->HandleSessionAction(ActionIdx);
                        }
                    })
                    .OnHoverChanged(this, &SDevilApproachesRootWidget::HandleTooltipHover)
                ]
            ]
        ]

        // Z=10: Top Bar (always above drawer)
        + SOverlay::Slot()
        .VAlign(VAlign_Top)
        .HAlign(HAlign_Fill)
        .Padding(FMargin(0.0f, DevilUI::kTopBarInset, 0.0f, 0.0f))
        [
            SAssignNew(TopBar, SDevilTopBar)
            .Resources(Resources)
            .TrackedLabels(&TrackedLabels)
            .OnMenuClicked_Lambda([GetHUD]()
            {
                if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleMenuFromUI();
            })
            .OnSidebarToggleClicked_Lambda([GetHUD]()
            {
                if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleSidebarFromUI();
            })
            .OnHoverChanged(this, &SDevilApproachesRootWidget::HandleTooltipHover)
        ]

        // Z=20: Menu Dropdown
        + SOverlay::Slot()
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Top)
        .Padding(FMargin(0.0f, DevilUI::kTopBarBottom + 4.0f, 16.0f, 0.0f))
        [
            SAssignNew(MenuDropdown, SDevilMenuDropdown)
            .Resources(Resources)
            .Visibility(EVisibility::Collapsed)
            .OnOpenOptions_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleOpenOptionsFromUI(); })
            .OnToggleRoster_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleRosterFromUI(); })
            .OnToggleDebug_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleDebugFromUI(); })
            .OnQuickSave_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleSessionAction(2); })
            .OnQuickLoad_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleSessionAction(3); })
        ]

        // Z=30: Modals (Crew Roster, Debug Panel, Options, FlowOverlay)
        + SOverlay::Slot()
        [
            SAssignNew(CrewRosterModal, SDevilCrewRosterModal)
            .Resources(Resources)
            .Visibility(EVisibility::Collapsed)
            .OnCloseRoster_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleRosterFromUI(); })
            .OnHireSpecies_Lambda([GetHUD](devil::core::SpeciesId Sp) { if (ADevilApproachesHUD* H = GetHUD()) H->InvokeHireSpecies(Sp); })
            .OnSelectRoomTool_Lambda([GetHUD](devil::core::RoomType Rt) { if (ADevilApproachesHUD* H = GetHUD()) H->HandleGlossarySelectRoom(Rt); })
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(16.0f, 0.0f, 0.0f, 16.0f))
        [
            SAssignNew(DebugPanel, SDevilDebugPanel)
            .Resources(Resources)
            .Visibility(EVisibility::Collapsed)
            .OnCloseDebug_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleCloseDebugFromUI(); })
            .OnRunCommand_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleRunDebugCommandFromUI(); })
            .OnFocusInput_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleFocusDebugInputFromUI(); })
        ]

        // Options modal is mounted after MainMenuOverlay so it renders on top of the Main Menu

        + SOverlay::Slot()
        [
            SAssignNew(FlowOverlay, SDevilFlowOverlay)
            .Resources(Resources)
            .Visibility(EVisibility::Collapsed)
        ]

        + SOverlay::Slot()
        [
            SAssignNew(MainMenuOverlay, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
            .Visibility(EVisibility::SelfHitTestInvisible)
            .Padding(FMargin(0.0f, 0.0f, 110.0f, 0.0f))
            .HAlign(HAlign_Right)
            .VAlign(VAlign_Center)
            [
                SNew(SBox)
                .WidthOverride(450.0f)
                .HeightOverride(630.0f)
                [
                    SNew(SOverlay)
                    + SOverlay::Slot()
                    [
                        SNew(SImage)
                        .Image(MainMenuCrestBrush.IsValid() ? MainMenuCrestBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Plaque")))
                    ]
                    + SOverlay::Slot()
                    .Padding(FMargin(44.0f, 78.0f, 44.0f, 64.0f))
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 4.0f)
                        [
                            SNew(STextBlock)
                            .Text(FText::FromString(TEXT("DEVIL APPROACHES")))
                            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 23))
                            .ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f))
                            .ShadowOffset(FVector2D(1.0f, 2.0f))
                            .ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f))
                        ]
                        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 26.0f)
                        [
                            SAssignNew(MenuEasterEggText, STextBlock)
                            .Text(FText::FromString(TEXT("T H E   D E E P H O L D   A W A I T S")))
                            .Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
                            .ColorAndOpacity(FLinearColor(0.76f, 0.68f, 0.65f, 1.0f))
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
                        [
                            SNew(SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .OnHovered_Lambda([this, GetHUD]() { HoveredMenuIndex = 0; if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_hover")); })
                            .OnClicked_Lambda([this, GetHUD]() { bMainMenuActive = false; TransitionLoadSec = 0.0f; if (MainMenuOverlay.IsValid()) MainMenuOverlay->SetVisibility(EVisibility::Collapsed); if (LoadingSplashImage.IsValid()) LoadingSplashImage->SetVisibility(EVisibility::Collapsed); if (LoadingBackdropBorder.IsValid()) { LoadingBackdropBorder->SetBorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)); LoadingBackdropBorder->SetVisibility(EVisibility::Visible); } if (ADevilApproachesHUD* H = GetHUD()) { if (UDungeonSimSubsystem* SS = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>()) { SS->bPendingLoadSave = true; SS->SetMenuFlowPhase(EMenuFlowPhase::LoadingIntoGame); } if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_click")); } return FReply::Handled(); })
                            [ SNew(SBox).HeightOverride(48.0f) [ SNew(SOverlay) + SOverlay::Slot() [ SNew(SImage).Visibility_Lambda([this]() { return HoveredMenuIndex == 0 ? EVisibility::Visible : EVisibility::Collapsed; }).Image(MainMenuRibbonBrush.IsValid() ? MainMenuRibbonBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))) ] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(TEXT("Continue"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f)) ] ] ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
                        [
                            SAssignNew(NewGameButton, SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .OnHovered_Lambda([this, GetHUD]() { HoveredMenuIndex = 1; if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_hover")); })
                            .OnClicked_Lambda([this]() { TriggerMainMenuAction(false); return FReply::Handled(); })
                            [ SNew(SBox).HeightOverride(48.0f) [ SNew(SOverlay) + SOverlay::Slot() [ SNew(SImage).Visibility_Lambda([this]() { return HoveredMenuIndex == 1 ? EVisibility::Visible : EVisibility::Collapsed; }).Image(MainMenuRibbonBrush.IsValid() ? MainMenuRibbonBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))) ] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(TEXT("New Game"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f)) ] ] ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
                        [
                            SAssignNew(GalleryButton, SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .OnHovered_Lambda([this, GetHUD]() { HoveredMenuIndex = 2; if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_hover")); })
                            .OnClicked_Lambda([this]() { OpenGalleryModal(0, 0); return FReply::Handled(); })
                            [ SNew(SBox).HeightOverride(48.0f) [ SNew(SOverlay) + SOverlay::Slot() [ SNew(SImage).Visibility_Lambda([this]() { return HoveredMenuIndex == 2 ? EVisibility::Visible : EVisibility::Collapsed; }).Image(MainMenuRibbonBrush.IsValid() ? MainMenuRibbonBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))) ] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(TEXT("Gallery"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f)) ] ] ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
                        [
                            SNew(SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .OnHovered_Lambda([this, GetHUD]() { HoveredMenuIndex = 3; if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_hover")); })
                            .OnClicked_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) { if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_click")); H->HandleOpenOptionsFromUI(); } return FReply::Handled(); })
                            [ SNew(SBox).HeightOverride(48.0f) [ SNew(SOverlay) + SOverlay::Slot() [ SNew(SImage).Visibility_Lambda([this]() { return HoveredMenuIndex == 3 ? EVisibility::Visible : EVisibility::Collapsed; }).Image(MainMenuRibbonBrush.IsValid() ? MainMenuRibbonBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))) ] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(TEXT("Options"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f)) ] ] ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
                        [
                            SNew(SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .OnHovered_Lambda([this, GetHUD]() { HoveredMenuIndex = 4; if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_hover")); })
                            .OnClicked_Lambda([this, GetHUD]() { bCreditsOpen = !bCreditsOpen; if (CreditsModal.IsValid()) CreditsModal->SetVisibility(bCreditsOpen ? EVisibility::Visible : EVisibility::Collapsed); if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_click")); return FReply::Handled(); })
                            [ SNew(SBox).HeightOverride(48.0f) [ SNew(SOverlay) + SOverlay::Slot() [ SNew(SImage).Visibility_Lambda([this]() { return HoveredMenuIndex == 4 ? EVisibility::Visible : EVisibility::Collapsed; }).Image(MainMenuRibbonBrush.IsValid() ? MainMenuRibbonBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))) ] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(TEXT("Credits"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f)) ] ] ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
                        [
                            SNew(SButton)
                            .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .IsFocusable(false)
                            .OnHovered_Lambda([this, GetHUD]() { HoveredMenuIndex = 5; if (ADevilApproachesHUD* H = GetHUD()) if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>()) Audio->PlaySfxCue(TEXT("sfx_ui_hover")); })
                            .OnClicked_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) { if (UWorld* W = H->GetWorld()) UKismetSystemLibrary::QuitGame(W, H->GetOwningPlayerController(), EQuitPreference::Quit, false); } FPlatformMisc::RequestExit(false); return FReply::Handled(); })
                            [ SNew(SBox).HeightOverride(48.0f) [ SNew(SOverlay) + SOverlay::Slot() [ SNew(SImage).Visibility_Lambda([this]() { return HoveredMenuIndex == 5 ? EVisibility::Visible : EVisibility::Collapsed; }).Image(MainMenuRibbonBrush.IsValid() ? MainMenuRibbonBrush.Get() : Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))) ] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(TEXT("Exit"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.89f, 1.0f)) ] ] ]
                        ]
                    ]
                ]
            ]
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SAssignNew(CreditsModal, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.02f, 0.015f, 0.022f, 0.94f))
            .Visibility(EVisibility::Collapsed)
            .Padding(FMargin(36.0f, 28.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(TEXT("DEVIL APPROACHES — CREDITS")))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
                    .ColorAndOpacity(DevilUI::ColGold)
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 18.0f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(TEXT("Created for Keith  ·  Unreal Engine 5.9  ·  DevilCore Simulation")))
                    .Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
                    .ColorAndOpacity(DevilUI::ColParchment)
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(SButton)
                    .ButtonStyle(Resources->InvisibleButtonStyle.Get())
                    .OnClicked_Lambda([this]()
                    {
                        bCreditsOpen = false;
                        if (CreditsModal.IsValid()) CreditsModal->SetVisibility(EVisibility::Collapsed);
                        return FReply::Handled();
                    })
                    [
                        SNew(SBorder)
                        .BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles")))
                        .Padding(FMargin(24.0f, 8.0f))
                        [
                            SNew(STextBlock)
                            .Text(FText::FromString(TEXT("Back")))
                            .Font(FCoreStyle::GetDefaultFontStyle("Medium", 14))
                            .ColorAndOpacity(DevilUI::ColGold)
                        ]
                    ]
                ]
            ]
        ]

        + SOverlay::Slot()
        [
            SAssignNew(LoadingBackdropBorder, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.018f, 0.014f, 0.020f, 1.0f))
            .Visibility(EVisibility::Visible)
            .Padding(FMargin(0.0f))
            [
                SNew(SOverlay)
                + SOverlay::Slot()
                [
                    SAssignNew(LoadingSplashImage, SImage)
                    .Image_Lambda([this]() -> const FSlateBrush*
                    {
                        if (!LoadingSplashBrush.IsValid())
                        {
                            const FString SplashPath = FPaths::ProjectContentDir() / TEXT("DevilApproaches/UI/LoadingSplash.png");
                            if (UTexture2D* SplashTex = FImageUtils::ImportFileAsTexture2D(SplashPath))
                            {
                                SplashTex->AddToRoot();
                                TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
                                Brush->SetResourceObject(SplashTex);
                                Brush->ImageSize = FVector2D(2560.0f, 1440.0f);
                                Brush->DrawAs = ESlateBrushDrawType::Image;
                                const_cast<SDevilApproachesRootWidget*>(this)->LoadingSplashBrush = Brush;
                            }
                        }
                        return LoadingSplashBrush.IsValid() ? LoadingSplashBrush.Get() : FCoreStyle::Get().GetBrush("BlackBrush");
                    })
                ]
                + SOverlay::Slot()
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Bottom)
                .Padding(0.0f, 0.0f, 0.0f, 44.0f)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 10.0f)
                    [
                        SAssignNew(LoadingStatusText, STextBlock)
                        .Text(FText::FromString(TEXT("Preparing the Deephold...")))
                        .Font(FCoreStyle::GetDefaultFontStyle("Medium", 15))
                        .ColorAndOpacity(DevilUI::ColParchment)
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 12.0f)
                    [
                        SNew(SBox)
                        .WidthOverride(540.0f)
                        .HeightOverride(10.0f)
                        [
                            SNew(SBorder)
                            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(FLinearColor(0.08f, 0.06f, 0.08f, 0.92f))
                            .Padding(FMargin(1.0f))
                            [
                                SNew(SHorizontalBox)
                                + SHorizontalBox::Slot().AutoWidth()
                                [
                                    SAssignNew(LoadingBarFill, SBox)
                                    .WidthOverride(40.0f)
                                    [
                                        SNew(SBorder)
                                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                                        .BorderBackgroundColor(FLinearColor(0.82f, 0.22f, 0.12f, 1.0f))
                                    ]
                                ]
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    [
                        SAssignNew(LoadingQuipText, STextBlock)
                        .Text(FText::FromString(TEXT("Polishing the bronze carapace of The Bellback...")))
                        .Font(FCoreStyle::GetDefaultFontStyle("Italic", 14))
                        .ColorAndOpacity(DevilUI::ColMuted)
                    ]
                ]
            ]
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        .Padding(FMargin(36.0f + DevilUI::kMinimapSize + 12.0f, DevilUI::kTopBarBottom + 12.0f, 0.0f, 0.0f))
        [
            SAssignNew(FpsCounter, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(DevilUI::ColObsidianDeep)
            .Visibility(EVisibility::Collapsed)
            .Padding(FMargin(10.0f, 5.0f))
            [
                SNew(STextBlock)
                .Font(Resources->MakeTabularFont(17.0f))
                .ColorAndOpacity(DevilUI::ColGold)
                .Text_Lambda([]
                {
                    return FText::FromString(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt(GAverageFPS)));
                })
            ]
        ]

        // Z=40: Clamped Hover Tooltip & Toast Banner
        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        [
            SAssignNew(TooltipBox, SBox)
            .WidthOverride(320.0f)
            .Visibility(EVisibility::Collapsed)
            [
                DevilUIHelpers::MakeDoubleBorderFrame(*Resources, TipFrameBrush, TipContent, FMargin(12.0f, 10.0f))
            ]
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Top)
        .Padding(FMargin(0.0f, DevilUI::kTopBarBottom + 16.0f, 0.0f, 0.0f))
        [
            SAssignNew(ToastBox, SBox)
            .MaxDesiredWidth(640.0f)
            .Visibility(EVisibility::Collapsed)
            [
                DevilUIHelpers::MakeDoubleBorderFrame(
                    *Resources,
                    Resources ? Resources->SolidObsidianDeepBrush.Get() : nullptr,
                    SNew(SScaleBox)
                    .Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    [
                        SAssignNew(ToastLabelText, STextBlock)
                        .Font(ToastFont)
                        .ColorAndOpacity(DevilUI::ColParchment)
                        .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                    ],
                    FMargin(16.0f, 8.0f))
            ]
        ]

        + SOverlay::Slot()
        [
            SAssignNew(OptionsModal, SDevilOptionsModal)
            .Resources(Resources)
            .Visibility(EVisibility::Collapsed)
            .OnCloseOptions_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleCloseOptionsFromUI(); })
            .OnToggleBlood_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleBloodFromUI(); })
            .OnSelectResumeSpeed_Lambda([GetHUD](int32 Spd) { if (ADevilApproachesHUD* H = GetHUD()) H->HandleSelectResumeSpeedFromUI(Spd); })
            .OnAudioDown_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleAdjustVolumeFromUI(-0.10f); })
            .OnAudioUp_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleAdjustVolumeFromUI(0.10f); })
            .OnAudioMute_Lambda([GetHUD]() { if (ADevilApproachesHUD* H = GetHUD()) H->HandleToggleMuteFromUI(); })
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Fill)
        .VAlign(VAlign_Fill)
        [
            SAssignNew(GalleryModalOverlay, SBorder)
            .Visibility(EVisibility::Collapsed)
            .BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
            .Padding(FMargin(36.0f, 28.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
                    [
                        SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                        .OnClicked_Lambda([this]() { OpenGalleryModal(0, 0); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(16.0f, 8.0f))
                          [ SNew(STextBlock).Text(FText::FromString(TEXT("Player"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
                    [
                        SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                        .OnClicked_Lambda([this]() { OpenGalleryModal(1, 0); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(16.0f, 8.0f))
                          [ SNew(STextBlock).Text(FText::FromString(TEXT("Bosses"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
                    [
                        SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                        .OnClicked_Lambda([this]() { OpenGalleryModal(2, 0); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(16.0f, 8.0f))
                          [ SNew(STextBlock).Text(FText::FromString(TEXT("Dungeon Dwellers"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
                    [
                        SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                        .OnClicked_Lambda([this]() { OpenGalleryModal(3, 0); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(16.0f, 8.0f))
                          [ SNew(STextBlock).Text(FText::FromString(TEXT("Concepts"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f) [ SNew(SSpacer) ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                        .OnClicked_Lambda([this]() { CloseGalleryModal(); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(16.0f, 8.0f))
                          [ SNew(STextBlock).Text(FText::FromString(TEXT("Close"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                    ]
                ]
                + SVerticalBox::Slot().FillHeight(1.0f)
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
                    .OnMouseButtonDown_Lambda([this](const FGeometry&, const FPointerEvent& E)
                    {
                        if (E.GetEffectingButton() == EKeys::LeftMouseButton && GalleryTabIndex != 3)
                        {
                            bGalleryDragging = true;
                            return FReply::Handled();
                        }
                        return FReply::Unhandled();
                    })
                    .OnMouseButtonUp_Lambda([this](const FGeometry&, const FPointerEvent&)
                    {
                        bGalleryDragging = false;
                        return FReply::Handled();
                    })
                    .OnMouseMove_Lambda([this](const FGeometry&, const FPointerEvent& E)
                    {
                        if (bGalleryDragging && GalleryTabIndex != 3)
                        {
                            if (ADevilApproachesHUD* H = OwnerHUD.Get())
                                if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                    PC->RotateGalleryCharacter(E.GetCursorDelta().X * 0.65f);
                            return FReply::Handled();
                        }
                        return FReply::Unhandled();
                    })
                    [
                        SNew(SBox)
                        .HAlign(HAlign_Center)
                        .VAlign(VAlign_Center)
                        [
                            SAssignNew(GalleryPreviewImage, SImage)
                            .Visibility(EVisibility::Collapsed)
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
                [
                    SNew(SBorder)
                    .BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Plaque")))
                    .BorderBackgroundColor(FLinearColor(0.05f, 0.03f, 0.04f, 0.88f))
                    .Padding(FMargin(20.0f, 14.0f))
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
                            [
                                SAssignNew(GalleryTitleText, STextBlock)
                                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
                                .ColorAndOpacity(DevilUI::ColGold)
                            ]
                            + SVerticalBox::Slot().AutoHeight()
                            [
                                SAssignNew(GalleryDescText, STextBlock)
                                .Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
                                .ColorAndOpacity(DevilUI::ColParchment)
                                .AutoWrapText(true)
                            ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.0f, 0.0f)
                        [
                            SAssignNew(GalleryAnimCaptionText, STextBlock)
                            .Font(FCoreStyle::GetDefaultFontStyle("Medium", 12))
                            .ColorAndOpacity(DevilUI::ColGold)
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.0f, 0.0f)
                        [
                            SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .OnClicked_Lambda([this]() {
                                if (ADevilApproachesHUD* H = OwnerHUD.Get())
                                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                        PC->CycleGalleryAnimation(-1);
                                return FReply::Handled();
                            })
                            [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(10.0f, 6.0f))
                              [ SNew(STextBlock).Text(FText::FromString(TEXT("Prev Anim"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.0f, 0.0f)
                        [
                            SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .OnClicked_Lambda([this]() {
                                if (ADevilApproachesHUD* H = OwnerHUD.Get())
                                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                                        PC->CycleGalleryAnimation(1);
                                return FReply::Handled();
                            })
                            [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(10.0f, 6.0f))
                              [ SNew(STextBlock).Text(FText::FromString(TEXT("Next Anim"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.0f, 0.0f)
                        [
                            SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .OnClicked_Lambda([this]() { OpenGalleryModal(GalleryTabIndex, GalleryItemIndex - 1); return FReply::Handled(); })
                            [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(12.0f, 6.0f))
                              [ SNew(STextBlock).Text(FText::FromString(TEXT("Prev"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.0f, 0.0f)
                        [
                            SNew(SButton).ButtonStyle(Resources->InvisibleButtonStyle.Get())
                            .OnClicked_Lambda([this]() { OpenGalleryModal(GalleryTabIndex, GalleryItemIndex + 1); return FReply::Handled(); })
                            [ SNew(SBorder).BorderImage(Resources->GetTextureBrush(TEXT("HUD_Reference_Tiles"))).Padding(FMargin(12.0f, 6.0f))
                              [ SNew(STextBlock).Text(FText::FromString(TEXT("Next"))).ColorAndOpacity(DevilUI::ColGold) ] ]
                        ]
                    ]
                ]
            ]
        ]
    ];
}

void SDevilApproachesRootWidget::OpenGlossaryForSpecies(devil::core::SpeciesId Species)
{
    if (CrewRosterModal.IsValid())
    {
        CrewRosterModal->OpenGlossaryForSpecies(Species);
    }
}

bool SDevilApproachesRootWidget::TriggerMainMenuAction(bool bContinue)
{
    bMainMenuActive = false;
    bLoadingDismissed = true;
    TransitionLoadSec = 0.0f;
    if (MainMenuOverlay.IsValid()) MainMenuOverlay->SetVisibility(EVisibility::Collapsed);
    if (LoadingSplashImage.IsValid()) LoadingSplashImage->SetVisibility(EVisibility::Collapsed);
    if (LoadingBackdropBorder.IsValid())
    {
        LoadingBackdropBorder->SetBorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
        LoadingBackdropBorder->SetVisibility(EVisibility::Visible);
    }
    if (ADevilApproachesHUD* H = OwnerHUD.Get())
    {
        if (UWorld* World = H->GetWorld())
        {
            if (UDungeonSimSubsystem* SS = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr)
            {
                SS->bPendingLoadSave = bContinue;
                SS->SetMenuFlowPhase(EMenuFlowPhase::LoadingIntoGame);
                if (bContinue)
                {
                    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
                    {
                        PC->QuickLoad();
                    }
                }
            }
            if (UDungeonAudioSubsystem* Audio = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>() : nullptr)
            {
                Audio->PlaySfxCueVaried(TEXT("SFX_UI_CLICK"), 3);
            }
        }
        return true;
    }
    return false;
}

void SDevilApproachesRootWidget::HandleTooltipHover(const FDevilTooltipData& TipData, bool bHovered)
{
    ActiveTooltip = bHovered ? TipData : FDevilTooltipData();
    UpdateTooltipLayout();
}

void SDevilApproachesRootWidget::UpdateTooltipLayout()
{
    if (!TooltipBox.IsValid()) return;
    if (!ActiveTooltip.bActive || CachedFlowStateByte != 2)
    {
        TooltipBox->SetVisibility(EVisibility::Collapsed);
        return;
    }

    TooltipBox->SetVisibility(EVisibility::HitTestInvisible);
    if (TooltipTitleText.IsValid())
    {
        TooltipTitleText->SetText(FText::FromString(ActiveTooltip.Title));
        TooltipTitleText->SetColorAndOpacity(ActiveTooltip.Accent);
    }
    if (TooltipAccentRule.IsValid())
    {
        TooltipAccentRule->SetBorderBackgroundColor(ActiveTooltip.Accent);
    }
    if (TooltipCostText.IsValid())
    {
        TooltipCostText->SetText(FText::FromString(ActiveTooltip.CostLine));
        TooltipCostText->SetVisibility(ActiveTooltip.CostLine.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
    }
    if (TooltipStatsText.IsValid())
    {
        TooltipStatsText->SetText(FText::FromString(ActiveTooltip.StatsLine));
        TooltipStatsText->SetVisibility(ActiveTooltip.StatsLine.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
    }
    if (TooltipDescText.IsValid())
    {
        TooltipDescText->SetText(FText::FromString(ActiveTooltip.DescLine));
        TooltipDescText->SetVisibility(ActiveTooltip.DescLine.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
    }

    const FGeometry& RootGeom = GetCachedGeometry();
    const FVector2f VirtualSize = RootGeom.GetLocalSize();
    const float VirtualW = (VirtualSize.X > 10.0f) ? VirtualSize.X : 1920.0f;
    const float VirtualH = (VirtualSize.Y > 10.0f) ? VirtualSize.Y : 1080.0f;

    const FVector2f AnchorLocal = (RootGeom.Scale > 0.0f)
        ? FVector2f(RootGeom.AbsoluteToLocal(ActiveTooltip.AnchorAbsPos))
        : ActiveTooltip.AnchorAbsPos;
    const FVector2f AnchorSizeLocal = (RootGeom.Scale > 0.0f)
        ? (ActiveTooltip.AnchorAbsSize / RootGeom.Scale)
        : ActiveTooltip.AnchorAbsSize;

    const float TipW = 320.0f;
    const FVector2f DesiredTipSize = TooltipBox->GetDesiredSize();
    const float TipH = FMath::Max(88.0f, DesiredTipSize.Y);

    float TipX = AnchorLocal.X;
    float TipY = AnchorLocal.Y;
    if (ActiveTooltip.bFromTopBar)
    {
        TipY = DevilUI::kTopBarBottom + 8.0f;
    }
    else
    {
        TipX = AnchorLocal.X - TipW - 14.0f;
        if (TipX < 12.0f)
        {
            TipX = AnchorLocal.X + AnchorSizeLocal.X + 14.0f;
        }
    }

    const float ClampedX = FMath::Clamp(TipX, 12.0f, FMath::Max(12.0f, VirtualW - TipW - 12.0f));
    const float MinY = DevilUI::kTopBarBottom + 8.0f;
    const float ClampedY = FMath::Clamp(TipY, MinY, FMath::Max(MinY, VirtualH - TipH - 12.0f));
    TooltipBox->SetRenderTransform(FSlateRenderTransform(FVector2f(ClampedX, ClampedY)));
}

void SDevilApproachesRootWidget::UpdateFromHUD(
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
    float WorldTimeSec)
{
    OwnerHUD = HUD;
    CachedFlowStateByte = FlowStateByte;
    CachedSidebarReveal = SidebarReveal;

    const bool bInGame = (SimSub == nullptr || SimSub->GetMenuFlowPhase() == EMenuFlowPhase::InGame);
    const bool bPlaying = bInGame && (FlowStateByte == 2);
    const bool bCreatureView = bPlaying && PC && PC->IsInCreatureView();
    const bool bStrategyView = bPlaying && !bCreatureView;
    const bool bPaused = SimSub ? SimSub->IsEffectivePaused() : false;
    const float SimTimeSec = SimSub ? static_cast<float>(SimSub->GetSim().simTimeSeconds()) : WorldTimeSec;

    if (FlowOverlay.IsValid())
    {
        FlowOverlay->SetVisibility(bPlaying ? EVisibility::Collapsed : EVisibility::Visible);
        if (bGalleryOpen && GalleryTabIndex != 3 && GalleryAnimCaptionText.IsValid())
    {
        if (ADevilApproachesHUD* H = OwnerHUD.Get())
        {
            if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
            {
                GalleryAnimCaptionText->SetText(FText::FromString(PC->GetGalleryAnimCaption()));
            }
        }
    }

    if (!bPlaying)
        {
            FlowOverlay->UpdateFlowState(FlowStateByte, IntroShotIdx, SimSub);
        }
    }

    if (TopBar.IsValid())
    {
        TopBar->SetVisibility(bStrategyView ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
        if (bStrategyView)
        {
            TopBar->UpdateFromSim(SimSub, HeartFlowPhase, LubDubPulse);
        }
    }

    if (ObjectivesCard.IsValid())
    {
        ObjectivesCard->SetVisibility(bStrategyView ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        if (bStrategyView)
        {
            ObjectivesCard->UpdateFromState(SimSub, ObjectiveText);
        }
    }

    const bool bMenuOpen = bStrategyView && SimSub && SimSub->IsMenuBarOpen();
    const bool bRosterOpen = bStrategyView && SimSub && SimSub->IsCrewRosterOpen();
    const bool bDebugOpen = bStrategyView && SimSub && SimSub->IsDebugPanelOpen();
    const bool bOptionsOpen = bStrategyView && SimSub && SimSub->IsOptionsOpen();
    const bool bAnyOverlayOpen = bMenuOpen || bRosterOpen || bDebugOpen || bOptionsOpen;

    if (MinimapWidget.IsValid())
    {
        MinimapWidget->SetWorldGrid(WorldGridW, WorldGridH, TileCm);
        MinimapWidget->SetInteractive(bStrategyView && !bAnyOverlayOpen);
        if (!bStrategyView)
        {
            MinimapWidget->SetVisibility(EVisibility::Collapsed);
        }
    }

    const devil::core::Creature* Selected = nullptr;
    if (bStrategyView && PC && SimSub && !bAnyOverlayOpen)
    {
        const auto& Crew = SimSub->GetSim().creatures();
        const auto It = Crew.find(PC->GetSelectedCrewId());
        if (It != Crew.end() && It->second.isAlive() && !It->second.hasLeft()) Selected = &It->second;
    }
    SelectedCrewPanel->SetVisibility(Selected ? EVisibility::Visible : EVisibility::Collapsed);
    CreatureViewHint->SetVisibility(bCreatureView ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    if (Selected)
    {
        SelectedCrewName->SetText(FText::FromString(UTF8_TO_TCHAR(Selected->name().c_str())));
        const TCHAR* UpgradeRoomLabel = TEXT("Fieldwork");
        if (Selected->canUpgradeInRoom(devil::core::RoomType::TrainingChamber, 1)) UpgradeRoomLabel = TEXT("Training Chamber");
        else if (Selected->canUpgradeInRoom(devil::core::RoomType::Archive, 1)) UpgradeRoomLabel = TEXT("Archive");
        else if (Selected->canUpgradeInRoom(devil::core::RoomType::Forge, 1)) UpgradeRoomLabel = TEXT("Forge");
        else if (Selected->canUpgradeInRoom(devil::core::RoomType::AnimalPen, 1)) UpgradeRoomLabel = TEXT("Animal Pen");

        FString SpecLabel;
        if (!Selected->specialization().empty())
        {
            SpecLabel = FString::Printf(TEXT("  ·  %s"), UTF8_TO_TCHAR(Selected->specialization().c_str()));
        }
        else if (Selected->level() >= 6)
        {
            SpecLabel = TEXT("  ·  Lv6 Spec Ready");
        }

        SelectedCrewDetails->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d %s  ·  %d/%d HP  ·  %s%s"),
            Selected->level(),
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Selected->species())),
            Selected->stats().hp, Selected->stats().maxHp,
            UpgradeRoomLabel,
            *SpecLabel)));

        if (CrewSpecRow.IsValid())
        {
            const bool bShowSpec = (Selected->level() >= 6 && Selected->specialization().empty());
            CrewSpecRow->SetVisibility(bShowSpec ? EVisibility::Visible : EVisibility::Collapsed);
            if (bShowSpec && CrewSpecAText.IsValid() && CrewSpecBText.IsValid())
            {
                const TCHAR* ALabel = (Selected->species() == devil::core::SpeciesId::Delver) ? TEXT("Excavator")
                    : (Selected->species() == devil::core::SpeciesId::IroncladBrute) ? TEXT("Juggernaut")
                    : (Selected->species() == devil::core::SpeciesId::GlyphScribe) ? TEXT("Archivist") : TEXT("Spec A");
                const TCHAR* BLabel = (Selected->species() == devil::core::SpeciesId::Delver) ? TEXT("Hauler")
                    : (Selected->species() == devil::core::SpeciesId::IroncladBrute) ? TEXT("Vanguard")
                    : (Selected->species() == devil::core::SpeciesId::GlyphScribe) ? TEXT("Warder") : TEXT("Spec B");
                CrewSpecAText->SetText(FText::FromString(ALabel));
                CrewSpecBText->SetText(FText::FromString(BLabel));
            }
        }
    }

    if (bGalleryOpen && GalleryTabIndex != 3 && GalleryAnimCaptionText.IsValid())
    {
        if (ADevilApproachesHUD* H = OwnerHUD.Get())
        {
            if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
            {
                GalleryAnimCaptionText->SetText(FText::FromString(PC->GetGalleryAnimCaption()));
            }
        }
    }

    if (!bPlaying)
    {
        CrewAnimationSeconds = 0.0f;
    }
    else if (!bPaused)
    {
        CrewAnimationSeconds += FMath::Clamp(WorldDt, 0.0f, 0.1f);
    }

    // 3-State Drawer Clipping & Hit-Testing
    const bool bCollapsed = SimSub && SimSub->IsSidebarCollapsed();
    const bool bFullyTucked = !bStrategyView || (bCollapsed && SidebarReveal <= 0.0f);
    if (DrawerClipWrapper.IsValid())
    {
        DrawerClipWrapper->SetVisibility(bFullyTucked ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible);
    }
    if (!bFullyTucked && SidebarMotionContainer.IsValid() && CommandSidebar.IsValid())
    {
        const float Smooth = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(SidebarReveal, 0.0f, 1.0f));
        const float SidebarH = FMath::Max(680.0f, CommandSidebar->GetDesiredSize().Y);
        const float OffsetY = -(SidebarH + 24.0f) * (1.0f - Smooth);
        SidebarMotionContainer->SetRenderTransform(FSlateRenderTransform(FVector2f(0.0f, OffsetY)));

        const bool bSidebarInteractive = !bCollapsed && SidebarReveal >= 1.0f && !bAnyOverlayOpen;
        CommandSidebar->UpdateFromState(
            SimSub, ActiveToolIndex, CrewAnimationSeconds, bPaused, bSidebarInteractive);
    }

    if (MenuDropdown.IsValid())
    {
        MenuDropdown->SetVisibility(bMenuOpen ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
        if (bMenuOpen) MenuDropdown->UpdateFromSim(SimSub, bRosterOpen);
    }

    if (CrewRosterModal.IsValid())
    {
        CrewRosterModal->SetVisibility(bRosterOpen ? EVisibility::Visible : EVisibility::Collapsed);
        if (bRosterOpen) CrewRosterModal->UpdateFromSim(SimSub, SimTimeSec, bPaused);
    }

    if (DebugPanel.IsValid())
    {
        DebugPanel->SetVisibility(bDebugOpen ? EVisibility::Visible : EVisibility::Collapsed);
        if (bDebugOpen) DebugPanel->UpdateFromSim(SimSub, ApiSub, WorldDt, WorldTimeSec);
    }

    if (OptionsModal.IsValid())
    {
        OptionsModal->SetVisibility(bOptionsOpen ? EVisibility::Visible : EVisibility::Collapsed);
        OptionsModal->UpdateDisplay(bOptionsOpen);
        if (bOptionsOpen) OptionsModal->UpdateFromSim(SimSub);
        FpsCounter->SetVisibility(bPlaying && OptionsModal->IsFpsCounterEnabled()
            ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }

    if (LoadingBackdropBorder.IsValid() && !bLoadingDismissed)
    {
        static const TCHAR* kLoadingQuips[] = {
            TEXT("Polishing the bronze carapace of The Bellback..."),
            TEXT("Reminding Delvers that Bedrock is, in fact, unbreakable..."),
            TEXT("Counting loose gold twice so nobody notices..."),
            TEXT("Filing complaints from the Ironclad Union..."),
            TEXT("Mopping up blood channels before the inspectors arrive..."),
            TEXT("Convincing the Dungeon Heart to breathe at a sensible pace..."),
            TEXT("Hiding the starter Gold Seam just two tiles out of reach..."),
            TEXT("Calibrating volumetric mist to maximum dramatic gloom..."),
            TEXT("Teaching Glyph Scribes not to read forbidden ink aloud..."),
            TEXT("Ensuring 100% of raiders arrive fashionably late..."),
            TEXT("Checking under the dais for runaway Delvers..."),
            TEXT("Sharpening pickaxes against suspiciously square dirt..."),
            TEXT("Negotiating overtime pay with the Hound Master's pack..."),
            TEXT("Warming up the braziers (no, not to 28,000 lumens)...")
        };
        const float StepDt = FMath::Clamp(static_cast<float>(FApp::GetDeltaTime()), 0.0f, 0.1f);
        LoadingElapsedSec += StepDt;
        LoadingQuipTimerSec += StepDt;
        if (LoadingQuipTimerSec >= 2.2f)
        {
            LoadingQuipTimerSec = 0.0f;
            LoadingQuipIndex = (LoadingQuipIndex + 1) % UE_ARRAY_COUNT(kLoadingQuips);
            if (LoadingQuipText.IsValid())
            {
                LoadingQuipText->SetText(FText::FromString(kLoadingQuips[LoadingQuipIndex]));
            }
        }
        const float Progress = FMath::Clamp(LoadingElapsedSec / 2.2f, 0.0f, 1.0f);
        if (LoadingStatusText.IsValid())
        {
            LoadingStatusText->SetText(FText::FromString(FString::Printf(TEXT("Preparing the Deephold... %d%%"), FMath::RoundToInt(Progress * 100.0f))));
        }
        if (LoadingBarFill.IsValid())
        {
            LoadingBarFill->SetWidthOverride(FMath::Lerp(24.0f, 538.0f, Progress));
        }
        const bool bDungeonReady = (SimSub != nullptr && SimSub->GetSim().grid().width() > 0);
        if (bDungeonReady && LoadingElapsedSec >= 2.2f)
        {
            bLoadingDismissed = true;
            LoadingBackdropBorder->SetVisibility(EVisibility::Collapsed);
        }
    }

    if (SimSub && SimSub->GetMenuFlowPhase() == EMenuFlowPhase::LoadingIntoGame && LoadingBackdropBorder.IsValid())
    {
        TransitionLoadSec += FMath::Clamp(static_cast<float>(FApp::GetDeltaTime()), 0.0f, 0.1f);
        const float TransProg = FMath::Clamp(TransitionLoadSec / 1.8f, 0.0f, 1.0f);
        if (LoadingStatusText.IsValid())
        {
            LoadingStatusText->SetText(FText::FromString(FString::Printf(TEXT("Entering the Deephold... %d%%"), FMath::RoundToInt(TransProg * 100.0f))));
        }
        if (LoadingBarFill.IsValid())
        {
            LoadingBarFill->SetWidthOverride(FMath::Lerp(24.0f, 538.0f, TransProg));
        }
        if (TransitionLoadSec >= 1.8f)
        {
            LoadingBackdropBorder->SetVisibility(EVisibility::Collapsed);
            SimSub->SetMenuFlowPhase(EMenuFlowPhase::CameraGlideToRTS);
        }
    }

    if (bMainMenuActive && bLoadingDismissed)
    {
        MenuAmbienceTimerSec -= FMath::Clamp(static_cast<float>(FApp::GetDeltaTime()), 0.0f, 0.1f);
        if (MenuAmbienceTimerSec <= 0.0f)
        {
            MenuAmbienceTimerSec = FMath::FRandRange(7.0f, 12.0f);
            if (ADevilApproachesHUD* H = OwnerHUD.Get())
            {
                if (UDungeonAudioSubsystem* Audio = H->GetWorld()->GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>())
                {
                    Audio->PlaySfxCue(TEXT("SFX_HEART_PULSE_01"));
                }
            }
        }
    }

    if (ToastBox.IsValid() && ToastLabelText.IsValid())
    {
        const bool bToastVisible = bStrategyView && bShowToast && !ToastText.IsEmpty();
        ToastBox->SetVisibility(bToastVisible ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        if (bToastVisible)
        {
            ToastLabelText->SetText(FText::FromString(ToastText));
        }
    }

    if (DebugQueueCanvas.IsValid())
    {
        const bool bQueueOpen = bStrategyView && SimSub && SimSub->IsDebugQueueOverlayOpen();
        DebugQueueCanvas->SetVisibility(bQueueOpen ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        if (bQueueOpen)
        {
            UpdateDebugQueueOverlay(SimSub, PC);
        }
    }

    if (ActiveTooltip.bActive)
    {
        if (!bStrategyView || bAnyOverlayOpen)
        {
            ActiveTooltip = FDevilTooltipData();
        }
        UpdateTooltipLayout();
    }
}

void SDevilApproachesRootWidget::UpdateDebugQueueOverlay(const UDungeonSimSubsystem* SimSub, ADungeonPlayerController* PC)
{
    if (!DebugQueueCanvas.IsValid() || !SimSub || !PC) return;

    const auto& Sim = SimSub->GetSim();
    const auto& Grid = Sim.grid();
    const float TileCm = static_cast<float>(Grid.tileSizeCm());
    const FGeometry& RootGeom = GetCachedGeometry();
    const float Scale = FMath::Max(0.01f, RootGeom.Scale);
    const FSlateFontInfo PillFont = Resources ? Resources->MakeTabularFont(12.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 12);

    DebugQueueCanvas->ClearChildren();

    TArray<devil::core::JobRecord> QueuedJobs;
    TArray<devil::core::JobRecord> ActiveJobs;
    for (const auto& [Jid, Job] : Sim.scheduler().allJobs())
    {
        if (Job.state == devil::core::JobState::Queued) QueuedJobs.Add(Job);
        else if (Job.state == devil::core::JobState::Assigned) ActiveJobs.Add(Job);
    }
    QueuedJobs.Sort([](const devil::core::JobRecord& A, const devil::core::JobRecord& B)
    {
        if (A.priority != B.priority) return A.priority > B.priority;
        return A.id < B.id;
    });

    auto JobWorldZ = [&Grid](int32 Tx, int32 Ty) -> float
    {
        const devil::core::Material Mat = Grid.getMaterial(Tx, Ty);
        const bool bWall = (Mat == devil::core::Material::Bedrock || Mat == devil::core::Material::SolidRock ||
                            Mat == devil::core::Material::Dirt || Mat == devil::core::Material::OreVein);
        return bWall ? 232.0f : 28.0f;
    };

    auto AddPill = [&](const FVector& WorldPos, const FString& Label, const FLinearColor& Col)
    {
        FVector2D ScreenPos;
        if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPos, true)) return;
        if (IsPointInHUDChrome(static_cast<float>(ScreenPos.X), static_cast<float>(ScreenPos.Y), 2, SimSub)) return;

        const float VX = static_cast<float>(ScreenPos.X) / Scale;
        const float VY = static_cast<float>(ScreenPos.Y) / Scale;

        DebugQueueCanvas->AddSlot()
            .HAlign(HAlign_Left)
            .VAlign(VAlign_Top)
            .Padding(FMargin(FMath::Max(0.0f, VX - 22.0f), FMath::Max(0.0f, VY - 10.0f), 0.0f, 0.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(Col)
                .Padding(DevilUI::ClampStrokePx(1.0f))
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                    .Padding(FMargin(5.0f, 2.0f))
                    [
                        SNew(STextBlock).Text(FText::FromString(Label)).Font(PillFont).ColorAndOpacity(Col)
                    ]
                ]
            ];
    };

    for (const devil::core::JobRecord& Job : ActiveJobs)
    {
        AddPill(
            FVector((Job.target.x + 0.5f) * TileCm, (Job.target.y + 0.5f) * TileCm, JobWorldZ(Job.target.x, Job.target.y)),
            TEXT("[ACTIVE]"),
            DevilUI::ColMoss);
    }
    for (int32 i = 0; i < QueuedJobs.Num(); ++i)
    {
        const devil::core::JobRecord& Job = QueuedJobs[i];
        const bool bReach = Sim.isJobReachable(Job);
        AddPill(
            FVector((Job.target.x + 0.5f) * TileCm, (Job.target.y + 0.5f) * TileCm, JobWorldZ(Job.target.x, Job.target.y)),
            bReach ? FString::Printf(TEXT("#%d"), i + 1) : FString::Printf(TEXT("#%d (BLOCKED)"), i + 1),
            bReach ? DevilUI::ColCyanCrew : DevilUI::ColCrimson);
    }
}

FVector4f SDevilApproachesRootWidget::AbsRectToClientPixels(const FSlateRect& AbsRect) const
{
    const FGeometry& RootGeom = GetCachedGeometry();
    const float Scale = RootGeom.Scale;
    if (Scale <= KINDA_SMALL_NUMBER)
    {
        return FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
    }
    const FVector2f TL = FVector2f(RootGeom.AbsoluteToLocal(FVector2f(AbsRect.Left, AbsRect.Top))) * Scale;
    const FVector2f BR = FVector2f(RootGeom.AbsoluteToLocal(FVector2f(AbsRect.Right, AbsRect.Bottom))) * Scale;
    return FVector4f(TL.X, TL.Y, FMath::Max(0.0f, BR.X - TL.X), FMath::Max(0.0f, BR.Y - TL.Y));
}

bool SDevilApproachesRootWidget::IsWidgetVisibleAndOnScreen(const TSharedPtr<SWidget>& Widget) const
{
    if (!Widget.IsValid()) return false;
    if (Widget->GetVisibility() == EVisibility::Collapsed || Widget->GetVisibility() == EVisibility::Hidden)
    {
        return false;
    }
    const FGeometry& Geom = Widget->GetCachedGeometry();
    const FVector2f LocalSize = Geom.GetLocalSize();
    return LocalSize.X > 0.5f && LocalSize.Y > 0.5f;
}

bool SDevilApproachesRootWidget::IsPointInHUDChrome(float ScreenX, float ScreenY, uint8 FlowStateByte, const UDungeonSimSubsystem* SimSub) const
{
    if (FlowStateByte != 2) return true;

    const auto CheckWidget = [this, ScreenX, ScreenY](const TSharedPtr<SWidget>& W) -> bool
    {
        if (!IsWidgetVisibleAndOnScreen(W)) return false;
        const FVector4f R = AbsRectToClientPixels(W->GetCachedGeometry().GetRenderBoundingRect());
        return PointInVec4Rect(ScreenX, ScreenY, R);
    };

    if (TopBar.IsValid() && CheckWidget(TopBar->GetTopBarFrameWidget())) return true;
    if (CheckWidget(MinimapWidget)) return true;
    if (CheckWidget(SelectedCrewPanel)) return true;
    if (SimSub && SimSub->IsMenuBarOpen() && MenuDropdown.IsValid() && CheckWidget(MenuDropdown->GetDropdownBox())) return true;
    if (SimSub && SimSub->IsCrewRosterOpen() && CrewRosterModal.IsValid() && CheckWidget(CrewRosterModal->GetModalBox())) return true;
    if (SimSub && SimSub->IsOptionsOpen() && OptionsModal.IsValid() && CheckWidget(OptionsModal->GetModalBox())) return true;
    if (SimSub && SimSub->IsDebugPanelOpen() && DebugPanel.IsValid() && CheckWidget(DebugPanel->GetPanelBox())) return true;

    // 3-state drawer check: Tucked returns false; Mid-Transition & Expanded check cropped render rect below TopBar
    const bool bCollapsed = SimSub && SimSub->IsSidebarCollapsed();
    const bool bTucked = bCollapsed && CachedSidebarReveal <= 0.0f;
    if (!bTucked && DrawerClipWrapper.IsValid() && IsWidgetVisibleAndOnScreen(DrawerClipWrapper) && CommandSidebar.IsValid())
    {
        const TSharedPtr<SWidget> SideFrame = CommandSidebar->GetSidebarFrameWidget();
        if (IsWidgetVisibleAndOnScreen(SideFrame))
        {
            FVector4f TopR = TopBar.IsValid() ? AbsRectToClientPixels(TopBar->GetTopBarFrameWidget()->GetCachedGeometry().GetRenderBoundingRect()) : FVector4f(0,0,0,0);
            FVector4f SideR = AbsRectToClientPixels(SideFrame->GetCachedGeometry().GetRenderBoundingRect());
            const float ClipTop = TopR.Y + TopR.W;
            const float Bottom = SideR.Y + SideR.W;
            SideR.Y = FMath::Max(SideR.Y, ClipTop);
            SideR.W = FMath::Max(0.0f, Bottom - SideR.Y);
            if (PointInVec4Rect(ScreenX, ScreenY, SideR)) return true;
        }
    }

    return false;
}

bool SDevilApproachesRootWidget::IsPointOverCrewScroll(float ScreenX, float ScreenY, const UDungeonSimSubsystem* SimSub, float SidebarReveal) const
{
    if (CachedFlowStateByte != 2 || !SimSub) return false;
    if (SimSub->IsSidebarCollapsed() || SidebarReveal < 1.0f) return false;
    if (SimSub->IsMenuBarOpen() || SimSub->IsOptionsOpen() || SimSub->IsDebugPanelOpen() || SimSub->IsCrewRosterOpen())
    {
        return false;
    }
    if (!CommandSidebar.IsValid()) return false;

    const TSharedPtr<SWidget> CrewScrollW = CommandSidebar->GetCrewScrollWidget();
    if (!IsWidgetVisibleAndOnScreen(CrewScrollW)) return false;

    const FVector4f R = AbsRectToClientPixels(CrewScrollW->GetCachedGeometry().GetRenderBoundingRect());
    return PointInVec4Rect(ScreenX, ScreenY, R);
}

FDevilHUDLayoutSnapshot SDevilApproachesRootWidget::BuildLayoutSnapshot(
    const UDungeonSimSubsystem* SimSub,
    float SidebarReveal) const
{
    FDevilHUDLayoutSnapshot Snap;
    const FGeometry& RootGeom = GetCachedGeometry();
    const float Scale = FMath::Max(0.01f, RootGeom.Scale);
    const FVector2f VirtualSize = RootGeom.GetLocalSize();

    FVector2D ViewportPx(VirtualSize.X * Scale, VirtualSize.Y * Scale);
    if (GEngine && GEngine->GameViewport)
    {
        GEngine->GameViewport->GetViewportSize(ViewportPx);
    }

    Snap.ViewportWidth = FMath::RoundToInt(ViewportPx.X);
    Snap.ViewportHeight = FMath::RoundToInt(ViewportPx.Y);
    Snap.DpiScale = Scale;
    Snap.CrewCatalogCount = FDevilUnitCatalog::Get().Num();

    const bool bCollapsed = SimSub && SimSub->IsSidebarCollapsed();
    if (bCollapsed && SidebarReveal <= 0.0f)
    {
        Snap.SidebarState = TEXT("Tucked");
    }
    else if (!bCollapsed && SidebarReveal >= 1.0f)
    {
        Snap.SidebarState = TEXT("Expanded");
    }
    else
    {
        Snap.SidebarState = TEXT("Mid-Transition");
    }

    auto MeasureRect = [this](const TSharedPtr<SWidget>& W) -> FVector4f
    {
        if (!IsWidgetVisibleAndOnScreen(W)) return FVector4f(0.0f, 0.0f, 0.0f, 0.0f);
        return AbsRectToClientPixels(W->GetCachedGeometry().GetRenderBoundingRect());
    };

    if (IsWidgetVisibleAndOnScreen(TopBar))
    {
        Snap.TopBarRect = MeasureRect(TopBar->GetTopBarFrameWidget());
        Snap.HeaderToggleRect = MeasureRect(TopBar->GetHeaderToggleWidget());
    }
    Snap.MinimapRect = MeasureRect(MinimapWidget);
    if (IsWidgetVisibleAndOnScreen(OptionsModal))
    {
        Snap.OptionsRect = MeasureRect(OptionsModal->GetModalBox());
    }
    Snap.FpsCounterRect = MeasureRect(FpsCounter);
    if (IsWidgetVisibleAndOnScreen(SelectedCrewPanel))
    {
        Snap.CrewEyesRect = MeasureRect(CrewEyesButton);
    }
    if (bMainMenuActive && IsWidgetVisibleAndOnScreen(MainMenuOverlay) && NewGameButton.IsValid())
    {
        Snap.NewGameRect = MeasureRect(NewGameButton);
    }

    const bool bDrawerActive = (Snap.SidebarState != TEXT("Tucked")) && IsWidgetVisibleAndOnScreen(DrawerClipWrapper);
    if (bDrawerActive && CommandSidebar.IsValid())
    {
        FVector4f SideR = MeasureRect(CommandSidebar->GetSidebarFrameWidget());
        const float ClipTop = Snap.TopBarRect.Y + Snap.TopBarRect.W;
        const float Bottom = SideR.Y + SideR.W;
        SideR.Y = FMath::Max(SideR.Y, ClipTop);
        SideR.W = FMath::Max(0.0f, Bottom - SideR.Y);
        Snap.SidebarRect = SideR;

        Snap.CrewRosterToggleRect = MeasureRect(CommandSidebar->GetCrewRosterToggleWidget());
        const TSharedPtr<SWidget> CrewScroll = CommandSidebar->GetCrewScrollWidget();
        Snap.CrewScrollRect = MeasureRect(CrewScroll);
        Snap.CrewScrollOffset = CommandSidebar->GetCrewScrollOffset();

        TArray<TSharedRef<SWidget>> CrewButtons;
        TSet<TSharedRef<SWidget>> CrewTargets;
        for (int32 i = 0; i < Snap.CrewCatalogCount; ++i)
        {
            if (const TSharedPtr<SWidget> Button = CommandSidebar->GetMedallionWidget(i))
            {
                CrewButtons.Add(Button.ToSharedRef());
                CrewTargets.Add(Button.ToSharedRef());
            }
        }
        // Offscreen children can retain geometry from the last time they were painted.
        TMap<TSharedRef<SWidget>, FArrangedWidget> CrewGeometries;
        FindChildGeometries(RootGeom, CrewTargets, CrewGeometries);
        for (const TSharedRef<SWidget>& Button : CrewButtons)
        {
            if (const FArrangedWidget* Arranged = CrewGeometries.Find(Button))
            {
                const FVector4f Rect = AbsRectToClientPixels(Arranged->Geometry.GetRenderBoundingRect());
                if (RectsOverlapStrict(Rect, Snap.CrewScrollRect))
                {
                    Snap.CrewMedallionRects.Add(Rect);
                }
            }
        }
        for (int32 i = 0; i < 6; ++i)
        {
            const FVector4f BR = MeasureRect(CommandSidebar->GetBuildOrderWidget(i));
            if (BR.Z > 0.0f && BR.W > 0.0f)
            {
                Snap.BuildOrderRects.Add(BR);
            }
        }
        for (int32 i = 0; i < 4; ++i)
        {
            const FVector4f SR = MeasureRect(CommandSidebar->GetSessionButtonWidget(i));
            if (SR.Z > 0.0f && SR.W > 0.0f)
            {
                Snap.SessionButtonRects.Add(SR);
            }
        }
    }

    FVector4f HoverPillRect(0.0f, 0.0f, 0.0f, 0.0f);
    if (IsWidgetVisibleAndOnScreen(ObjectivesCard))
    {
        Snap.ObjectivesRect = MeasureRect(ObjectivesCard->GetObjectivesBoxWidget());
        HoverPillRect = MeasureRect(ObjectivesCard->GetHoverPillWidget());
    }

    // Dynamic clipped label detection across tracked labels
    for (const TWeakPtr<STextBlock>& WeakLbl : TrackedLabels)
    {
        TSharedPtr<STextBlock> Lbl = WeakLbl.Pin();
        if (!Lbl.IsValid()) continue;
        if (Lbl->GetVisibility() == EVisibility::Collapsed || Lbl->GetVisibility() == EVisibility::Hidden) continue;

        // Skip labels inside tucked or mid-transition sidebar (DrawerClipWrapper intentionally clips upper labels during slide)
        if (Snap.SidebarState != TEXT("Expanded") && CommandSidebar.IsValid())
        {
            TSharedPtr<SWidget> Walk = Lbl->GetParentWidget();
            bool bInSidebar = false;
            while (Walk.IsValid())
            {
                if (Walk == CommandSidebar) { bInSidebar = true; break; }
                Walk = Walk->GetParentWidget();
            }
            if (bInSidebar) continue;
        }

        const FGeometry& LblGeom = Lbl->GetCachedGeometry();
        const FVector2f LocalSz = LblGeom.GetLocalSize();
        if (LocalSz.X <= 0.5f || LocalSz.Y <= 0.5f)
        {
            continue;
        }

        const FVector4f PixRect = AbsRectToClientPixels(LblGeom.GetRenderBoundingRect());
        if (PixRect.X < -2.0f || PixRect.Y < -2.0f ||
            (PixRect.X + PixRect.Z) > static_cast<float>(Snap.ViewportWidth) + 2.0f ||
            (PixRect.Y + PixRect.W) > static_cast<float>(Snap.ViewportHeight) + 2.0f)
        {
            Snap.ClippedLabels.Add(Lbl->GetText().ToString());
            continue;
        }

        // Check if parent container clips this label
        if (TSharedPtr<SWidget> Parent = Lbl->GetParentWidget())
        {
            const FVector4f ParentPix = AbsRectToClientPixels(Parent->GetCachedGeometry().GetRenderBoundingRect());
            if (ParentPix.Z > 0.0f && ParentPix.W > 0.0f)
            {
                if (PixRect.X < ParentPix.X - 3.0f ||
                    (PixRect.X + PixRect.Z) > (ParentPix.X + ParentPix.Z + 3.0f))
                {
                    Snap.ClippedLabels.Add(Lbl->GetText().ToString());
                }
            }
        }
    }
    Snap.ClippedLabelCount = Snap.ClippedLabels.Num();

    // Dynamic overlap detection across sibling HUD rects
    int32 Overlaps = 0;
    if (Snap.SidebarState == TEXT("Expanded") && RectsOverlapStrict(Snap.TopBarRect, Snap.SidebarRect)) ++Overlaps;
    if (RectsOverlapStrict(Snap.TopBarRect, Snap.ObjectivesRect)) ++Overlaps;
    if (RectsOverlapStrict(Snap.ObjectivesRect, HoverPillRect)) ++Overlaps;
    if (RectsOverlapStrict(Snap.CrewRosterToggleRect, Snap.HeaderToggleRect)) ++Overlaps;

    for (int32 i = 0; i < Snap.BuildOrderRects.Num(); ++i)
    {
        for (int32 j = i + 1; j < Snap.BuildOrderRects.Num(); ++j)
        {
            if (RectsOverlapStrict(Snap.BuildOrderRects[i], Snap.BuildOrderRects[j])) ++Overlaps;
        }
    }
    for (int32 i = 0; i < Snap.CrewMedallionRects.Num(); ++i)
    {
        for (int32 j = i + 1; j < Snap.CrewMedallionRects.Num(); ++j)
        {
            if (RectsOverlapStrict(Snap.CrewMedallionRects[i], Snap.CrewMedallionRects[j])) ++Overlaps;
        }
    }
    for (int32 i = 0; i < Snap.SessionButtonRects.Num(); ++i)
    {
        for (int32 j = i + 1; j < Snap.SessionButtonRects.Num(); ++j)
        {
            if (RectsOverlapStrict(Snap.SessionButtonRects[i], Snap.SessionButtonRects[j])) ++Overlaps;
        }
    }
    Snap.OverlapCount = Overlaps;

    return Snap;
}

void SDevilApproachesRootWidget::OpenGalleryModal(int32 TabIdx, int32 ItemIdx)
{
    GalleryTabIndex = FMath::Clamp(TabIdx, 0, 3);
    GalleryItemIndex = ItemIdx;
    bGalleryOpen = true;
    if (MainMenuOverlay.IsValid())
    {
        MainMenuOverlay->SetVisibility(EVisibility::Collapsed);
    }
    if (GalleryModalOverlay.IsValid())
    {
        GalleryModalOverlay->SetVisibility(EVisibility::Visible);
    }
    RefreshGalleryEntry();
}

void SDevilApproachesRootWidget::CloseGalleryModal()
{
    bGalleryOpen = false;
    bGalleryDragging = false;
    if (GalleryModalOverlay.IsValid())
    {
        GalleryModalOverlay->SetVisibility(EVisibility::Collapsed);
    }
    if (MainMenuOverlay.IsValid() && bMainMenuActive)
    {
        MainMenuOverlay->SetVisibility(EVisibility::SelfHitTestInvisible);
    }
    if (ADevilApproachesHUD* H = OwnerHUD.Get())
    {
        if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(H->GetOwningPlayerController()))
        {
            PC->CloseGalleryStage();
        }
    }
}

void SDevilApproachesRootWidget::RefreshGalleryEntry()
{
    struct FGalleryCharInfo { const TCHAR* Folder; const TCHAR* Title; const TCHAR* Story; };
    static const FGalleryCharInfo kPlayerEntries[] = {
        { TEXT("DEVIL_OVERLORD"), TEXT("The Devil Himself — Sovereign of the Deephold"), TEXT("Ancient architect of the subterranean realms. Though bound to the pulsing Dungeon Heart, his will commands every pickaxe, forge, and blade below.") },
        { TEXT("CREW_01_DELVER"), TEXT("Delver — Subterranean Pioneer"), TEXT("Tireless excavators of the Deephold. Armed with iron picks and oil lanterns, they carve new chambers, haul raw gold, and fortify the outer walls.") },
        { TEXT("CREW_02_IRONCLAD"), TEXT("Ironclad Brute — Deephold Vanguard"), TEXT("Encased in riveted basalt-iron plate, the Ironclad holds narrow chokepoints against surface raids and absorbs blows meant for softer kin.") },
        { TEXT("CREW_03_VEIN_STALKER"), TEXT("Vein Stalker — Tunnel Assassin"), TEXT("Born in the lightless seams, Vein Stalkers slip through shadows to hamstring enemy archers and scouts before they reach the Heart.") },
        { TEXT("CREW_04_GLYPH_SCRIBE"), TEXT("Glyph Scribe — Archive Arcanist"), TEXT("Keepers of forbidden ink and runic wards. In the Archive they unlock subterranean doctrines; in battle they hurl searing sigils.") },
        { TEXT("CREW_05_CINDER_ARBALEST"), TEXT("Cinder Arbalest — Siege Marksman"), TEXT("Wielders of heavy repeating crossbows loaded with ember-tipped bolts, raining fire down long corridors.") },
        { TEXT("CREW_06_ASH_MARSHAL"), TEXT("Ash Marshal — Warband Commander"), TEXT("Veteran tacticians whose banners rally nearby crew, turning desperate corridor scrambles into disciplined counter-offensives.") },
        { TEXT("CREW_07_DEEP_SAPPER"), TEXT("Deep Sapper — Demolition Specialist"), TEXT("Masters of black-powder charges and structural collapse, capable of shattering fortified barricades in a single blast.") },
        { TEXT("CREW_08_RUNESMITH"), TEXT("Runesmith — Forge Master"), TEXT("Artisans of the Workshop who temper iron doors and spike traps, then march out with rune-etched warhammers.") },
        { TEXT("CREW_09_BLIGHT_ALCHEMIST"), TEXT("Blight Alchemist — Plague Brewer"), TEXT("Brewers of caustic subterranean ichor that corrodes heavy armor and denies chokepoints to advancing surface squads.") },
        { TEXT("CREW_10_CRYPT_WARDEN"), TEXT("Crypt Warden — Bastion Sentinel"), TEXT("Tower-shielded guardians of the inner sanctum, sworn never to yield a single claimed tile while breath remains.") },
        { TEXT("CREW_11_HOUND_MASTER"), TEXT("Hound Master — Pack Handler"), TEXT("Trackers who loose subterranean cave-hounds ahead of the line to flush out ambushes and harry retreating foes.") },
        { TEXT("CREW_12_VEIL_WEAVER"), TEXT("Veil Weaver — Shadow Mystic"), TEXT("Weavers of mist and illusion who cloak allied formations and sap the resolve of surface invaders.") },
        { TEXT("CREW_13_IRON_PIONIER"), TEXT("Iron Pionier — Combat Engineer"), TEXT("Frontline builders who erect field barricades and repair damaged doors under fire.") },
        { TEXT("CREW_14_OMEN_SEER"), TEXT("Omen Seer — Fate Reader"), TEXT("Blind prophets who read tremors in the stone, foretelling raid portals and boss openings before they strike.") },
        { TEXT("CREW_15_PYRE_EXECUTIONER"), TEXT("Pyre Executioner — Judgment Blade"), TEXT("Towering executioners bearing white-hot greataxes, reserved for breaking the heaviest enemy champions.") }
    };
    static const FGalleryCharInfo kBossEntries[] = {
        { TEXT("BOSS_10_BELLBACK"), TEXT("The Bellback — Warden of the Shallow Holds"), TEXT("A squat bronze-shelled colossus whose carapace halves normal strikes. Bait its charge beneath the suspended counterweight to shatter its shell.") },
        { TEXT("BOSS_20_ROOT_WIDOW"), TEXT("The Root Widow — Weaver of the Sunken Roots"), TEXT("A long-legged burrower anchored to living root-nests that mend its wounds. Sever its feeding tendrils to force a vulnerable transit.") },
        { TEXT("BOSS_30_CINDER_GRAZER"), TEXT("The Cinder Grazer — Furnace of the Basalt Warrens"), TEXT("A ceramic-plated beast whose throat glows white-hot before a breath cone. Redirect the cooling sluice to crack its superheated hide.") },
        { TEXT("BOSS_40_CHOIR_OF_TEETH"), TEXT("The Choir of Teeth — Resonance Horror"), TEXT("A many-jawed abomination whose echoing calls stagger attackers. Interrupt its vocal perches in sequence to silence the chorus.") },
        { TEXT("BOSS_50_SALT_REGENT"), TEXT("The Salt Regent — Sovereign of Flooded Sluices"), TEXT("A crusted amphibian that retreats into deep basins. Drain its flooded sanctum while holding a dry causeway open for your assault crew.") },
        { TEXT("BOSS_60_LANTERN_MAW"), TEXT("The Lantern Maw — Blind Cave Hunter"), TEXT("A predator that stalks from darkness toward motion-reactive lures. Bait it out of its alcove and cut off its return route.") },
        { TEXT("BOSS_70_OSSUARY_ENGINE"), TEXT("The Ossuary Engine — Scavenger Construct"), TEXT("A jointed bone-and-iron frame that rebuilds shattered armor from loose rubble. Deny it fresh debris and strike its exposed core.") },
        { TEXT("BOSS_80_CROWN_OF_MOTHS"), TEXT("The Crown of Moths — Brood Host"), TEXT("A winged sovereign shielded by a shifting moth swarm. Cycle the arena braziers in order to peel the brood away and force it to land.") },
        { TEXT("BOSS_90_UNDERTOW_SAINT"), TEXT("The Undertow Saint — Tethered Sentinel"), TEXT("Bound to twin pressure sluices whose currents sweep crews back. Split your warband to close both valves and strike on the lull.") },
        { TEXT("BOSS_100_HOLLOW_SOVEREIGN"), TEXT("The Hollow Sovereign — Lord of the Nether Sanctum"), TEXT("A towering four-layer armored sovereign echoing every guardian below. Strip each layer in sequence before committing your reserve.") }
    };
    static const FGalleryCharInfo kDwellerEntries[] = {
        { TEXT("ENEMY_SOLDIER"), TEXT("Surface Soldier — Vanguard Infantry"), TEXT("Disciplined surface-world footmen sent through Nether portals to breach dungeon doors and strike the Heart.") },
        { TEXT("ENEMY_ARCHER"), TEXT("Surface Archer — Corridor Marksman"), TEXT("Lightly armored sharpshooters who pepper defenders from behind soldier shields.") },
        { TEXT("ENEMY_SPELLCASTER"), TEXT("Surface Spellcaster — Arcane Breacher"), TEXT("Mages tasked with shattering fortified walls and suppressing Delvers with arcane bolts.") },
        { TEXT("ENEMY_TANK"), TEXT("Surface Tank — Siege Juggernaut"), TEXT("Heavy shield-bearers who soak trap blasts and batter down Lv.1–10 dungeon doors.") }
    };
    struct FConceptInfo { const TCHAR* Title; const TCHAR* Desc; const TCHAR* RelPath; };
    static const FConceptInfo kConcepts[] = {
        { TEXT("The Obsidian Soul Forge"), TEXT("Pre-release concept: vaulted basalt smithy for late-game traps & runic doors."), TEXT("Content/DevilApproaches/Gallery/Concepts/CONCEPT_SOUL_FORGE.png") },
        { TEXT("The Abyssal Reliquary"), TEXT("Pre-release concept: endgame subterranean vault housing ancient artifacts."), TEXT("Content/DevilApproaches/Gallery/Concepts/CONCEPT_ABYSSAL_RELIQUARY.png") },
        { TEXT("Flooded Sluice Siege Engine"), TEXT("Update concept: heavy iron sluice gates & water-channel boss arena hazard."), TEXT("Content/DevilApproaches/Gallery/Concepts/CONCEPT_SLUICE_SIEGE.png") },
        { TEXT("Deephold HUD Direction"), TEXT("Approved Gothic HUD & chamber atmosphere reference."), TEXT("../../docs/design/assets/hud_reference/HUD_Full_Reference.png") }
    };

    ADevilApproachesHUD* H = OwnerHUD.Get();
    ADungeonPlayerController* PC = H ? Cast<ADungeonPlayerController>(H->GetOwningPlayerController()) : nullptr;

    if (GalleryTabIndex == 3)
    {
        if (PC) PC->CloseGalleryStage();
        const int32 Count = UE_ARRAY_COUNT(kConcepts);
        GalleryItemIndex = (GalleryItemIndex % Count + Count) % Count;
        const FConceptInfo& C = kConcepts[GalleryItemIndex];
        if (GalleryTitleText.IsValid()) GalleryTitleText->SetText(FText::FromString(C.Title));
        if (GalleryDescText.IsValid()) GalleryDescText->SetText(FText::FromString(C.Desc));
        if (GalleryAnimCaptionText.IsValid()) GalleryAnimCaptionText->SetText(FText::GetEmpty());
        if (GalleryPreviewImage.IsValid()) GalleryPreviewImage->SetVisibility(EVisibility::Visible);
        const FString FullPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / C.RelPath);
        if (UTexture2D* Tex = FImageUtils::ImportFileAsTexture2D(FullPath))
        {
            GalleryConceptTextures.Add(TStrongObjectPtr<UTexture2D>(Tex));
            if (!GalleryConceptBrush.IsValid())
            {
                GalleryConceptBrush = MakeShared<FSlateBrush>();
            }
            GalleryConceptBrush->SetResourceObject(Tex);
            GalleryConceptBrush->ImageSize = FVector2D(1280.0f, 720.0f);
            if (GalleryPreviewImage.IsValid())
            {
                GalleryPreviewImage->SetImage(GalleryConceptBrush.Get());
            }
        }
        return;
    }

    if (GalleryPreviewImage.IsValid())
    {
        GalleryPreviewImage->SetVisibility(EVisibility::Collapsed);
    }

    const FGalleryCharInfo* Entry = &kPlayerEntries[0];
    bool bIsBoss = false;
    if (GalleryTabIndex == 0)
    {
        const int32 Count = UE_ARRAY_COUNT(kPlayerEntries);
        GalleryItemIndex = (GalleryItemIndex % Count + Count) % Count;
        Entry = &kPlayerEntries[GalleryItemIndex];
    }
    else if (GalleryTabIndex == 1)
    {
        const int32 Count = UE_ARRAY_COUNT(kBossEntries);
        GalleryItemIndex = (GalleryItemIndex % Count + Count) % Count;
        Entry = &kBossEntries[GalleryItemIndex];
        bIsBoss = true;
    }
    else
    {
        const int32 Count = UE_ARRAY_COUNT(kDwellerEntries);
        GalleryItemIndex = (GalleryItemIndex % Count + Count) % Count;
        Entry = &kDwellerEntries[GalleryItemIndex];
    }

    if (GalleryTitleText.IsValid()) GalleryTitleText->SetText(FText::FromString(Entry->Title));
    if (GalleryDescText.IsValid()) GalleryDescText->SetText(FText::FromString(Entry->Story));

    if (PC)
    {
        PC->OpenGalleryStage(Entry->Folder, bIsBoss);
        if (GalleryAnimCaptionText.IsValid())
        {
            GalleryAnimCaptionText->SetText(FText::FromString(PC->GetGalleryAnimCaption()));
        }
    }
}
