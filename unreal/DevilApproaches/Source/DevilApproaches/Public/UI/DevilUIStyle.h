#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Text/STextBlock.h"

class UFont;
class UMaterialInstanceDynamic;
class UTexture2D;
class SWidget;

namespace DevilUI
{
    // Layout dimensions in virtual design units (1920x1080 = 1.0x)
    constexpr float kTopBarHeight = 88.0f;
    constexpr float kTopBarInset = 16.0f;
    constexpr float kTopBarBottom = kTopBarHeight + kTopBarInset;
    constexpr float kTopBarMaxContentWidth = 1662.0f;
    constexpr float kSidebarWidth = 438.0f;
    constexpr float kSidebarRevealDurationSec = 0.34f;
    constexpr float kMinimapSize = 152.0f;
    constexpr int32 kCrewColumns = 3;

    // Physical-scale typography floors (at 1280x720, 0.72x)
    constexpr float kFontResourceLabel = 14.0f;
    constexpr float kFontNumeral = 20.0f;
    constexpr float kFontSectionHeader = 15.0f;
    constexpr float kFontPlaqueTitle = 17.0f;
    constexpr float kFontTitleMain = 26.0f;
    constexpr float kFontSubtitle = 12.0f;

    // Canonical Dark Gothic Palette (ART_BIBLE.md + reference image)
    inline const FLinearColor ColObsidianDeep(0.014f, 0.015f, 0.022f, 0.96f);
    inline const FLinearColor ColObsidian(0.028f, 0.030f, 0.042f, 0.94f);
    inline const FLinearColor ColObsidianHover(0.085f, 0.062f, 0.048f, 0.96f);
    inline const FLinearColor ColObsidianActive(0.145f, 0.055f, 0.035f, 0.98f);
    inline const FLinearColor ColBronzeLine(0.32f, 0.21f, 0.08f, 1.0f);
    inline const FLinearColor ColBronzeBright(0.62f, 0.42f, 0.16f, 1.0f);
    inline const FLinearColor ColGold(0.95f, 0.78f, 0.30f, 1.0f);
    inline const FLinearColor ColParchment(0.92f, 0.85f, 0.74f, 1.0f);
    inline const FLinearColor ColText(0.94f, 0.92f, 0.88f, 1.0f);
    inline const FLinearColor ColMuted(0.66f, 0.63f, 0.59f, 1.0f);
    inline const FLinearColor ColCrimson(0.84f, 0.16f, 0.13f, 1.0f);
    inline const FLinearColor ColEmber(0.96f, 0.34f, 0.12f, 1.0f);
    inline const FLinearColor ColCyanCrew(0.42f, 0.92f, 0.98f, 1.0f);
    inline const FLinearColor ColAmberOre(0.95f, 0.58f, 0.14f, 1.0f);
    inline const FLinearColor ColMoss(0.36f, 0.82f, 0.34f, 1.0f);
    inline const FLinearColor ColArcane(0.40f, 0.68f, 0.98f, 1.0f);
    inline const FLinearColor ColDropShadow(0.0f, 0.0f, 0.0f, 0.72f);

    inline float ClampStrokePx(float NominalStrokePx)
    {
        return FMath::Max(1.0f, NominalStrokePx);
    }
}

struct FDevilTooltipData
{
    bool bActive = false;
    bool bFromTopBar = false;
    FVector2f AnchorAbsPos = FVector2f::ZeroVector;
    FVector2f AnchorAbsSize = FVector2f::ZeroVector;
    FString Title;
    FString CostLine;
    FString StatsLine;
    FString DescLine;
    FLinearColor Accent = DevilUI::ColGold;
};

struct FDevilUIResources
{
    UFont* SerifFont = nullptr;
    UFont* TabularFont = nullptr;

