#include "UI/SDevilCommandSidebar.h"
#include "DungeonSimSubsystem.h"
#include "UI/DevilUnitCatalog.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"


namespace
{
    class SSidebarTileHoverWrapper : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SSidebarTileHoverWrapper) {}
            SLATE_DEFAULT_SLOT(FArguments, Content)
            SLATE_EVENT(FSimpleDelegate, OnEnter)
            SLATE_EVENT(FSimpleDelegate, OnLeave)
        SLATE_END_ARGS()

        void Construct(const FArguments& InArgs)
        {
            OnEnterDel = InArgs._OnEnter;
            OnLeaveDel = InArgs._OnLeave;
            ChildSlot[ InArgs._Content.Widget ];
        }

        virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
        {
            SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
            if (OnEnterDel.IsBound()) OnEnterDel.Execute();
        }

        virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override
        {
            SCompoundWidget::OnMouseLeave(MouseEvent);
            if (OnLeaveDel.IsBound()) OnLeaveDel.Execute();
        }

    private:
        FSimpleDelegate OnEnterDel;
        FSimpleDelegate OnLeaveDel;
    };
}

void SDevilCommandSidebar::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    OnSelectTool = InArgs._OnSelectTool;
    OnHireSpecies = InArgs._OnHireSpecies;
    OnOpenGlossaryForSpecies = InArgs._OnOpenGlossaryForSpecies;
    OnToggleRoster = InArgs._OnToggleRoster;
    OnSessionAction = InArgs._OnSessionAction;
    OnHoverChanged = InArgs._OnHoverChanged;
    TArray<TWeakPtr<STextBlock>>* TrackedLabels = InArgs._TrackedLabels;

    const FSlateFontInfo HeaderFont = Resources ? Resources->MakeSerifFont(27.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 27);
    const FSlateFontInfo PlaqueFont = FCoreStyle::GetDefaultFontStyle("Regular", 15);
    const FSlateFontInfo TabularSmallFont = Resources ? Resources->MakeTabularFont(13.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 13);
    const FSlateFontInfo BadgeFont = Resources ? Resources->MakeTabularFont(12.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 12);

    const FButtonStyle* InvsBtnStyle = (Resources && Resources->InvisibleButtonStyle.IsValid())
        ? Resources->InvisibleButtonStyle.Get()
        : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");

    // 1. Build Orders Grid (2x3)
    BuildOrders.Reset();
    auto AddBuildSpec = [this](
        int32 ToolIdx, const TCHAR* IconKey, bool bAnim, const TCHAR* Label, const TCHAR* Hotkey,
        const TCHAR* TipTitle, const TCHAR* TipCost, const TCHAR* TipStats, const TCHAR* TipDesc, const FLinearColor& Acc)
    {
        FBuildOrderSlot S;
        S.ToolIndex = ToolIdx;
        S.IconKey = IconKey;
        S.bAnimatedIcon = bAnim;
        S.Label = Label;
        S.Hotkey = Hotkey;
        S.TipTitle = TipTitle;
        S.TipCost = TipCost;
        S.TipStats = TipStats;
        S.TipDesc = TipDesc;
        S.Accent = Acc;
        BuildOrders.Add(MoveTemp(S));
    };

    AddBuildSpec(0, TEXT("ICO_Ore"), false, TEXT("Dig & claim"), TEXT("1"),
        TEXT("Dig & Claim  [1]"), TEXT("Cost: Free"),
        TEXT("Priority: Dig > Haul > Claim > Fortify"), TEXT("Click or drag over Dirt/Ore walls to excavate."), DevilUI::ColGold);
    AddBuildSpec(1, TEXT("Room_Treasury"), true, TEXT("Treasury"), TEXT("2"),
        TEXT("Treasury  [2]"), TEXT("Cost: 50G, 20S / tile"),
        TEXT("Max Lv.10  ·  Vault Storage"), TEXT("Stores hauled Gold and boosts mining yield."), DevilUI::ColGold);
    AddBuildSpec(2, TEXT("Room_Lair"), true, TEXT("Lair"), TEXT("3"),
        TEXT("Lair  [3]"), TEXT("Cost: 40G, 20S / tile"),
        TEXT("Max Lv.10  ·  Rest & Morale"), TEXT("Provides resting beds to keep crew morale high."), DevilUI::ColEmber);
    AddBuildSpec(3, TEXT("Room_AnimalPen"), true, TEXT("Animal pen"), TEXT("4"),
        TEXT("Animal Pen  [4]"), TEXT("Cost: 60G, 25S / tile"),
        TEXT("Max Lv.10  ·  +Crew Cap & Food"), TEXT("Feeds minions and expands maximum crew capacity."), DevilUI::ColMoss);
    AddBuildSpec(4, TEXT("Room_TrainingChamber"), true, TEXT("Training"), TEXT("5"),
        TEXT("Training Chamber  [5]"), TEXT("Cost: 80G, 30S / tile"),
        TEXT("Max Lv.10  ·  Combat XP"), TEXT("Trains defenders to level up HP and attack power."), DevilUI::ColCrimson);
    AddBuildSpec(5, TEXT("Room_Archive"), true, TEXT("Archive"), TEXT("6"),
        TEXT("Archive  [6]"), TEXT("Cost: 100G, 35S / tile"),
        TEXT("Max Lv.10  ·  Research"), TEXT("Generates Arcane Essence and Knowledge."), DevilUI::ColArcane);

    TSharedRef<SGridPanel> BuildGrid = SNew(SGridPanel)
        .FillColumn(0, 1.0f)
        .FillColumn(1, 1.0f);

    for (int32 i = 0; i < BuildOrders.Num(); ++i)
    {
        FBuildOrderSlot& Slot = BuildOrders[i];
        const int32 Col = i % 2;
        const int32 Row = i / 2;

        if (Resources)
        {
            if (UTexture2D* Tex = Resources->Textures.FindRef(Slot.IconKey))
            {
                Slot.IconBrush = FSlateImageBrush(static_cast<UObject*>(Tex), FVector2D(30.0f, 30.0f));
                if (Slot.bAnimatedIcon)
                {
                    Slot.IconBrush.SetUVRegion(FBox2f(FVector2f(0.0f, 0.0f), FVector2f(0.25f, 1.0f)));
                }
            }
        }

        const FSlateBrush* PlaqueBg = (Resources && Resources->BuildPlaqueBrushes.IsValidIndex(i) && Resources->BuildPlaqueBrushes[i].IsValid())
            ? Resources->BuildPlaqueBrushes[i].Get()
            : (Resources ? Resources->SolidObsidianBrush.Get() : FCoreStyle::Get().GetBrush("WhiteBrush"));

        TSharedRef<STextBlock> PlaqueLabelRef = SNew(STextBlock)
            .Text(FText::FromString(Slot.Label))
            .Font(PlaqueFont)
            .ColorAndOpacity(DevilUI::ColParchment)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
        Slot.LabelText = PlaqueLabelRef;
        if (TrackedLabels) TrackedLabels->Add(PlaqueLabelRef);

        TSharedRef<SButton> Btn = SNew(SButton)
            .ButtonStyle(InvsBtnStyle)
            .IsFocusable(false)
            .ContentPadding(FMargin(0.0f))
            .OnClicked_Lambda([this, i]()
            {
                if (OnSelectTool.IsBound()) OnSelectTool.Execute(i);
                return FReply::Handled();
            })
            [
                SNew(SBox)
                .HeightOverride(57.0f)
                [
                    SNew(SOverlay)
                    + SOverlay::Slot()
                    [
                        SNew(SImage)
                        .Image(PlaqueBg)
                    ]
                    + SOverlay::Slot()
                    .Padding(FMargin(8.0f, 4.0f, 22.0f, 4.0f))
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot()
                        .AutoWidth()
                        .VAlign(VAlign_Center)
                        .Padding(FMargin(0.0f, 0.0f, 7.0f, 0.0f))
                        [
                            SNew(SBox)
                            .WidthOverride(28.0f)
                            .HeightOverride(28.0f)
                            [
                                SAssignNew(Slot.IconImage, SImage)
                                .Image(&Slot.IconBrush)
                            ]
                        ]
                        + SHorizontalBox::Slot()
                        .FillWidth(1.0f)
                        .VAlign(VAlign_Center)
                        [
                            SNew(SScaleBox)
                            .Stretch(EStretch::ScaleToFit)
                            .StretchDirection(EStretchDirection::DownOnly)
                            .HAlign(HAlign_Left)
                            [
                                PlaqueLabelRef
                            ]
                        ]
                    ]
                    + SOverlay::Slot()
                    .HAlign(HAlign_Right)
                    .VAlign(VAlign_Top)
                    .Padding(FMargin(0.0f, 4.0f, 6.0f, 0.0f))
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(Slot.Hotkey))
                        .Font(BadgeFont)
                        .ColorAndOpacity(DevilUI::ColMuted)
                        .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                    ]
                ]
            ];
        Slot.Button = Btn;

        TSharedRef<SSidebarTileHoverWrapper> WrappedBtn = SNew(SSidebarTileHoverWrapper)
            .OnEnter_Lambda([this, i]()
            {
                if (BuildOrders.IsValidIndex(i))
                {
                    BuildOrders[i].bHovered = true;
                    if (OnHoverChanged.IsBound() && BuildOrders[i].Button.IsValid())
                    {
                        const FSlateRect R = BuildOrders[i].Button->GetCachedGeometry().GetRenderBoundingRect();
                        FDevilTooltipData Tip;
                        Tip.bActive = true;
                        Tip.bFromTopBar = false;
                        Tip.AnchorAbsPos = FVector2f(R.Left, R.Top);
                        Tip.AnchorAbsSize = FVector2f(R.Right - R.Left, R.Bottom - R.Top);
                        Tip.Title = BuildOrders[i].TipTitle;
                        Tip.CostLine = BuildOrders[i].TipCost;
                        Tip.StatsLine = BuildOrders[i].TipStats;
                        Tip.DescLine = BuildOrders[i].TipDesc;
                        Tip.Accent = BuildOrders[i].Accent;
                        OnHoverChanged.Execute(Tip, true);
                    }
                }
            })
            .OnLeave_Lambda([this, i]()
            {
                if (BuildOrders.IsValidIndex(i))
                {
                    BuildOrders[i].bHovered = false;
                }
                if (OnHoverChanged.IsBound())
                {
                    OnHoverChanged.Execute(FDevilTooltipData(), false);
                }
            })
            [
                Btn
            ];

        BuildGrid->AddSlot(Col, Row)
            .Padding(FMargin(Col == 0 ? 0.0f : 3.0f, Row == 0 ? 0.0f : 3.0f, Col == 1 ? 0.0f : 3.0f, Row == 2 ? 0.0f : 3.0f))
            [
                WrappedBtn
            ];
    }

    // 2. CREW header with the active count and roster shortcut.
    TSharedRef<STextBlock> CrewCountRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("0/4")))
        .Font(TabularSmallFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    CrewCountText = CrewCountRef;
    if (TrackedLabels) TrackedLabels->Add(CrewCountRef);

    TSharedRef<STextBlock> RosterTextRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("Roster [C]")))
        .Font(BadgeFont)
        .ColorAndOpacity(DevilUI::ColGold)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    RosterToggleText = RosterTextRef;
    if (TrackedLabels) TrackedLabels->Add(RosterTextRef);

    TSharedRef<SHorizontalBox> CrewHeaderExtras = SNew(SHorizontalBox)
        + SHorizontalBox::Slot()
        .AutoWidth().VAlign(VAlign_Center).Padding(FMargin(9.0f, 0.0f))
        [
            SNew(SScaleBox)
            .Stretch(EStretch::ScaleToFit)
            .StretchDirection(EStretchDirection::DownOnly)
            [
                CrewCountRef
            ]
        ]
        + SHorizontalBox::Slot()
        .AutoWidth().VAlign(VAlign_Center)
        [
            SAssignNew(RosterToggleButton, SButton)
            .ButtonStyle(InvsBtnStyle)
            .IsFocusable(false)
            .ContentPadding(FMargin(0.0f))
            .OnClicked_Lambda([this]()
            {
                if (OnToggleRoster.IsBound()) OnToggleRoster.Execute();
                return FReply::Handled();
            })
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColBronzeBright)
                .Padding(DevilUI::ClampStrokePx(1.0f))
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(DevilUI::ColObsidian)
                    .Padding(FMargin(7.0f, 3.0f))
                    [
                        SNew(SScaleBox)
                        .Stretch(EStretch::ScaleToFit)
                        .StretchDirection(EStretchDirection::DownOnly)
                        [
                            RosterTextRef
                        ]
                    ]
                ]
            ]
        ];

    // Display the full catalog in the existing three-column order.
    CrewMedallions.Reset();
    TSharedRef<SGridPanel> CrewGrid = SNew(SGridPanel).Clipping(EWidgetClipping::Inherit);
    for (int32 Column = 0; Column < DevilUI::kCrewColumns; ++Column)
    {
        CrewGrid->SetColumnFill(Column, 1.0f);
    }

    const FDevilUnitCatalog& Catalog = FDevilUnitCatalog::Get();
    for (int32 SlotIdx = 0; SlotIdx < Catalog.Num(); ++SlotIdx)
    {
        // Keep Delver, Ironclad and Arbalest in the opening row.
        const int32 DisplayIndex = SlotIdx == 2 ? 4 : (SlotIdx == 4 ? 2 : SlotIdx);
        const FDevilUnitCatalogEntry* Entry = Catalog.GetByIndex(DisplayIndex);
        if (!Entry) continue;
        const devil::core::SpeciesId MedSpecies = Entry->Species;
        TSharedRef<SDevilUnitMedallion> Medallion = SNew(SDevilUnitMedallion)
            .Resources(Resources)
            .Species(MedSpecies)
            .MedallionSize(98.0f)
            .bUseReferenceArt(true)
            .OnLeftClickHire_Lambda([this](devil::core::SpeciesId Sp)
            {
                if (OnHireSpecies.IsBound()) OnHireSpecies.Execute(Sp);
            })
            .OnRightClickGlossary_Lambda([this](devil::core::SpeciesId Sp)
            {
                if (OnOpenGlossaryForSpecies.IsBound()) OnOpenGlossaryForSpecies.Execute(Sp);
            })
            .OnHoverChanged_Lambda([this, MedSpecies](const FDevilTooltipData& RawTip, bool bHovered)
            {
                if (!OnHoverChanged.IsBound()) return;
                if (!bHovered)
                {
                    OnHoverChanged.Execute(RawTip, false);
                    return;
                }
                FDevilTooltipData Tip = RawTip;
                if (const FDevilUnitCatalogEntry* Cat = FDevilUnitCatalog::Get().FindBySpecies(MedSpecies))
                {
                    Tip.CostLine = FString::Printf(TEXT("Cost: %sG  ·  Upkeep: -%.0f Food/m  ·  Spawn: %.0fs"),
                        *FDevilUnitCatalog::FormatIntWithCommas(Cat->HireCostGold),
                        Cat->FoodPerMin,
                        Cat->SpawnDurationSec);
                    const int64 MinFood = devil::core::CampaignSim::minFoodReserveForSpawn(MedSpecies) / devil::core::kMilliScale;
                    if (bCachedAtSupplyCap)
                    {
                        Tip.DescLine = TEXT("BLOCKED: Supply cap reached (build Animal Pen). Right-click for Glossary [C].");
                    }
                    else if (CachedFoodBalance < MinFood)
                    {
                        Tip.DescLine = FString::Printf(TEXT("BLOCKED: Food reserve below %lld. Right-click for Glossary [C]."), MinFood);
                    }
                    else if (CachedGoldBalance < Cat->HireCostGold)
                    {
                        Tip.DescLine = FString::Printf(TEXT("BLOCKED: Need %s Gold. Right-click for Glossary [C]."),
                            *FDevilUnitCatalog::FormatIntWithCommas(Cat->HireCostGold));
                    }
                    else
                    {
                        Tip.DescLine = FString::Printf(TEXT("Left-click to queue at Heart (%.0fs). Right-click for Glossary [C]."),
                            Cat->SpawnDurationSec);
                    }
                }
                OnHoverChanged.Execute(Tip, true);
            });

        CrewMedallions.Add(Medallion);

        CrewGrid->AddSlot(SlotIdx % DevilUI::kCrewColumns, SlotIdx / DevilUI::kCrewColumns)
            .Padding(FMargin(0.0f, 1.0f))
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            [
                Medallion
            ];
    }

    auto MakeScrollBrush = [](const FLinearColor& Tint)
    {
        FSlateBrush Brush = *FCoreStyle::Get().GetBrush("WhiteBrush");
        Brush.TintColor = FSlateColor(Tint);
        return Brush;
    };
    CrewScrollBarStyle = FScrollBarStyle()
        .SetVerticalBackgroundImage(MakeScrollBrush(DevilUI::ColObsidianDeep))
        .SetNormalThumbImage(MakeScrollBrush(DevilUI::ColBronzeBright))
        .SetHoveredThumbImage(MakeScrollBrush(DevilUI::ColGold))
        .SetDraggedThumbImage(MakeScrollBrush(DevilUI::ColGold));

    // 4. SESSION Header + 4-Button Row (Raid [B], Pause [Space], Save [F5], Load [F9])
    TSharedRef<STextBlock> SessionStatusRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("1x · 00:00")))
        .Font(TabularSmallFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    SessionStatusText = SessionStatusRef;
    if (TrackedLabels) TrackedLabels->Add(SessionStatusRef);

    SessionButtons.Reset();
    struct FSessSpec
    {
        int32 ActionIdx;
        const TCHAR* Title;
        const TCHAR* Sub;
        FLinearColor Accent;
        const TCHAR* TipTitle;
        const TCHAR* TipDesc;
    };
    const FSessSpec SessSpecs[] = {
        { 0, TEXT("Raid"),  TEXT("B"),     DevilUI::ColCrimson,      TEXT("Spawn Raid  [B]"),    TEXT("Triggers an immediate attack wave against the Dungeon Heart.") },
        { 1, TEXT("Pause"), TEXT("Space"), DevilUI::ColEmber,        TEXT("Pause / Resume  [Space]"), TEXT("Halts or resumes simulation time, movement, and blood pulse.") },
        { 2, TEXT("Save"),  TEXT("F5"),    DevilUI::ColGold,         TEXT("Quick Save  [F5]"),   TEXT("Saves full grid, rooms, crew roster, and simulation state.") },
        { 3, TEXT("Load"),  TEXT("F9"),    DevilUI::ColArcane,       TEXT("Quick Load  [F9]"),   TEXT("Restores the most recent Quick Save snapshot.") },
    };

    TSharedRef<SHorizontalBox> SessionRow = SNew(SHorizontalBox);
    for (int32 i = 0; i < UE_ARRAY_COUNT(SessSpecs); ++i)
    {
        const FSessSpec& Sp = SessSpecs[i];
        FSessionSlot S;
        S.ActionIndex = Sp.ActionIdx;
        S.Title = Sp.Title;
        S.Hotkey = Sp.Sub;
        S.Accent = Sp.Accent;

        const FSlateBrush* BtnBrush = (Resources && Resources->SessionButtonBrushes.IsValidIndex(i) && Resources->SessionButtonBrushes[i].IsValid())
            ? Resources->SessionButtonBrushes[i].Get()
            : (Resources ? Resources->SolidObsidianBrush.Get() : FCoreStyle::Get().GetBrush("WhiteBrush"));

        TSharedRef<STextBlock> TitleRef = SNew(STextBlock)
            .Text(FText::FromString(Sp.Title))
            .Font(PlaqueFont)
            .ColorAndOpacity(DevilUI::ColParchment)
            .Justification(ETextJustify::Center)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
        S.TitleText = TitleRef;
        if (TrackedLabels) TrackedLabels->Add(TitleRef);

        TSharedRef<STextBlock> SubRef = SNew(STextBlock)
            .Text(FText::FromString(Sp.Sub))
            .Font(BadgeFont)
            .ColorAndOpacity(DevilUI::ColMuted)
            .Justification(ETextJustify::Center)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
        S.SubText = SubRef;
        if (TrackedLabels) TrackedLabels->Add(SubRef);

        TSharedRef<SButton> Btn = SNew(SButton)
            .ButtonStyle(InvsBtnStyle)
            .IsFocusable(false)
            .ContentPadding(FMargin(0.0f))
            .OnClicked_Lambda([this, i]()
            {
                if (OnSessionAction.IsBound()) OnSessionAction.Execute(i);
                return FReply::Handled();
            })
            [
                SNew(SBox)
                .HeightOverride(55.0f)
                [
                    SNew(SOverlay)
                    + SOverlay::Slot()
                    [
                        SNew(SImage)
                        .Image(BtnBrush)
                    ]
                    + SOverlay::Slot()
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    .Padding(FMargin(4.0f, 3.0f))
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot()
                        .AutoHeight()
                        .HAlign(HAlign_Center)
                        [
                            SNew(SScaleBox)
                            .Stretch(EStretch::ScaleToFit)
                            .StretchDirection(EStretchDirection::DownOnly)
                            [
                                TitleRef
                            ]
                        ]
                        + SVerticalBox::Slot()
                        .AutoHeight()
                        .HAlign(HAlign_Center)
                        [
                            SubRef
                        ]
                    ]
                ]
            ];
        S.Button = Btn;
        SessionButtons.Add(MoveTemp(S));

        const FString TipTitleStr = Sp.TipTitle;
        const FString TipDescStr = Sp.TipDesc;
        const FLinearColor TipAccent = Sp.Accent;

        SessionRow->AddSlot()
            .FillWidth(1.0f)
            .Padding(FMargin(i == 0 ? 0.0f : 3.0f, 0.0f, i == 3 ? 0.0f : 3.0f, 0.0f))
            [
                SNew(SSidebarTileHoverWrapper)
                .OnEnter_Lambda([this, i, TipTitleStr, TipDescStr, TipAccent]()
                {
                    if (SessionButtons.IsValidIndex(i) && SessionButtons[i].Button.IsValid())
                    {
                        SessionButtons[i].bHovered = true;
                        if (OnHoverChanged.IsBound())
                        {
                            const FSlateRect R = SessionButtons[i].Button->GetCachedGeometry().GetRenderBoundingRect();
                            FDevilTooltipData Tip;
                            Tip.bActive = true;
                            Tip.bFromTopBar = false;
                            Tip.AnchorAbsPos = FVector2f(R.Left, R.Top);
                            Tip.AnchorAbsSize = FVector2f(R.Right - R.Left, R.Bottom - R.Top);
                            Tip.Title = TipTitleStr;
                            Tip.StatsLine = bCachedOptionsPaused
                                ? TEXT("Options Pause Active")
                                : FString::Printf(TEXT("Speed: %dx"), CachedSpeedMult);
                            Tip.DescLine = TipDescStr;
                            Tip.Accent = TipAccent;
                            OnHoverChanged.Execute(Tip, true);
                        }
                    }
                })
                .OnLeave_Lambda([this, i]()
                {
                    if (SessionButtons.IsValidIndex(i)) SessionButtons[i].bHovered = false;
                    if (OnHoverChanged.IsBound()) OnHoverChanged.Execute(FDevilTooltipData(), false);
                })
                [
                    Btn
                ]
            ];
    }

    // Compose the drawer on the reference's 438u by 842u panel.
    const FSlateBrush* SideFrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->SidebarFrameMID, Resources->SidebarFrameBrush)
        : nullptr;
    const FSlateBrush* SideDripBrush = (Resources && Resources->SidebarBloodDripBrush.IsValid())
        ? Resources->SidebarBloodDripBrush.Get()
        : FCoreStyle::Get().GetBrush("NoBrush");

    constexpr float PanelHeight = 842.0f;
    constexpr float Gutter = 26.0f;
    constexpr float ContentWidth = DevilUI::kSidebarWidth - Gutter * 2.0f;
    TSharedRef<SConstraintCanvas> Body = SNew(SConstraintCanvas);

    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 9.0f, ContentWidth, 52.0f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
            [
                DevilUIHelpers::MakeDiamondOrnament(DevilUI::ColCrimson, 10.0f)
            ]
            + SHorizontalBox::Slot()
            .FillWidth(1.0f)
            .VAlign(VAlign_Center)
            [
                DevilUIHelpers::MakeScaledEllipsisText(
                    FText::FromString(TEXT("Dungeon Command")),
                    HeaderFont,
                    DevilUI::ColParchment,
                    ETextJustify::Left,
                    TrackedLabels)
            ]
        ];

    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 68.0f, ContentWidth, 1.0f))
        [
            SNew(SImage).Image(Resources->SolidBronzeBrush.Get())
        ];
    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 73.0f, ContentWidth, 27.0f))
        [
            BuildSectionHeader(TEXT("BUILD ORDERS"), nullptr, TrackedLabels)
        ];
    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 102.0f, ContentWidth, 183.0f))
        [
            BuildGrid
        ];

    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 290.0f, ContentWidth, 417.0f))
        [
            SNew(SVerticalBox)
            .Clipping(EWidgetClipping::Inherit)
            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(FMargin(0.0f, 0.0f, 0.0f, 1.0f))
            [
                BuildSectionHeader(TEXT("CREW"), CrewHeaderExtras, TrackedLabels)
            ]
            + SVerticalBox::Slot()
            .FillHeight(1.0f)
            [
                SAssignNew(CrewScroll, SScrollBox)
                .ScrollBarStyle(&CrewScrollBarStyle)
                .ScrollBarAlwaysVisible(true)
                .ScrollBarThickness(FVector2D(10.0, 10.0))
                .ScrollBarPadding(FMargin(3.0f, 0.0f, 0.0f, 0.0f))
                .ConsumeMouseWheel(EConsumeMouseWheel::Always)
                .AllowOverscroll(EAllowOverscroll::No)
                .AnimateWheelScrolling(true)
                + SScrollBox::Slot()
                .Padding(FMargin(0.0f, 4.0f))
                [
                    CrewGrid
                ]
            ]
        ];

    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 707.0f, ContentWidth, 30.0f))
        [
            BuildSectionHeader(
                TEXT("SESSION"),
                SNew(SScaleBox)
                .Stretch(EStretch::ScaleToFit)
                .StretchDirection(EStretchDirection::DownOnly)
                [
                    SessionStatusRef
                ],
                TrackedLabels)
        ];
    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 743.0f, ContentWidth, 56.0f))
        [
            SessionRow
        ];

    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(Gutter, 813.0f, ContentWidth, 1.0f))
        [
            SNew(SImage).Image(Resources->SolidBronzeBrush.Get())
        ];
    Body->AddSlot()
        .Alignment(FVector2D::ZeroVector)
        .Offset(FMargin(DevilUI::kSidebarWidth * 0.5f - 5.0f, 808.0f, 10.0f, 10.0f))
        [
            DevilUIHelpers::MakeDiamondOrnament(DevilUI::ColBronzeBright, 9.0f)
        ];

    ChildSlot
    [
        SAssignNew(SidebarFrameBox, SBox)
        .WidthOverride(DevilUI::kSidebarWidth)
        .HeightOverride(PanelHeight)
        .Clipping(EWidgetClipping::Inherit)
        [
            SNew(SOverlay)
            .Clipping(EWidgetClipping::Inherit)
            + SOverlay::Slot()
            [
                SNew(SBorder)
                .BorderImage(SideFrameBrush)
                .Padding(0.0f)
                [
                    Body
                ]
            ]
            + SOverlay::Slot()
            .VAlign(VAlign_Bottom)
            .Padding(FMargin(18.0f, 0.0f, 18.0f, -45.0f))
            [
                SAssignNew(BloodDripStrip, SBox)
                .HeightOverride(48.0f)
                .Visibility(EVisibility::HitTestInvisible)
                [
                    SNew(SImage)
                    .Image(SideDripBrush)
                ]
            ]
        ]
    ];
}

