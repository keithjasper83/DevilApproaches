#pragma once

#include "CoreMinimal.h"
#include "Core/CoreTypes.hpp"
#include "UI/DevilUIStyle.h"
#include "Widgets/SCompoundWidget.h"

class UDungeonSimSubsystem;

DECLARE_DELEGATE(FOnDevilTopBarAction);
DECLARE_DELEGATE_TwoParams(FOnDevilTopBarHover, const FDevilTooltipData&, bool /*bHovered*/);

class SDevilTopBar : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilTopBar)
        : _Resources(nullptr)
        , _TrackedLabels(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_ARGUMENT(TArray<TWeakPtr<STextBlock>>*, TrackedLabels)
        SLATE_EVENT(FOnDevilTopBarAction, OnMenuClicked)
        SLATE_EVENT(FOnDevilTopBarAction, OnSidebarToggleClicked)
        SLATE_EVENT(FOnDevilTopBarHover, OnHoverChanged)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void UpdateFromSim(const UDungeonSimSubsystem* SimSub, float HeartFlowPhase, float LubDubPulse);

    TSharedPtr<SWidget> GetTopBarFrameWidget() const { return TopBarFrameWidget; }
    TSharedPtr<SWidget> GetHeaderToggleWidget() const { return SidebarToggleButton; }

private:
    struct FResourceSlotWidgets
    {
        devil::core::ResourceType Type = devil::core::ResourceType::Gold;
        FString Label;
        FString RoleDesc;
        TSharedPtr<STextBlock> LabelText;
        TSharedPtr<STextBlock> ValueText;
        TSharedPtr<SWidget> SlotRoot;
    };

    TSharedRef<SWidget> BuildResourceSlot(
        devil::core::ResourceType Type,
        const FString& Label,
        FName IconKey,
        const FString& RoleDesc,
        bool bUseGoldGlimmer,
        TArray<TWeakPtr<STextBlock>>* TrackedLabels);

    const FDevilUIResources* Resources = nullptr;
    FOnDevilTopBarAction OnMenuClicked;
    FOnDevilTopBarAction OnSidebarToggleClicked;
    FOnDevilTopBarHover OnHoverChanged;

    TSharedPtr<SWidget> TopBarFrameWidget;
    TSharedPtr<SButton> MenuButton;
    TSharedPtr<SButton> SidebarToggleButton;
    TSharedPtr<STextBlock> HeartHpText;
    TSharedPtr<STextBlock> HeartQueueText;
    TSharedPtr<SBox> HeartQueueProgressFill;
    TSharedPtr<STextBlock> MenuLabelText;
    TSharedPtr<STextBlock> TilesToggleGlyphText;
    TSharedPtr<SWidget> BloodDripStrip;
    TSharedPtr<SWidget> HeartHoverBox;

    TArray<FResourceSlotWidgets> ResourceSlots;
    TArray<FString> CachedResourceCaps;
    TArray<FString> CachedResourceStats;
    FString CachedHeartQueueSummary = TEXT("Spawn Queue: Empty");
    int32 CachedHeartHp = 1000;
    int32 CachedHeartMaxHp = 1000;
    bool bCachedRaidActive = false;
};
