#include "UI/SDevilModals.h"
#include "DebugRuntimeApiSubsystem.h"
#include "DungeonSimSubsystem.h"
#include "UI/DevilUnitCatalog.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "DynamicRHI.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWindow.h"

namespace
{
    constexpr const TCHAR* DisplayConfigSection = TEXT("DevilApproaches.Display");
    constexpr const TCHAR* ShowFpsKey = TEXT("ShowFPS");
    constexpr double DisplayPreviewSeconds = 15.0;

    const TCHAR* DisplayModeLabel(EWindowMode::Type Mode)
    {
        switch (Mode)
        {
        case EWindowMode::Fullscreen: return TEXT("Fullscreen");
        case EWindowMode::WindowedFullscreen: return TEXT("Borderless");
        default: return TEXT("Windowed");
        }
    }

    FText ResolutionLabel(FIntPoint Size)
    {
        return Size.X > 0 && Size.Y > 0
            ? FText::FromString(FString::Printf(TEXT("%d × %d"), Size.X, Size.Y))
            : FText::FromString(TEXT("Unavailable"));
    }

    FIntPoint RectSize(const FPlatformRect& Rect)
    {
        return FIntPoint(Rect.Right - Rect.Left, Rect.Bottom - Rect.Top);
    }

    struct FIntroBeatDef
    {
        const TCHAR* ShotCode;
        const TCHAR* Title;
        const TCHAR* Subtitle;
    };

    // Cleared-frame intro animatic beats: S01/S10/S20/S30 only (never S39/C06).
    const FIntroBeatDef GFlowIntroBeats[] = {
        {
            TEXT("S01  |  00:00-00:15"),
            TEXT("THE GREAT CHASM"),
            TEXT("Beneath stratified basalt and hanging iron chains, a faint ember vein glows in the dark.")
        },
        {
            TEXT("S10  |  02:15-02:30"),
            TEXT("THE DEEP SEAM"),
            TEXT("C04: \"Hold picks. Nobody touches that seam.\"")
        },
        {
            TEXT("S20  |  04:45-05:00"),
            TEXT("AFTERMATH"),
            TEXT("Among shattered carts and ash-slick timber, an intact angular relic glows coldly.")
        },
        {
            TEXT("S30  |  07:15-07:30"),
            TEXT("THE APPROACH"),
            TEXT("Through ribbed vaulted corridors, Commander and Archivist stride toward the high dais.")
        }
    };

    const TCHAR* JobKindString(devil::core::JobKind Kind)
    {
        switch (Kind)
        {
            case devil::core::JobKind::Dig:      return TEXT("Dig");
            case devil::core::JobKind::Claim:    return TEXT("Claim");
            case devil::core::JobKind::Fortify:  return TEXT("Fortify");
            case devil::core::JobKind::Haul:     return TEXT("Haul");
            case devil::core::JobKind::TendPen:  return TEXT("Tend Pen");
            case devil::core::JobKind::Train:    return TEXT("Train");
            case devil::core::JobKind::Research: return TEXT("Research");
            case devil::core::JobKind::Guard:    return TEXT("Guard");
            default:                             return TEXT("Task");
        }
    }

    FName RoomAnimIconKey(devil::core::RoomType Type)
    {
        switch (Type)
        {
            case devil::core::RoomType::DungeonHeart:      return TEXT("Room_DungeonHeart");
            case devil::core::RoomType::Treasury:          return TEXT("Room_Treasury");
            case devil::core::RoomType::Stockpile:         return TEXT("Room_Stockpile");
            case devil::core::RoomType::Lair:              return TEXT("Room_Lair");
            case devil::core::RoomType::AnimalPen:         return TEXT("Room_AnimalPen");
            case devil::core::RoomType::FeedHall:          return TEXT("Room_FeedHall");
            case devil::core::RoomType::TrainingChamber:   return TEXT("Room_TrainingChamber");
            case devil::core::RoomType::Archive:           return TEXT("Room_Archive");
            case devil::core::RoomType::Forge:             return TEXT("Room_Forge");
            case devil::core::RoomType::Infirmary:         return TEXT("Room_Infirmary");
            case devil::core::RoomType::GuardPost:         return TEXT("Room_GuardPost");
            case devil::core::RoomType::RitualChamber:     return TEXT("Room_RitualChamber");
            case devil::core::RoomType::Gatehouse:         return TEXT("Room_Gatehouse");
            case devil::core::RoomType::RecruitmentPortal: return TEXT("Room_RecruitmentPortal");
            case devil::core::RoomType::Prison:            return TEXT("Room_Prison");
            default:                                       return TEXT("Room_DungeonHeart");
        }
    }

    bool TryGetRoomCostLabel(devil::core::RoomType Type, FString& OutCost)
    {
        switch (Type)
        {
            case devil::core::RoomType::Treasury:        OutCost = TEXT("[2] 50G 20S"); return true;
            case devil::core::RoomType::Lair:            OutCost = TEXT("[3] 40G 20S"); return true;
            case devil::core::RoomType::AnimalPen:       OutCost = TEXT("[4] 60G 25S"); return true;
            case devil::core::RoomType::TrainingChamber: OutCost = TEXT("[5] 80G 30S"); return true;
            case devil::core::RoomType::Archive:         OutCost = TEXT("[6] 100G 35S"); return true;
            case devil::core::RoomType::Stockpile:       OutCost = TEXT("[7] 45G 15S"); return true;
            default:                                     OutCost = TEXT("REFERENCE ONLY"); return false;
        }
    }

    TSharedRef<SButton> MakeModalActionButton(
        const FDevilUIResources* Res,
        const FString& Label,
        const FSlateFontInfo& Font,
        const FLinearColor& BorderCol,
        const FLinearColor& BgCol,
        const FLinearColor& TextCol,
        FSimpleDelegate OnClicked,
        TSharedPtr<STextBlock>* OutTextPtr = nullptr,
        float MinHeight = 34.0f)
    {
        const FButtonStyle* InvsStyle = (Res && Res->InvisibleButtonStyle.IsValid())
            ? Res->InvisibleButtonStyle.Get()
            : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");

        TSharedRef<STextBlock> Txt = SNew(STextBlock)
            .Text(FText::FromString(Label))
            .Font(Font)
            .ColorAndOpacity(TextCol)
            .Justification(ETextJustify::Center)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
        if (OutTextPtr) *OutTextPtr = Txt;

        return SNew(SButton)
            .ButtonStyle(InvsStyle)
            .IsFocusable(false)
            .ContentPadding(FMargin(0.0f))
            .OnClicked_Lambda([OnClicked]()
            {
                if (OnClicked.IsBound()) OnClicked.Execute();
                return FReply::Handled();
            })
            [
                SNew(SBox)
                .MinDesiredHeight(MinHeight)
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(BorderCol)
                    .Padding(DevilUI::ClampStrokePx(1.0f))
                    [
                        SNew(SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(BgCol)
                        .HAlign(HAlign_Center)
                        .VAlign(VAlign_Center)
                        .Padding(FMargin(10.0f, 4.0f))
                        [
                            SNew(SScaleBox)
                            .Stretch(EStretch::ScaleToFit)
                            .StretchDirection(EStretchDirection::DownOnly)
                            [
                                Txt
                            ]
                        ]
                    ]
                ]
            ];
    }
}

// ============================================================================
// SDevilMenuDropdown
// ============================================================================
void SDevilMenuDropdown::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    const FSlateBrush* FrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->ModalFrameMID, Resources->ModalFrameBrush)
        : nullptr;

    TSharedRef<SVerticalBox> Stack = SNew(SVerticalBox);
    Stack->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
    [
        MakeMenuButton(TEXT("Options  [O]"), DevilUI::ColGold, InArgs._OnOpenOptions, OptionsTxt)
    ];
    Stack->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
    [
        MakeMenuButton(TEXT("Crew Roster  [C]"), DevilUI::ColArcane, InArgs._OnToggleRoster, RosterTxt)
    ];
    Stack->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
    [
        MakeMenuButton(TEXT("Debug Panel  [F12]"), DevilUI::ColEmber, InArgs._OnToggleDebug, DebugTxt)
    ];
    TSharedPtr<STextBlock> Dummy;
    Stack->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
    [
        MakeMenuButton(TEXT("Quick Save  [F5]"), DevilUI::ColGold, InArgs._OnQuickSave, Dummy)
    ];
    Stack->AddSlot().AutoHeight()
    [
        MakeMenuButton(TEXT("Quick Load  [F9]"), DevilUI::ColArcane, InArgs._OnQuickLoad, Dummy)
    ];

    ChildSlot
    [
        SAssignNew(DropdownBox, SBox)
        .WidthOverride(236.0f)
        [
            DevilUIHelpers::MakeDoubleBorderFrame(*Resources, FrameBrush, Stack, FMargin(10.0f))
        ]
    ];
}

TSharedRef<SWidget> SDevilMenuDropdown::MakeMenuButton(
    const FString& Label,
    const FLinearColor& Accent,
    FSimpleDelegate OnClick,
    TSharedPtr<STextBlock>& OutText)
{
    const FSlateFontInfo Font = Resources ? Resources->MakeSerifFont(DevilUI::kFontPlaqueTitle) : FCoreStyle::GetDefaultFontStyle("Bold", 17);
    return MakeModalActionButton(Resources, Label, Font, Accent, DevilUI::ColObsidian, DevilUI::ColParchment, OnClick, &OutText, 36.0f);
}

void SDevilMenuDropdown::UpdateFromSim(const UDungeonSimSubsystem* SimSub, bool bCrewRosterOpen)
{
    if (!SimSub) return;
    if (OptionsTxt.IsValid()) OptionsTxt->SetColorAndOpacity(SimSub->IsOptionsOpen() ? DevilUI::ColGold : DevilUI::ColParchment);
    if (RosterTxt.IsValid()) RosterTxt->SetColorAndOpacity(bCrewRosterOpen ? DevilUI::ColGold : DevilUI::ColParchment);
    if (DebugTxt.IsValid()) DebugTxt->SetColorAndOpacity(SimSub->IsDebugPanelOpen() ? DevilUI::ColGold : DevilUI::ColParchment);
}

