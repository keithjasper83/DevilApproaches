#pragma once

#include "CoreMinimal.h"
#include "Core/RosterUtils.hpp"
#include "GenericPlatform/GenericApplication.h"
#include "GenericPlatform/GenericWindow.h"
#include "UI/DevilUIStyle.h"
#include "Widgets/SCompoundWidget.h"

class ADevilApproachesHUD;
class UDebugRuntimeApiSubsystem;
class UDungeonSimSubsystem;
template<typename OptionType> class SComboBox;

DECLARE_DELEGATE_OneParam(FOnDevilModalHireSpecies, devil::core::SpeciesId);
DECLARE_DELEGATE_OneParam(FOnDevilModalSelectRoomTool, devil::core::RoomType);
DECLARE_DELEGATE_OneParam(FOnDevilSelectResumeSpeed, int32);

class SDevilMenuDropdown : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilMenuDropdown)
        : _Resources(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_EVENT(FSimpleDelegate, OnOpenOptions)
        SLATE_EVENT(FSimpleDelegate, OnToggleRoster)
        SLATE_EVENT(FSimpleDelegate, OnToggleDebug)
        SLATE_EVENT(FSimpleDelegate, OnQuickSave)
        SLATE_EVENT(FSimpleDelegate, OnQuickLoad)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void UpdateFromSim(const UDungeonSimSubsystem* SimSub, bool bCrewRosterOpen);

    TSharedPtr<SWidget> GetDropdownBox() const { return DropdownBox; }

private:
    TSharedRef<SWidget> MakeMenuButton(
        const FString& Label,
        const FLinearColor& Accent,
        FSimpleDelegate OnClick,
        TSharedPtr<STextBlock>& OutText);

    const FDevilUIResources* Resources = nullptr;
    TSharedPtr<SWidget> DropdownBox;
    TSharedPtr<STextBlock> OptionsTxt;
    TSharedPtr<STextBlock> RosterTxt;
    TSharedPtr<STextBlock> DebugTxt;
};

class SDevilOptionsModal : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilOptionsModal)
        : _Resources(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_EVENT(FSimpleDelegate, OnCloseOptions)
        SLATE_EVENT(FSimpleDelegate, OnToggleBlood)
        SLATE_EVENT(FOnDevilSelectResumeSpeed, OnSelectResumeSpeed)
        SLATE_EVENT(FSimpleDelegate, OnAudioDown)
        SLATE_EVENT(FSimpleDelegate, OnAudioUp)
        SLATE_EVENT(FSimpleDelegate, OnAudioMute)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void UpdateFromSim(const UDungeonSimSubsystem* SimSub);
    void UpdateDisplay(bool bOptionsOpen);
    bool IsFpsCounterEnabled() const { return bShowFps; }

    TSharedPtr<SWidget> GetModalBox() const { return ModalBox; }

private:
    struct FDisplayTarget
    {
        FMonitorInfo Monitor;
        int32 Index = INDEX_NONE;
    };

    void RebuildMonitorChoices(const TArray<FMonitorInfo>& Monitors);
    void RebuildResolutionChoices(FIntPoint Preferred);
    FIntPoint GetSelectedNativeResolution() const;
    FText GetMonitorLabel(const FDisplayTarget& Target) const;
    FText GetResolutionChoiceLabel(FIntPoint Size) const;
    bool CanPreviewDisplay() const;
    bool CanKeepDisplay() const;
    void PreviewDisplay();
    void KeepDisplay();
    void RevertDisplay();
    void ToggleFps();

    TArray<TSharedPtr<EWindowMode::Type>> DisplayModes;
    TArray<TSharedPtr<FDisplayTarget>> MonitorChoices;
    TArray<TSharedPtr<FIntPoint>> ResolutionChoices;
    TSharedPtr<SComboBox<TSharedPtr<EWindowMode::Type>>> DisplayModeCombo;
    TSharedPtr<SComboBox<TSharedPtr<FDisplayTarget>>> MonitorCombo;
    TSharedPtr<SComboBox<TSharedPtr<FIntPoint>>> ResolutionCombo;
    TSharedPtr<FDisplayTarget> SelectedMonitor;
    FString PreviousMonitorId;
    int32 ActiveMonitorIndex = INDEX_NONE;
    int32 PreviousMonitorIndex = INDEX_NONE;
    EWindowMode::Type ActiveMode = EWindowMode::Windowed;
    EWindowMode::Type SelectedMode = EWindowMode::Windowed;
    EWindowMode::Type PreviousMode = EWindowMode::Windowed;
    FIntPoint ActiveResolution = FIntPoint::ZeroValue;
    FIntPoint SelectedResolution = FIntPoint::ZeroValue;
    FIntPoint PreviousResolution = FIntPoint::ZeroValue;
    FIntPoint LastWindowedResolution = FIntPoint::ZeroValue;
    double PreviewDeadline = 0.0;
    bool bDisplayAvailable = false;
    bool bOptionsWereOpen = false;
    bool bShowFps = true;

    const FDevilUIResources* Resources = nullptr;
    TSharedPtr<SWidget> ModalBox;
    TSharedPtr<SWidget> BloodDividerStrip;
    TSharedPtr<STextBlock> BloodToggleText;
    TSharedPtr<STextBlock> SpeedTexts[3];
    TSharedPtr<STextBlock> VolumePctText;
    TSharedPtr<STextBlock> MuteBtnText;
};

