#include "UI/SDevilUnitMedallion.h"
#include "Core/RosterUtils.hpp"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SDevilUnitMedallion::Construct(const FArguments& InArgs)
{
    Resources = InArgs._Resources;
    Species = InArgs._Species;
    MedallionSize = InArgs._MedallionSize;
    bShowCostPillOnHover = InArgs._bShowCostPillOnHover;
    bUseReferenceArt = InArgs._bUseReferenceArt;
    OnLeftClickHire = InArgs._OnLeftClickHire;
    OnRightClickGlossary = InArgs._OnRightClickGlossary;
    OnHoverChanged = InArgs._OnHoverChanged;
    AnimPhaseOffset = static_cast<float>(static_cast<uint8>(Species)) * 0.43f;

    // 136% size gives ±18% overhang on all four sides for breakout VFX
    const float BreakoutSize = MedallionSize * 1.36f;
    const FButtonStyle* BtnStyle = (Resources && Resources->InvisibleButtonStyle.IsValid())
        ? Resources->InvisibleButtonStyle.Get()
        : &FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");

    const FSlateFontInfo BadgeFont = Resources ? Resources->MakeTabularFont(12.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 12);
    const FSlateFontInfo NameFont = FCoreStyle::GetDefaultFontStyle("Medium", 15);
    const FSlateFontInfo CostFont = Resources ? Resources->MakeTabularFont(12.0f) : FCoreStyle::GetDefaultFontStyle("Bold", 12);

    TSharedRef<STextBlock> ShortTextRef = SNew(STextBlock)
        .Font(NameFont)
        .ColorAndOpacity(DevilUI::ColParchment)
        .Justification(ETextJustify::Center)
        .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
        .ShadowOffset(FVector2D(1.0, 1.0))
        .ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.90f));
    ShortLabelText = ShortTextRef;
    if (InArgs._TrackedLabels)
    {
        InArgs._TrackedLabels->Add(ShortTextRef);
    }

    TSharedRef<SWidget> ScaledShortLabel = SNew(SScaleBox)
        .Stretch(EStretch::ScaleToFit)
        .StretchDirection(EStretchDirection::DownOnly)
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            ShortTextRef
        ];

    ChildSlot
    [
        SAssignNew(ClickButton, SButton)
        .ButtonStyle(BtnStyle)
        .IsFocusable(false)
        .ContentPadding(FMargin(0.0f))
        .OnClicked(this, &SDevilUnitMedallion::HandleLeftClicked)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot()
            .AutoHeight()
            .HAlign(HAlign_Center)
            [
                SNew(SBox)
                .WidthOverride(MedallionSize)
                .HeightOverride(MedallionSize)
                .Clipping(EWidgetClipping::Inherit)
                [
                    SNew(SOverlay)

                    // Layer 0: Inner aperture (ClipToBounds = true, circular mask in M_UI_MedallionPortrait)
                    + SOverlay::Slot()
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    [
                        SAssignNew(InnerLayerWidget, SBox)
                        .WidthOverride(MedallionSize)
                        .HeightOverride(MedallionSize)
                        .Clipping(EWidgetClipping::ClipToBounds)
                        .RenderTransformPivot(FVector2D(0.5, 0.5))
                        [
                            SAssignNew(InnerImage, SImage)
                        ]
                    ]

                    // Layer 1: Stationary barbed-wire / bronze ring
                    + SOverlay::Slot()
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    [
                        SNew(SBox)
                        .WidthOverride(MedallionSize)
                        .HeightOverride(MedallionSize)
                        [
                            SAssignNew(RingImage, SImage).RenderTransformPivot(FVector2D(0.5, 0.5))
                        ]
                    ]

                    // Layer 2: External breakout VFX disabled (collapsed for static uniform medallions)
                    + SOverlay::Slot()
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Center)
                    .Padding(FMargin(-(BreakoutSize - MedallionSize) * 0.5f))
                    [
                        SNew(SBox)
                        .WidthOverride(BreakoutSize)
                        .HeightOverride(BreakoutSize)
                        .Visibility(EVisibility::Collapsed)
                        .Clipping(EWidgetClipping::Inherit)
                        [
                            SAssignNew(BreakoutImage, SImage)
                            .Visibility(EVisibility::Collapsed)
                        ]
                    ]

                    // Layer 3A: Top-right hotkey badge ([R] / [T])
                    + SOverlay::Slot()
                    .HAlign(HAlign_Right)
                    .VAlign(VAlign_Top)
                    .Padding(FMargin(0.0f, 2.0f, 2.0f, 0.0f))
                    [
                        SAssignNew(HotkeyBadgeBox, SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                        .Padding(FMargin(4.0f, 1.0f))
                        [
                            SAssignNew(HotkeyText, STextBlock)
                            .Font(BadgeFont)
                            .ColorAndOpacity(DevilUI::ColGold)
                            .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                        ]
                    ]

                    // Layer 3B: Hover Gold Cost pill
                    + SOverlay::Slot()
                    .HAlign(HAlign_Center)
                    .VAlign(VAlign_Bottom)
                    .Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
                    [
                        SAssignNew(CostPillBox, SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.90f))
                        .Padding(FMargin(5.0f, 1.0f))
                        .Visibility(EVisibility::Collapsed)
                        [
                            SAssignNew(CostPillText, STextBlock)
                            .Font(CostFont)
                            .ColorAndOpacity(DevilUI::ColGold)
                            .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                        ]
                    ]
                ]
            ]

            // Layer 3C: Bottom Gothic serif short label
            + SVerticalBox::Slot()
            .AutoHeight()
            .HAlign(HAlign_Center)
            .Padding(FMargin(2.0f, 2.0f, 2.0f, 0.0f))
            [
                SNew(SBox)
                .WidthOverride(MedallionSize + 8.0f)
                .HeightOverride(26.0f)
                [
                    SNew(SBorder)
                    .BorderImage(Resources && bUseReferenceArt ? Resources->GetTextureBrush(TEXT("HUD_Reference_Nameplate")) : nullptr)
                    .Padding(FMargin(6.0f, 0.0f))
                    [
                        ScaledShortLabel
                    ]
                ]
            ]
        ]
    ];

    SetSpecies(Species);
}