// ============================================================================
// SDevilOptionsModal
// ============================================================================
void SDevilOptionsModal::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    GConfig->GetBool(DisplayConfigSection, ShowFpsKey, bShowFps, GGameUserSettingsIni);
    DisplayModes = {
        MakeShared<EWindowMode::Type>(EWindowMode::Windowed),
        MakeShared<EWindowMode::Type>(EWindowMode::Fullscreen),
        MakeShared<EWindowMode::Type>(EWindowMode::WindowedFullscreen)
    };
    const FSlateFontInfo TitleFont = Resources ? Resources->MakeSerifFont(22.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 22);
    const FSlateFontInfo BodyFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontPlaqueTitle) : FCoreStyle::GetDefaultFontStyle("Bold", 17);
    const FSlateFontInfo BadgeFont = Resources ? Resources->MakeTabularFont(14.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 14);
    const FSlateBrush* FrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->ModalFrameMID, Resources->ModalFrameBrush)
        : nullptr;
    const FSlateBrush* DripBrush = (Resources && Resources->ModalBloodDripBrush.IsValid())
        ? Resources->ModalBloodDripBrush.Get()
        : FCoreStyle::Get().GetBrush("NoBrush");

    TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);

    // Header
    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(TEXT("OPTIONS & SETTINGS")), TitleFont, DevilUI::ColGold)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(DevilUI::ColCrimson)
            .Padding(DevilUI::ClampStrokePx(1.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.28f, 0.04f, 0.04f, 0.96f))
                .Padding(FMargin(10.0f, 4.0f))
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("GAME PAUSED"))).Font(BadgeFont).ColorAndOpacity(DevilUI::ColText)
                ]
            ]
        ]
    ];

    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SBox).HeightOverride(DevilUI::ClampStrokePx(1.0f))
            [
                SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeBright)
            ]
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SAssignNew(BloodDividerStrip, SBox)
            .HeightOverride(20.0f)
            [
                SNew(SImage).Image(DripBrush)
            ]
        ]
    ];

    // Row 1: Blood Drips Toggle (Opt_ToggleBlood)
    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(TEXT("Blood Drips (Visual Gore)")), BodyFont, DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(120.0f)
            [
                MakeModalActionButton(Resources, TEXT("[ ON ]"), BodyFont, DevilUI::ColCrimson, DevilUI::ColObsidian, DevilUI::ColGold, InArgs._OnToggleBlood, &BloodToggleText)
            ]
        ]
    ];

    // Row 2: Resume Game Speed (1x, 2x, 4x)
    auto OnSpeed = InArgs._OnSelectResumeSpeed;
    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(TEXT("Resume Game Speed")), BodyFont, DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(64.0f)
            [
                MakeModalActionButton(Resources, TEXT("1x"), BodyFont, DevilUI::ColBronzeLine, DevilUI::ColObsidian, DevilUI::ColParchment,
                    FSimpleDelegate::CreateLambda([OnSpeed]() { if (OnSpeed.IsBound()) OnSpeed.Execute(1); }), &SpeedTexts[0])
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(64.0f)
            [
                MakeModalActionButton(Resources, TEXT("2x"), BodyFont, DevilUI::ColBronzeLine, DevilUI::ColObsidian, DevilUI::ColParchment,
                    FSimpleDelegate::CreateLambda([OnSpeed]() { if (OnSpeed.IsBound()) OnSpeed.Execute(2); }), &SpeedTexts[1])
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(64.0f)
            [
                MakeModalActionButton(Resources, TEXT("4x"), BodyFont, DevilUI::ColBronzeLine, DevilUI::ColObsidian, DevilUI::ColParchment,
                    FSimpleDelegate::CreateLambda([OnSpeed]() { if (OnSpeed.IsBound()) OnSpeed.Execute(4); }), &SpeedTexts[2])
            ]
        ]
    ];

    // Row 3: Master Audio
    TSharedPtr<STextBlock> DummyTxt;
    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(TEXT("Master Audio")), BodyFont, DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(42.0f)
            [
                MakeModalActionButton(Resources, TEXT("-"), BodyFont, DevilUI::ColBronzeLine, DevilUI::ColObsidian, DevilUI::ColParchment, InArgs._OnAudioDown, &DummyTxt)
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(76.0f).HAlign(HAlign_Center)
            [
                SAssignNew(VolumePctText, STextBlock).Text(FText::FromString(TEXT("100%"))).Font(BadgeFont).ColorAndOpacity(DevilUI::ColGold)
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(42.0f)
            [
                MakeModalActionButton(Resources, TEXT("+"), BodyFont, DevilUI::ColBronzeLine, DevilUI::ColObsidian, DevilUI::ColParchment, InArgs._OnAudioUp, &DummyTxt)
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(98.0f)
            [
                MakeModalActionButton(Resources, TEXT("MUTE"), BodyFont, DevilUI::ColCrimson, DevilUI::ColObsidian, DevilUI::ColParchment, InArgs._OnAudioMute, &MuteBtnText)
            ]
        ]
    ];

    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 14.0f, 0.0f, 6.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("DISPLAY"))).Font(BadgeFont).ColorAndOpacity(DevilUI::ColGold)
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(STextBlock).Font(BadgeFont).ColorAndOpacity(DevilUI::ColParchment)
            .Text_Lambda([this]
            {
                return bDisplayAvailable
                    ? FText::FromString(FString::Printf(TEXT("Current  %s  ·  %s"),
                        *ResolutionLabel(ActiveResolution).ToString(), DisplayModeLabel(ActiveMode)))
                    : FText::FromString(TEXT("Display settings unavailable"));
            })
        ]
    ];

    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("Monitor"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
        [
            SNew(STextBlock).Font(BadgeFont).ColorAndOpacity(DevilUI::ColParchment)
            .Text_Lambda([this]
            {
                const FIntPoint Native = GetSelectedNativeResolution();
                return Native == FIntPoint::ZeroValue ? FText::GetEmpty()
                    : FText::FromString(FString::Printf(TEXT("Native  %s"), *ResolutionLabel(Native).ToString()));
            })
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(200.0f)
            .IsEnabled_Lambda([this] { return bDisplayAvailable && PreviewDeadline == 0.0 && MonitorChoices.Num() > 1; })
            [
                SAssignNew(MonitorCombo, SComboBox<TSharedPtr<FDisplayTarget>>)
                .IsFocusable(false)
                .OptionsSource(&MonitorChoices)
                .OnGenerateWidget_Lambda([this, BadgeFont](TSharedPtr<FDisplayTarget> Target)
                {
                    return SNew(STextBlock).Text(GetMonitorLabel(*Target)).Font(BadgeFont);
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<FDisplayTarget> Target, ESelectInfo::Type How)
                {
                    if (Target && How != ESelectInfo::Direct)
                    {
                        SelectedMonitor = Target;
                        RebuildResolutionChoices(SelectedMode == EWindowMode::Fullscreen ? GetSelectedNativeResolution() : SelectedResolution);
                    }
                })
                [
                    SNew(STextBlock).Font(BadgeFont).ColorAndOpacity(DevilUI::ColParchment)
                    .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                    .Text_Lambda([this]
                    {
                        return SelectedMonitor ? GetMonitorLabel(*SelectedMonitor) : FText::FromString(TEXT("Unavailable"));
                    })
                ]
            ]
        ]
    ];

    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
    [
        SNew(SHorizontalBox)
        .IsEnabled_Lambda([this] { return bDisplayAvailable && PreviewDeadline == 0.0; })
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("Screen Mode"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(200.0f)
            [
                SAssignNew(DisplayModeCombo, SComboBox<TSharedPtr<EWindowMode::Type>>)
                .IsFocusable(false)
                .OptionsSource(&DisplayModes)
                .OnGenerateWidget_Lambda([BadgeFont](TSharedPtr<EWindowMode::Type> Mode)
                {
                    return SNew(STextBlock).Text(FText::FromString(DisplayModeLabel(*Mode))).Font(BadgeFont);
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<EWindowMode::Type> Mode, ESelectInfo::Type How)
                {
                    if (Mode && How != ESelectInfo::Direct)
                    {
                        SelectedMode = *Mode;
                        RebuildResolutionChoices(SelectedMode == EWindowMode::Fullscreen ? GetSelectedNativeResolution() : SelectedResolution);
                    }
                })
                [
                    SNew(STextBlock).Font(BadgeFont).ColorAndOpacity(DevilUI::ColParchment)
                    .Text_Lambda([this] { return FText::FromString(DisplayModeLabel(SelectedMode)); })
                ]
            ]
        ]
    ];

    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("Resolution"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(200.0f)
            .IsEnabled_Lambda([this]
            {
                return bDisplayAvailable && PreviewDeadline == 0.0 && SelectedMode != EWindowMode::WindowedFullscreen &&
                    !ResolutionChoices.IsEmpty();
            })
            [
                SAssignNew(ResolutionCombo, SComboBox<TSharedPtr<FIntPoint>>)
                .IsFocusable(false)
                .OptionsSource(&ResolutionChoices)
                .MaxListHeight(240.0f)
                .OnGenerateWidget_Lambda([this, BadgeFont](TSharedPtr<FIntPoint> Size)
                {
                    return SNew(STextBlock).Text(GetResolutionChoiceLabel(*Size)).Font(BadgeFont);
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<FIntPoint> Size, ESelectInfo::Type How)
                {
                    if (Size && How != ESelectInfo::Direct) SelectedResolution = *Size;
                })
                [
                    SNew(STextBlock).Font(BadgeFont).ColorAndOpacity(DevilUI::ColParchment)
                    .Text_Lambda([this] { return GetResolutionChoiceLabel(SelectedResolution); })
                ]
            ]
        ]
    ];

    const TSharedRef<SButton> ApplyDisplay = MakeModalActionButton(Resources, TEXT("Apply Display"), BodyFont, DevilUI::ColBronzeLine,
        DevilUI::ColObsidian, DevilUI::ColGold, FSimpleDelegate::CreateSP(this, &SDevilOptionsModal::PreviewDisplay));
    ApplyDisplay->SetEnabled(TAttribute<bool>::CreateSP(this, &SDevilOptionsModal::CanPreviewDisplay));
    ApplyDisplay->SetVisibility(TAttribute<EVisibility>::CreateLambda([this]
    {
        return PreviewDeadline == 0.0 ? EVisibility::Visible : EVisibility::Collapsed;
    }));
    const TSharedRef<SButton> KeepDisplayButton = MakeModalActionButton(Resources, TEXT("Keep"), BodyFont, DevilUI::ColGold,
        DevilUI::ColObsidian, DevilUI::ColGold, FSimpleDelegate::CreateSP(this, &SDevilOptionsModal::KeepDisplay));
    KeepDisplayButton->SetEnabled(TAttribute<bool>::CreateSP(this, &SDevilOptionsModal::CanKeepDisplay));

    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Font(BadgeFont).ColorAndOpacity(DevilUI::ColParchment)
            .Text_Lambda([this]
            {
                return PreviewDeadline > 0.0
                    ? FText::FromString(FString::Printf(TEXT("Reverting in %ds"),
                        FMath::Max(0, FMath::CeilToInt32(PreviewDeadline - FPlatformTime::Seconds()))))
                    : FText::GetEmpty();
            })
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(200.0f)
            [
                SNew(SOverlay)
                + SOverlay::Slot()
                [
                    ApplyDisplay
                ]
                + SOverlay::Slot()
                [
                    SNew(SHorizontalBox)
                    .Visibility_Lambda([this] { return PreviewDeadline > 0.0 ? EVisibility::Visible : EVisibility::Collapsed; })
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
                    [
                        KeepDisplayButton
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f)
                    [
                        MakeModalActionButton(Resources, TEXT("Revert"), BodyFont, DevilUI::ColBronzeLine,
                            DevilUI::ColObsidian, DevilUI::ColParchment, FSimpleDelegate::CreateSP(this, &SDevilOptionsModal::RevertDisplay))
                    ]
                ]
            ]
        ]
    ];

    TSharedPtr<STextBlock> FpsToggleText;
    const TSharedRef<SButton> FpsToggle = MakeModalActionButton(Resources, TEXT("Off"), BodyFont, DevilUI::ColBronzeLine,
        DevilUI::ColObsidian, DevilUI::ColGold, FSimpleDelegate::CreateSP(this, &SDevilOptionsModal::ToggleFps), &FpsToggleText);
    FpsToggleText->SetText(TAttribute<FText>::CreateLambda([this]
    {
        return FText::FromString(bShowFps ? TEXT("On") : TEXT("Off"));
    }));
    Body->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("FPS Counter"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColText)
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(200.0f)[ FpsToggle ]
        ]
    ];

    // Close & Resume
    Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.0f, 16.0f, 0.0f, 0.0f))
    [
        SNew(SBox).WidthOverride(260.0f)
        [
            MakeModalActionButton(Resources, TEXT("Close & Resume  [ESC]"), BodyFont, DevilUI::ColGold, DevilUI::ColObsidianActive, DevilUI::ColGold, InArgs._OnCloseOptions, &DummyTxt, 42.0f)
        ]
    ];

    ChildSlot
    [
        SNew(SOverlay)
        + SOverlay::Slot()
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f))
        ]
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SAssignNew(ModalBox, SBox)
            .WidthOverride(640.0f)
            [
                DevilUIHelpers::MakeDoubleBorderFrame(*Resources, FrameBrush, Body, FMargin(22.0f, 18.0f))
            ]
        ]
    ];
}

