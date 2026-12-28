#include "DungeonSimSubsystem.h"
#include "DungeonAudioSubsystem.h"
#include "Engine/GameInstance.h"

namespace
{
    constexpr int32 kMaxDebugLogLines = 120;
    constexpr int32 kMaxDebugHistoryEntries = 64;
    constexpr int32 kMaxDebugInputChars = 256;

    bool IsValidSimSpeed(int32 Mult)
    {
        return Mult == 0 || Mult == 1 || Mult == 2 || Mult == 4;
    }
}

void UDungeonSimSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Sim.newCampaign(1337);
    SavedSpeedBeforeOptions = Sim.speedMultiplier();
    DebugLogLines.Empty();
    DebugLogLines.Add(TEXT("Debug console ready. Type 'help' for commands."));
}

void UDungeonSimSubsystem::Deinitialize()
{
    Super::Deinitialize();
}

void UDungeonSimSubsystem::StartNewCampaign(int64 Seed)
{
    Sim.newCampaign(static_cast<uint64_t>(Seed));
    InspectedUnitId = 0;
    bHasHoveredTileState = false;
    HoveredTileSummary.Reset();
    if (bPausedByOptions || bOptionsOpen)
    {
        SavedSpeedBeforeOptions = Sim.speedMultiplier();
        bPausedByOptions = true;
        Sim.setSpeedMultiplier(0);
    }
    else
    {
        SavedSpeedBeforeOptions = Sim.speedMultiplier();
    }
}

void UDungeonSimSubsystem::RestartCampaign()
{
    Sim.restart();
    InspectedUnitId = 0;
    bHasHoveredTileState = false;
    HoveredTileSummary.Reset();
    if (bPausedByOptions || bOptionsOpen)
    {
        SavedSpeedBeforeOptions = Sim.speedMultiplier();
        bPausedByOptions = true;
        Sim.setSpeedMultiplier(0);
    }
    else
    {
        SavedSpeedBeforeOptions = Sim.speedMultiplier();
    }
}

void UDungeonSimSubsystem::AdvanceSimulation(float DeltaSeconds)
{
    if (bPausedByOptions)
    {
        return;
    }
    Sim.advanceTime(static_cast<double>(DeltaSeconds));
}

void UDungeonSimSubsystem::SetSpeedMultiplier(int32 Multiplier)
{
    if (!IsValidSimSpeed(Multiplier))
    {
        return;
    }
    if (bPausedByOptions)
    {
        SavedSpeedBeforeOptions = Multiplier;
        return;
    }
    Sim.setSpeedMultiplier(Multiplier);
    SavedSpeedBeforeOptions = Sim.speedMultiplier();
}

double UDungeonSimSubsystem::GetSimTimeSeconds() const
{
    return Sim.simTimeSeconds();
}

int64 UDungeonSimSubsystem::GetGoldMilli() const
{
    return Sim.economy().getBalance(devil::core::ResourceType::Gold);
}

void UDungeonSimSubsystem::SetOptionsOpen(bool bOpen)
{
    if (bOpen == bOptionsOpen)
    {
        return;
    }

    if (bOpen)
    {
        if (!bPausedByOptions)
        {
            SavedSpeedBeforeOptions = Sim.speedMultiplier();
        }
        bOptionsOpen = true;
        bPausedByOptions = true;
        bMenuBarOpen = false;
        Sim.setSpeedMultiplier(0);
    }
    else
    {
        bOptionsOpen = false;
        bPausedByOptions = false;
        const int32 RestoreSpeed = IsValidSimSpeed(SavedSpeedBeforeOptions) ? SavedSpeedBeforeOptions : 1;
        Sim.setSpeedMultiplier(RestoreSpeed);
    }
}

void UDungeonSimSubsystem::SetResumeSpeedMultiplier(int32 Mult)
{
    if (!IsValidSimSpeed(Mult))
    {
        return;
    }
    SavedSpeedBeforeOptions = Mult;
    if (!bPausedByOptions)
    {
        Sim.setSpeedMultiplier(Mult);
    }
}

void UDungeonSimSubsystem::ReapplyOptionsPauseAfterLoad()
{
    if (bPausedByOptions || bOptionsOpen)
    {
        SavedSpeedBeforeOptions = Sim.speedMultiplier();
        bPausedByOptions = true;
        Sim.setSpeedMultiplier(0);
    }
    else
    {
        SavedSpeedBeforeOptions = Sim.speedMultiplier();
    }
}

void UDungeonSimSubsystem::SyncMasterVolumeToAudio()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonAudioSubsystem* Audio = GI->GetSubsystem<UDungeonAudioSubsystem>())
        {
            Audio->SetMasterVolume(bMasterMuted ? 0.0f : MasterVolume01);
        }
    }
}

