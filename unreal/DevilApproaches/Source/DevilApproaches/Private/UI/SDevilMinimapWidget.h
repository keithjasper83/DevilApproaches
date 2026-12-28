#pragma once

#include "UI/DevilUIStyle.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_OneParam(FOnDevilMinimapPan, const FVector&);

class SDevilMinimapWidget : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilMinimapWidget)
        : _Resources(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_EVENT(FOnDevilMinimapPan, OnMinimapPan)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs)
    {
        Resources = InArgs._Resources;
        OnMinimapPan = InArgs._OnMinimapPan;

        const FSlateBrush* MapBrush = (Resources && Resources->MinimapBrush.IsValid())
            ? Resources->MinimapBrush.Get()
            : FCoreStyle::Get().GetBrush("WhiteBrush");

        ChildSlot
        [
            SNew(SBox)
            .WidthOverride(DevilUI::kMinimapSize)
            .HeightOverride(DevilUI::kMinimapSize)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(DevilUI::ColBronzeLine)
                .Padding(DevilUI::ClampStrokePx(1.0f))
                [
                    SNew(SBorder)
                    .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(DevilUI::ColObsidianDeep)
                    .Padding(2.0f)
                    [
                        SAssignNew(MapImage, SImage)
                        .Image(MapBrush)
                    ]
                ]
            ]
        ];
    }

    void SetWorldGrid(int32 InW, int32 InH, float InTileCm)
    {
        GridW = FMath::Max(1, InW);
        GridH = FMath::Max(1, InH);
        TileCm = FMath::Max(10.0f, InTileCm);
    }

    void SetInteractive(bool bInInteractive)
    {
        bInteractive = bInInteractive;
        SetVisibility(bInInteractive ? EVisibility::Visible : EVisibility::HitTestInvisible);
    }

    virtual int32 OnPaint(
        const FPaintArgs& Args,
        const FGeometry& AllottedGeometry,
        const FSlateRect& MyCullingRect,
        FSlateWindowElementList& OutDrawElements,
        int32 LayerId,
        const FWidgetStyle& InWidgetStyle,
        bool bParentEnabled) const override
    {
        int32 OutLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

        // Subtle grid lines matching reference Deep map
        const FVector2f Size = AllottedGeometry.GetLocalSize();
        const float Pad = 3.0f;
        const float InnerW = FMath::Max(4.0f, Size.X - Pad * 2.0f);
        const float InnerH = FMath::Max(4.0f, Size.Y - Pad * 2.0f);
        const FLinearColor GridLineCol(0.55f, 0.45f, 0.30f, 0.14f);
        const float Stroke = DevilUI::ClampStrokePx(1.0f);

        constexpr int32 SubDivs = 8;
        for (int32 i = 1; i < SubDivs; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(SubDivs);
            const float X = Pad + InnerW * T;
            const float Y = Pad + InnerH * T;

            TArray<FVector2D> VLine{ FVector2D(X, Pad), FVector2D(X, Pad + InnerH) };
            FSlateDrawElement::MakeLines(OutDrawElements, OutLayer + 1, AllottedGeometry.ToPaintGeometry(), VLine, ESlateDrawEffect::None, GridLineCol, true, Stroke);

            TArray<FVector2D> HLine{ FVector2D(Pad, Y), FVector2D(Pad + InnerW, Y) };
            FSlateDrawElement::MakeLines(OutDrawElements, OutLayer + 1, AllottedGeometry.ToPaintGeometry(), HLine, ESlateDrawEffect::None, GridLineCol, true, Stroke);
        }

        return OutLayer + 1;
    }

    virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
    {
        if (bInteractive && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            bDragging = true;
            EmitPanFromPointer(MyGeometry, MouseEvent);
            return FReply::Handled().CaptureMouse(SharedThis(this));
        }
        return FReply::Unhandled();
    }

    virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
    {
        if (bInteractive && bDragging && HasMouseCapture())
        {
            EmitPanFromPointer(MyGeometry, MouseEvent);
            return FReply::Handled();
        }
        return FReply::Unhandled();
    }

    virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
    {
        if (bDragging && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            bDragging = false;
            return FReply::Handled().ReleaseMouseCapture();
        }
        return FReply::Unhandled();
    }

private:
    void EmitPanFromPointer(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const
    {
        if (!OnMinimapPan.IsBound()) return;
        const FVector2f Local = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
        const FVector2f Size = MyGeometry.GetLocalSize();
        const float Pad = 3.0f;
        const float NormX = FMath::Clamp((Local.X - Pad) / FMath::Max(1.0f, Size.X - Pad * 2.0f), 0.0f, 1.0f);
        // Minimap Y is inverted (north/high Y at top)
        const float NormY = 1.0f - FMath::Clamp((Local.Y - Pad) / FMath::Max(1.0f, Size.Y - Pad * 2.0f), 0.0f, 1.0f);
        const FVector WorldPos(
            NormX * static_cast<float>(GridW) * TileCm,
            NormY * static_cast<float>(GridH) * TileCm,
            0.0f);
        OnMinimapPan.Execute(WorldPos);
    }

    const FDevilUIResources* Resources = nullptr;
    FOnDevilMinimapPan OnMinimapPan;
    TSharedPtr<SImage> MapImage;
    int32 GridW = 64;
    int32 GridH = 64;
    float TileCm = 200.0f;
    bool bInteractive = true;
    bool bDragging = false;
};