void SDevilOptionsModal::UpdateFromSim(const UDungeonSimSubsystem* SimSub)
{
    if (!SimSub) return;

    const bool bBlood = SimSub->IsBloodDripsEnabled();
    if (BloodDividerStrip.IsValid())
    {
        BloodDividerStrip->SetVisibility(bBlood ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }
    if (BloodToggleText.IsValid())
    {
        BloodToggleText->SetText(FText::FromString(bBlood ? TEXT("[ ON ]") : TEXT("[ OFF ]")));
        BloodToggleText->SetColorAndOpacity(bBlood ? DevilUI::ColGold : DevilUI::ColMuted);
    }

    const int32 Spd = SimSub->GetResumeSpeedMultiplier();
    const int32 Speeds[3] = { 1, 2, 4 };
    for (int32 i = 0; i < 3; ++i)
    {
        if (SpeedTexts[i].IsValid())
        {
            SpeedTexts[i]->SetColorAndOpacity(Spd == Speeds[i] ? DevilUI::ColGold : DevilUI::ColParchment);
        }
    }

    const bool bMuted = SimSub->IsMasterMuted();
    const int32 Pct = FMath::RoundToInt(SimSub->GetMasterVolume01() * 100.0f);
    if (VolumePctText.IsValid())
    {
        VolumePctText->SetText(FText::FromString(bMuted ? TEXT("MUTED") : FString::Printf(TEXT("%d%%"), Pct)));
        VolumePctText->SetColorAndOpacity(bMuted ? DevilUI::ColCrimson : DevilUI::ColGold);
    }
    if (MuteBtnText.IsValid())
    {
        MuteBtnText->SetText(FText::FromString(bMuted ? TEXT("UNMUTE") : TEXT("MUTE")));
    }
}

void SDevilOptionsModal::UpdateDisplay(bool bOptionsOpen)
{
    if (PreviewDeadline > 0.0 && (!bOptionsOpen || FPlatformTime::Seconds() >= PreviewDeadline))
    {
        RevertDisplay();
        return;
    }

    if (bOptionsOpen)
    {
        UGameViewportClient* Client = GEngine ? GEngine->GameViewport : nullptr;
        FViewport* Viewport = Client ? Client->Viewport : nullptr;
        const TSharedPtr<SWindow> Window = Client ? Client->GetWindow() : nullptr;
        bDisplayAvailable = Viewport && Window && !Viewport->IsPlayInEditorViewport() && GEngine->GetGameUserSettings();
        if (bDisplayAvailable)
        {
            const TArray<FMonitorInfo>& Monitors = FSlateApplication::Get().GetCachedDisplayMetricsByRef().MonitorInfo;
            const FSlateRect WindowMonitor = Window->GetFullScreenInfo();
            ActiveMonitorIndex = Monitors.IndexOfByPredicate([&WindowMonitor](const FMonitorInfo& Monitor)
            {
                return Monitor.DisplayRect.Left == WindowMonitor.Left && Monitor.DisplayRect.Top == WindowMonitor.Top;
            });
            ActiveResolution = Viewport->GetSizeXY();
            ActiveMode = Window->GetWindowMode();
            if (ActiveMode == EWindowMode::Windowed && PreviewDeadline == 0.0)
            {
                LastWindowedResolution = ActiveResolution;
            }
            bool bMonitorListChanged = MonitorChoices.Num() != Monitors.Num();
            for (int32 Index = 0; !bMonitorListChanged && Index < Monitors.Num(); ++Index)
            {
                bMonitorListChanged = MonitorChoices[Index]->Monitor.ID != Monitors[Index].ID;
            }
            if (PreviewDeadline == 0.0 && (!bOptionsWereOpen || bMonitorListChanged))
            {
                RebuildMonitorChoices(Monitors);
                SelectedMode = ActiveMode;
                for (const TSharedPtr<EWindowMode::Type>& Mode : DisplayModes)
                {
                    if (*Mode == SelectedMode) DisplayModeCombo->SetSelectedItem(Mode);
                }
                RebuildResolutionChoices(ActiveResolution);
            }
        }
    }
    bOptionsWereOpen = bOptionsOpen && bDisplayAvailable;
}

void SDevilOptionsModal::RebuildMonitorChoices(const TArray<FMonitorInfo>& Monitors)
{
    MonitorChoices.Reset();
    for (int32 Index = 0; Index < Monitors.Num(); ++Index)
    {
        MonitorChoices.Add(MakeShared<FDisplayTarget>(FDisplayTarget{ Monitors[Index], Index }));
    }
    SelectedMonitor = MonitorChoices.IsValidIndex(ActiveMonitorIndex) ? MonitorChoices[ActiveMonitorIndex] : nullptr;
    MonitorCombo->RefreshOptions();
    MonitorCombo->SetSelectedItem(SelectedMonitor);
}

FIntPoint SDevilOptionsModal::GetSelectedNativeResolution() const
{
    return SelectedMonitor
        ? FIntPoint(SelectedMonitor->Monitor.NativeWidth, SelectedMonitor->Monitor.NativeHeight)
        : FIntPoint::ZeroValue;
}

FText SDevilOptionsModal::GetMonitorLabel(const FDisplayTarget& Target) const
{
    const FString& Name = Target.Monitor.FriendlyName;
    return FText::FromString(FString::Printf(TEXT("%d · %s"), Target.Index + 1,
        Name.IsEmpty() ? TEXT("Monitor") : *Name));
}

FText SDevilOptionsModal::GetResolutionChoiceLabel(FIntPoint Size) const
{
    const FText Label = ResolutionLabel(Size);
    if (Size.X > 0 && Size.Y > 0 && Size == GetSelectedNativeResolution())
    {
        return FText::FromString(FString::Printf(TEXT("%s (Native)"), *Label.ToString()));
    }
    return Label;
}

void SDevilOptionsModal::RebuildResolutionChoices(FIntPoint Preferred)
{
    TArray<FIntPoint> Sizes;
    if (SelectedMonitor)
    {
        const FMonitorInfo& Monitor = SelectedMonitor->Monitor;
        const FIntPoint Native = GetSelectedNativeResolution();
        const FIntPoint Desktop = RectSize(Monitor.DisplayRect);
        const FIntPoint Common[] = { {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440} };
        if (SelectedMode == EWindowMode::Windowed)
        {
            const bool bExclusiveOnTarget = ActiveMode == EWindowMode::Fullscreen &&
                SelectedMonitor->Index == ActiveMonitorIndex && Native.X > 0 && Native.Y > 0;
            // The detected work area may be temporarily reduced while in exclusive fullscreen.
            const FIntPoint WorkArea = bExclusiveOnTarget ? Native : RectSize(Monitor.WorkArea);
            for (FIntPoint Standard : Common)
            {
                if (Standard.X < WorkArea.X && Standard.Y + 48 <= WorkArea.Y) Sizes.Add(Standard);
            }
            if (LastWindowedResolution.X > 0 && LastWindowedResolution.Y > 0 &&
                LastWindowedResolution.X < WorkArea.X && LastWindowedResolution.Y < WorkArea.Y)
            {
                Sizes.AddUnique(LastWindowedResolution);
                if (ActiveMode != EWindowMode::Windowed) Preferred = LastWindowedResolution;
            }
            if (Sizes.IsEmpty())
            {
                Sizes.Add(FIntPoint(FMath::Min(1280, WorkArea.X - 32), FMath::Min(720, WorkArea.Y - 64)));
            }
        }
        else if (SelectedMode == EWindowMode::Fullscreen)
        {
            FScreenResolutionArray Supported;
            if (GDynamicRHI) RHIGetAvailableResolutionsForDisplay(Supported, true, Monitor.NativeHandle);
            for (const FScreenResolutionRHI& Mode : Supported)
            {
                const FIntPoint Size(Mode.Width, Mode.Height);
                if (Size == Native || Size == Desktop ||
                    ((Native == FIntPoint::ZeroValue || (Size.X <= Native.X && Size.Y <= Native.Y)) &&
                    MakeArrayView(Common).Contains(Size)))
                {
                    Sizes.AddUnique(Size);
                }
            }
            if (Sizes.IsEmpty()) Sizes.Add(Desktop);
        }
        else
        {
            Sizes.Add(Desktop);
        }
    }

    if (SelectedMode == ActiveMode && SelectedMonitor && SelectedMonitor->Index == ActiveMonitorIndex &&
        ActiveResolution.X > 0 && ActiveResolution.Y > 0)
    {
        Sizes.AddUnique(ActiveResolution);
    }
    Sizes.Sort([](FIntPoint Left, FIntPoint Right)
    {
        return Left.X == Right.X ? Left.Y < Right.Y : Left.X < Right.X;
    });

    ResolutionChoices.Reset();
    TSharedPtr<FIntPoint> Choice;
    int32 BestDistance = MAX_int32;
    for (FIntPoint Size : Sizes)
    {
        if (Size.X <= 0 || Size.Y <= 0 || (!ResolutionChoices.IsEmpty() && *ResolutionChoices.Last() == Size)) continue;
        ResolutionChoices.Add(MakeShared<FIntPoint>(Size));
        const int32 Distance = FMath::Abs(Size.X - Preferred.X) + FMath::Abs(Size.Y - Preferred.Y);
        if (Distance < BestDistance)
        {
            Choice = ResolutionChoices.Last();
            BestDistance = Distance;
        }
    }

    SelectedResolution = Choice ? *Choice : FIntPoint::ZeroValue;
    ResolutionCombo->RefreshOptions();
    ResolutionCombo->SetSelectedItem(Choice);
}

bool SDevilOptionsModal::CanPreviewDisplay() const
{
    return bDisplayAvailable && SelectedMonitor && PreviewDeadline == 0.0 &&
        SelectedResolution.X > 0 && SelectedResolution.Y > 0 &&
        (SelectedMode != ActiveMode || SelectedResolution != ActiveResolution || SelectedMonitor->Index != ActiveMonitorIndex);
}

bool SDevilOptionsModal::CanKeepDisplay() const
{
    return bDisplayAvailable && SelectedMonitor && SelectedMonitor->Index == ActiveMonitorIndex &&
        PreviewDeadline > FPlatformTime::Seconds() && ActiveMode == SelectedMode &&
        (ActiveResolution == SelectedResolution || ActiveMode == EWindowMode::WindowedFullscreen);
}

void SDevilOptionsModal::PreviewDisplay()
{
    if (!CanPreviewDisplay()) return;
    if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
    {
        PreviousResolution = ActiveResolution;
        PreviousMode = ActiveMode;
        PreviousMonitorIndex = ActiveMonitorIndex;
        PreviousMonitorId = MonitorChoices.IsValidIndex(ActiveMonitorIndex)
            ? MonitorChoices[ActiveMonitorIndex]->Monitor.ID : FString();
        PreviewDeadline = FPlatformTime::Seconds() + DisplayPreviewSeconds;
        Settings->SetDisplayProperties(SelectedMonitor->Monitor.ID, SelectedMonitor->Index);
        Settings->SetScreenResolution(SelectedResolution);
        Settings->SetFullscreenMode(SelectedMode);
        Settings->ApplyResolutionSettings(false);
    }
}

void SDevilOptionsModal::KeepDisplay()
{
    if (!CanKeepDisplay()) return;
    if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
    {
        Settings->SetScreenResolution(ActiveResolution);
        Settings->ConfirmVideoMode();
        Settings->SaveSettings();
        PreviewDeadline = 0.0;
    }
}

void SDevilOptionsModal::RevertDisplay()
{
    PreviewDeadline = 0.0;
    if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        Settings->SetScreenResolution(PreviousResolution);
        Settings->SetFullscreenMode(PreviousMode);
        Settings->SetDisplayProperties(PreviousMonitorId, PreviousMonitorIndex);
        Settings->ApplyResolutionSettings(false);
    }
    // Reload both selectors against the restored viewport on the next update.
    bOptionsWereOpen = false;
}

