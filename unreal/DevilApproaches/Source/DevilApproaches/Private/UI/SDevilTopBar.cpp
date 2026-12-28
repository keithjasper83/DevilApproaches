#include "UI/SDevilTopBar.h"
#include "Core/RosterUtils.hpp"
#include "DungeonSimSubsystem.h"
#include "UI/DevilUnitCatalog.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    class SDevilHoverRegion : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SDevilHoverRegion) {}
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

void SDevilTopBar::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    OnMenuClicked = InArgs._OnMenuClicked;
    OnSidebarToggleClicked = InArgs._OnSidebarToggleClicked;
    OnHoverChanged = InArgs._OnHoverChanged;
    TArray<TWeakPtr<STextBlock>>* TrackedLabels = InArgs._TrackedLabels;

    const FSlateFontInfo TitleFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontTitleMain) : FCoreStyle::GetDefaultFontStyle("Bold", 22);
    const FSlateFontInfo SubTitleFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontSubtitle) : FCoreStyle::GetDefaultFontStyle("Regular", 12);
    const FSlateFontInfo HeaderLabelFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);
    const FSlateFontInfo HeartNumFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);
    const FSlateFontInfo ButtonFont = Resources ? Resources->MakeSerifFont(DevilUI::kFontSectionHeader) : FCoreStyle::GetDefaultFontStyle("Bold", 15);
    const FSlateFontInfo BadgeFont = Resources ? Resources->MakeTabularFont(12.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 12);

    const FButtonStyle* InvsBtnStyle = (Resources && Resources->InvisibleButtonStyle.IsValid())
        ? Resources->InvisibleButtonStyle.Get()
        : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");

    const FSlateBrush* BarBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->TopBarFrameMID, Resources->TopBarFrameBrush)
        : nullptr;
    const FSlateBrush* ButtonFallback = Resources ? Resources->SolidObsidianBrush.Get() : nullptr;
    const FSlateBrush* MenuBrush = Resources && Resources->MenuPlaqueBrush.IsValid()
        ? Resources->MenuPlaqueBrush.Get() : ButtonFallback;
    const FSlateBrush* TilesBrush = Resources && Resources->TilesPlaqueBrush.IsValid()
        ? Resources->TilesPlaqueBrush.Get() : ButtonFallback;

    TSharedRef<SHorizontalBox> BarRow = SNew(SHorizontalBox);

    // 1. Left title plate
    BarRow->AddSlot()
    .AutoWidth()
    .VAlign(VAlign_Center)
    [
        SNew(SBox)
        .WidthOverride(278.0f)
        .Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(2.0f, 0.0f, 10.0f, 0.0f))
            [
            DevilUIHelpers::MakeDiamondOrnament(DevilUI::ColCrimson, 17.0f)
            ]
            + SHorizontalBox::Slot()
            .FillWidth(1.0f)
            .VAlign(VAlign_Center)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                    DevilUIHelpers::MakeScaledEllipsisText(
                        FText::FromString(TEXT("Devil Approaches")),
                        TitleFont,
                        DevilUI::ColParchment,
                        ETextJustify::Left,
                        TrackedLabels)
                ]
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                    DevilUIHelpers::MakeScaledEllipsisText(
                        FText::FromString(TEXT("THE DEEPHOLD")),
                        SubTitleFont,
                        DevilUI::ColBronzeBright,
                        ETextJustify::Left,
                        TrackedLabels)
                ]
            ]
        ]
    ];

    // Vertical bronze divider
    BarRow->AddSlot()
    .AutoWidth()
    .VAlign(VAlign_Center)
    .Padding(FMargin(4.0f, 10.0f))
    [
        SNew(SBox)
        .WidthOverride(DevilUI::ClampStrokePx(1.0f))
        .HeightOverride(42.0f)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(DevilUI::ColBronzeLine)
        ]
    ];

    // 2. 7 Resource Slots (GOLD, STONE, ORE, WOOD, FOOD, WATER, ESSENCE)
    struct FResSpec
    {
        devil::core::ResourceType Type;
        const TCHAR* Label;
        FName IconKey;
        const TCHAR* RoleDesc;
        bool bGoldGlimmer;
    };
    const FResSpec Specs[] = {
        { devil::core::ResourceType::Gold,          TEXT("GOLD"),    TEXT("ICO_Gold"),    TEXT("Used for rooms, wages, and recruiting crew."), true },
        { devil::core::ResourceType::Stone,         TEXT("STONE"),   TEXT("ICO_Stone"),   TEXT("Quarried basalt used for room masonry and fortifications."), false },
        { devil::core::ResourceType::Ore,           TEXT("ORE"),     TEXT("ICO_Ore"),     TEXT("Refined subterranean ore for forged chambers and arms."), false },
        { devil::core::ResourceType::FungalTimber,  TEXT("WOOD"),    TEXT("ICO_Wood"),    TEXT("Fungal timber shoring used for pens, lairs, and scaffolding."), false },
        { devil::core::ResourceType::Food,          TEXT("FOOD"),    TEXT("ICO_Food"),    TEXT("Sustains dungeon crew to prevent hunger and desertion."), false },
        { devil::core::ResourceType::Water,         TEXT("WATER"),   TEXT("ICO_Water"),   TEXT("Subterranean spring supply supporting pens and alchemy."), false },
        { devil::core::ResourceType::ArcaneEssence, TEXT("ESSENCE"), TEXT("ICO_Essence"), TEXT("Condensed nether essence harvested for arcane research."), false },
    };

    CachedResourceCaps.SetNum(UE_ARRAY_COUNT(Specs));
    CachedResourceStats.SetNum(UE_ARRAY_COUNT(Specs));
    for (const FResSpec& S : Specs)
    {
        BarRow->AddSlot()
        .FillWidth(1.0f)
        .VAlign(VAlign_Center)
        .Padding(FMargin(4.0f, 0.0f, 0.0f, 0.0f))
        [
            BuildResourceSlot(S.Type, S.Label, S.IconKey, S.RoleDesc, S.bGoldGlimmer, TrackedLabels)
        ];
    }

    // 3. Breathing room between the resource bank and the Heart.
    BarRow->AddSlot()
    .AutoWidth()
    [
        SNew(SSpacer)
        .Size(FVector2D(8.0f, 1.0f))
    ];

    BarRow->AddSlot()
    .AutoWidth()
    .VAlign(VAlign_Center)
    .Padding(FMargin(6.0f, 10.0f))
    [
        SNew(SBox)
        .WidthOverride(DevilUI::ClampStrokePx(1.0f))
        .HeightOverride(42.0f)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(DevilUI::ColBronzeLine)
        ]
    ];

    // 4. Dungeon Heart blood vial
    const FSlateBrush* VialBrush = (Resources && Resources->BloodVialBrush.IsValid())
        ? Resources->BloodVialBrush.Get()
        : (Resources ? Resources->SolidCrimsonBrush.Get() : FCoreStyle::Get().GetBrush("WhiteBrush"));

    TSharedRef<STextBlock> HeartHpRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("1,000 / 1,000")))
        .Font(HeartNumFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .Justification(ETextJustify::Right)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    HeartHpText = HeartHpRef;
    if (TrackedLabels) TrackedLabels->Add(HeartHpRef);

    TSharedRef<SWidget> HeartBlock = SNew(SBox)
        .WidthOverride(225.0f)
        .VAlign(VAlign_Center)
        .Padding(FMargin(4.0f, 0.0f, 6.0f, 0.0f))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot()
                .FillWidth(1.0f)
                .Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
                .VAlign(VAlign_Center)
                [
                    DevilUIHelpers::MakeScaledEllipsisText(
                        FText::FromString(TEXT("DUNGEON HEART")),
                        HeaderLabelFont,
                        DevilUI::ColParchment,
                        ETextJustify::Left,
                        TrackedLabels)
                ]
                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(VAlign_Center)
                [
                    SNew(SScaleBox)
                    .Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    [
                        HeartHpRef
                    ]
                ]
            ]
            + SVerticalBox::Slot()
            .AutoHeight()
            [
                SNew(SBox)
                .HeightOverride(22.0f)
                [
                    SNew(SOverlay)
                    + SOverlay::Slot()
                    [
                        SNew(SImage)
                        .Image(VialBrush)
                    ]
                    + SOverlay::Slot()
                    .HAlign(HAlign_Left)
                    .VAlign(VAlign_Bottom)
                    [
                        SAssignNew(HeartQueueProgressFill, SBox)
                        .HeightOverride(2.0f)
                        .WidthOverride(0.0f)
                        .Visibility(EVisibility::Collapsed)
                        [
                            SNew(SBorder)
                            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(DevilUI::ColGold)
                        ]
                    ]
                    + SOverlay::Slot()
                    .HAlign(HAlign_Right)
                    .VAlign(VAlign_Center)
                    .Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
                    [
                        SNew(SScaleBox)
                        .Stretch(EStretch::ScaleToFit)
                        .StretchDirection(EStretchDirection::DownOnly)
                        [
                            SAssignNew(HeartQueueText, STextBlock)
                            .Text(FText::GetEmpty())
                            .Font(HeaderLabelFont)
                            .ColorAndOpacity(DevilUI::ColGold)
                            .Justification(ETextJustify::Right)
                            .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                            .Visibility(EVisibility::Collapsed)
                        ]
                    ]
                ]
            ]
        ];

    BarRow->AddSlot()
    .AutoWidth()
    .VAlign(VAlign_Center)
    [
        SAssignNew(HeartHoverBox, SDevilHoverRegion)
        .OnEnter_Lambda([this]()
        {
            if (HeartHoverBox.IsValid() && OnHoverChanged.IsBound())
            {
                const FSlateRect R = HeartHoverBox->GetCachedGeometry().GetRenderBoundingRect();
                FDevilTooltipData Tip;
                Tip.bActive = true;
                Tip.bFromTopBar = true;
                Tip.AnchorAbsPos = FVector2f(R.Left, R.Top);
                Tip.AnchorAbsSize = FVector2f(R.Right - R.Left, R.Bottom - R.Top);
                Tip.Title = TEXT("Dungeon Heart Integrity");
                Tip.CostLine = FString::Printf(TEXT("HP: %s / %s"),
                    *FDevilUnitCatalog::FormatIntWithCommas(CachedHeartHp),
                    *FDevilUnitCatalog::FormatIntWithCommas(CachedHeartMaxHp));
                Tip.StatsLine = FString::Printf(TEXT("%s  ·  %s"),
                    bCachedRaidActive ? TEXT("ALERT: Raid active!") : TEXT("Holding steady"),
                    *CachedHeartQueueSummary);
                Tip.DescLine = TEXT("Your sovereign core. Spawns queued recruits. If Heart HP reaches 0, the Deephold falls.");
                Tip.Accent = DevilUI::ColCrimson;
                OnHoverChanged.Execute(Tip, true);
            }
        })
        .OnLeave_Lambda([this]()
        {
            if (OnHoverChanged.IsBound())
            {
                OnHoverChanged.Execute(FDevilTooltipData(), false);
            }
        })
        [
            HeartBlock
        ]
    ];

    // 5. Menu plaque
    TSharedRef<STextBlock> MenuTextRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("MENU")))
        .Font(HeaderLabelFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .Justification(ETextJustify::Center)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    MenuLabelText = MenuTextRef;
    if (TrackedLabels) TrackedLabels->Add(MenuTextRef);

    BarRow->AddSlot()
    .AutoWidth()
    .VAlign(VAlign_Center)
    .Padding(FMargin(6.0f, 0.0f, 6.0f, 0.0f))
    [
        SNew(SBox)
        .WidthOverride(122.0f)
        .HeightOverride(56.0f)
        [
            SAssignNew(MenuButton, SButton)
            .ButtonStyle(InvsBtnStyle)
            .IsFocusable(false)
            .ContentPadding(FMargin(0.0f))
            .OnClicked_Lambda([this]()
            {
                if (OnMenuClicked.IsBound()) OnMenuClicked.Execute();
                return FReply::Handled();
            })
            [
                SNew(SBorder)
                .BorderImage(MenuBrush)
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .Padding(FMargin(9.0f, 4.0f))
                [
                    MenuTextRef
                ]
            ]
        ]
    ];

    // 6. Tiles drawer clasp
    TSharedRef<STextBlock> TilesTitleRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("TILES")))
        .Font(ButtonFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    if (TrackedLabels) TrackedLabels->Add(TilesTitleRef);

    TSharedRef<STextBlock> ToggleGlyphRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("^")))
        .Font(ButtonFont)
        .ColorAndOpacity(DevilUI::ColGold)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    TilesToggleGlyphText = ToggleGlyphRef;

    TSharedRef<STextBlock> TabBadgeRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("TAB")))
        .Font(BadgeFont)
        .ColorAndOpacity(DevilUI::ColMuted)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    if (TrackedLabels) TrackedLabels->Add(TabBadgeRef);

    BarRow->AddSlot()
    .AutoWidth()
    .VAlign(VAlign_Center)
    [
        SNew(SBox)
        .WidthOverride(210.0f)
        .HeightOverride(58.0f)
        [
            SAssignNew(SidebarToggleButton, SButton)
            .ButtonStyle(InvsBtnStyle)
            .IsFocusable(false)
            .ContentPadding(FMargin(0.0f))
            .OnClicked_Lambda([this]()
            {
                if (OnSidebarToggleClicked.IsBound()) OnSidebarToggleClicked.Execute();
                return FReply::Handled();
            })
            [
                SNew(SBorder)
                .BorderImage(TilesBrush)
                .Padding(FMargin(24.0f, 5.0f, 20.0f, 5.0f))
                [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot()
                        .FillWidth(1.0f)
                        .VAlign(VAlign_Center)
                        [
                            SNew(SScaleBox)
                            .Stretch(EStretch::ScaleToFit)
                            .StretchDirection(EStretchDirection::DownOnly)
                            .HAlign(HAlign_Left)
                            [
                                TilesTitleRef
                            ]
                        ]
                        + SHorizontalBox::Slot()
                        .AutoWidth()
                        .VAlign(VAlign_Center)
                        .Padding(FMargin(6.0f, 0.0f))
                        [
                            ToggleGlyphRef
                        ]
                        + SHorizontalBox::Slot()
                        .AutoWidth()
                        .VAlign(VAlign_Center)
                        [
                            SNew(SBorder)
                            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                            .Padding(FMargin(5.0f, 2.0f))
                            [
                                TabBadgeRef
                            ]
                        ]
                ]
            ]
        ]
    ];

    const FSlateBrush* TopDripBrush = (Resources && Resources->TopBarBloodDripBrush.IsValid())
        ? Resources->TopBarBloodDripBrush.Get()
        : FCoreStyle::Get().GetBrush("NoBrush");

    ChildSlot
    [
        SNew(SOverlay)

        // The texture already carries its bevel and ornament.
        + SOverlay::Slot()
        .Padding(FMargin(24.0f, 0.0f, 24.0f, 0.0f))
        [
            SAssignNew(TopBarFrameWidget, SBox)
            .HeightOverride(DevilUI::kTopBarHeight)
            [
                SNew(SBorder)
                .BorderImage(BarBrush)
                .Padding(FMargin(2.0f))
                [
                    SNew(SScaleBox)
                    .Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Fill)
                    .VAlign(VAlign_Center)
                    [
                        SNew(SBox)
                        .Padding(FMargin(25.0f, 0.0f))
                        [
                            BarRow
                        ]
                    ]
                ]
            ]
        ]

        // Bottom-rail Blood Drips (M_UI_BloodDrip, Collapsed when disabled)
        + SOverlay::Slot()
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(32.0f, 0.0f, 32.0f, -26.0f))
        [
            SAssignNew(BloodDripStrip, SBox)
            .HeightOverride(28.0f)
            .Visibility(EVisibility::HitTestInvisible)
            [
                SNew(SImage).Image(TopDripBrush)
            ]
        ]
    ];
}

