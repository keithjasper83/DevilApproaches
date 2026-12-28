#pragma once

#include "CoreMinimal.h"
#include "UI/DevilUIStyle.h"
#include "UI/DevilUnitCatalog.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_OneParam(FOnDevilMedallionSpeciesAction, devil::core::SpeciesId);
DECLARE_DELEGATE_TwoParams(FOnDevilMedallionHover, const FDevilTooltipData&, bool /*bHovered*/);

class SDevilUnitMedallion : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilUnitMedallion)
        : _Resources(nullptr)
        , _Species(devil::core::SpeciesId::Delver)
        , _MedallionSize(86.0f)
        , _bShowCostPillOnHover(true)
        , _bUseReferenceArt(false)
        , _TrackedLabels(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_ARGUMENT(devil::core::SpeciesId, Species)
        SLATE_ARGUMENT(float, MedallionSize)
        SLATE_ARGUMENT(bool, bShowCostPillOnHover)
        SLATE_ARGUMENT(bool, bUseReferenceArt)
        SLATE_ARGUMENT(TArray<TWeakPtr<STextBlock>>*, TrackedLabels)
        SLATE_EVENT(FOnDevilMedallionSpeciesAction, OnLeftClickHire)
        SLATE_EVENT(FOnDevilMedallionSpeciesAction, OnRightClickGlossary)
        SLATE_EVENT(FOnDevilMedallionHover, OnHoverChanged)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void SetSpecies(devil::core::SpeciesId InSpecies);
    void UpdateAnimation(float SimTimeSeconds, bool bPaused, bool bInteractive);

    devil::core::SpeciesId GetSpecies() const { return Species; }
    TSharedPtr<SWidget> GetInteractiveWidget() const { return ClickButton; }

    virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
    virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
    virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
    FReply HandleLeftClicked();
    void RefreshBrushesForSpecies();
    FDevilTooltipData BuildTooltip(const FGeometry& MyGeometry) const;

    const FDevilUIResources* Resources = nullptr;
    devil::core::SpeciesId Species = devil::core::SpeciesId::Delver;
    float MedallionSize = 86.0f;
    bool bShowCostPillOnHover = true;
    bool bUseReferenceArt = false;
    bool bIsHovered = false;
    bool bInteractiveState = true;
    float AnimPhaseOffset = 0.0f;
    float InnerArtScale = 1.0f;
    bool bAnimateInnerScale = true;

    FOnDevilMedallionSpeciesAction OnLeftClickHire;
    FOnDevilMedallionSpeciesAction OnRightClickGlossary;
    FOnDevilMedallionHover OnHoverChanged;

    TSharedPtr<SButton> ClickButton;
    TSharedPtr<SWidget> InnerLayerWidget;
    TSharedPtr<SImage> InnerImage;
    TSharedPtr<SImage> RingImage;
    TSharedPtr<SImage> BreakoutImage;
    TSharedPtr<SWidget> HotkeyBadgeBox;
    TSharedPtr<STextBlock> HotkeyText;
    TSharedPtr<STextBlock> ShortLabelText;
    TSharedPtr<SWidget> CostPillBox;
    TSharedPtr<STextBlock> CostPillText;

    FSlateImageBrush RingBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
    FSlateImageBrush BreakoutBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
    TStrongObjectPtr<UMaterialInstanceDynamic> BreakoutMotion;
    FSlateImageBrush FallbackInnerBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
};