void SDevilOptionsModal::ToggleFps()
{
    bShowFps = !bShowFps;
    GConfig->SetBool(DisplayConfigSection, ShowFpsKey, bShowFps, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}

// ============================================================================
// SDevilCrewRosterModal
// ============================================================================
void SDevilCrewRosterModal::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    OnCloseRoster = InArgs._OnCloseRoster;
    OnHireSpecies = InArgs._OnHireSpecies;
    OnSelectRoomTool = InArgs._OnSelectRoomTool;

    const FSlateFontInfo TitleFont = Resources ? Resources->MakeSerifFont(22.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 22);
    const FSlateFontInfo SectionFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontSectionHeader) : FCoreStyle::GetDefaultFontStyle("Bold", 15);
    const FSlateFontInfo BodyFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontResourceLabel) : FCoreStyle::GetDefaultFontStyle("Regular", 14);
    const FSlateFontInfo TabularFont = Resources ? Resources->MakeTabularFont(13.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 13);

    const FSlateBrush* FrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->ModalFrameMID, Resources->ModalFrameBrush)
        : nullptr;
    const FSlateBrush* DripBrush = (Resources && Resources->ModalBloodDripBrush.IsValid())
        ? Resources->ModalBloodDripBrush.Get()
        : FCoreStyle::Get().GetBrush("NoBrush");

    TSharedPtr<STextBlock> DummyTxt;
    const int32 UnitCount = FDevilUnitCatalog::Get().Num();

    // Header bar
    TSharedRef<SHorizontalBox> HeaderRow = SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
        [
            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(TEXT("CREW ROSTER & ARCHIVES")), TitleFont, DevilUI::ColGold)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(210.0f)
            [
                MakeModalActionButton(Resources, TEXT("Crew & Inspector"), SectionFont, DevilUI::ColGold, DevilUI::ColObsidian, DevilUI::ColGold,
                    FSimpleDelegate::CreateLambda([this]() { bGlossaryTab = false; }), &CrewTabBtnText, 32.0f)
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
        [
            SNew(SBox).WidthOverride(230.0f)
            [
                MakeModalActionButton(Resources, FString::Printf(TEXT("Units & Rooms (%d+15)"), UnitCount), SectionFont, DevilUI::ColArcane, DevilUI::ColObsidian, DevilUI::ColParchment,
                    FSimpleDelegate::CreateLambda([this]() { bGlossaryTab = true; }), &GlossaryTabBtnText, 32.0f)
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(84.0f)
            [
                MakeModalActionButton(Resources, TEXT("[C] X"), SectionFont, DevilUI::ColCrimson, DevilUI::ColObsidian, DevilUI::ColText, OnCloseRoster, &DummyTxt, 32.0f)
            ]
        ];

    // Sortable Crew Table Header
    TSharedRef<SHorizontalBox> TableHeader = SNew(SHorizontalBox);
    struct FSortColDef { const TCHAR* Name; devil::core::RosterSortColumn Col; float Fill; };
    const FSortColDef ColDefs[] = {
        { TEXT("Name"),    devil::core::RosterSortColumn::Name,    0.26f },
        { TEXT("Species"), devil::core::RosterSortColumn::Species, 0.16f },
        { TEXT("Role"),    devil::core::RosterSortColumn::Role,    0.14f },
        { TEXT("Lvl"),     devil::core::RosterSortColumn::Level,   0.07f },
        { TEXT("HP"),      devil::core::RosterSortColumn::Hp,      0.11f },
        { TEXT("Morale"),  devil::core::RosterSortColumn::Morale,  0.09f },
        { TEXT("Hunger"),  devil::core::RosterSortColumn::Hunger,  0.08f },
        { TEXT("Status"),  devil::core::RosterSortColumn::Status,  0.09f },
    };
    for (const FSortColDef& Def : ColDefs)
    {
        const devil::core::RosterSortColumn SCol = Def.Col;
        TableHeader->AddSlot().FillWidth(Def.Fill).Padding(FMargin(1.0f, 0.0f))
        [
            MakeModalActionButton(Resources, Def.Name, TabularFont, DevilUI::ColBronzeLine, DevilUI::ColObsidianDeep, DevilUI::ColParchment,
                FSimpleDelegate::CreateLambda([this, SCol]() { ToggleSort(SCol); }), &DummyTxt, 28.0f)
        ];
    }

    // Left: Crew Table; Right: Unit Inspector
    TSharedRef<SHorizontalBox> CrewContent = SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(0.62f).Padding(FMargin(0.0f, 0.0f, 14.0f, 0.0f))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))[ TableHeader ]
            + SVerticalBox::Slot().FillHeight(1.0f)
            [
                SAssignNew(RosterRowsContainer, SVerticalBox)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                [
                    SAssignNew(RosterFooterText, STextBlock).Font(TabularFont).ColorAndOpacity(DevilUI::ColMuted)
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
                [
                    SAssignNew(PrevPageBtn, SButton)
                    .ButtonStyle(Resources && Resources->InvisibleButtonStyle.IsValid() ? Resources->InvisibleButtonStyle.Get() : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
                    .IsFocusable(false)
                    .OnClicked_Lambda([this]() { ScrollOffset = FMath::Max(0, ScrollOffset - 8); return FReply::Handled(); })
                    [
                        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeLine).Padding(FMargin(10.0f, 4.0f))
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("< Prev"))).Font(TabularFont).ColorAndOpacity(DevilUI::ColParchment) ]
                    ]
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SAssignNew(NextPageBtn, SButton)
                    .ButtonStyle(Resources && Resources->InvisibleButtonStyle.IsValid() ? Resources->InvisibleButtonStyle.Get() : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
                    .IsFocusable(false)
                    .OnClicked_Lambda([this]() { ScrollOffset += 8; return FReply::Handled(); })
                    [
                        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeLine).Padding(FMargin(10.0f, 4.0f))
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("Next >"))).Font(TabularFont).ColorAndOpacity(DevilUI::ColParchment) ]
                    ]
                ]
            ]
        ]
        + SHorizontalBox::Slot().FillWidth(0.38f)
        [
            DevilUIHelpers::MakeDoubleBorderFrame(
                *Resources,
                Resources ? Resources->SolidObsidianDeepBrush.Get() : nullptr,
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("UNIT INSPECTOR"))).Font(SectionFont).ColorAndOpacity(DevilUI::ColGold)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
                    [
                        SNew(SBox).WidthOverride(64.0f).HeightOverride(64.0f)
                        [
                            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColGold).Padding(1.0f)
                            [
                                SAssignNew(InspPortraitImg, SImage)
                            ]
                        ]
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()[ SAssignNew(InspNameText, STextBlock).Font(TitleFont).ColorAndOpacity(DevilUI::ColGold).OverflowPolicy(ETextOverflowPolicy::Ellipsis) ]
                        + SVerticalBox::Slot().AutoHeight()[ SAssignNew(InspMetaText, STextBlock).Font(BodyFont).ColorAndOpacity(DevilUI::ColText).OverflowPolicy(ETextOverflowPolicy::Ellipsis) ]
                        + SVerticalBox::Slot().AutoHeight()[ SAssignNew(InspRoleText, STextBlock).Font(TabularFont).ColorAndOpacity(DevilUI::ColEmber).OverflowPolicy(ETextOverflowPolicy::Ellipsis) ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                [
                    SNew(SBox).HeightOverride(22.0f)
                    [
                        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColCrimson).Padding(1.0f)
                        [
                            SNew(SOverlay)
                            + SOverlay::Slot()
                            [
                                SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColObsidianDeep)
                            ]
                            + SOverlay::Slot().HAlign(HAlign_Left)
                            [
                                SAssignNew(InspHpFillBox, SBox).WidthOverride(160.0f)
                                [
                                    SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColCrimson)
                                ]
                            ]
                            + SOverlay::Slot().VAlign(VAlign_Center).Padding(FMargin(8.0f, 0.0f))
                            [
                                SAssignNew(InspHpText, STextBlock).Font(TabularFont).ColorAndOpacity(DevilUI::ColText)
                            ]
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                [
                    SAssignNew(InspNeedsText, STextBlock).Font(BodyFont).ColorAndOpacity(DevilUI::ColParchment).AutoWrapText(true)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                [
                    SAssignNew(InspStatsText, STextBlock).Font(TabularFont).ColorAndOpacity(DevilUI::ColText).AutoWrapText(true)
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SAssignNew(InspJobText, STextBlock).Font(BodyFont).ColorAndOpacity(DevilUI::ColArcane).AutoWrapText(true)
                ],
                FMargin(12.0f))
        ];

    // Glossary Tab: Scrollable 15 Units + 15 Rooms
    GlossaryUnits.Reset();
    GlossaryRooms.Reset();
    TSharedRef<SGridPanel> UnitsGrid = SNew(SGridPanel).FillColumn(0, 1.0f).FillColumn(1, 1.0f).FillColumn(2, 1.0f);
    const TArray<FDevilUnitCatalogEntry>& CatalogUnits = FDevilUnitCatalog::Get().GetUnits();
    // Each image keeps a pointer to the brush stored in its card.
    GlossaryUnits.Reserve(CatalogUnits.Num());
    for (int32 i = 0; i < CatalogUnits.Num(); ++i)
    {
        const FDevilUnitCatalogEntry& U = CatalogUnits[i];
        FGlossaryUnitCard Card;
        Card.Species = U.Species;
        if (Resources)
        {
            if (UTexture2D* Tex = Resources->Textures.FindRef(U.PortraitAsset))
            {
                Card.IconBrush = FSlateImageBrush(static_cast<UObject*>(Tex), FVector2D(46.0f, 46.0f));
                Card.IconBrush.SetUVRegion(FBox2f(FVector2f(0.0f, 0.0f), FVector2f(1.0f / FMath::Max(1, U.FrameCols), 1.0f)));
            }
        }

        const devil::core::SpeciesId SpId = U.Species;
        TSharedRef<SImage> IconImgRef = SNew(SImage);
        Card.IconImg = IconImgRef;

        TSharedRef<SBorder> BorderRef = SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(DevilUI::ColBronzeLine)
            .Padding(DevilUI::ClampStrokePx(1.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColObsidian)
                .Padding(FMargin(8.0f, 6.0f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
                    [
                        SNew(SBox).WidthOverride(46.0f).HeightOverride(46.0f)[ IconImgRef ]
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(U.DisplayName), BodyFont, DevilUI::ColGold)
                        ]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            DevilUIHelpers::MakeScaledEllipsisText(
                                FText::FromString(FString::Printf(TEXT("%s · %lldG"), *U.Role, U.HireCostGold)),
                                TabularFont, DevilUI::ColMuted)
                        ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [
                        SNew(SBox).WidthOverride(64.0f)
                        [
                            MakeModalActionButton(Resources, TEXT("Hire"), TabularFont, DevilUI::ColGold, DevilUI::ColObsidianDeep, DevilUI::ColGold,
                                FSimpleDelegate::CreateLambda([this, SpId]()
                                {
                                    if (OnHireSpecies.IsBound()) OnHireSpecies.Execute(SpId);
                                }), &DummyTxt, 28.0f)
                        ]
                    ]
                ]
            ];
        Card.CardBorder = BorderRef;
        GlossaryUnits.Add(MoveTemp(Card));
        GlossaryUnits.Last().IconImg->SetImage(&GlossaryUnits.Last().IconBrush);

        UnitsGrid->AddSlot(i % 3, i / 3).Padding(FMargin(3.0f))[ BorderRef ];
    }

    TSharedRef<SGridPanel> RoomsGrid = SNew(SGridPanel).FillColumn(0, 1.0f).FillColumn(1, 1.0f).FillColumn(2, 1.0f);
    const auto& AllRooms = devil::core::RosterUtils::allRoomTypes();
    GlossaryRooms.Reserve(static_cast<int32>(AllRooms.size()));
    for (int32 i = 0; i < static_cast<int32>(AllRooms.size()); ++i)
    {
        const devil::core::RoomType Rt = AllRooms[static_cast<size_t>(i)];
        FGlossaryRoomCard RCard;
        RCard.Type = Rt;
        if (Resources)
        {
            if (UTexture2D* Tex = Resources->Textures.FindRef(RoomAnimIconKey(Rt)))
            {
                RCard.IconBrush = FSlateImageBrush(static_cast<UObject*>(Tex), FVector2D(40.0f, 40.0f));
                RCard.IconBrush.SetUVRegion(FBox2f(FVector2f(0.0f, 0.0f), FVector2f(0.25f, 1.0f)));
            }
        }
        FString CostStr;
        const bool bBuildable = TryGetRoomCostLabel(Rt, CostStr);
        const FString RmName = UTF8_TO_TCHAR(devil::core::RosterUtils::roomDisplayName(Rt));
        TSharedRef<SImage> RoomIconRef = SNew(SImage);
        RCard.IconImg = RoomIconRef;

        TSharedRef<SWidget> CardContent = SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(bBuildable ? DevilUI::ColGold : DevilUI::ColBronzeLine)
            .Padding(DevilUI::ClampStrokePx(1.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColObsidian)
                .Padding(FMargin(8.0f, 6.0f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
                    [
                        SNew(SBox).WidthOverride(40.0f).HeightOverride(40.0f)[ RoomIconRef ]
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(RmName), BodyFont, bBuildable ? DevilUI::ColParchment : DevilUI::ColMuted)
                        ]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(CostStr), TabularFont, bBuildable ? DevilUI::ColGold : DevilUI::ColMuted)
                        ]
                    ]
                ]
            ];

        if (bBuildable)
        {
            const FButtonStyle* InvsStyle = (Resources && Resources->InvisibleButtonStyle.IsValid())
                ? Resources->InvisibleButtonStyle.Get()
                : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
            CardContent = SNew(SButton)
                .ButtonStyle(InvsStyle)
                .IsFocusable(false)
                .ContentPadding(FMargin(0.0f))
                .OnClicked_Lambda([this, Rt]()
                {
                    if (OnSelectRoomTool.IsBound()) OnSelectRoomTool.Execute(Rt);
                    return FReply::Handled();
                })
                [
                    CardContent
                ];
        }

        GlossaryRooms.Add(MoveTemp(RCard));
        GlossaryRooms.Last().IconImg->SetImage(&GlossaryRooms.Last().IconBrush);
        RoomsGrid->AddSlot(i % 3, i / 3).Padding(FMargin(3.0f))[ CardContent ];
    }

    TSharedRef<SScrollBox> GlossaryScroll = SNew(SScrollBox)
        + SScrollBox::Slot().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(FString::Printf(TEXT("HIREABLE UNIT ARCHETYPES (%d) — ANIMATED PORTRAITS"), UnitCount)))
            .Font(SectionFont)
            .ColorAndOpacity(DevilUI::ColGold)
        ]
        + SScrollBox::Slot().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
        [
            UnitsGrid
        ]
        + SScrollBox::Slot().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
        [
            SNew(STextBlock)
            .Text(FText::FromString(TEXT("DUNGEON ROOMS CATALOG (15) — 6 BUILDABLE TOOLS + 9 REFERENCE ROOMS")))
            .Font(SectionFont)
            .ColorAndOpacity(DevilUI::ColEmber)
        ]
        + SScrollBox::Slot()
        [
            RoomsGrid
        ];

    ChildSlot
    [
        SNew(SOverlay)
        + SOverlay::Slot()
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.45f))
        ]
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SAssignNew(ModalBox, SBox)
            .WidthOverride(1180.0f)
            .HeightOverride(760.0f)
            [
                DevilUIHelpers::MakeDoubleBorderFrame(
                    *Resources,
                    FrameBrush,
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))[ HeaderRow ]
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SNew(SBox).HeightOverride(DevilUI::ClampStrokePx(1.0f))
                            [
                                SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeBright)
                            ]
                        ]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(BloodDividerStrip, SBox).HeightOverride(18.0f)
                            [
                                SNew(SImage).Image(DripBrush)
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().FillHeight(1.0f)
                    [
                        SNew(SOverlay)
                        + SOverlay::Slot()
                        [
                            SAssignNew(CrewTabContainer, SBox)[ CrewContent ]
                        ]
                        + SOverlay::Slot()
                        [
                            SAssignNew(GlossaryTabContainer, SBox).Visibility(EVisibility::Collapsed)[ GlossaryScroll ]
                        ]
                    ],
                    FMargin(18.0f, 14.0f))
            ]
        ]
    ];
}

