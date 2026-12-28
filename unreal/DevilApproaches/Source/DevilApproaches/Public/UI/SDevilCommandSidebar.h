#pragma once

#include "CoreMinimal.h"
#include "UI/DevilUIStyle.h"
#include "UI/SDevilUnitMedallion.h"
#include "Widgets/SCompoundWidget.h"

class ADungeonPlayerController;
class SScrollBox;
class UDungeonSimSubsystem;

DECLARE_DELEGATE_OneParam(FOnDevilSelectToolIndex, int32 /*ToolIndex 0..5*/);
DECLARE_DELEGATE_OneParam(FOnDevilSessionAction, int32 /*0=Raid,1=Pause,2=Save,3=Load*/);
DECLARE_DELEGATE_TwoParams(FOnDevilSidebarHover, const FDevilTooltipData&, bool /*bHovered*/);

class SDevilCommandSidebar : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilCommandSidebar)
        : _Resources(nullptr)
        , _TrackedLabels(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_ARGUMENT(TArray<TWeakPtr<STextBlock>>*, TrackedLabels)
        SLATE_EVENT(FOnDevilSelectToolIndex, OnSelectTool)
        SLATE_EVENT(FOnDevilMedallionSpeciesAction, OnHireSpecies)
        SLATE_EVENT(FOnDevilMedallionSpeciesAction, OnOpenGlossaryForSpecies)
        SLATE_EVENT(FSimpleDelegate, OnToggleRoster)
        SLATE_EVENT(FOnDevilSessionAction, OnSessionAction)
        SLATE_EVENT(FOnDevilSidebarHover, OnHoverChanged)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void UpdateFromState(
        const UDungeonSimSubsystem* SimSub,
        int32 ActiveToolIndex,
        float SimTimeSeconds,
        bool bPaused,
        bool bInteractive);

    TSharedPtr<SWidget> GetSidebarFrameWidget() const { return SidebarFrameBox; }
    TSharedPtr<SWidget> GetCrewRosterToggleWidget() const { return RosterToggleButton; }
    TSharedPtr<SWidget> GetCrewScrollWidget() const;
    float GetCrewScrollOffset() const;
    TSharedPtr<SWidget> GetMedallionWidget(int32 SlotIdx) const;
    TSharedPtr<SWidget> GetBuildOrderWidget(int32 SlotIdx) const;
    TSharedPtr<SWidget> GetSessionButtonWidget(int32 SlotIdx) const;

private:
    struct FBuildOrderSlot
    {
        int32 ToolIndex = 0;
        FName IconKey;
        bool bAnimatedIcon = false;
        FString Label;
        FString Hotkey;
        FString TipTitle;
        FString TipCost;
        FString TipStats;
        FString TipDesc;
        FLinearColor Accent = DevilUI::ColGold;

        TSharedPtr<SButton> Button;
        TSharedPtr<SImage> IconImage;
        TSharedPtr<STextBlock> LabelText;
        FSlateImageBrush IconBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
        bool bHovered = false;
    };

    struct FSessionSlot
    {
        int32 ActionIndex = 0;
        FString Title;
        FString Hotkey;
        FLinearColor Accent = DevilUI::ColBronzeBright;
        TSharedPtr<SButton> Button;
        TSharedPtr<STextBlock> TitleText;
        TSharedPtr<STextBlock> SubText;
        bool bHovered = false;
    };

    TSharedRef<SWidget> BuildSectionHeader(
        const FString& Title,
        TSharedPtr<SWidget> RightExtra,
        TArray<TWeakPtr<STextBlock>>* TrackedLabels);

    const FDevilUIResources* Resources = nullptr;
    FOnDevilSelectToolIndex OnSelectTool;
    FOnDevilMedallionSpeciesAction OnHireSpecies;
    FOnDevilMedallionSpeciesAction OnOpenGlossaryForSpecies;
    FSimpleDelegate OnToggleRoster;
    FOnDevilSessionAction OnSessionAction;
    FOnDevilSidebarHover OnHoverChanged;

    TSharedPtr<SWidget> SidebarFrameBox;
    FScrollBarStyle CrewScrollBarStyle;
    TSharedPtr<SScrollBox> CrewScroll;
    TSharedPtr<STextBlock> CrewCountText;
    TSharedPtr<SButton> RosterToggleButton;
    TSharedPtr<STextBlock> RosterToggleText;
    TSharedPtr<STextBlock> SessionStatusText;
    TSharedPtr<SWidget> BloodDripStrip;

    TArray<FBuildOrderSlot> BuildOrders;
    TArray<TSharedPtr<SDevilUnitMedallion>> CrewMedallions;
    TArray<FSessionSlot> SessionButtons;

    int32 CachedSpeedMult = 1;
    bool bCachedOptionsPaused = false;
    bool bCachedAtSupplyCap = false;
    int64 CachedFoodBalance = 0;
    int64 CachedGoldBalance = 0;
    int32 CachedQueuedCount = 0;
};