TSharedRef<SWidget> SDevilCommandSidebar::BuildSectionHeader(
    const FString& Title,
    TSharedPtr<SWidget> RightExtra,
    TArray<TWeakPtr<STextBlock>>* TrackedLabels)
{
    const FSlateFontInfo SectionFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);

    TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
    Row->AddSlot()
        .AutoWidth()
        .VAlign(VAlign_Center)
        .Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
        [
            DevilUIHelpers::MakeScaledEllipsisText(
                FText::FromString(Title),
                SectionFont,
                DevilUI::ColParchment,
                ETextJustify::Left,
                TrackedLabels)
        ];

    Row->AddSlot()
        .FillWidth(1.0f)
        .VAlign(VAlign_Center)
        [
            SNew(SBox)
            .HeightOverride(DevilUI::ClampStrokePx(1.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColBronzeLine)
            ]
        ];

    if (RightExtra.IsValid())
    {
        Row->AddSlot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(6.0f, 0.0f, 0.0f, 0.0f))
            [
                RightExtra.ToSharedRef()
            ];
    }

    return Row;
}

void SDevilCommandSidebar::UpdateFromState(
    const UDungeonSimSubsystem* SimSub,
    int32 ActiveToolIndex,
    float SimTimeSeconds,
    bool bPaused,
    bool bInteractive)
{
    const EVisibility InteractiveVis = bInteractive ? EVisibility::Visible : EVisibility::HitTestInvisible;


    CrewScroll->SetVisibility(InteractiveVis);
    if (RosterToggleButton.IsValid()) RosterToggleButton->SetVisibility(InteractiveVis);

    // Build Orders plaques & animated icons
    for (int32 i = 0; i < BuildOrders.Num(); ++i)
    {
        FBuildOrderSlot& Slot = BuildOrders[i];
        if (Slot.Button.IsValid())
        {
            Slot.Button->SetVisibility(InteractiveVis);
        }

        const bool bActive = (i == ActiveToolIndex);
        if (Resources && Resources->BuildPlaqueMIDs.IsValidIndex(i) && Resources->BuildPlaqueMIDs[i])
        {
            const float StateVal = bActive ? 2.0f : (Slot.bHovered ? 1.0f : 0.0f);
            Resources->BuildPlaqueMIDs[i]->SetScalarParameterValue(TEXT("State"), StateVal);
        }
        if (Slot.LabelText.IsValid())
        {
            Slot.LabelText->SetColorAndOpacity(bActive ? DevilUI::ColGold : DevilUI::ColParchment);
        }
        if (Slot.bAnimatedIcon && !bPaused && Slot.IconImage.IsValid() && Slot.IconBrush.GetResourceObject() != nullptr)
        {
            const int32 FrameIdx = FMath::Abs(FMath::FloorToInt((SimTimeSeconds + i * 0.17f) * 6.0f)) % 4;
            const float U0 = static_cast<float>(FrameIdx) * 0.25f;
            Slot.IconBrush.SetUVRegion(FBox2f(FVector2f(U0, 0.0f), FVector2f(U0 + 0.25f, 1.0f)));
            Slot.IconImage->SetImage(&Slot.IconBrush);
        }
    }

    for (const TSharedPtr<SDevilUnitMedallion>& Med : CrewMedallions)
    {
        if (Med.IsValid() && Med->GetVisibility() == EVisibility::Visible)
        {
            Med->UpdateAnimation(SimTimeSeconds, bPaused, bInteractive);
        }
    }

    if (SimSub)
    {
        const auto& Sim = SimSub->GetSim();
        CachedQueuedCount = Sim.queuedSpawnCount();
        bCachedAtSupplyCap = (Sim.activeCrewCount() + CachedQueuedCount >= Sim.maxCrewCapacity());
        CachedFoodBalance = Sim.economy().getBalance(devil::core::ResourceType::Food) / devil::core::kMilliScale;
        CachedGoldBalance = Sim.economy().getAvailable(devil::core::ResourceType::Gold) / devil::core::kMilliScale;

        for (const TSharedPtr<SDevilUnitMedallion>& Med : CrewMedallions)
        {
            if (!Med.IsValid()) continue;
            const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Med->GetSpecies());
            const int64 GoldCost = Entry ? Entry->HireCostGold : 150;
            const bool bCanQueue = SimSub->CanQueueUnitSpawn(Med->GetSpecies(), GoldCost);
            Med->SetRenderOpacity(bCanQueue ? 1.0f : 0.62f);
        }

        if (CrewCountText.IsValid())
        {
            const FString CrewStr = (CachedQueuedCount > 0)
                ? FString::Printf(TEXT("%d/%d (+%dQ)"), Sim.activeCrewCount(), Sim.maxCrewCapacity(), CachedQueuedCount)
                : FString::Printf(TEXT("%d/%d"), Sim.activeCrewCount(), Sim.maxCrewCapacity());
            CrewCountText->SetText(FText::FromString(CrewStr));
        }
        if (RosterToggleText.IsValid())
        {
            RosterToggleText->SetColorAndOpacity(SimSub->IsCrewRosterOpen() ? DevilUI::ColGold : DevilUI::ColParchment);
        }

        CachedSpeedMult = Sim.speedMultiplier();
        bCachedOptionsPaused = SimSub->IsPausedByOptions();
        const int32 TotalSec = static_cast<int32>(Sim.simTimeSeconds());
        const FString ClockStr = FString::Printf(TEXT("%02d:%02d"), TotalSec / 60, TotalSec % 60);
        if (SessionStatusText.IsValid())
        {
            FString SessStr = SimSub->IsEffectivePaused()
                ? FString::Printf(TEXT("PAUSED · %s"), *ClockStr)
                : FString::Printf(TEXT("%dx · %s"), CachedSpeedMult, *ClockStr);
            if (CachedQueuedCount > 0)
            {
                SessStr += FString::Printf(TEXT(" · Q%d"), CachedQueuedCount);
            }
            SessionStatusText->SetText(FText::FromString(SessStr));
            SessionStatusText->SetColorAndOpacity(SimSub->IsEffectivePaused() ? DevilUI::ColCrimson : DevilUI::ColParchment);
        }

        const bool bBloodOn = SimSub->IsBloodDripsEnabled();
        if (Resources && Resources->SidebarBloodDripMID)
        {
            Resources->SidebarBloodDripMID->SetScalarParameterValue(TEXT("BloodEnabled"), bBloodOn ? 1.0f : 0.0f);
        }
        if (BloodDripStrip.IsValid())
        {
            BloodDripStrip->SetVisibility(bBloodOn ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        }
    }

    // Session buttons (0=Raid, 1=Pause, 2=Save, 3=Load)
    for (int32 i = 0; i < SessionButtons.Num(); ++i)
    {
        FSessionSlot& S = SessionButtons[i];
        if (S.Button.IsValid())
        {
            S.Button->SetVisibility(InteractiveVis);
        }
        const bool bPauseActive = (i == 1 && (CachedSpeedMult == 0 || bCachedOptionsPaused));
        const bool bRaidAccent = (i == 0);
        if (Resources && Resources->SessionButtonMIDs.IsValidIndex(i) && Resources->SessionButtonMIDs[i])
        {
            const float StateVal = (bPauseActive || bRaidAccent) ? 2.0f : (S.bHovered ? 1.0f : 0.0f);
            Resources->SessionButtonMIDs[i]->SetScalarParameterValue(TEXT("State"), StateVal);
        }
        if (S.TitleText.IsValid())
        {
            if (i == 1)
            {
                S.TitleText->SetText(FText::FromString(bCachedOptionsPaused ? TEXT("Locked") : (CachedSpeedMult == 0 ? TEXT("Resume") : TEXT("Pause"))));
                S.TitleText->SetColorAndOpacity(bCachedOptionsPaused ? DevilUI::ColMuted : (CachedSpeedMult == 0 ? DevilUI::ColGold : DevilUI::ColParchment));
            }
            else
            {
                S.TitleText->SetColorAndOpacity(S.bHovered ? DevilUI::ColGold : DevilUI::ColParchment);
            }
        }
    }
}

TSharedPtr<SWidget> SDevilCommandSidebar::GetMedallionWidget(int32 SlotIdx) const
{
    if (CrewMedallions.IsValidIndex(SlotIdx) && CrewMedallions[SlotIdx].IsValid() &&
        CrewMedallions[SlotIdx]->GetVisibility().IsVisible())
    {
        return CrewMedallions[SlotIdx]->GetInteractiveWidget();
    }
    return nullptr;
}

TSharedPtr<SWidget> SDevilCommandSidebar::GetBuildOrderWidget(int32 SlotIdx) const
{
    return BuildOrders.IsValidIndex(SlotIdx) ? BuildOrders[SlotIdx].Button : nullptr;
}

TSharedPtr<SWidget> SDevilCommandSidebar::GetSessionButtonWidget(int32 SlotIdx) const
{
    return SessionButtons.IsValidIndex(SlotIdx) ? SessionButtons[SlotIdx].Button : nullptr;
}

TSharedPtr<SWidget> SDevilCommandSidebar::GetCrewScrollWidget() const
{
    return CrewScroll;
}

float SDevilCommandSidebar::GetCrewScrollOffset() const
{
    return CrewScroll->GetScrollOffset();
}