void SDevilCrewRosterModal::OpenGlossaryForSpecies(devil::core::SpeciesId Species)
{
    bGlossaryTab = true;
    HighlightedGlossarySpecies = Species;
}

void SDevilCrewRosterModal::ToggleSort(devil::core::RosterSortColumn Col)
{
    if (SortCol == Col)
    {
        SortOrd = (SortOrd == devil::core::RosterSortOrder::Ascending)
            ? devil::core::RosterSortOrder::Descending
            : devil::core::RosterSortOrder::Ascending;
    }
    else
    {
        SortCol = Col;
        const bool bNumericDesc = (Col == devil::core::RosterSortColumn::Level || Col == devil::core::RosterSortColumn::Hp || Col == devil::core::RosterSortColumn::Morale);
        SortOrd = bNumericDesc ? devil::core::RosterSortOrder::Descending : devil::core::RosterSortOrder::Ascending;
    }
    ScrollOffset = 0;
}

void SDevilCrewRosterModal::UpdateFromSim(UDungeonSimSubsystem* SimSub, float SimTimeSeconds, bool bPaused)
{
    if (!SimSub) return;

    if (BloodDividerStrip.IsValid())
    {
        BloodDividerStrip->SetVisibility(SimSub->IsBloodDripsEnabled() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }

    if (CrewTabContainer.IsValid()) CrewTabContainer->SetVisibility(bGlossaryTab ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible);
    if (GlossaryTabContainer.IsValid()) GlossaryTabContainer->SetVisibility(bGlossaryTab ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
    if (CrewTabBtnText.IsValid()) CrewTabBtnText->SetColorAndOpacity(!bGlossaryTab ? DevilUI::ColGold : DevilUI::ColParchment);
    if (GlossaryTabBtnText.IsValid()) GlossaryTabBtnText->SetColorAndOpacity(bGlossaryTab ? DevilUI::ColGold : DevilUI::ColParchment);

    if (!bGlossaryTab)
    {
        const auto& Sim = SimSub->GetSim();
        const uint64 Tick = Sim.tickCount();
        const uint64 InspId = SimSub->GetInspectedUnitId();
        const int32 CreatureCount = static_cast<int32>(Sim.creatures().size());
        if (Tick != LastSimTickRebuild || InspId != LastInspectedIdRebuild ||
            ScrollOffset != LastScrollRebuild || CreatureCount != LastCreatureCountRebuild ||
            SortCol != LastSortColRebuild || SortOrd != LastSortOrdRebuild)
        {
            LastSimTickRebuild = Tick;
            LastInspectedIdRebuild = InspId;
            LastScrollRebuild = ScrollOffset;
            LastCreatureCountRebuild = CreatureCount;
            LastSortColRebuild = SortCol;
            LastSortOrdRebuild = SortOrd;
            RebuildRosterRows(SimSub);
            UpdateInspector(SimSub);
        }
    }
    else
    {
        // Animate Glossary portraits & rooms + highlight right-clicked species
        for (int32 i = 0; i < GlossaryUnits.Num(); ++i)
        {
            FGlossaryUnitCard& Card = GlossaryUnits[i];
            if (Card.CardBorder.IsValid())
            {
                Card.CardBorder->SetBorderBackgroundColor(
                    Card.Species == HighlightedGlossarySpecies ? DevilUI::ColGold : DevilUI::ColBronzeLine);
            }
            if (!bPaused && Card.IconImg.IsValid() && Card.IconBrush.GetResourceObject() != nullptr)
            {
                const int32 Frame = FMath::Abs(FMath::FloorToInt((SimTimeSeconds + i * 0.17f) * 6.0f)) % 4;
                const float U0 = static_cast<float>(Frame) * 0.25f;
                Card.IconBrush.SetUVRegion(FBox2f(FVector2f(U0, 0.0f), FVector2f(U0 + 0.25f, 1.0f)));
                Card.IconImg->SetImage(&Card.IconBrush);
            }
        }
        for (int32 i = 0; i < GlossaryRooms.Num(); ++i)
        {
            FGlossaryRoomCard& RCard = GlossaryRooms[i];
            if (!bPaused && RCard.IconImg.IsValid() && RCard.IconBrush.GetResourceObject() != nullptr)
            {
                const int32 Frame = FMath::Abs(FMath::FloorToInt((SimTimeSeconds + i * 0.13f) * 6.0f)) % 4;
                const float U0 = static_cast<float>(Frame) * 0.25f;
                RCard.IconBrush.SetUVRegion(FBox2f(FVector2f(U0, 0.0f), FVector2f(U0 + 0.25f, 1.0f)));
                RCard.IconImg->SetImage(&RCard.IconBrush);
            }
        }
    }
}

void SDevilCrewRosterModal::RebuildRosterRows(UDungeonSimSubsystem* SimSub)
{
    if (!SimSub || !RosterRowsContainer.IsValid()) return;
    const auto& Sim = SimSub->GetSim();
    const FSlateFontInfo RowFont = Resources ? Resources->MakeSerifFont(13.0f) : FCoreStyle::GetDefaultFontStyle("Regular", 13);
    const FSlateFontInfo TabFont = Resources ? Resources->MakeTabularFont(13.0f) : FCoreStyle::GetDefaultFontStyle("Regular", 13);
    const FButtonStyle* InvsStyle = (Resources && Resources->InvisibleButtonStyle.IsValid())
        ? Resources->InvisibleButtonStyle.Get()
        : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");

    std::vector<devil::core::RosterRow> Rows;
    Rows.reserve(Sim.creatures().size());
    for (const auto& [eid, c] : Sim.creatures())
    {
        devil::core::RosterRow R;
        R.id = eid;
        R.name = c.name().empty() ? TCHAR_TO_UTF8(TEXT("Unit")) : c.name();
        R.species = c.species();
        R.level = c.level();
        R.hp = c.stats().hp;
        R.maxHp = c.stats().maxHp;
        R.morale = c.morale();
        R.hunger = c.hunger();
        R.isAlive = c.isAlive();
        R.hasLeft = c.hasLeft();
        R.isWorking = (Sim.scheduler().activeJobForWorker(eid) != 0);
        R.loyalty = c.loyalty();
        R.fatigue = c.fatigue();
        Rows.push_back(MoveTemp(R));
    }
    Rows = devil::core::RosterUtils::sortRoster(std::move(Rows), SortCol, SortOrd);

    uint64 InspectedId = SimSub->GetInspectedUnitId();
    if (InspectedId == 0 || Sim.creatures().find(InspectedId) == Sim.creatures().end())
    {
        if (!Rows.empty())
        {
            InspectedId = Rows.front().id;
            SimSub->SetInspectedUnitId(InspectedId);
        }
    }

    constexpr int32 kPageSize = 12;
    const int32 TotalRows = static_cast<int32>(Rows.size());
    ScrollOffset = FMath::Clamp(ScrollOffset, 0, FMath::Max(0, TotalRows - kPageSize));

    RosterRowsContainer->ClearChildren();
    for (int32 VisIdx = 0; VisIdx < kPageSize; ++VisIdx)
    {
        const int32 DataIdx = ScrollOffset + VisIdx;
        if (DataIdx >= TotalRows) break;

        const devil::core::RosterRow& R = Rows[static_cast<size_t>(DataIdx)];
        const bool bSelected = (R.id == InspectedId);
        const uint64 RowEid = R.id;
        const FLinearColor RowBg = bSelected ? DevilUI::ColObsidianActive : ((VisIdx % 2 == 0) ? DevilUI::ColObsidian : DevilUI::ColObsidianDeep);
        const FLinearColor RowCol = R.hasLeft ? DevilUI::ColCrimson : (!R.isAlive ? DevilUI::ColMuted : DevilUI::ColText);

        const FString NameStr = UTF8_TO_TCHAR(R.name.c_str());
        const FDevilUnitCatalogEntry* CatEntry = FDevilUnitCatalog::Get().FindBySpecies(R.species);
        const FString SpStr = CatEntry ? CatEntry->ShortLabel : FString(UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(R.species)));
        const FString RoleStr = UTF8_TO_TCHAR(devil::core::RosterUtils::speciesRoleName(R.species));
        const FString StatusStr = UTF8_TO_TCHAR(devil::core::RosterUtils::rosterStatusLabel(R));

        RosterRowsContainer->AddSlot()
            .AutoHeight()
            .Padding(FMargin(0.0f, 1.0f))
            [
                SNew(SButton)
                .ButtonStyle(InvsStyle)
                .IsFocusable(false)
                .ContentPadding(FMargin(0.0f))
                .OnClicked_Lambda([SimSub, RowEid]()
                {
                    if (SimSub) SimSub->SetInspectedUnitId(RowEid);
                    return FReply::Handled();
                })
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(bSelected ? DevilUI::ColGold : DevilUI::ColBronzeLine)
                    .Padding(DevilUI::ClampStrokePx(1.0f))
                    [
                        SNew(SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(RowBg)
                        .Padding(FMargin(6.0f, 5.0f))
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(0.26f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(NameStr), RowFont, bSelected ? DevilUI::ColGold : RowCol) ]
                            + SHorizontalBox::Slot().FillWidth(0.16f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(SpStr), RowFont, RowCol) ]
                            + SHorizontalBox::Slot().FillWidth(0.14f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(RoleStr), RowFont, DevilUI::ColMuted) ]
                            + SHorizontalBox::Slot().FillWidth(0.07f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(FString::Printf(TEXT("%d"), R.level)), TabFont, DevilUI::ColGold) ]
                            + SHorizontalBox::Slot().FillWidth(0.11f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(FString::Printf(TEXT("%d/%d"), R.hp, R.maxHp)), TabFont, RowCol) ]
                            + SHorizontalBox::Slot().FillWidth(0.09f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(FString::Printf(TEXT("%d%%"), R.morale)), TabFont, R.morale >= 60 ? DevilUI::ColMoss : DevilUI::ColEmber) ]
                            + SHorizontalBox::Slot().FillWidth(0.08f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(FString::Printf(TEXT("%d%%"), R.hunger)), TabFont, R.hunger >= 70 ? DevilUI::ColCrimson : RowCol) ]
                            + SHorizontalBox::Slot().FillWidth(0.09f)[ DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(StatusStr), RowFont, RowCol) ]
                        ]
                    ]
                ]
            ];
    }

    if (RosterFooterText.IsValid())
    {
        RosterFooterText->SetText(FText::FromString(FString::Printf(
            TEXT("Active Crew: %d / %d  (Total Roster: %d)"),
            Sim.activeCrewCount(), Sim.maxCrewCapacity(), TotalRows)));
    }
    if (PrevPageBtn.IsValid()) PrevPageBtn->SetVisibility(TotalRows > kPageSize && ScrollOffset > 0 ? EVisibility::Visible : EVisibility::Collapsed);
    if (NextPageBtn.IsValid()) NextPageBtn->SetVisibility(TotalRows > kPageSize && ScrollOffset + kPageSize < TotalRows ? EVisibility::Visible : EVisibility::Collapsed);
}

