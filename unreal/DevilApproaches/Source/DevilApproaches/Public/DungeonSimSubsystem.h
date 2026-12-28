#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/CampaignSim.hpp"
#include "DungeonSimSubsystem.generated.h"

/**
 * UE 5.9 GameInstanceSubsystem wrapping the pure C++20 DevilCore CampaignSim
 * plus authoritative cross-milestone UI/Options/Debug/Audio state.
 */
enum class EMenuFlowPhase : uint8
{
    MainMenu = 0,
    LoadingIntoGame,
    CameraGlideToRTS,
    InGame
};

UCLASS()
class DEVILAPPROACHES_API UDungeonSimSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Sim")
    void StartNewCampaign(int64 Seed);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Sim")
    void RestartCampaign();

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Sim")
    void AdvanceSimulation(float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Sim")
    void SetSpeedMultiplier(int32 Multiplier);

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Sim")
    double GetSimTimeSeconds() const;

    UFUNCTION(BlueprintPure, Category = "DevilApproaches|Sim")
    int64 GetGoldMilli() const;

    devil::core::CampaignSim& GetSim() { return Sim; }
    const devil::core::CampaignSim& GetSim() const { return Sim; }

    bool ChooseCreatureSpecialization(uint64 CreatureId, const FString& SpecId);
    bool TrainCreatureInEligibleRoom(uint64 CreatureId);
    bool PurchaseDelverSpeedUpgrade();
    void UnlockDelverSpeedResearch();
    void StartMission(int32 MissionNumber);
    int32 GetCurrentMission() const { return Sim.currentMission(); }

    // R3.1-R3.5 Economy, Spawn Queue, Hauling & Wall Upgrade Helpers
    int64 GetResourceCap(devil::core::ResourceType Type) const;
    int64 GetGoldCap() const { return GetResourceCap(devil::core::ResourceType::Gold); }
    int64 GetStoneCap() const { return GetResourceCap(devil::core::ResourceType::Stone); }
    int64 GetOreCap() const { return GetResourceCap(devil::core::ResourceType::Ore); }
    int64 GetTimberCap() const { return GetResourceCap(devil::core::ResourceType::FungalTimber); }
    int64 GetFoodCap() const { return GetResourceCap(devil::core::ResourceType::Food); }
    float GetFoodConsumptionPerMin() const;
    double GetFoodRunwaySeconds() const;
    int32 GetQueuedSpawnCount() const;
    const std::vector<devil::core::SpawnQueueEntry>& GetSpawnQueue() const { return Sim.spawnQueue(); }
    bool CanQueueUnitSpawn(devil::core::SpeciesId Species, int64 GoldCost) const;
    uint64 EnqueueUnitSpawn(devil::core::SpeciesId Species, int64 GoldCost);
    const std::map<devil::core::EntityId, int32_t>& GetWorkerCarryGold() const { return Sim.workerCarryGold(); }
    std::vector<devil::core::EntityId> ConsumeRecentlyEmergedIds() { return Sim.consumeRecentlyEmergedIds(); }
    bool QueueWallUpgrade(int32 X, int32 Y);
    devil::core::RoomId BuildRoomWithCost(devil::core::RoomType Type, const std::vector<devil::core::TileCoord>& Tiles, int64 GoldCost, int64 StoneCost);
    int32 GetFortifiedWallsMaxLevel() const;

    bool IsInMainMenu() const { return MenuFlowPhase != EMenuFlowPhase::InGame; }
    void SetInMainMenu(bool bActive) { MenuFlowPhase = bActive ? EMenuFlowPhase::MainMenu : EMenuFlowPhase::InGame; }
    EMenuFlowPhase GetMenuFlowPhase() const { return MenuFlowPhase; }
    void SetMenuFlowPhase(EMenuFlowPhase Phase) { MenuFlowPhase = Phase; }

    float SyncedOrbitYawDeg = 25.0f;
    float SyncedHeartSimTime = 0.0f;
    bool bPendingLoadSave = false;

private:
    EMenuFlowPhase MenuFlowPhase = EMenuFlowPhase::MainMenu;

public:

    // --- Collapsible Sidebar, Menu Bar, Roster, Debug Queue Overlay ---
    bool IsSidebarCollapsed() const { return bSidebarCollapsed; }
    void SetSidebarCollapsed(bool bCollapsed) { bSidebarCollapsed = bCollapsed; }
    void ToggleSidebarCollapsed() { bSidebarCollapsed = !bSidebarCollapsed; }

    bool IsMenuBarOpen() const { return bMenuBarOpen; }
    void SetMenuBarOpen(bool bOpen) { bMenuBarOpen = bOpen; }
    void ToggleMenuBar() { bMenuBarOpen = !bMenuBarOpen; }

    bool IsCrewRosterOpen() const { return bCrewRosterOpen; }
    void SetCrewRosterOpen(bool bOpen) { bCrewRosterOpen = bOpen; }
    void ToggleCrewRoster() { bCrewRosterOpen = !bCrewRosterOpen; }

    bool IsDebugQueueOverlayOpen() const { return bDebugQueueOverlayOpen; }
    void SetDebugQueueOverlayOpen(bool bOpen) { bDebugQueueOverlayOpen = bOpen; }
    void ToggleDebugQueueOverlay() { bDebugQueueOverlayOpen = !bDebugQueueOverlayOpen; }

    // --- Options & Pause Lock Guard ---
    bool IsOptionsOpen() const { return bOptionsOpen; }
    void SetOptionsOpen(bool bOpen);
    bool IsPausedByOptions() const { return bPausedByOptions; }
    bool IsEffectivePaused() const { return bPausedByOptions || Sim.speedMultiplier() == 0; }
    int32 GetResumeSpeedMultiplier() const { return SavedSpeedBeforeOptions; }
    void SetResumeSpeedMultiplier(int32 Mult);
    void ReapplyOptionsPauseAfterLoad();

    // --- Master Audio Controls ---
    bool IsMasterMuted() const { return bMasterMuted; }
    void SetMasterMuted(bool bMuted);
    bool ToggleMasterMute();
    float GetMasterVolume01() const { return bMasterMuted ? 0.0f : MasterVolume01; }
    void SetMasterVolume01(float Vol01);

    // --- Debug Panel & Typed Console Input ---
    bool IsDebugPanelOpen() const { return bDebugPanelOpen; }
    void SetDebugPanelOpen(bool bOpen);
    void ToggleDebugPanel();

    bool IsDebugInputFocused() const { return bDebugInputFocused; }
    void SetDebugInputFocused(bool bFocused) { bDebugInputFocused = bFocused; }

    const FString& GetDebugInputBuffer() const { return DebugInputBuffer; }
    void AppendDebugInputChar(TCHAR Ch);
    void BackspaceDebugInput();
    void ClearDebugInput();
    void AddDebugHistoryEntry(const FString& Cmd);
    void HistoryStepDebugInput(int32 Dir);

    const TArray<FString>& GetDebugLogLines() const { return DebugLogLines; }
    void AppendDebugLogLine(const FString& Line);

    // --- Unit Inspector ---
    uint64 GetInspectedUnitId() const { return InspectedUnitId; }
    void SetInspectedUnitId(uint64 Id) { InspectedUnitId = Id; }

    // --- Blood Drips Toggle (delegates to CampaignSim) ---
    bool IsBloodDripsEnabled() const { return Sim.bloodDripsEnabled(); }
    void SetBloodDripsEnabled(bool bEnabled) { Sim.setBloodDripsEnabled(bEnabled); }
    bool ToggleBloodDrips() { return Sim.toggleBloodDrips(); }

    // --- Hovered Tile Summary ---
    FString GetHoveredTileSummary() const { return HoveredTileSummary; }
    void SetHoveredTileSummary(const FString& Summary, devil::core::TileCoord Tile, bool bHasTile);
    bool HasHoveredTile() const { return bHasHoveredTileState; }
    devil::core::TileCoord GetHoveredTile() const { return HoveredTileCoord; }

private:
    void SyncMasterVolumeToAudio();

    devil::core::CampaignSim Sim;

    bool bSidebarCollapsed = false;
    bool bMenuBarOpen = false;
    bool bCrewRosterOpen = false;
    bool bDebugQueueOverlayOpen = false;

    bool bOptionsOpen = false;
    bool bPausedByOptions = false;
    int32 SavedSpeedBeforeOptions = 1;

    bool bMasterMuted = false;
    float MasterVolume01 = 1.0f;
    float PreMuteMasterVolume = 1.0f;

    bool bDebugPanelOpen = false;
    bool bDebugInputFocused = false;
    FString DebugInputBuffer;
    TArray<FString> DebugHistory;
    int32 DebugHistoryCursor = -1;
    TArray<FString> DebugLogLines;

    uint64 InspectedUnitId = 0;

    FString HoveredTileSummary;
    devil::core::TileCoord HoveredTileCoord{0, 0};
    bool bHasHoveredTileState = false;
};