void SDevilUnitMedallion::SetSpecies(devil::core::SpeciesId InSpecies)
{
    Species = InSpecies;
    AnimPhaseOffset = static_cast<float>(static_cast<uint8>(Species)) * 0.43f;
    RefreshBrushesForSpecies();
}

void SDevilUnitMedallion::RefreshBrushesForSpecies()
{
    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Species);
    if (!Entry) return;

    if (ShortLabelText.IsValid())
    {
        ShortLabelText->SetText(Species == devil::core::SpeciesId::IroncladBrute
            ? FText::FromString(TEXT("Ironclad")) : FText::FromString(Entry->ShortLabel));
        ShortLabelText->SetColorAndOpacity(bIsHovered ? DevilUI::ColGold : DevilUI::ColParchment);
    }

    if (HotkeyBadgeBox.IsValid() && HotkeyText.IsValid())
    {
        if (Entry->HotkeyBadge.IsEmpty())
        {
            HotkeyBadgeBox->SetVisibility(EVisibility::Collapsed);
        }
        else
        {
            HotkeyBadgeBox->SetVisibility(EVisibility::HitTestInvisible);
            HotkeyText->SetText(FText::FromString(Entry->HotkeyBadge));
        }
    }

    if (CostPillText.IsValid())
    {
        CostPillText->SetText(FText::FromString(FString::Printf(TEXT("%lldG"), Entry->HireCostGold)));
    }

    if (!Resources) return;

    const int32 SpIdx = static_cast<int32>(Species);
    const FSlateBrush* ReferenceBrush = nullptr;
    if (bUseReferenceArt)
    {
        using devil::core::SpeciesId;
        switch (Species)
        {
        case SpeciesId::Delver: ReferenceBrush = Resources->GetTextureBrush(TEXT("HUD_Reference_Delver")); break;
        case SpeciesId::IroncladBrute: ReferenceBrush = Resources->GetTextureBrush(TEXT("HUD_Reference_Ironclad")); break;
        case SpeciesId::CinderArbalest: ReferenceBrush = Resources->GetTextureBrush(TEXT("HUD_Reference_Arbalest")); break;
        default: break;
        }
    }
    if (ReferenceBrush)
    {
        InnerImage->SetImage(ReferenceBrush);
    }
    else if (const TSharedPtr<FSlateImageBrush>* FoundMIDBrush = Resources->MedallionPortraitBrushes.Find(SpIdx))
    {
        if (InnerImage.IsValid() && FoundMIDBrush->IsValid())
        {
            InnerImage->SetImage(FoundMIDBrush->Get());
        }
    }
    else if (UTexture2D* InnerTex = Resources->Textures.FindRef(Entry->InnerAsset))
    {
        FallbackInnerBrush = FSlateImageBrush(static_cast<UObject*>(InnerTex), FVector2D(MedallionSize, MedallionSize));
        if (InnerImage.IsValid())
        {
            InnerImage->SetImage(&FallbackInnerBrush);
        }
    }

    UTexture2D* RingTex = Resources->Textures.FindRef(Entry->RingAsset);
    if (RingTex)
    {
        RingBrush = FSlateImageBrush(static_cast<UObject*>(RingTex), FVector2D(MedallionSize, MedallionSize));
        if (RingImage.IsValid())
        {
            RingImage->SetImage(&RingBrush);
        }
    }
    RingImage->SetVisibility(!ReferenceBrush && RingTex ? EVisibility::HitTestInvisible : EVisibility::Hidden);
    // Measure the body of the rim and the portrait aperture independently of spikes and effects.
    constexpr float VisibleFrameFraction = 0.88f;
    constexpr float VisibleApertureFraction = 0.72f;
    constexpr float ReferenceFrameFraction = 88.0f / 90.0f;
    const float RingScale = VisibleFrameFraction / Entry->RingDiameterFraction;
    const float PortraitTarget = Entry->bInnerIncludesFrame ? VisibleFrameFraction : VisibleApertureFraction;
    InnerArtScale = ReferenceBrush
        ? VisibleFrameFraction / ReferenceFrameFraction
        : PortraitTarget / Entry->InnerDiameterFraction;
    bAnimateInnerScale = false;
    RingImage->SetRenderTransform(FSlateRenderTransform(FScale2D(RingScale, RingScale)));
    InnerLayerWidget->SetRenderTransform(FSlateRenderTransform(FScale2D(InnerArtScale, InnerArtScale)));

    if (BreakoutImage.IsValid())
    {
        BreakoutImage->SetVisibility(EVisibility::Collapsed);
        BreakoutImage->SetImage(nullptr);
    }
    BreakoutBrush.SetResourceObject(nullptr);
    BreakoutMotion.Reset();
}