void SDevilCrewRosterModal::UpdateInspector(UDungeonSimSubsystem* SimSub)
{
    if (!SimSub) return;
    const auto& Sim = SimSub->GetSim();
    const auto It = Sim.creatures().find(SimSub->GetInspectedUnitId());
    if (It == Sim.creatures().end())
    {
        if (InspNameText.IsValid()) InspNameText->SetText(FText::FromString(TEXT("No Unit Selected")));
        return;
    }

    const devil::core::Creature& C = It->second;
    const devil::core::CreatureStats& S = C.stats();
    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(C.species());

    if (Resources && Entry && InspPortraitImg.IsValid())
    {
        if (UTexture2D* Tex = Resources->Textures.FindRef(Entry->InnerAsset))
        {
            InspPortraitBrush = FSlateImageBrush(static_cast<UObject*>(Tex), FVector2D(62.0f, 62.0f));
            InspPortraitImg->SetImage(&InspPortraitBrush);
        }
    }

    const FString FullName = C.name().empty() ? (Entry ? Entry->DisplayName : TEXT("Unit")) : FString(UTF8_TO_TCHAR(C.name().c_str()));
    if (InspNameText.IsValid()) InspNameText->SetText(FText::FromString(FullName));
    if (InspMetaText.IsValid())
    {
        InspMetaText->SetText(FText::FromString(FString::Printf(
            TEXT("#%llu  |  %s"),
            static_cast<unsigned long long>(C.id()),
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(C.species())))));
    }
    if (InspRoleText.IsValid())
    {
        InspRoleText->SetText(FText::FromString(FString::Printf(
            TEXT("Role: %s  |  Lv.%d (XP %lld)"),
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesRoleName(C.species())),
            C.level(), static_cast<long long>(C.xp()))));
    }

    const float HpRatio = FMath::Clamp(static_cast<float>(S.hp) / static_cast<float>(FMath::Max(1, S.maxHp)), 0.0f, 1.0f);
    if (InspHpFillBox.IsValid()) InspHpFillBox->SetWidthOverride(340.0f * HpRatio);
    if (InspHpText.IsValid()) InspHpText->SetText(FText::FromString(FString::Printf(TEXT("HP  %d / %d"), S.hp, S.maxHp)));

    if (InspNeedsText.IsValid())
    {
        InspNeedsText->SetText(FText::FromString(FString::Printf(
            TEXT("Morale: %d%%   |   Loyalty: %d%%\nHunger: %d%%   |   Fatigue: %d%%"),
            C.morale(), C.loyalty(), C.hunger(), C.fatigue())));
    }
    if (InspStatsText.IsValid())
    {
        InspStatsText->SetText(FText::FromString(FString::Printf(
            TEXT("STR %d   END %d   AGI %d\nPER %d   INT %d   RES %d\nDIG %d   HAUL %d   CRAFT %d\nRESCH %d   CMB %d"),
            S.strength, S.endurance, S.agility, S.perception, S.intellect, S.resilience,
            S.digging, S.hauling, S.crafting, S.research, S.combat)));
    }

    if (InspJobText.IsValid())
    {
        const devil::core::JobId Jid = Sim.scheduler().activeJobForWorker(C.id());
        const devil::core::JobRecord* Job = Jid ? Sim.scheduler().getJob(Jid) : nullptr;
        FString JobStr = TEXT("Job: Idle / Wandering");
        if (C.hasLeft()) JobStr = TEXT("Job: Deserted (needs food/morale)");
        else if (!C.isAlive()) JobStr = TEXT("Job: Fallen");
        else if (Job) JobStr = FString::Printf(TEXT("Job: %s at (%d, %d)"), JobKindString(Job->kind), Job->target.x, Job->target.y);
        InspJobText->SetText(FText::FromString(JobStr));
    }
}

