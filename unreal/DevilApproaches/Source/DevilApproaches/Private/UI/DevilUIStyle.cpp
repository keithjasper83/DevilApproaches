#include "UI/DevilUIStyle.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

FSlateFontInfo FDevilUIResources::MakeSerifFont(float Size) const
{
    if (SerifFont)
    {
        FSlateFontInfo Info(SerifFont, FMath::RoundToInt(Size));
        Info.OutlineSettings.OutlineSize = 1;
        Info.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.72f);
        return Info;
    }
    FSlateFontInfo Fallback = FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt(Size));
    Fallback.OutlineSettings.OutlineSize = 1;
    Fallback.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.72f);
    return Fallback;
}

FSlateFontInfo FDevilUIResources::MakeTabularFont(float Size) const
{
    if (TabularFont)
    {
        FSlateFontInfo Info(TabularFont, FMath::RoundToInt(Size));
        Info.OutlineSettings.OutlineSize = 1;
        Info.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.72f);
        return Info;
    }
    FSlateFontInfo Fallback = FCoreStyle::GetDefaultFontStyle("Regular", FMath::RoundToInt(Size));
    Fallback.OutlineSettings.OutlineSize = 1;
    Fallback.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.72f);
    return Fallback;
}

const FSlateBrush* FDevilUIResources::GetTextureBrush(FName Key) const
{
    if (const TSharedPtr<FSlateImageBrush>* Found = TextureBrushes.Find(Key))
    {
        return Found->Get();
    }
    return nullptr;
}

const FSlateBrush* FDevilUIResources::GetObsidianFrameBrush(UMaterialInstanceDynamic* MID, const TSharedPtr<FSlateImageBrush>& BrushPtr) const
{
    if (BrushPtr.IsValid())
    {
        return BrushPtr.Get();
    }
    return SolidObsidianBrush.Get();
}

void FDevilUIResources::InitializeBrushes()
{
    SolidObsidianBrush = MakeShared<FSlateColorBrush>(DevilUI::ColObsidian);
    SolidObsidianDeepBrush = MakeShared<FSlateColorBrush>(DevilUI::ColObsidianDeep);
    SolidBronzeBrush = MakeShared<FSlateColorBrush>(DevilUI::ColBronzeLine);
    SolidCrimsonBrush = MakeShared<FSlateColorBrush>(DevilUI::ColCrimson);
    SolidTransparentBrush = MakeShared<FSlateColorBrush>(FLinearColor::Transparent);

    InvisibleButtonStyle = MakeShared<FButtonStyle>();
    InvisibleButtonStyle->SetNormal(*SolidTransparentBrush);
    InvisibleButtonStyle->SetHovered(*SolidTransparentBrush);
    InvisibleButtonStyle->SetPressed(*SolidTransparentBrush);
    InvisibleButtonStyle->SetDisabled(*SolidTransparentBrush);
    InvisibleButtonStyle->SetNormalPadding(FMargin(0.0f));
    InvisibleButtonStyle->SetPressedPadding(FMargin(0.0f));

    auto MakeMatBrush = [](UMaterialInstanceDynamic* MID, const FVector2D& Size) -> TSharedPtr<FSlateImageBrush>
    {
        if (!MID) return nullptr;
        return MakeShared<FSlateImageBrush>(static_cast<UObject*>(MID), Size);
    };

    TopBarFrameBrush = MakeMatBrush(TopBarFrameMID, FVector2D(1920.0, 68.0));
    SidebarFrameBrush = MakeMatBrush(SidebarFrameMID, FVector2D(392.0, 780.0));
    ObjectivesFrameBrush = MakeMatBrush(ObjectivesFrameMID, FVector2D(300.0, 170.0));
    ModalFrameBrush = MakeMatBrush(ModalFrameMID, FVector2D(800.0, 560.0));
    TooltipFrameBrush = MakeMatBrush(TooltipFrameMID, FVector2D(320.0, 150.0));
    GoldGlimmerBrush = MakeMatBrush(GoldGlimmerMID, FVector2D(36.0, 36.0));
    BloodVialBrush = MakeMatBrush(BloodVialMID, FVector2D(240.0, 18.0));
    TopBarBloodDripBrush = MakeMatBrush(TopBarBloodDripMID, FVector2D(420.0, 34.0));
    SidebarBloodDripBrush = MakeMatBrush(SidebarBloodDripMID, FVector2D(360.0, 32.0));
    ModalBloodDripBrush = MakeMatBrush(ModalBloodDripMID, FVector2D(420.0, 26.0));
    MenuPlaqueBrush = MakeMatBrush(MenuPlaqueMID, FVector2D(122.0, 56.0));
    TilesPlaqueBrush = MakeMatBrush(TilesPlaqueMID, FVector2D(210.0, 58.0));

    if (MinimapTexture)
    {
        MinimapBrush = MakeShared<FSlateImageBrush>(
            static_cast<UObject*>(MinimapTexture),
            FVector2D(DevilUI::kMinimapSize, DevilUI::kMinimapSize));
    }

    BuildPlaqueBrushes.Reset();
    for (UMaterialInstanceDynamic* MID : BuildPlaqueMIDs)
    {
        BuildPlaqueBrushes.Add(MakeMatBrush(MID, FVector2D(168.0, 54.0)));
    }

    SessionButtonBrushes.Reset();
    for (UMaterialInstanceDynamic* MID : SessionButtonMIDs)
    {
        SessionButtonBrushes.Add(MakeMatBrush(MID, FVector2D(84.0, 44.0)));
    }

    MedallionPortraitBrushes.Reset();
    for (const auto& Pair : MedallionPortraitMIDs)
    {
        if (Pair.Value)
        {
            MedallionPortraitBrushes.Add(Pair.Key, MakeMatBrush(Pair.Value, FVector2D(104.0, 104.0)));
        }
    }

    TextureBrushes.Reset();
    for (const auto& Pair : Textures)
    {
        if (Pair.Value)
        {
            TextureBrushes.Add(
                Pair.Key,
                MakeShared<FSlateImageBrush>(
                    static_cast<UObject*>(Pair.Value),
                    FVector2D(Pair.Value->GetSizeX(), Pair.Value->GetSizeY())));
        }
    }

    if (const auto* Brush = TextureBrushes.Find(TEXT("HUD_Reference_Rail")))
    {
        TopBarFrameBrush = *Brush;
    }
    if (const auto* Brush = TextureBrushes.Find(TEXT("HUD_Reference_Drawer")))
    {
        SidebarFrameBrush = *Brush;
    }
    if (const auto* Brush = TextureBrushes.Find(TEXT("HUD_Reference_Objectives")))
    {
        ObjectivesFrameBrush = *Brush;
    }
}