class SDevilCrewRosterModal : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilCrewRosterModal)
        : _Resources(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_EVENT(FSimpleDelegate, OnCloseRoster)
        SLATE_EVENT(FOnDevilModalHireSpecies, OnHireSpecies)
        SLATE_EVENT(FOnDevilModalSelectRoomTool, OnSelectRoomTool)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void UpdateFromSim(UDungeonSimSubsystem* SimSub, float SimTimeSeconds, bool bPaused);
    void OpenGlossaryForSpecies(devil::core::SpeciesId Species);

    TSharedPtr<SWidget> GetModalBox() const { return ModalBox; }

private:
    void RebuildRosterRows(UDungeonSimSubsystem* SimSub);
    void UpdateInspector(UDungeonSimSubsystem* SimSub);
    void ToggleSort(devil::core::RosterSortColumn Col);

    const FDevilUIResources* Resources = nullptr;
    FSimpleDelegate OnCloseRoster;
    FOnDevilModalHireSpecies OnHireSpecies;
    FOnDevilModalSelectRoomTool OnSelectRoomTool;

    bool bGlossaryTab = false;
    devil::core::SpeciesId HighlightedGlossarySpecies = devil::core::SpeciesId::Delver;
    devil::core::RosterSortColumn SortCol = devil::core::RosterSortColumn::Id;
    devil::core::RosterSortOrder SortOrd = devil::core::RosterSortOrder::Ascending;
    int32 ScrollOffset = 0;

    TSharedPtr<SWidget> ModalBox;
    TSharedPtr<SWidget> BloodDividerStrip;
    TSharedPtr<SWidget> CrewTabContainer;
    TSharedPtr<SWidget> GlossaryTabContainer;
    TSharedPtr<STextBlock> CrewTabBtnText;
    TSharedPtr<STextBlock> GlossaryTabBtnText;
    TSharedPtr<SVerticalBox> RosterRowsContainer;
    TSharedPtr<STextBlock> RosterFooterText;
    TSharedPtr<SButton> PrevPageBtn;
    TSharedPtr<SButton> NextPageBtn;

    // Inspector widgets
    TSharedPtr<SImage> InspPortraitImg;
    FSlateImageBrush InspPortraitBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
    TSharedPtr<STextBlock> InspNameText;
    TSharedPtr<STextBlock> InspMetaText;
    TSharedPtr<STextBlock> InspRoleText;
    TSharedPtr<STextBlock> InspHpText;
    TSharedPtr<SBox> InspHpFillBox;
    TSharedPtr<STextBlock> InspNeedsText;
    TSharedPtr<STextBlock> InspStatsText;
    TSharedPtr<STextBlock> InspJobText;

    // Glossary animated icons
    struct FGlossaryUnitCard
    {
        devil::core::SpeciesId Species = devil::core::SpeciesId::Delver;
        TSharedPtr<SImage> IconImg;
        FSlateImageBrush IconBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
        TSharedPtr<SBorder> CardBorder;
    };
    struct FGlossaryRoomCard
    {
        devil::core::RoomType Type = devil::core::RoomType::Treasury;
        TSharedPtr<SImage> IconImg;
        FSlateImageBrush IconBrush = FSlateImageBrush(static_cast<UObject*>(nullptr), FVector2D(1.0, 1.0));
    };
    TArray<FGlossaryUnitCard> GlossaryUnits;
    TArray<FGlossaryRoomCard> GlossaryRooms;

    uint64 LastSimTickRebuild = MAX_uint64;
    uint64 LastInspectedIdRebuild = MAX_uint64;
    int32 LastScrollRebuild = -1;
    int32 LastCreatureCountRebuild = -1;
    devil::core::RosterSortColumn LastSortColRebuild = devil::core::RosterSortColumn::Id;
    devil::core::RosterSortOrder LastSortOrdRebuild = devil::core::RosterSortOrder::Ascending;
};

class SDevilDebugPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilDebugPanel)
        : _Resources(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_EVENT(FSimpleDelegate, OnCloseDebug)
        SLATE_EVENT(FSimpleDelegate, OnRunCommand)
        SLATE_EVENT(FSimpleDelegate, OnFocusInput)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void UpdateFromSim(const UDungeonSimSubsystem* SimSub, const UDebugRuntimeApiSubsystem* ApiSub, float WorldDt, float WorldTimeSec);

    TSharedPtr<SWidget> GetPanelBox() const { return PanelBox; }

private:
    const FDevilUIResources* Resources = nullptr;
    TSharedPtr<SWidget> PanelBox;
    TSharedPtr<SWidget> BloodDividerStrip;
    TSharedPtr<STextBlock> TelemetryLine1;
    TSharedPtr<STextBlock> TelemetryLine2;
    TSharedPtr<SVerticalBox> LogLinesBox;
    TSharedPtr<STextBlock> InputText;
    TSharedPtr<SBorder> InputBorder;

    int32 LastLogCount = -1;
    FString LastLogTail;
};

class SDevilFlowOverlay : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilFlowOverlay)
        : _Resources(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void UpdateFlowState(uint8 FlowStateByte, int32 IntroShotIdx, const UDungeonSimSubsystem* SimSub);

private:
    const FDevilUIResources* Resources = nullptr;
    TSharedPtr<SWidget> MainMenuBox;
    TSharedPtr<SWidget> IntroBox;
    TSharedPtr<SWidget> EndScreenBox;

    TSharedPtr<STextBlock> IntroCodeText;
    TSharedPtr<STextBlock> IntroTitleText;
    TSharedPtr<STextBlock> IntroSubtitleText;
    TSharedPtr<STextBlock> IntroProgressText;

    TSharedPtr<STextBlock> EndTitleText;
    TSharedPtr<STextBlock> EndSubtitleText;
    TSharedPtr<STextBlock> EndStatsText;
};