void UDungeonSimSubsystem::SetMasterMuted(bool bMuted)
{
    if (bMuted == bMasterMuted)
    {
        SyncMasterVolumeToAudio();
        return;
    }

    if (bMuted)
    {
        if (MasterVolume01 > KINDA_SMALL_NUMBER)
        {
            PreMuteMasterVolume = MasterVolume01;
        }
        bMasterMuted = true;
    }
    else
    {
        bMasterMuted = false;
        if (MasterVolume01 <= KINDA_SMALL_NUMBER)
        {
            MasterVolume01 = (PreMuteMasterVolume > KINDA_SMALL_NUMBER) ? PreMuteMasterVolume : 1.0f;
        }
    }
    SyncMasterVolumeToAudio();
}

bool UDungeonSimSubsystem::ToggleMasterMute()
{
    SetMasterMuted(!bMasterMuted);
    return bMasterMuted;
}

void UDungeonSimSubsystem::SetMasterVolume01(float Vol01)
{
    const float Clamped = FMath::Clamp(Vol01, 0.0f, 1.0f);
    if (Clamped <= KINDA_SMALL_NUMBER)
    {
        if (MasterVolume01 > KINDA_SMALL_NUMBER)
        {
            PreMuteMasterVolume = MasterVolume01;
        }
        MasterVolume01 = 0.0f;
        bMasterMuted = true;
    }
    else
    {
        MasterVolume01 = Clamped;
        PreMuteMasterVolume = Clamped;
        bMasterMuted = false;
    }
    SyncMasterVolumeToAudio();
}

void UDungeonSimSubsystem::SetDebugPanelOpen(bool bOpen)
{
    bDebugPanelOpen = bOpen;
    if (!bOpen)
    {
        bDebugInputFocused = false;
    }
}

void UDungeonSimSubsystem::ToggleDebugPanel()
{
    SetDebugPanelOpen(!bDebugPanelOpen);
}

void UDungeonSimSubsystem::AppendDebugInputChar(TCHAR Ch)
{
    if (DebugInputBuffer.Len() >= kMaxDebugInputChars)
    {
        return;
    }
    if (Ch >= 32 && Ch != 127)
    {
        DebugInputBuffer.AppendChar(Ch);
        DebugHistoryCursor = DebugHistory.Num();
    }
}

void UDungeonSimSubsystem::BackspaceDebugInput()
{
    if (!DebugInputBuffer.IsEmpty())
    {
        DebugInputBuffer.LeftChopInline(1, EAllowShrinking::No);
        DebugHistoryCursor = DebugHistory.Num();
    }
}

void UDungeonSimSubsystem::ClearDebugInput()
{
    DebugInputBuffer.Reset();
    DebugHistoryCursor = DebugHistory.Num();
}

void UDungeonSimSubsystem::AddDebugHistoryEntry(const FString& Cmd)
{
    const FString Trimmed = Cmd.TrimStartAndEnd();
    if (Trimmed.IsEmpty())
    {
        return;
    }
    if (DebugHistory.Num() == 0 || DebugHistory.Last() != Trimmed)
    {
        DebugHistory.Add(Trimmed);
        if (DebugHistory.Num() > kMaxDebugHistoryEntries)
        {
            DebugHistory.RemoveAt(0, DebugHistory.Num() - kMaxDebugHistoryEntries);
        }
    }
    DebugHistoryCursor = DebugHistory.Num();
}

void UDungeonSimSubsystem::HistoryStepDebugInput(int32 Dir)
{
    if (DebugHistory.Num() == 0)
    {
        return;
    }

    if (DebugHistoryCursor < 0 || DebugHistoryCursor > DebugHistory.Num())
    {
        DebugHistoryCursor = DebugHistory.Num();
    }

    if (Dir < 0)
    {
        if (DebugHistoryCursor > 0)
        {
            --DebugHistoryCursor;
        }
        DebugInputBuffer = DebugHistory[DebugHistoryCursor];
    }
    else if (Dir > 0)
    {
        if (DebugHistoryCursor + 1 < DebugHistory.Num())
        {
            ++DebugHistoryCursor;
            DebugInputBuffer = DebugHistory[DebugHistoryCursor];
        }
        else
        {
            DebugHistoryCursor = DebugHistory.Num();
            DebugInputBuffer.Reset();
        }
    }
}