    // Shared / per-panel MaterialInstanceDynamics (GC-retained by ADevilApproachesHUD)
    UMaterialInstanceDynamic* TopBarFrameMID = nullptr;
    UMaterialInstanceDynamic* SidebarFrameMID = nullptr;
    UMaterialInstanceDynamic* ObjectivesFrameMID = nullptr;
    UMaterialInstanceDynamic* ModalFrameMID = nullptr;
    UMaterialInstanceDynamic* TooltipFrameMID = nullptr;
    UMaterialInstanceDynamic* GoldGlimmerMID = nullptr;
    UMaterialInstanceDynamic* BloodVialMID = nullptr;
    UMaterialInstanceDynamic* TopBarBloodDripMID = nullptr;
    UMaterialInstanceDynamic* SidebarBloodDripMID = nullptr;
    UMaterialInstanceDynamic* ModalBloodDripMID = nullptr;

    TArray<UMaterialInstanceDynamic*> BuildPlaqueMIDs;   // 6 plaques
    TArray<UMaterialInstanceDynamic*> SessionButtonMIDs; // 4 buttons
    UMaterialInstanceDynamic* MenuPlaqueMID = nullptr;
    UMaterialInstanceDynamic* TilesPlaqueMID = nullptr;
    TMap<int32, UMaterialInstanceDynamic*> MedallionPortraitMIDs; // Species index -> MID

    UTexture2D* MinimapTexture = nullptr;
    TMap<FName, UTexture2D*> Textures;

    // Slate brushes backed by GC-retained UObjects
    TSharedPtr<FSlateImageBrush> TopBarFrameBrush;
    TSharedPtr<FSlateImageBrush> SidebarFrameBrush;
    TSharedPtr<FSlateImageBrush> ObjectivesFrameBrush;
    TSharedPtr<FSlateImageBrush> ModalFrameBrush;
    TSharedPtr<FSlateImageBrush> TooltipFrameBrush;
    TSharedPtr<FSlateImageBrush> GoldGlimmerBrush;
    TSharedPtr<FSlateImageBrush> BloodVialBrush;
    TSharedPtr<FSlateImageBrush> TopBarBloodDripBrush;
    TSharedPtr<FSlateImageBrush> SidebarBloodDripBrush;
    TSharedPtr<FSlateImageBrush> ModalBloodDripBrush;
    TSharedPtr<FSlateImageBrush> MinimapBrush;

    TArray<TSharedPtr<FSlateImageBrush>> BuildPlaqueBrushes;
    TArray<TSharedPtr<FSlateImageBrush>> SessionButtonBrushes;
    TSharedPtr<FSlateImageBrush> MenuPlaqueBrush;
    TSharedPtr<FSlateImageBrush> TilesPlaqueBrush;
    TMap<int32, TSharedPtr<FSlateImageBrush>> MedallionPortraitBrushes;
    TMap<FName, TSharedPtr<FSlateImageBrush>> TextureBrushes;

    TSharedPtr<FSlateColorBrush> SolidObsidianBrush;
    TSharedPtr<FSlateColorBrush> SolidObsidianDeepBrush;
    TSharedPtr<FSlateColorBrush> SolidBronzeBrush;
    TSharedPtr<FSlateColorBrush> SolidCrimsonBrush;
    TSharedPtr<FSlateColorBrush> SolidTransparentBrush;
    TSharedPtr<FButtonStyle> InvisibleButtonStyle;

    FSlateFontInfo MakeSerifFont(float Size) const;
    FSlateFontInfo MakeTabularFont(float Size) const;
    const FSlateBrush* GetTextureBrush(FName Key) const;
    const FSlateBrush* GetObsidianFrameBrush(UMaterialInstanceDynamic* MID, const TSharedPtr<FSlateImageBrush>& BrushPtr) const;

    void InitializeBrushes();
};

namespace DevilUIHelpers
{
    TSharedRef<SWidget> MakeScaledEllipsisText(
        TAttribute<FText> TextAttr,
        const FSlateFontInfo& FontInfo,
        TAttribute<FSlateColor> ColorAttr,
        ETextJustify::Type Justification = ETextJustify::Left,
        TArray<TWeakPtr<STextBlock>>* OutTrackedLabels = nullptr);

    TSharedRef<SWidget> MakeDiamondOrnament(const FLinearColor& Color, float Size = 8.0f);

    TSharedRef<SWidget> MakeDoubleBorderFrame(
        const FDevilUIResources& Res,
        const FSlateBrush* FrameBrush,
        const TSharedRef<SWidget>& Content,
        const FMargin& Padding = FMargin(10.0f));
}