// ============================================================================
// SDevilDebugPanel
// ============================================================================
void SDevilDebugPanel::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    const FSlateFontInfo TitleFont = Resources ? Resources->MakeSerifFont(18.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 18);
    const FSlateFontInfo MonoFont = Resources ? Resources->MakeTabularFont(13.0f) : FCoreStyle::GetDefaultFontStyle("Regular", 13);
    const FSlateBrush* FrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->ModalFrameMID, Resources->ModalFrameBrush)
        : nullptr;
    const FSlateBrush* DripBrush = (Resources && Resources->ModalBloodDripBrush.IsValid())
        ? Resources->ModalBloodDripBrush.Get()
        : FCoreStyle::Get().GetBrush("NoBrush");
    const FButtonStyle* InvsStyle = (Resources && Resources->InvisibleButtonStyle.IsValid())
        ? Resources->InvisibleButtonStyle.Get()
        : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");

    TSharedPtr<STextBlock> DummyTxt;
    FSimpleDelegate OnFocusInput = InArgs._OnFocusInput;

    ChildSlot
    [
        SAssignNew(PanelBox, SBox)
        .WidthOverride(840.0f)
        .HeightOverride(400.0f)
        [
            DevilUIHelpers::MakeDoubleBorderFrame(
                *Resources,
                FrameBrush,
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                    [
                        DevilUIHelpers::MakeScaledEllipsisText(FText::FromString(TEXT("DEBUG CONSOLE & LIVE TELEMETRY  [F12]")), TitleFont, DevilUI::ColGold)
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(SBox).WidthOverride(68.0f)
                        [
                            MakeModalActionButton(Resources, TEXT("[X]"), MonoFont, DevilUI::ColCrimson, DevilUI::ColObsidian, DevilUI::ColText, InArgs._OnCloseDebug, &DummyTxt, 28.0f)
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SBox).HeightOverride(DevilUI::ClampStrokePx(1.0f))
                        [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeBright) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SAssignNew(BloodDividerStrip, SBox).HeightOverride(14.0f)
                        [ SNew(SImage).Image(DripBrush) ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SAssignNew(TelemetryLine1, STextBlock).Font(MonoFont).ColorAndOpacity(DevilUI::ColText).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 6.0f))
                [
                    SAssignNew(TelemetryLine2, STextBlock).Font(MonoFont).ColorAndOpacity(DevilUI::ColArcane).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                ]
                + SVerticalBox::Slot().FillHeight(1.0f).Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(DevilUI::ColBronzeLine)
                    .Padding(DevilUI::ClampStrokePx(1.0f))
                    [
                        SNew(SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                        .Padding(FMargin(8.0f, 6.0f))
                        [
                            SNew(SScrollBox)
                            + SScrollBox::Slot()
                            [
                                SAssignNew(LogLinesBox, SVerticalBox)
                            ]
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
                    [
                        SNew(SButton)
                        .ButtonStyle(InvsStyle)
                        .IsFocusable(false)
                        .ContentPadding(FMargin(0.0f))
                        .OnClicked_Lambda([OnFocusInput]()
                        {
                            if (OnFocusInput.IsBound()) OnFocusInput.Execute();
                            return FReply::Handled();
                        })
                        [
                            SAssignNew(InputBorder, SBorder)
                            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(DevilUI::ColBronzeLine)
                            .Padding(DevilUI::ClampStrokePx(1.0f))
                            [
                                SNew(SBorder)
                                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                                .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                                .Padding(FMargin(8.0f, 6.0f))
                                [
                                    SAssignNew(InputText, STextBlock).Font(MonoFont).ColorAndOpacity(DevilUI::ColGold).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                                ]
                            ]
                        ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(SBox).WidthOverride(88.0f)
                        [
                            MakeModalActionButton(Resources, TEXT("RUN"), MonoFont, DevilUI::ColEmber, DevilUI::ColObsidian, DevilUI::ColGold, InArgs._OnRunCommand, &DummyTxt, 32.0f)
                        ]
                    ]
                ],
                FMargin(14.0f, 12.0f))
        ]
    ];
}

void SDevilDebugPanel::UpdateFromSim(const UDungeonSimSubsystem* SimSub, const UDebugRuntimeApiSubsystem* ApiSub, float WorldDt, float WorldTimeSec)
{
    if (!SimSub) return;

    if (BloodDividerStrip.IsValid())
    {
        BloodDividerStrip->SetVisibility(SimSub->IsBloodDripsEnabled() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }

    const auto& Sim = SimSub->GetSim();
    const auto& Sched = Sim.scheduler();
    const int32 FPS = FMath::RoundToInt(1.0f / FMath::Max(0.0001f, WorldDt));

    if (TelemetryLine1.IsValid())
    {
        TelemetryLine1->SetText(FText::FromString(FString::Printf(
            TEXT("FPS: %d  |  Sim: %.1fs (Tick %llu)  |  Speed: %dx%s  |  Blood: %s  |  Crew: %d/%d"),
            FPS, Sim.simTimeSeconds(), static_cast<unsigned long long>(Sim.tickCount()),
            Sim.speedMultiplier(), SimSub->IsPausedByOptions() ? TEXT(" [OPT-PAUSED]") : TEXT(""),
            SimSub->IsBloodDripsEnabled() ? TEXT("ON") : TEXT("OFF"),
            Sim.activeCrewCount(), Sim.maxCrewCapacity())));
    }
    if (TelemetryLine2.IsValid())
    {
        const FString HoverStr = SimSub->HasHoveredTile() ? SimSub->GetHoveredTileSummary() : TEXT("None");
        const FString ApiUrl = ApiSub ? ApiSub->GetApiUrl() : TEXT("offline");
        TelemetryLine2->SetText(FText::FromString(FString::Printf(
            TEXT("Jobs Q/A/C: %llu/%llu/%llu  |  Hover: %s  |  API: %s"),
            static_cast<unsigned long long>(Sched.countByState(devil::core::JobState::Queued)),
            static_cast<unsigned long long>(Sched.countByState(devil::core::JobState::Assigned)),
            static_cast<unsigned long long>(Sched.countByState(devil::core::JobState::Completed)),
            *HoverStr, *ApiUrl)));
    }

    const TArray<FString>& LogLines = SimSub->GetDebugLogLines();
    const FString Tail = LogLines.Num() > 0 ? LogLines.Last() : FString();
    if (LogLinesBox.IsValid() && (LogLines.Num() != LastLogCount || Tail != LastLogTail))
    {
        LastLogCount = LogLines.Num();
        LastLogTail = Tail;
        const FSlateFontInfo MonoFont = Resources ? Resources->MakeTabularFont(13.0f) : FCoreStyle::GetDefaultFontStyle("Regular", 13);
        LogLinesBox->ClearChildren();
        const int32 StartIdx = FMath::Max(0, LogLines.Num() - 18);
        for (int32 i = StartIdx; i < LogLines.Num(); ++i)
        {
            const FString& Line = LogLines[i];
            LogLinesBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
            [
                SNew(STextBlock)
                .Text(FText::FromString(Line))
                .Font(MonoFont)
                .ColorAndOpacity(Line.StartsWith(TEXT(">")) ? DevilUI::ColGold : DevilUI::ColText)
                .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
            ];
        }
    }

    const bool bFocused = SimSub->IsDebugInputFocused();
    if (InputBorder.IsValid())
    {
        InputBorder->SetBorderBackgroundColor(bFocused ? DevilUI::ColGold : DevilUI::ColBronzeLine);
    }
    if (InputText.IsValid())
    {
        const FString& Buf = SimSub->GetDebugInputBuffer();
        const bool bBlink = bFocused && (FMath::Fmod(WorldTimeSec, 1.0f) < 0.5f);
        if (Buf.IsEmpty() && !bFocused)
        {
            InputText->SetText(FText::FromString(TEXT("> Click here and type command (e.g. 'help', 'blood off', 'status')")));
            InputText->SetColorAndOpacity(DevilUI::ColMuted);
        }
        else
        {
            InputText->SetText(FText::FromString(FString::Printf(TEXT("> %s%s"), *Buf, bBlink ? TEXT("|") : TEXT(""))));
            InputText->SetColorAndOpacity(bFocused ? DevilUI::ColGold : DevilUI::ColText);
        }
    }
}

// ============================================================================
// SDevilFlowOverlay
// ============================================================================
void SDevilFlowOverlay::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    const FSlateFontInfo HeroFont = Resources ? Resources->MakeSerifFont(34.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 34);
    const FSlateFontInfo TitleFont = Resources ? Resources->MakeSerifFont(22.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 22);
    const FSlateFontInfo BodyFont = Resources ? Resources->MakeSerifFont(17.0f) : FCoreStyle::GetDefaultFontStyle("Regular", 17);
    const FSlateFontInfo MonoFont = Resources ? Resources->MakeTabularFont(16.0f) : FCoreStyle::GetDefaultFontStyle("Regular", 16);

    const FSlateBrush* FrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->ModalFrameMID, Resources->ModalFrameBrush)
        : nullptr;

    ChildSlot
    [
        SNew(SOverlay)

        // 1. Main Menu
        + SOverlay::Slot()
        [
            SAssignNew(MainMenuBox, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.01f, 0.01f, 0.02f, 0.88f))
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            .Visibility(EVisibility::Collapsed)
            [
                SNew(SBox).WidthOverride(760.0f).HeightOverride(420.0f)
                [
                    DevilUIHelpers::MakeDoubleBorderFrame(
                        *Resources,
                        FrameBrush,
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("DEVIL APPROACHES"))).Font(HeroFont).ColorAndOpacity(DevilUI::ColGold)
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 18.0f))
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("CARVE THE DEEP. HOLD THE LINE. ANSWER THE DEBT."))).Font(BodyFont).ColorAndOpacity(DevilUI::ColMuted)
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 20.0f))
                        [
                            SNew(SBox).HeightOverride(DevilUI::ClampStrokePx(1.0f))
                            [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeBright) ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("[ENTER]   Start Campaign"))).Font(TitleFont).ColorAndOpacity(DevilUI::ColText) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("[I]       Intro Animatic (S01 / S10 / S20 / S30)"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColText) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("[ESC]     Quit"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColMuted) ]
                        + SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SSpacer) ]
                        + SVerticalBox::Slot().AutoHeight()
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("UE 5.9  |  DETERMINISTIC 20 HZ SIM  |  DARK GOTHIC EDITION"))).Font(MonoFont).ColorAndOpacity(DevilUI::ColMuted) ],
                        FMargin(36.0f, 28.0f))
                ]
            ]
        ]

        // 2. Intro Animatic (Cleared S01/S10/S20/S30 only)
        + SOverlay::Slot()
        [
            SAssignNew(IntroBox, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.01f, 0.01f, 0.015f, 0.72f))
            .Visibility(EVisibility::Collapsed)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                    .Padding(FMargin(64.0f, 24.0f))
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()[ SAssignNew(IntroCodeText, STextBlock).Font(MonoFont).ColorAndOpacity(DevilUI::ColGold) ]
                        + SVerticalBox::Slot().AutoHeight()[ SAssignNew(IntroTitleText, STextBlock).Font(TitleFont).ColorAndOpacity(DevilUI::ColText) ]
                    ]
                ]
                + SVerticalBox::Slot().FillHeight(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [
                    SNew(SBox).WidthOverride(780.0f)
                    [
                        DevilUIHelpers::MakeDoubleBorderFrame(*Resources, FrameBrush,
                            SNew(STextBlock).Text(FText::FromString(TEXT("INTRO ANIMATIC  —  CLEARED STORYBOARD FRAME"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColGold),
                            FMargin(28.0f, 24.0f))
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                    .Padding(FMargin(64.0f, 24.0f))
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                        [ SAssignNew(IntroSubtitleText, STextBlock).Font(BodyFont).ColorAndOpacity(DevilUI::ColText).AutoWrapText(true) ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(16.0f, 0.0f, 0.0f, 0.0f))
                        [ SAssignNew(IntroProgressText, STextBlock).Font(MonoFont).ColorAndOpacity(DevilUI::ColMuted) ]
                    ]
                ]
            ]
        ]

        // 3. Victory / Defeat
        + SOverlay::Slot()
        [
            SAssignNew(EndScreenBox, SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.01f, 0.01f, 0.02f, 0.86f))
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            .Visibility(EVisibility::Collapsed)
            [
                SNew(SBox).WidthOverride(720.0f).HeightOverride(400.0f)
                [
                    DevilUIHelpers::MakeDoubleBorderFrame(
                        *Resources,
                        FrameBrush,
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
                        [ SAssignNew(EndTitleText, STextBlock).Font(HeroFont) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
                        [ SAssignNew(EndSubtitleText, STextBlock).Font(BodyFont).ColorAndOpacity(DevilUI::ColText) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
                        [
                            SNew(SBox).HeightOverride(DevilUI::ClampStrokePx(1.0f))
                            [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(DevilUI::ColBronzeBright) ]
                        ]
                        + SVerticalBox::Slot().FillHeight(1.0f)
                        [ SAssignNew(EndStatsText, STextBlock).Font(MonoFont).ColorAndOpacity(DevilUI::ColParchment) ]
                        + SVerticalBox::Slot().AutoHeight()
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("[ENTER]  Restart Campaign     |     [ESC]  Main Menu"))).Font(BodyFont).ColorAndOpacity(DevilUI::ColMuted) ],
                        FMargin(32.0f, 26.0f))
                ]
            ]
        ]
    ];
}

