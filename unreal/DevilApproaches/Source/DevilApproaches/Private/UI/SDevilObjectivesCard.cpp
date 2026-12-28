#include "UI/SDevilObjectivesCard.h"
#include "DungeonSimSubsystem.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    void ParseGoalLabelAndCount(const FString& RawGoal, FString& OutLabel, FString& OutCount)
    {
        const FString Trimmed = RawGoal.TrimStartAndEnd();
        OutLabel = Trimmed;
        OutCount.Reset();

        // Split trailing token if it looks like "X/Y"
        int32 SpaceIdx = INDEX_NONE;
        if (Trimmed.FindLastChar(TEXT(' '), SpaceIdx) && SpaceIdx > 0)
        {
            const FString Tail = Trimmed.Mid(SpaceIdx + 1).TrimStartAndEnd();
            if (Tail.Contains(TEXT("/")))
            {
                OutLabel = Trimmed.Left(SpaceIdx).TrimStartAndEnd();
                OutCount = Tail;
            }
        }

        if (OutLabel.Equals(TEXT("Dig/Claim"), ESearchCase::IgnoreCase))
        {
            OutLabel = TEXT("Dig and claim");
        }
        else if (OutLabel.Equals(TEXT("Rooms"), ESearchCase::IgnoreCase))
        {
            OutLabel = TEXT("Build rooms");
        }
        else if (OutLabel.Equals(TEXT("Hire"), ESearchCase::IgnoreCase))
        {
            OutLabel = TEXT("Recruit crew");
        }
        else if (OutLabel.Equals(TEXT("Waves"), ESearchCase::IgnoreCase))
        {
            OutLabel = TEXT("Survive waves");
        }
    }
}

void SDevilObjectivesCard::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    TArray<TWeakPtr<STextBlock>>* TrackedLabels = InArgs._TrackedLabels;

    const FSlateFontInfo HeaderFont = Resources ? Resources->MakeSerifFont(23.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 23);
    const FSlateFontInfo RowFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);
    const FSlateFontInfo CountFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);

    const FSlateBrush* FrameBrush = Resources
        ? Resources->GetObsidianFrameBrush(Resources->ObjectivesFrameMID, Resources->ObjectivesFrameBrush)
        : nullptr;

    TSharedRef<SVerticalBox> GoalsBox = SNew(SVerticalBox);
    TSharedRef<STextBlock> HeaderRef = SNew(STextBlock)
        .Text(FText::FromString(TEXT("Objectives")))
        .Font(HeaderFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    HeaderTitleText = HeaderRef;
    if (TrackedLabels) TrackedLabels->Add(HeaderRef);

    GoalsBox->AddSlot()
        .AutoHeight()
        .Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
        [
            SNew(SScaleBox)
            .Stretch(EStretch::ScaleToFit)
            .StretchDirection(EStretchDirection::DownOnly)
            .HAlign(HAlign_Left)
            [
                HeaderRef
            ]
        ];

    GoalsBox->AddSlot()
        .AutoHeight()
        .Padding(FMargin(0.0f, 0.0f, 0.0f, 7.0f))
        [
            SNew(SBox)
            .HeightOverride(DevilUI::ClampStrokePx(1.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColBronzeLine)
            ]
        ];

    Rows.Reset();
    for (int32 i = 0; i < 5; ++i)
    {
        FObjectiveRowWidget RowW;
        TSharedRef<STextBlock> LblRef = SNew(STextBlock)
            .Font(RowFont)
            .ColorAndOpacity(DevilUI::ColText)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
        TSharedRef<STextBlock> CntRef = SNew(STextBlock)
            .Font(CountFont)
            .ColorAndOpacity(DevilUI::ColParchment)
            .Justification(ETextJustify::Right)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
        RowW.LabelText = LblRef;
        RowW.CountText = CntRef;
        if (TrackedLabels)
        {
            TrackedLabels->Add(LblRef);
            TrackedLabels->Add(CntRef);
        }

        TSharedRef<SWidget> DiamondW = DevilUIHelpers::MakeDiamondOrnament(DevilUI::ColEmber, 6.0f);
        RowW.Diamond = DiamondW;

        TSharedRef<SHorizontalBox> RowBox = SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(0.0f, 0.0f, 9.0f, 0.0f))
            [
                DiamondW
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
                    LblRef
                ]
            ]
            + SHorizontalBox::Slot()
            .AutoWidth()
            .VAlign(VAlign_Center)
            .Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
            [
                CntRef
            ];

        RowW.RowBox = RowBox;
        Rows.Add(MoveTemp(RowW));

        GoalsBox->AddSlot()
            .AutoHeight()
            .Padding(FMargin(0.0f, 2.0f))
            [
                RowBox
            ];
    }

    TSharedRef<STextBlock> HoverTextRef = SNew(STextBlock)
        .Font(RowFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis);
    HoverPillText = HoverTextRef;
    if (TrackedLabels) TrackedLabels->Add(HoverTextRef);

    ChildSlot
    [
        SNew(SOverlay)
        .Visibility(EVisibility::HitTestInvisible)

        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(36.0f, 0.0f, 0.0f, 50.0f))
        [
            SAssignNew(ObjectivesCardBox, SBox)
            .WidthOverride(295.0f)
            .HeightOverride(188.0f)
            [
                SNew(SBorder)
                .BorderImage(FrameBrush)
                .Padding(FMargin(21.0f, 13.0f))
                [
                    GoalsBox
                ]
            ]
        ]

        // Keep the hover readout to the right of the card.
        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(348.0f, 0.0f, 0.0f, 50.0f))
        [
            SAssignNew(HoverPillBox, SBox)
            .MaxDesiredWidth(520.0f)
            .Visibility(EVisibility::Collapsed)
            [
                DevilUIHelpers::MakeDoubleBorderFrame(
                    *Resources,
                    Resources ? Resources->SolidObsidianDeepBrush.Get() : nullptr,
                    SNew(SScaleBox)
                    .Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left)
                    [
                        HoverTextRef
                    ],
                    FMargin(12.0f, 6.0f))
            ]
        ]
    ];
}