void UDungeonSimSubsystem::AppendDebugLogLine(const FString& Line)
{
    if (Line.IsEmpty())
    {
        return;
    }
    TArray<FString> SplitLines;
    Line.ParseIntoArrayLines(SplitLines, false);
    for (const FString& SubLine : SplitLines)
    {
        DebugLogLines.Add(SubLine);
    }
    if (DebugLogLines.Num() > kMaxDebugLogLines)
    {
        DebugLogLines.RemoveAt(0, DebugLogLines.Num() - kMaxDebugLogLines);
    }
}

void UDungeonSimSubsystem::SetHoveredTileSummary(const FString& Summary, devil::core::TileCoord Tile, bool bHasTile)
{
    HoveredTileSummary = Summary;
    HoveredTileCoord = Tile;
    bHasHoveredTileState = bHasTile;
}

bool UDungeonSimSubsystem::ChooseCreatureSpecialization(uint64 CreatureId, const FString& SpecId)
{
    return Sim.chooseCreatureSpecialization(static_cast<devil::core::EntityId>(CreatureId), TCHAR_TO_UTF8(*SpecId));
}

bool UDungeonSimSubsystem::TrainCreatureInEligibleRoom(uint64 CreatureId)
{
    const auto It = Sim.creatures().find(static_cast<devil::core::EntityId>(CreatureId));
    if (It == Sim.creatures().end()) return false;
    for (const auto& [Rid, Room] : Sim.rooms().allRooms())
    {
        if (Room.owner == It->second.owner() && It->second.canUpgradeInRoom(Room.type, Room.level))
        {
            return Sim.trainCreatureInRoom(static_cast<devil::core::EntityId>(CreatureId), Rid);
        }
    }
    return false;
}

bool UDungeonSimSubsystem::PurchaseDelverSpeedUpgrade()
{
    return Sim.purchaseDelverSpeedUpgrade();
}

void UDungeonSimSubsystem::UnlockDelverSpeedResearch()
{
    Sim.unlockDelverSpeedResearch();
}

int64 UDungeonSimSubsystem::GetResourceCap(devil::core::ResourceType Type) const
{
    const devil::core::FixedMilli CapMilli = Sim.economy().getCapacity(Type);
    return (CapMilli >= 0) ? (CapMilli / devil::core::kMilliScale) : -1;
}

float UDungeonSimSubsystem::GetFoodConsumptionPerMin() const
{
    return static_cast<float>(Sim.foodConsumptionPerMinMilli()) / static_cast<float>(devil::core::kMilliScale);
}

double UDungeonSimSubsystem::GetFoodRunwaySeconds() const
{
    return Sim.foodRunwaySeconds();
}

int32 UDungeonSimSubsystem::GetQueuedSpawnCount() const
{
    return Sim.queuedSpawnCount();
}

bool UDungeonSimSubsystem::CanQueueUnitSpawn(devil::core::SpeciesId Species, int64 GoldCost) const
{
    return Sim.canQueueUnitSpawn(Species, devil::core::FactionId::Player, GoldCost * devil::core::kMilliScale);
}

uint64 UDungeonSimSubsystem::EnqueueUnitSpawn(devil::core::SpeciesId Species, int64 GoldCost)
{
    return static_cast<uint64>(Sim.enqueueUnitSpawn(Species, devil::core::FactionId::Player, GoldCost * devil::core::kMilliScale));
}

bool UDungeonSimSubsystem::QueueWallUpgrade(int32 X, int32 Y)
{
    return Sim.queueWallUpgrade({X, Y});
}

devil::core::RoomId UDungeonSimSubsystem::BuildRoomWithCost(
    devil::core::RoomType Type,
    const std::vector<devil::core::TileCoord>& Tiles,
    int64 GoldCost,
    int64 StoneCost)
{
    return Sim.buildRoomWithCost(
        Type,
        devil::core::FactionId::Player,
        Tiles,
        GoldCost * devil::core::kMilliScale,
        StoneCost * devil::core::kMilliScale);
}

int32 UDungeonSimSubsystem::GetFortifiedWallsMaxLevel() const
{
    int32 MaxLevel = 0;
    const auto& Grid = Sim.grid();
    for (int32 y = 0; y < Grid.height(); ++y)
    {
        for (int32 x = 0; x < Grid.width(); ++x)
        {
            if (const devil::core::CellState* Cell = Grid.getCell(x, y))
            {
                if (Cell->fortified && static_cast<int32>(Cell->wallLevel) > MaxLevel)
                {
                    MaxLevel = static_cast<int32>(Cell->wallLevel);
                }
            }
        }
    }
    return MaxLevel;
}

void UDungeonSimSubsystem::StartMission(int32 MissionNumber)
{
    Sim.startMission(MissionNumber);
}