namespace DevilUIHelpers
{
    TSharedRef<SWidget> MakeScaledEllipsisText(
        TAttribute<FText> TextAttr,
        const FSlateFontInfo& FontInfo,
        TAttribute<FSlateColor> ColorAttr,
        ETextJustify::Type Justification,
        TArray<TWeakPtr<STextBlock>>* OutTrackedLabels)
    {
        TSharedRef<STextBlock> TextWidget = SNew(STextBlock)
            .Text(TextAttr)
            .Font(FontInfo)
            .ColorAndOpacity(ColorAttr)
            .Justification(Justification)
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
            .ShadowOffset(FVector2D(1.0, 1.0))
            .ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));

        if (OutTrackedLabels)
        {
            OutTrackedLabels->Add(TextWidget);
        }

        EHorizontalAlignment HAlign = HAlign_Left;
        if (Justification == ETextJustify::Center) HAlign = HAlign_Center;
        else if (Justification == ETextJustify::Right) HAlign = HAlign_Right;

        return SNew(SScaleBox)
            .Stretch(EStretch::ScaleToFit)
            .StretchDirection(EStretchDirection::DownOnly)
            .HAlign(HAlign)
            .VAlign(VAlign_Center)
            [
                TextWidget
            ];
    }

    TSharedRef<SWidget> MakeDiamondOrnament(const FLinearColor& Color, float Size)
    {
        const float Half = Size * 0.7071f;
        return SNew(SBox)
            .WidthOverride(Size)
            .HeightOverride(Size)
            .HAlign(HAlign_Center)
            .VAlign(VAlign_Center)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(Color)
                .Padding(0.0f)
                .RenderTransformPivot(FVector2D(0.5, 0.5))
                .RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(45.0f))))
                [
                    SNew(SBox)
                    .WidthOverride(Half)
                    .HeightOverride(Half)
                ]
            ];
    }

    TSharedRef<SWidget> MakeDoubleBorderFrame(
        const FDevilUIResources& Res,
        const FSlateBrush* FrameBrush,
        const TSharedRef<SWidget>& Content,
        const FMargin& Padding)
    {
        const FSlateBrush* EffectiveBrush = FrameBrush ? FrameBrush : Res.SolidObsidianDeepBrush.Get();
        const float Hairline = DevilUI::ClampStrokePx(1.0f);

        return SNew(SOverlay)
            + SOverlay::Slot()
            .Padding(FMargin(0.0f, 3.0f, 0.0f, -3.0f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColDropShadow)
            ]
            + SOverlay::Slot()
            [
                SNew(SBorder)
                .BorderImage(Res.SolidBronzeBrush.Get())
                .Padding(Hairline)
                [
                    SNew(SBorder)
                    .BorderImage(Res.SolidObsidianDeepBrush.Get())
                    .Padding(2.0f)
                    [
                        SNew(SBorder)
                        .BorderImage(Res.SolidBronzeBrush.Get())
                        .BorderBackgroundColor(DevilUI::ColBronzeBright)
                        .Padding(Hairline)
                        [
                            SNew(SBorder)
                            .BorderImage(EffectiveBrush)
                            .Padding(Padding)
                            [
                                Content
                            ]
                        ]
                    ]
                ]
            ];
    }
}