void SDevilFlowOverlay::UpdateFlowState(uint8 FlowStateByte, int32 IntroShotIdx, const UDungeonSimSubsystem* SimSub)
{
    // 0=MainMenu, 1=IntroAnimatic, 2=Playing, 3=Victory, 4=Defeat
    if (MainMenuBox.IsValid()) MainMenuBox->SetVisibility(FlowStateByte == 0 ? EVisibility::Visible : EVisibility::Collapsed);
    if (IntroBox.IsValid()) IntroBox->SetVisibility(FlowStateByte == 1 ? EVisibility::Visible : EVisibility::Collapsed);
    if (EndScreenBox.IsValid()) EndScreenBox->SetVisibility((FlowStateByte == 3 || FlowStateByte == 4) ? EVisibility::Visible : EVisibility::Collapsed);

    if (FlowStateByte == 1)
    {
        const int32 Clamped = FMath::Clamp(IntroShotIdx, 0, UE_ARRAY_COUNT(GFlowIntroBeats) - 1);
        const FIntroBeatDef& Beat = GFlowIntroBeats[Clamped];
        if (IntroCodeText.IsValid()) IntroCodeText->SetText(FText::FromString(Beat.ShotCode));
        if (IntroTitleText.IsValid()) IntroTitleText->SetText(FText::FromString(Beat.Title));
        if (IntroSubtitleText.IsValid()) IntroSubtitleText->SetText(FText::FromString(Beat.Subtitle));
        if (IntroProgressText.IsValid()) IntroProgressText->SetText(FText::FromString(FString::Printf(TEXT("BEAT %d / %d   |   [SPACE / ESC] Skip Intro"), Clamped + 1, static_cast<int32>(UE_ARRAY_COUNT(GFlowIntroBeats)))));
    }
    else if (FlowStateByte == 3 || FlowStateByte == 4)
    {
        const bool bVictory = (FlowStateByte == 3);
        if (EndTitleText.IsValid())
        {
            EndTitleText->SetText(FText::FromString(bVictory ? TEXT("VICTORY") : TEXT("DEFEAT")));
            EndTitleText->SetColorAndOpacity(bVictory ? DevilUI::ColGold : DevilUI::ColCrimson);
        }
        if (EndSubtitleText.IsValid())
        {
            EndSubtitleText->SetText(FText::FromString(bVictory
                ? TEXT("The Deephold endures. The iron seal holds.")
                : TEXT("The Dungeon Heart has fallen to the breach.")));
        }
        if (EndStatsText.IsValid() && SimSub)
        {
            const auto& Sim = SimSub->GetSim();
            const int32 TotalSec = static_cast<int32>(Sim.simTimeSeconds());
            const int64 Gold = Sim.economy().getBalance(devil::core::ResourceType::Gold) / devil::core::kMilliScale;
            EndStatsText->SetText(FText::FromString(FString::Printf(
                TEXT("Time Elapsed:    %02d:%02d\nGold Reserve:    %s\nActive Crew:     %d / %d\nRooms Held:      %d\nRaids Faced:     %d"),
                TotalSec / 60, TotalSec % 60,
                *FDevilUnitCatalog::FormatIntWithCommas(Gold),
                Sim.activeCrewCount(), Sim.maxCrewCapacity(),
                static_cast<int32>(Sim.rooms().roomCount()),
                static_cast<int32>(Sim.raidsSeen().size()))));
        }
    }
}