TSharedRef<SWidget> SDevilTopBar::BuildResourceSlot(
    devil::core::ResourceType Type,
    const FString& Label,
    FName IconKey,
    const FString& RoleDesc,
    bool bUseGoldGlimmer,
    TArray<TWeakPtr<STextBlock>>* TrackedLabels)
{
    const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Regular", 10);
    const FSlateFontInfo ValFont = FCoreStyle::GetDefaultFontStyle("Regular", 18);

    const FSlateBrush* IconBrush = nullptr;
    if (bUseGoldGlimmer && Resources && Resources->GoldGlimmerBrush.IsValid())
    {
        IconBrush = Resources->GoldGlimmerBrush.Get();
    }
    else if (Resources)
    {
        const FString ReferenceName = TEXT("HUD_Reference_") + IconKey.ToString().RightChop(4);
        IconBrush = Resources->GetTextureBrush(FName(*ReferenceName));
        if (!IconBrush)
        {
            IconBrush = Resources->GetTextureBrush(IconKey);
        }
    }

    TSharedRef<STextBlock> ValueTextRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("0")))
        .Font(ValFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);

    if (TrackedLabels)
    {
        TrackedLabels->Add(ValueTextRef);
    }

    TSharedRef<STextBlock> LabelTextRef = SNew(STextBlock)
        .Text(FText::FromString(Label))
        .Font(LabelFont)
        .ColorAndOpacity(DevilUI::ColMuted)
        .Justification(ETextJustify::Left)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);

    if (TrackedLabels)
    {
        TrackedLabels->Add(LabelTextRef);
    }

    const int32 SlotIndex = ResourceSlots.Num();
    FResourceSlotWidgets Entry;
    Entry.Type = Type;
    Entry.Label = Label;
    Entry.RoleDesc = RoleDesc;
    Entry.LabelText = LabelTextRef;
    Entry.ValueText = ValueTextRef;

    TSharedRef<SWidget> SlotContent = SNew(SBox)
        .MinDesiredWidth(106.0f)
        .HeightOverride(48.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
            [
                SNew(SBox)
                .WidthOverride(36.0f)
                .HeightOverride(36.0f)
                [
                    SNew(SImage).Image(IconBrush)
                ]
            ]
            + SHorizontalBox::Slot()
            .FillWidth(1.0f)
            .VAlign(VAlign_Center)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                    SNew(SScaleBox)
                    .Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left)
                    [
                        LabelTextRef
                    ]
                ]
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                    SNew(SScaleBox)
                    .Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left)
                    [
                        ValueTextRef
                    ]
                ]
            ]
        ];

    TSharedRef<SDevilHoverRegion> HoverWrapper = SNew(SDevilHoverRegion)
        .OnEnter_Lambda([this, SlotIndex]()
        {
            if (ResourceSlots.IsValidIndex(SlotIndex) && OnHoverChanged.IsBound())
            {
                const FResourceSlotWidgets& RSlot = ResourceSlots[SlotIndex];
                const FSlateRect R = RSlot.SlotRoot->GetCachedGeometry().GetRenderBoundingRect();
                FDevilTooltipData Tip;
                Tip.bActive = true;
                Tip.bFromTopBar = true;
                Tip.AnchorAbsPos = FVector2f(R.Left, R.Top);
                Tip.AnchorAbsSize = FVector2f(R.Right - R.Left, R.Bottom - R.Top);
                Tip.Title = RSlot.Label;
                if (CachedResourceCaps.IsValidIndex(SlotIndex))
                {
                    Tip.CostLine = CachedResourceCaps[SlotIndex];
                }
                if (CachedResourceStats.IsValidIndex(SlotIndex) && !CachedResourceStats[SlotIndex].IsEmpty())
                {
                    Tip.StatsLine = CachedResourceStats[SlotIndex];
                }
                Tip.DescLine = RSlot.RoleDesc;
                Tip.Accent = (RSlot.Type == devil::core::ResourceType::Gold) ? DevilUI::ColGold : DevilUI::ColParchment;
                OnHoverChanged.Execute(Tip, true);
            }
        })
        .OnLeave_Lambda([this]()
        {
            if (OnHoverChanged.IsBound())
            {
                OnHoverChanged.Execute(FDevilTooltipData(), false);
            }
        })
        [
            SlotContent
        ];

    Entry.SlotRoot = HoverWrapper;
    ResourceSlots.Add(MoveTemp(Entry));
    return HoverWrapper;
}