void SDevilObjectivesCard::UpdateFromState(const UDungeonSimSubsystem* SimSub, const FString& ObjectiveText)
{
    int32 RaiderCount = 0;
    bool bDebugOpen = false;
    bool bHasHover = false;
    FString HoverSummary;

    if (SimSub)
    {
        const auto& Sim = SimSub->GetSim();
        RaiderCount = static_cast<int32>(Sim.activeRaiders().size());
        bDebugOpen = SimSub->IsDebugPanelOpen();
        bHasHover = SimSub->HasHoveredTile();
        HoverSummary = SimSub->GetHoveredTileSummary();
    }

    const bool bRaidAlert = (RaiderCount > 0);
    if (HeaderTitleText.IsValid())
    {
        HeaderTitleText->SetText(FText::FromString(bRaidAlert ? TEXT("RAID ALERT") : TEXT("Objectives")));
        HeaderTitleText->SetColorAndOpacity(bRaidAlert ? DevilUI::ColCrimson : DevilUI::ColParchment);
    }

    TArray<FString> Goals;
    if (bRaidAlert)
    {
        Goals.Add(FString::Printf(TEXT("%d raider(s) active. Defend the Heart."), RaiderCount));
    }
    else
    {
        ObjectiveText.ParseIntoArray(Goals, TEXT("|"), true);
        if (Goals.Num() == 0)
        {
            Goals = { TEXT("Dig and claim 0/3"), TEXT("Build rooms 0/2"), TEXT("Recruit crew 0/1"), TEXT("Survive waves 0/3") };
        }
    }

    for (int32 i = 0; i < Rows.Num(); ++i)
    {
        FObjectiveRowWidget& RowW = Rows[i];
        if (i < Goals.Num())
        {
            FString LabelPart, CountPart;
            ParseGoalLabelAndCount(Goals[i], LabelPart, CountPart);
            if (RowW.RowBox.IsValid()) RowW.RowBox->SetVisibility(EVisibility::HitTestInvisible);
            if (RowW.LabelText.IsValid()) RowW.LabelText->SetText(FText::FromString(LabelPart));
            if (RowW.CountText.IsValid())
            {
                RowW.CountText->SetText(FText::FromString(CountPart));
                RowW.CountText->SetVisibility(CountPart.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
            }
        }
        else
        {
            if (RowW.RowBox.IsValid()) RowW.RowBox->SetVisibility(EVisibility::Collapsed);
        }
    }

    if (HoverPillBox.IsValid())
    {
        const bool bShowPill = !bDebugOpen && bHasHover && !HoverSummary.IsEmpty();
        HoverPillBox->SetVisibility(bShowPill ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        if (bShowPill && HoverPillText.IsValid())
        {
            HoverPillText->SetText(FText::FromString(HoverSummary));
        }
    }
}