void SDevilUnitMedallion::UpdateAnimation(float SimTimeSeconds, bool bPaused, bool bInteractive)
{
    bInteractiveState = bInteractive;
    if (ClickButton.IsValid())
    {
        ClickButton->SetVisibility(bInteractive ? EVisibility::Visible : EVisibility::HitTestInvisible);
    }

    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Species);
    if (!Entry) return;

    if (Resources)
    {
        if (UMaterialInstanceDynamic* MID = Resources->MedallionPortraitMIDs.FindRef(static_cast<int32>(Species)))
        {
            MID->SetScalarParameterValue(TEXT("HoverGlow"), bIsHovered ? 1.0f : 0.0f);
        }
    }

    if (CostPillBox.IsValid())
    {
        const bool bShowCost = bShowCostPillOnHover && bIsHovered && bInteractive;
        CostPillBox->SetVisibility(bShowCost ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }

    if (ShortLabelText.IsValid())
    {
        ShortLabelText->SetColorAndOpacity(bIsHovered ? DevilUI::ColGold : DevilUI::ColParchment);
    }

    // Crew portrait medallions remain 100% static and uniform (no inner scale pulse or breakout animation).
    (void)SimTimeSeconds;
    (void)bPaused;
}

void SDevilUnitMedallion::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
    SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
    bIsHovered = true;
    if (bInteractiveState && OnHoverChanged.IsBound())
    {
        OnHoverChanged.Execute(BuildTooltip(MyGeometry), true);
    }
}

void SDevilUnitMedallion::OnMouseLeave(const FPointerEvent& MouseEvent)
{
    SCompoundWidget::OnMouseLeave(MouseEvent);
    bIsHovered = false;
    if (OnHoverChanged.IsBound())
    {
        OnHoverChanged.Execute(FDevilTooltipData(), false);
    }
}

FReply SDevilUnitMedallion::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
    if (bInteractiveState && MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
    {
        if (OnRightClickGlossary.IsBound())
        {
            OnRightClickGlossary.Execute(Species);
            return FReply::Handled();
        }
    }
    return SCompoundWidget::OnMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SDevilUnitMedallion::HandleLeftClicked()
{
    if (bInteractiveState && OnLeftClickHire.IsBound())
    {
        OnLeftClickHire.Execute(Species);
    }
    return FReply::Handled();
}

FDevilTooltipData SDevilUnitMedallion::BuildTooltip(const FGeometry& MyGeometry) const
{
    FDevilTooltipData Tip;
    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Species);
    if (!Entry) return Tip;

    Tip.bActive = true;
    Tip.bFromTopBar = false;
    const FSlateRect Rect = MyGeometry.GetRenderBoundingRect();
    Tip.AnchorAbsPos = FVector2f(Rect.Left, Rect.Top);
    Tip.AnchorAbsSize = FVector2f(Rect.Right - Rect.Left, Rect.Bottom - Rect.Top);
    Tip.Title = Entry->HotkeyBadge.IsEmpty()
        ? FString::Printf(TEXT("Recruit %s"), *Entry->DisplayName)
        : FString::Printf(TEXT("Recruit %s  [%s]"), *Entry->DisplayName, *Entry->HotkeyBadge);
    Tip.CostLine = FString::Printf(TEXT("Cost: %s Gold  ·  Role: %s"),
        *FDevilUnitCatalog::FormatIntWithCommas(Entry->HireCostGold), *Entry->Role);
    Tip.StatsLine = FString::Printf(TEXT("Speed: %.0f cm/s  ·  %s"),
        Entry->MoveSpeedWorkingCm,
        Entry->bCombatDefender ? TEXT("Combat Defender") : TEXT("Dungeon Worker"));
    Tip.DescLine = TEXT("Left-click to hire 1 unit. Right-click to open Glossary [C].");
    Tip.Accent = Entry->AccentColor;
    return Tip;
}