void SDevilTopBar::UpdateFromSim(const UDungeonSimSubsystem* SimSub, float HeartFlowPhase, float LubDubPulse)
{
    if (!SimSub) return;

    const auto& Sim = SimSub->GetSim();
    const auto& Econ = Sim.economy();

    for (int32 i = 0; i < ResourceSlots.Num(); ++i)
    {
        const FResourceSlotWidgets& RSlot = ResourceSlots[i];
        const int64 Bal = Econ.getBalance(RSlot.Type) / devil::core::kMilliScale;
        const int64 CapRaw = Econ.getCapacity(RSlot.Type);
        const int64 Cap = (CapRaw >= 0) ? (CapRaw / devil::core::kMilliScale) : -1;

        if (RSlot.ValueText.IsValid())
        {
            RSlot.ValueText->SetText(FText::FromString(FDevilUnitCatalog::FormatIntWithCommas(Bal)));
        }
        if (CachedResourceCaps.IsValidIndex(i))
        {
            CachedResourceCaps[i] = (Cap >= 0)
                ? FString::Printf(TEXT("Stored: %s / %s"), *FDevilUnitCatalog::FormatIntWithCommas(Bal), *FDevilUnitCatalog::FormatIntWithCommas(Cap))
                : FString::Printf(TEXT("Stored: %s (Uncapped)"), *FDevilUnitCatalog::FormatIntWithCommas(Bal));
        }

        if (RSlot.Type == devil::core::ResourceType::Food)
        {
            const float RatePerMin = SimSub->GetFoodConsumptionPerMin();
            const double RunwaySec = SimSub->GetFoodRunwaySeconds();
            FString RunwayCompact;
            FString RunwayDetailed;
            if (RatePerMin <= 0.05f || RunwaySec < 0.0)
            {
                RunwayCompact = TEXT("∞");
                RunwayDetailed = TEXT("∞ (no upkeep)");
            }
            else if (RunwaySec >= 3600.0)
            {
                const int32 Hours = FMath::Max(1, FMath::RoundToInt(RunwaySec / 3600.0));
                RunwayCompact = FString::Printf(TEXT("%dh"), Hours);
                RunwayDetailed = FString::Printf(TEXT("%dh %dm"), static_cast<int32>(RunwaySec) / 3600, (static_cast<int32>(RunwaySec) % 3600) / 60);
            }
            else if (RunwaySec >= 60.0)
            {
                const int32 Mins = FMath::Max(1, FMath::RoundToInt(RunwaySec / 60.0));
                RunwayCompact = FString::Printf(TEXT("%dm"), Mins);
                RunwayDetailed = FString::Printf(TEXT("%dm %ds"), static_cast<int32>(RunwaySec) / 60, static_cast<int32>(RunwaySec) % 60);
            }
            else
            {
                const int32 Secs = FMath::Max(0, FMath::RoundToInt(RunwaySec));
                RunwayCompact = FString::Printf(TEXT("%ds"), Secs);
                RunwayDetailed = FString::Printf(TEXT("%ds (LOW!)"), Secs);
            }

            if (RSlot.LabelText.IsValid())
            {
                const FString CompactLabel = (RatePerMin <= 0.05f)
                    ? TEXT("FOOD 0/m·∞")
                    : FString::Printf(TEXT("FOOD -%.0f/m·%s"), RatePerMin, *RunwayCompact);
                RSlot.LabelText->SetText(FText::FromString(CompactLabel));
                RSlot.LabelText->SetColorAndOpacity((RunwaySec >= 0.0 && RunwaySec < 120.0) ? DevilUI::ColEmber : DevilUI::ColMuted);
            }
            if (CachedResourceStats.IsValidIndex(i))
            {
                CachedResourceStats[i] = FString::Printf(TEXT("Upkeep: -%.1f/m  ·  Runway: %s"), RatePerMin, *RunwayDetailed);
            }
        }
    }

    const auto& SpawnQueue = SimSub->GetSpawnQueue();
    if (SpawnQueue.empty())
    {
        CachedHeartQueueSummary = TEXT("Spawn Queue: Empty");
        if (HeartQueueText.IsValid())
        {
            HeartQueueText->SetVisibility(EVisibility::Collapsed);
        }
        if (HeartQueueProgressFill.IsValid())
        {
            HeartQueueProgressFill->SetVisibility(EVisibility::Collapsed);
        }
    }
    else
    {
        const auto& Front = SpawnQueue.front();
        const float TotalSec = FMath::Max(0.1f, Front.totalDurationSec);
        const float RemSec = FMath::Max(0.0f, Front.remainingSec);
        const float Progress01 = FMath::Clamp(1.0f - (RemSec / TotalSec), 0.0f, 1.0f);
        const FString FrontName = UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Front.species));

        CachedHeartQueueSummary = FString::Printf(TEXT("Spawn Queue: %d (%s %.1fs/%.0fs)"),
            static_cast<int32>(SpawnQueue.size()), *FrontName, RemSec, TotalSec);

        if (HeartQueueText.IsValid())
        {
            HeartQueueText->SetText(FText::FromString(FString::Printf(TEXT("Q:%d · %.0fs"),
                static_cast<int32>(SpawnQueue.size()), RemSec)));
            HeartQueueText->SetVisibility(EVisibility::HitTestInvisible);
        }
        if (HeartQueueProgressFill.IsValid())
        {
            HeartQueueProgressFill->SetWidthOverride(225.0f * Progress01);
            HeartQueueProgressFill->SetVisibility(EVisibility::HitTestInvisible);
        }
    }

    CachedHeartHp = Sim.dungeonHeartHP();
    CachedHeartMaxHp = FMath::Max(1, Sim.maxDungeonHeartHP());
    bCachedRaidActive = Sim.isWaveActive() || !Sim.activeRaiders().empty();
    const float Ratio = FMath::Clamp(static_cast<float>(CachedHeartHp) / static_cast<float>(CachedHeartMaxHp), 0.0f, 1.0f);

    if (HeartHpText.IsValid())
    {
        HeartHpText->SetText(FText::FromString(FString::Printf(
            TEXT("%s / %s"),
            *FDevilUnitCatalog::FormatIntWithCommas(CachedHeartHp),
            *FDevilUnitCatalog::FormatIntWithCommas(CachedHeartMaxHp))));
    }

    if (Resources && Resources->BloodVialMID)
    {
        Resources->BloodVialMID->SetScalarParameterValue(TEXT("HealthRatio"), Ratio);
        Resources->BloodVialMID->SetScalarParameterValue(TEXT("HeartFlowPhase"), HeartFlowPhase);
        Resources->BloodVialMID->SetScalarParameterValue(TEXT("LubDubPulse"), LubDubPulse);
    }

    if (TilesToggleGlyphText.IsValid())
    {
        TilesToggleGlyphText->SetText(FText::FromString(SimSub->IsSidebarCollapsed() ? TEXT("v") : TEXT("^")));
    }

    if (MenuLabelText.IsValid())
    {
        MenuLabelText->SetColorAndOpacity(SimSub->IsMenuBarOpen() ? DevilUI::ColGold : DevilUI::ColParchment);
    }
    if (Resources && Resources->MenuPlaqueMID)
    {
        const float State = SimSub->IsMenuBarOpen() ? 2.0f : (MenuButton->IsHovered() ? 1.0f : 0.0f);
        Resources->MenuPlaqueMID->SetScalarParameterValue(TEXT("State"), State);
    }
    if (Resources && Resources->TilesPlaqueMID)
    {
        const float State = SidebarToggleButton->IsHovered() ? 2.0f : 1.65f;
        Resources->TilesPlaqueMID->SetScalarParameterValue(TEXT("State"), State);
    }

    const bool bBloodOn = SimSub->IsBloodDripsEnabled();
    if (Resources && Resources->TopBarBloodDripMID)
    {
        Resources->TopBarBloodDripMID->SetScalarParameterValue(TEXT("BloodEnabled"), bBloodOn ? 1.0f : 0.0f);
    }
    if (BloodDripStrip.IsValid())
    {
        BloodDripStrip->SetVisibility(bBloodOn ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }
}
