#include "DebugRuntimeApiSubsystem.h"
#include "ChunkVisualBuilder.h"
#include "DevilApproachesHUD.h"
#include "DungeonAudioSubsystem.h"
#include "DungeonPlayerController.h"
#include "DungeonSimSubsystem.h"
#include "Core/RosterUtils.hpp"
#include "UI/DevilUnitCatalog.h"

#include "Async/Async.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if !UE_BUILD_SHIPPING
#include "HttpPath.h"
#include "HttpServerModule.h"
#include "HttpServerRequest.h"
#include "HttpServerResponse.h"
#include "IHttpRouter.h"
#endif

extern ENGINE_API float GAverageFPS;

namespace
{
    const TCHAR* OutcomeToString(devil::core::CampaignOutcome Outcome)
    {
        switch (Outcome)
        {
            case devil::core::CampaignOutcome::Victory: return TEXT("Victory");
            case devil::core::CampaignOutcome::Defeat:  return TEXT("Defeat");
            default:                                    return TEXT("InProgress");
        }
    }

    const TCHAR* MenuFlowPhaseToString(EMenuFlowPhase Phase)
    {
        switch (Phase)
        {
            case EMenuFlowPhase::MainMenu:          return TEXT("MainMenu");
            case EMenuFlowPhase::LoadingIntoGame:   return TEXT("LoadingIntoGame");
            case EMenuFlowPhase::CameraGlideToRTS:  return TEXT("CameraGlideToRTS");
            case EMenuFlowPhase::InGame:            return TEXT("InGame");
            default:                                return TEXT("MainMenu");
        }
    }

    FString NormalizeSpeciesKey(const FString& Raw)
    {
        FString Out = Raw.TrimStartAndEnd().ToLower();
        Out.ReplaceInline(TEXT(" "), TEXT(""));
        Out.ReplaceInline(TEXT("_"), TEXT(""));
        Out.ReplaceInline(TEXT("-"), TEXT(""));
        return Out;
    }

    bool TryParseSpeciesToken(const FString& TokenLower, devil::core::SpeciesId& OutSpecies, int64& OutGoldCost)
    {
        const FString CleanLower = TokenLower.TrimStartAndEnd().ToLower();
        const FString Norm = NormalizeSpeciesKey(CleanLower);

        // First match against the 15-unit catalog tokens, species_id, short_label, or display_name
        const FDevilUnitCatalog& Catalog = FDevilUnitCatalog::Get();
        for (const FDevilUnitCatalogEntry& Entry : Catalog.GetUnits())
        {
            if (CleanLower == Entry.SpawnToken.ToLower() ||
                Norm == NormalizeSpeciesKey(Entry.SpawnToken) ||
                Norm == NormalizeSpeciesKey(Entry.SpeciesIdString) ||
                Norm == NormalizeSpeciesKey(Entry.DisplayName) ||
                Norm == NormalizeSpeciesKey(Entry.ShortLabel))
            {
                OutSpecies = Entry.Species;
                OutGoldCost = Entry.HireCostGold;
                return true;
            }
        }

        // Additional convenient short aliases
        struct FAliasPair { const TCHAR* Alias; devil::core::SpeciesId Species; };
        static const FAliasPair Aliases[] = {
            { TEXT("ironclad"),    devil::core::SpeciesId::IroncladBrute },
            { TEXT("sapper"),      devil::core::SpeciesId::DeepSapper },
            { TEXT("alchemist"),   devil::core::SpeciesId::BlightAlchemist },
            { TEXT("warden"),      devil::core::SpeciesId::CryptWarden },
            { TEXT("hound"),       devil::core::SpeciesId::HoundMaster },
            { TEXT("houndmaster"), devil::core::SpeciesId::HoundMaster },
            { TEXT("weaver"),      devil::core::SpeciesId::VeilWeaver },
            { TEXT("pionier"),     devil::core::SpeciesId::IronPionier },
            { TEXT("seer"),        devil::core::SpeciesId::OmenSeer },
            { TEXT("executioner"), devil::core::SpeciesId::PyreExecutioner },
        };
        for (const FAliasPair& P : Aliases)
        {
            if (Norm == P.Alias)
            {
                OutSpecies = P.Species;
                const FDevilUnitCatalogEntry* Entry = Catalog.FindBySpecies(P.Species);
                OutGoldCost = Entry ? Entry->HireCostGold : 200;
                return true;
            }
        }

        return false;
    }

    FString BuildSpeciesTokenList()
    {
        TArray<FString> Tokens;
        for (const FDevilUnitCatalogEntry& Entry : FDevilUnitCatalog::Get().GetUnits())
        {
            Tokens.Add(Entry.SpawnToken);
        }
        return FString::Join(Tokens, TEXT("|"));
    }

    TSharedPtr<FJsonObject> MakeRectJsonObject(const FVector4f& R)
    {
        auto Round2 = [](float V) -> double
        {
            return FMath::RoundToDouble(static_cast<double>(V) * 100.0) / 100.0;
        };
        TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
        Obj->SetNumberField(TEXT("x"), Round2(R.X));
        Obj->SetNumberField(TEXT("y"), Round2(R.Y));
        Obj->SetNumberField(TEXT("w"), Round2(R.Z));
        Obj->SetNumberField(TEXT("h"), Round2(R.W));
        return Obj;
    }

    FString JsonObjectToString(const TSharedPtr<FJsonObject>& Obj)
    {
        FString Out;
        const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
        FJsonSerializer::Serialize(Obj.ToSharedRef(), Writer);
        return Out;
    }
}

void UDebugRuntimeApiSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    RuntimeInfoFilePath = FPaths::ProjectSavedDir() / TEXT("QA/runtime_api_info.json");

#if !UE_BUILD_SHIPPING
    TArray<int32> CandidatePorts;
    int32 RequestedPort = 0;
    if (FParse::Value(FCommandLine::Get(), TEXT("DevilApiPort="), RequestedPort) && RequestedPort > 0 && RequestedPort <= 65535)
    {
        CandidatePorts.Add(RequestedPort);
    }
    for (int32 Port = 18765; Port <= 18774; ++Port)
    {
        CandidatePorts.AddUnique(Port);
    }

    FHttpServerModule& HttpModule = FHttpServerModule::Get();
    for (int32 Port : CandidatePorts)
    {
        HttpModule.SetListenerBindAddress(static_cast<uint32>(Port), TEXT("127.0.0.1"));
        TSharedPtr<IHttpRouter> StartedRouter = HttpModule.StartListener(static_cast<uint32>(Port));
        if (!StartedRouter.IsValid())
        {
            continue;
        }
        TSharedPtr<IHttpRouter> Router = HttpModule.GetHttpRouter(static_cast<uint32>(Port), true);
        if (!Router.IsValid() || !HttpModule.IsListening(static_cast<uint32>(Port), Router))
        {
            HttpModule.StopListener(static_cast<uint32>(Port));
            continue;
        }

        BoundPort = Port;
        HttpRouter = Router;
        break;
    }

    if (HttpRouter.IsValid() && BoundPort > 0)
    {
        TWeakObjectPtr<UDebugRuntimeApiSubsystem> WeakThis(this);

        // GET /api/health
        RouteHandles.Add(HttpRouter->BindRoute(
            FHttpPath(TEXT("/api/health")),
            EHttpServerRequestVerbs::VERB_GET,
            FHttpRequestHandler::CreateLambda([WeakThis](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete) -> bool
            {
                auto RespondOnGameThread = [WeakThis, OnComplete]()
                {
                    UDebugRuntimeApiSubsystem* Self = WeakThis.Get();
                    if (!Self)
                    {
                        OnComplete(FHttpServerResponse::Error(EHttpServerResponseCodes::ServerError, TEXT("shutdown"), TEXT("Subsystem destroyed")));
                        return;
                    }
                    UDungeonSimSubsystem* SimSub = Self->GetGameInstance() ? Self->GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
                    const uint64 TickCount = SimSub ? static_cast<uint64>(SimSub->GetSim().tickCount()) : 0ULL;

                    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
                    Root->SetBoolField(TEXT("ok"), true);
                    Root->SetNumberField(TEXT("port"), Self->GetBoundPort());
                    Root->SetNumberField(TEXT("tick"), static_cast<double>(TickCount));
                    OnComplete(FHttpServerResponse::Create(JsonObjectToString(Root), TEXT("application/json")));
                };

                if (IsInGameThread())
                {
                    RespondOnGameThread();
                }
                else
                {
                    AsyncTask(ENamedThreads::GameThread, MoveTemp(RespondOnGameThread));
                }
                return true;
            })));

        // GET /api/state
        RouteHandles.Add(HttpRouter->BindRoute(
            FHttpPath(TEXT("/api/state")),
            EHttpServerRequestVerbs::VERB_GET,
            FHttpRequestHandler::CreateLambda([WeakThis](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete) -> bool
            {
                auto RespondOnGameThread = [WeakThis, OnComplete]()
                {
                    UDebugRuntimeApiSubsystem* Self = WeakThis.Get();
                    if (!Self)
                    {
                        OnComplete(FHttpServerResponse::Error(EHttpServerResponseCodes::ServerError, TEXT("shutdown"), TEXT("Subsystem destroyed")));
                        return;
                    }
                    OnComplete(FHttpServerResponse::Create(Self->BuildStateJsonString(), TEXT("application/json")));
                };

                if (IsInGameThread())
                {
                    RespondOnGameThread();
                }
                else
                {
                    AsyncTask(ENamedThreads::GameThread, MoveTemp(RespondOnGameThread));
                }
                return true;
            })));

        // POST /api/command
        RouteHandles.Add(HttpRouter->BindRoute(
            FHttpPath(TEXT("/api/command")),
            EHttpServerRequestVerbs::VERB_POST,
            FHttpRequestHandler::CreateLambda([WeakThis](const FHttpServerRequest& Request, const FHttpResultCallback& OnComplete) -> bool
            {
                TArray<uint8> BodyBytes = Request.Body;
                BodyBytes.Add(0);
                const FString BodyStr = UTF8_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(BodyBytes.GetData()));

                auto ExecuteOnGameThread = [WeakThis, BodyStr, OnComplete]()
                {
                    UDebugRuntimeApiSubsystem* Self = WeakThis.Get();
                    if (!Self)
                    {
                        OnComplete(FHttpServerResponse::Error(EHttpServerResponseCodes::ServerError, TEXT("shutdown"), TEXT("Subsystem destroyed")));
                        return;
                    }

                    FString CommandStr;
                    TSharedPtr<FJsonObject> ReqObj;
                    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BodyStr);
                    if (FJsonSerializer::Deserialize(Reader, ReqObj) && ReqObj.IsValid())
                    {
                        ReqObj->TryGetStringField(TEXT("command"), CommandStr);
                    }

                    if (CommandStr.TrimStartAndEnd().IsEmpty())
                    {
                        TSharedPtr<FJsonObject> ErrObj = MakeShared<FJsonObject>();
                        ErrObj->SetBoolField(TEXT("ok"), false);
                        ErrObj->SetStringField(TEXT("command"), TEXT(""));
                        ErrObj->SetStringField(TEXT("output"), TEXT("Missing 'command' field in JSON body"));
                        TUniquePtr<FHttpServerResponse> Resp = FHttpServerResponse::Create(JsonObjectToString(ErrObj), TEXT("application/json"));
                        Resp->Code = EHttpServerResponseCodes::BadRequest;
                        OnComplete(MoveTemp(Resp));
                        return;
                    }

                    FString Output;
                    const bool bOk = Self->ExecuteCommand(CommandStr, Output);

                    TSharedPtr<FJsonObject> RespObj = MakeShared<FJsonObject>();
                    RespObj->SetBoolField(TEXT("ok"), bOk);
                    RespObj->SetStringField(TEXT("command"), CommandStr);
                    RespObj->SetStringField(TEXT("output"), Output);
                    RespObj->SetObjectField(TEXT("state"), Self->BuildStateJsonObject());

                    OnComplete(FHttpServerResponse::Create(JsonObjectToString(RespObj), TEXT("application/json")));
                };

                if (IsInGameThread())
                {
                    ExecuteOnGameThread();
                }
                else
                {
                    AsyncTask(ENamedThreads::GameThread, MoveTemp(ExecuteOnGameThread));
                }
                return true;
            })));

        WriteRuntimeApiInfoFile();
        UE_LOG(LogTemp, Log, TEXT("[DevilApproaches] DebugRuntimeApiSubsystem listening on %s"), *GetApiUrl());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[DevilApproaches] DebugRuntimeApiSubsystem failed to bind any port in range 18765..18774"));
    }
#endif
}

void UDebugRuntimeApiSubsystem::Deinitialize()
{
#if !UE_BUILD_SHIPPING
    if (HttpRouter.IsValid())
    {
        for (const FHttpRouteHandle& Handle : RouteHandles)
        {
            HttpRouter->UnbindRoute(Handle);
        }
    }
    RouteHandles.Empty();
    HttpRouter.Reset();

    if (BoundPort > 0)
    {
        FHttpServerModule::Get().StopListener(static_cast<uint32>(BoundPort));
    }
    DeleteRuntimeApiInfoFile();
    BoundPort = 0;
#endif

    Super::Deinitialize();
}

FString UDebugRuntimeApiSubsystem::GetApiUrl() const
{
    return BoundPort > 0 ? FString::Printf(TEXT("http://127.0.0.1:%d"), BoundPort) : TEXT("offline");
}

void UDebugRuntimeApiSubsystem::WriteRuntimeApiInfoFile() const
{
    if (RuntimeInfoFilePath.IsEmpty() || BoundPort <= 0)
    {
        return;
    }

    const FString Dir = FPaths::GetPath(RuntimeInfoFilePath);
    IFileManager::Get().MakeDirectory(*Dir, true);

    TSharedPtr<FJsonObject> Info = MakeShared<FJsonObject>();
    Info->SetNumberField(TEXT("port"), BoundPort);
    Info->SetStringField(TEXT("url"), GetApiUrl());
    Info->SetNumberField(TEXT("pid"), static_cast<double>(FPlatformProcess::GetCurrentProcessId()));

    FFileHelper::SaveStringToFile(JsonObjectToString(Info), *RuntimeInfoFilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UDebugRuntimeApiSubsystem::DeleteRuntimeApiInfoFile() const
{
    if (RuntimeInfoFilePath.IsEmpty() || !FPaths::FileExists(RuntimeInfoFilePath))
    {
        return;
    }

    FString ExistingJson;
    if (FFileHelper::LoadFileToString(ExistingJson, *RuntimeInfoFilePath))
    {
        TSharedPtr<FJsonObject> Obj;
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ExistingJson);
        if (FJsonSerializer::Deserialize(Reader, Obj) && Obj.IsValid())
        {
            double FilePid = 0.0;
            if (Obj->TryGetNumberField(TEXT("pid"), FilePid) &&
                static_cast<uint32>(FilePid) != FPlatformProcess::GetCurrentProcessId())
            {
                return;
            }
        }
    }

    IFileManager::Get().Delete(*RuntimeInfoFilePath, false, true, true);
}

void UDebugRuntimeApiSubsystem::SyncWorldVisualsAfterCommand() const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    for (TActorIterator<AChunkVisualBuilder> It(World); It; ++It)
    {
        if (AChunkVisualBuilder* Builder = *It)
        {
            Builder->SyncFromSubsystem();
            Builder->SyncQueuedJobHighlights();
        }
    }
}

TSharedPtr<FJsonObject> UDebugRuntimeApiSubsystem::BuildStateJsonObject() const
{
    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub)
    {
        Root->SetBoolField(TEXT("ok"), false);
        return Root;
    }

    const devil::core::CampaignSim& Sim = SimSub->GetSim();
    const auto& Econ = Sim.economy();
    APlayerController* BasePC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    const ADungeonPlayerController* Controller = Cast<ADungeonPlayerController>(BasePC);

    Root->SetBoolField(TEXT("ok"), true);
    Root->SetNumberField(TEXT("port"), BoundPort);
    Root->SetStringField(TEXT("apiUrl"), GetApiUrl());
    Root->SetNumberField(TEXT("averageFps"), FMath::RoundToDouble(static_cast<double>(GAverageFPS) * 100.0) / 100.0);
    Root->SetNumberField(TEXT("simTimeSeconds"), Sim.simTimeSeconds());
    Root->SetNumberField(TEXT("tickCount"), static_cast<double>(Sim.tickCount()));
    Root->SetNumberField(TEXT("speedMultiplier"), Sim.speedMultiplier());
    Root->SetBoolField(TEXT("effectivePaused"), SimSub->IsEffectivePaused());
    Root->SetBoolField(TEXT("pausedByOptions"), SimSub->IsPausedByOptions());
    Root->SetBoolField(TEXT("bloodDripsEnabled"), SimSub->IsBloodDripsEnabled());
    Root->SetBoolField(TEXT("sidebarCollapsed"), SimSub->IsSidebarCollapsed());
    Root->SetBoolField(TEXT("optionsOpen"), SimSub->IsOptionsOpen());
    Root->SetBoolField(TEXT("debugPanelOpen"), SimSub->IsDebugPanelOpen());
    Root->SetBoolField(TEXT("crewRosterOpen"), SimSub->IsCrewRosterOpen());
    Root->SetNumberField(TEXT("inspectedUnitId"), static_cast<double>(SimSub->GetInspectedUnitId()));
    Root->SetNumberField(TEXT("heldCrewId"), static_cast<double>(Sim.heldCrew()));
    Root->SetNumberField(TEXT("selectedCrewId"), Controller ? static_cast<double>(Controller->GetSelectedCrewId()) : 0.0);
    Root->SetNumberField(TEXT("controlledCrewId"), static_cast<double>(Sim.controlledCrew()));
    const bool bCreatureView = Controller && Controller->IsInCreatureView();
    Root->SetBoolField(TEXT("creatureView"), bCreatureView);
    if (bCreatureView)
    {
        const FRotator ViewRotation = Controller->GetViewTarget()->GetActorRotation();
        Root->SetNumberField(TEXT("creatureViewYaw"), ViewRotation.Yaw);
        Root->SetNumberField(TEXT("creatureViewPitch"), ViewRotation.Pitch);
    }
    Root->SetNumberField(TEXT("dungeonHeartHP"), Sim.dungeonHeartHP());
    Root->SetNumberField(TEXT("maxDungeonHeartHP"), Sim.maxDungeonHeartHP());
    Root->SetStringField(TEXT("outcome"), OutcomeToString(Sim.outcome()));
    Root->SetStringField(TEXT("menuFlowPhase"), MenuFlowPhaseToString(SimSub->GetMenuFlowPhase()));
    if (UDungeonAudioSubsystem* AudioSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>() : nullptr)
    {
        Root->SetNumberField(TEXT("totalSfxPlayed"), AudioSub->GetTotalSfxPlayedCount());
        TArray<TSharedPtr<FJsonValue>> SfxArr;
        for (const FString& Entry : AudioSub->GetRecentPlayedSfx())
        {
            SfxArr.Add(MakeShared<FJsonValueString>(Entry));
        }
        Root->SetArrayField(TEXT("recentPlayedSfx"), SfxArr);
    }
    Root->SetNumberField(TEXT("queuedCrewCount"), SimSub->GetQueuedSpawnCount());
    Root->SetNumberField(TEXT("fortifiedWallsMaxLevel"), SimSub->GetFortifiedWallsMaxLevel());

    TArray<TSharedPtr<FJsonValue>> SpawnQueueVals;
    for (const devil::core::SpawnQueueEntry& Entry : SimSub->GetSpawnQueue())
    {
        TSharedPtr<FJsonObject> QObj = MakeShared<FJsonObject>();
        QObj->SetNumberField(TEXT("queueId"), static_cast<double>(Entry.queueId));
        QObj->SetStringField(TEXT("species"), UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Entry.species)));
        QObj->SetNumberField(TEXT("remainingSec"), static_cast<double>(Entry.remainingSec));
        QObj->SetNumberField(TEXT("totalDurationSec"), static_cast<double>(Entry.totalDurationSec));
        SpawnQueueVals.Add(MakeShared<FJsonValueObject>(QObj));
    }
    Root->SetArrayField(TEXT("spawnQueue"), SpawnQueueVals);

    TSharedPtr<FJsonObject> Resources = MakeShared<FJsonObject>();
    Resources->SetNumberField(TEXT("gold"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::Gold) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("stone"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::Stone) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("ore"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::Ore) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("timber"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::FungalTimber) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("food"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::Food) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("water"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::Water) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("essence"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::ArcaneEssence) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("knowledge"), static_cast<double>(Econ.getBalance(devil::core::ResourceType::Knowledge) / devil::core::kMilliScale));
    Resources->SetNumberField(TEXT("goldCap"), static_cast<double>(SimSub->GetGoldCap()));
    Resources->SetNumberField(TEXT("stoneCap"), static_cast<double>(SimSub->GetStoneCap()));
    Resources->SetNumberField(TEXT("oreCap"), static_cast<double>(SimSub->GetOreCap()));
    Resources->SetNumberField(TEXT("timberCap"), static_cast<double>(SimSub->GetTimberCap()));
    Resources->SetNumberField(TEXT("foodCap"), static_cast<double>(SimSub->GetFoodCap()));
    Resources->SetNumberField(TEXT("foodConsumptionPerMin"), static_cast<double>(SimSub->GetFoodConsumptionPerMin()));
    Resources->SetNumberField(TEXT("foodRunwaySeconds"), SimSub->GetFoodRunwaySeconds());
    Root->SetObjectField(TEXT("resources"), Resources);

    Root->SetNumberField(TEXT("crewCount"), Sim.activeCrewCount());
    Root->SetNumberField(TEXT("maxCrewCapacity"), Sim.maxCrewCapacity());

    const auto& Sched = Sim.scheduler();
    TSharedPtr<FJsonObject> Jobs = MakeShared<FJsonObject>();
    Jobs->SetNumberField(TEXT("queued"), static_cast<double>(Sched.countByState(devil::core::JobState::Queued)));
    Jobs->SetNumberField(TEXT("assigned"), static_cast<double>(Sched.countByState(devil::core::JobState::Assigned)));
    Jobs->SetNumberField(TEXT("completed"), static_cast<double>(Sched.countByState(devil::core::JobState::Completed)));
    Jobs->SetNumberField(TEXT("total"), static_cast<double>(Sched.totalJobs()));
    Root->SetObjectField(TEXT("jobs"), Jobs);

    TSharedPtr<FJsonObject> Hover = MakeShared<FJsonObject>();
    const devil::core::TileCoord HCoord = SimSub->GetHoveredTile();
    Hover->SetBoolField(TEXT("hasTile"), SimSub->HasHoveredTile());
    Hover->SetNumberField(TEXT("x"), HCoord.x);
    Hover->SetNumberField(TEXT("y"), HCoord.y);
    Hover->SetStringField(TEXT("summary"), SimSub->GetHoveredTileSummary());
    Hover->SetBoolField(TEXT("ownedWalkable"), SimSub->HasHoveredTile() &&
        Sim.grid().getOwner(HCoord.x, HCoord.y) == devil::core::FactionId::Player &&
        Sim.pathfinder().isWalkable(HCoord.x, HCoord.y));
    Hover->SetNumberField(TEXT("unitId"), Controller ? static_cast<double>(Controller->GetHoveredUnitId()) : 0.0);
    FVector HighlightCenter = FVector::ZeroVector;
    int32 HighlightWallFaces = 0;
    const bool bHighlighted = Controller && Controller->GetHoverHighlightCenter(HighlightCenter, HighlightWallFaces);
    Hover->SetBoolField(TEXT("highlighted"), bHighlighted);
    Hover->SetNumberField(TEXT("highlightWallFaces"), HighlightWallFaces);
    if (bHighlighted)
    {
        const auto Tile = Sim.grid().worldCmToTile(HighlightCenter.X, HighlightCenter.Y);
        Hover->SetNumberField(TEXT("highlightX"), Tile.x);
        Hover->SetNumberField(TEXT("highlightY"), Tile.y);
        Hover->SetNumberField(TEXT("highlightZ"), HighlightCenter.Z);
    }
    Root->SetObjectField(TEXT("hoveredTile"), Hover);

    TArray<TSharedPtr<FJsonValue>> CreatureVals;
    for (const auto& [Eid, Creature] : Sim.creatures())
    {
        TSharedPtr<FJsonObject> C = MakeShared<FJsonObject>();
        C->SetNumberField(TEXT("id"), static_cast<double>(Eid));
        C->SetStringField(TEXT("name"), UTF8_TO_TCHAR(Creature.name().c_str()));
        C->SetStringField(TEXT("species"), UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Creature.species())));
        C->SetStringField(TEXT("role"), UTF8_TO_TCHAR(devil::core::RosterUtils::speciesRoleName(Creature.species())));
        C->SetNumberField(TEXT("level"), Creature.level());
        C->SetNumberField(TEXT("hp"), Creature.stats().hp);
        C->SetNumberField(TEXT("maxHp"), Creature.stats().maxHp);
        C->SetNumberField(TEXT("morale"), Creature.morale());
        C->SetNumberField(TEXT("hunger"), Creature.hunger());
        C->SetBoolField(TEXT("hasLeft"), Creature.hasLeft());
        C->SetBoolField(TEXT("working"), Sched.activeJobForWorker(Eid) != 0);
        FVector UnitLocation;
        if (Controller && Controller->GetUnitWorldLocation(Eid, UnitLocation))
        {
            const auto Tile = Sim.grid().worldCmToTile(UnitLocation.X, UnitLocation.Y);
            C->SetNumberField(TEXT("tileX"), Tile.x);
            C->SetNumberField(TEXT("tileY"), Tile.y);
            FVector2D Pixel;
            if (Eid != Sim.heldCrew() && !Creature.hasLeft() && Creature.isAlive() &&
                Controller->ProjectWorldLocationToScreen(UnitLocation + FVector(0, 0, 90), Pixel, true))
            {
                C->SetNumberField(TEXT("screenX"), Pixel.X);
                C->SetNumberField(TEXT("screenY"), Pixel.Y);
            }
        }
        CreatureVals.Add(MakeShared<FJsonValueObject>(C));
    }
    Root->SetArrayField(TEXT("creatures"), CreatureVals);

    Root->SetNumberField(TEXT("roomsCount"), static_cast<double>(Sim.rooms().roomCount()));
    Root->SetNumberField(TEXT("activeRaidersCount"), static_cast<double>(Sim.activeRaiders().size()));

    FDevilHUDLayoutSnapshot LayoutSnap;
    LayoutSnap.CrewCatalogCount = FDevilUnitCatalog::Get().Num();
    if (BasePC)
    {
        if (ADevilApproachesHUD* HUD = Cast<ADevilApproachesHUD>(BasePC->GetHUD()))
        {
            LayoutSnap = HUD->GetHUDLayoutSnapshot();
        }
    }

    Root->SetNumberField(TEXT("crewCatalogCount"), LayoutSnap.CrewCatalogCount);

    TSharedPtr<FJsonObject> UiLayoutObj = MakeShared<FJsonObject>();
    UiLayoutObj->SetNumberField(TEXT("viewportWidth"), LayoutSnap.ViewportWidth);
    UiLayoutObj->SetNumberField(TEXT("viewportHeight"), LayoutSnap.ViewportHeight);
    UiLayoutObj->SetNumberField(TEXT("dpiScale"), FMath::RoundToDouble(static_cast<double>(LayoutSnap.DpiScale) * 1000.0) / 1000.0);
    UiLayoutObj->SetStringField(TEXT("sidebarState"), LayoutSnap.SidebarState);
    UiLayoutObj->SetObjectField(TEXT("topBarRect"), MakeRectJsonObject(LayoutSnap.TopBarRect));
    UiLayoutObj->SetObjectField(TEXT("sidebarRect"), MakeRectJsonObject(LayoutSnap.SidebarRect));
    UiLayoutObj->SetObjectField(TEXT("headerToggleRect"), MakeRectJsonObject(LayoutSnap.HeaderToggleRect));
    UiLayoutObj->SetObjectField(TEXT("crewRosterToggleRect"), MakeRectJsonObject(LayoutSnap.CrewRosterToggleRect));
    UiLayoutObj->SetNumberField(TEXT("crewScrollOffset"), LayoutSnap.CrewScrollOffset);
    UiLayoutObj->SetObjectField(TEXT("crewScrollRect"), MakeRectJsonObject(LayoutSnap.CrewScrollRect));
    UiLayoutObj->SetObjectField(TEXT("minimapRect"), MakeRectJsonObject(LayoutSnap.MinimapRect));
    UiLayoutObj->SetObjectField(TEXT("crewEyesRect"), MakeRectJsonObject(LayoutSnap.CrewEyesRect));
    UiLayoutObj->SetObjectField(TEXT("optionsRect"), MakeRectJsonObject(LayoutSnap.OptionsRect));
    UiLayoutObj->SetObjectField(TEXT("fpsCounterRect"), MakeRectJsonObject(LayoutSnap.FpsCounterRect));
    if (LayoutSnap.NewGameRect.Z > 0.0f && LayoutSnap.NewGameRect.W > 0.0f)
    {
        UiLayoutObj->SetObjectField(TEXT("newGameRect"), MakeRectJsonObject(LayoutSnap.NewGameRect));
    }

    TArray<TSharedPtr<FJsonValue>> MedallionArr;
    for (const FVector4f& R : LayoutSnap.CrewMedallionRects)
    {
        MedallionArr.Add(MakeShared<FJsonValueObject>(MakeRectJsonObject(R)));
    }
    UiLayoutObj->SetArrayField(TEXT("crewMedallionRects"), MedallionArr);

    TArray<TSharedPtr<FJsonValue>> BuildOrderArr;
    for (const FVector4f& R : LayoutSnap.BuildOrderRects)
    {
        BuildOrderArr.Add(MakeShared<FJsonValueObject>(MakeRectJsonObject(R)));
    }
    UiLayoutObj->SetArrayField(TEXT("buildOrderRects"), BuildOrderArr);

    TArray<TSharedPtr<FJsonValue>> SessionArr;
    for (const FVector4f& R : LayoutSnap.SessionButtonRects)
    {
        SessionArr.Add(MakeShared<FJsonValueObject>(MakeRectJsonObject(R)));
    }
    UiLayoutObj->SetArrayField(TEXT("sessionButtonRects"), SessionArr);

    UiLayoutObj->SetObjectField(TEXT("objectivesRect"), MakeRectJsonObject(LayoutSnap.ObjectivesRect));
    UiLayoutObj->SetNumberField(TEXT("clippedLabelCount"), LayoutSnap.ClippedLabelCount);
    TArray<TSharedPtr<FJsonValue>> ClippedLabels;
    for (const FString& Label : LayoutSnap.ClippedLabels)
    {
        ClippedLabels.Add(MakeShared<FJsonValueString>(Label));
    }
    UiLayoutObj->SetArrayField(TEXT("clippedLabels"), ClippedLabels);
    UiLayoutObj->SetNumberField(TEXT("overlapCount"), LayoutSnap.OverlapCount);
    Root->SetObjectField(TEXT("uiLayout"), UiLayoutObj);

    return Root;
}

FString UDebugRuntimeApiSubsystem::BuildStateJsonString() const
{
    return JsonObjectToString(BuildStateJsonObject());
}

bool UDebugRuntimeApiSubsystem::ExecuteCommand(const FString& CommandLine, FString& OutResult)
{
    const FString Trimmed = CommandLine.TrimStartAndEnd();
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub)
    {
        OutResult = TEXT("DungeonSimSubsystem unavailable.");
        return false;
    }

    if (Trimmed.IsEmpty())
    {
        OutResult = TEXT("Empty command. Type 'help' for commands.");
        return false;
    }

    SimSub->AddDebugHistoryEntry(Trimmed);
    SimSub->AppendDebugLogLine(FString::Printf(TEXT("> %s"), *Trimmed));

    TArray<FString> Tokens;
    Trimmed.ParseIntoArrayWS(Tokens);
    const FString Cmd = Tokens.Num() > 0 ? Tokens[0].ToLower() : FString();

    auto& Sim = SimSub->GetSim();
    bool bOk = false;

    auto Finish = [&](bool bSuccess, const FString& Msg) -> bool
    {
        OutResult = Msg;
        SimSub->AppendDebugLogLine(Msg);
        return bSuccess;
    };

    UWorld* World = GetWorld();
    ADungeonPlayerController* PC = World ? Cast<ADungeonPlayerController>(UGameplayStatics::GetPlayerController(World, 0)) : nullptr;
    ADevilApproachesHUD* HUD = PC ? Cast<ADevilApproachesHUD>(PC->GetHUD()) : nullptr;

    if (Cmd == TEXT("help"))
    {
        return Finish(true, FString::Printf(
            TEXT("Commands: help | status | menu start|continue | save | load | blood on|off|toggle | speed <0|1|2|4> | pause | resume | "
                 "options open|close|toggle | sidebar open|close|toggle | roster open|close|toggle | "
                 "inspect <id> | spawn <%s> [free] | hire <%s> | build <treasury|lair|pen|training|archive|stockpile> <x0> <y0> [x1 y1] | "
                 "raid [budget] | dig <x> <y> | fortify | upgrade_wall <x> <y> | gold <amount> | "
                 "res <W> <H> [w|f] | dpi_probe <W> <H>"),
            *BuildSpeciesTokenList(), *BuildSpeciesTokenList()));
    }

    if (Cmd == TEXT("save"))
    {
        if (!PC)
        {
            return Finish(false, TEXT("PlayerController unavailable"));
        }
        PC->QuickSave();
        return Finish(true, TEXT("QuickSave complete"));
    }

    if (Cmd == TEXT("load"))
    {
        if (!PC)
        {
            return Finish(false, TEXT("PlayerController unavailable"));
        }
        PC->QuickLoad();
        SyncWorldVisualsAfterCommand();
        return Finish(true, TEXT("QuickLoad complete"));
    }

    if (Cmd == TEXT("menu"))
    {
        if (Tokens.Num() < 2)
        {
            return Finish(false, TEXT("Usage: menu start|continue"));
        }
        const FString Arg = Tokens[1].ToLower();
        bool bContinue = false;
        if (Arg == TEXT("start") || Arg == TEXT("new") || Arg == TEXT("newgame"))
        {
            bContinue = false;
        }
        else if (Arg == TEXT("continue") || Arg == TEXT("load"))
        {
            bContinue = true;
        }
        else
        {
            return Finish(false, TEXT("Usage: menu start|continue"));
        }

        if (HUD && HUD->TriggerMainMenuAction(bContinue))
        {
            return Finish(true, bContinue ? TEXT("Main menu transition started (continue)") : TEXT("Main menu transition started (new_game)"));
        }
        SimSub->bPendingLoadSave = bContinue;
        SimSub->SetMenuFlowPhase(EMenuFlowPhase::LoadingIntoGame);
        if (bContinue && PC)
        {
            PC->QuickLoad();
        }
        return Finish(true, bContinue ? TEXT("MenuFlowPhase -> LoadingIntoGame (continue)") : TEXT("MenuFlowPhase -> LoadingIntoGame (new_game)"));
    }

    if (Cmd == TEXT("gallery"))
    {
        if (!HUD) return Finish(false, TEXT("HUD unavailable"));
        if (Tokens.Num() >= 2 && Tokens[1].Equals(TEXT("close"), ESearchCase::IgnoreCase))
        {
            HUD->CloseGalleryFromDebug();
            return Finish(true, TEXT("Gallery closed"));
        }
        const int32 TabIdx = (Tokens.Num() >= 2) ? FCString::Atoi(*Tokens[1]) : 0;
        const int32 ItemIdx = (Tokens.Num() >= 3) ? FCString::Atoi(*Tokens[2]) : 0;
        HUD->OpenGalleryFromDebug(TabIdx, ItemIdx);
        return Finish(true, FString::Printf(TEXT("Gallery opened tab=%d item=%d"), TabIdx, ItemIdx));
    }

    if (Cmd == TEXT("status"))
    {
        const auto& Econ = Sim.economy();
        return Finish(true, FString::Printf(
            TEXT("Time=%.1fs Tick=%llu Speed=%dx EffectivePaused=%s OptionsPaused=%s BloodDrips=%s "
                 "Heart=%d/%d Gold=%lld Stone=%lld Crew=%d/%d Rooms=%d Queued=%llu Assigned=%llu API=%s"),
            Sim.simTimeSeconds(),
            static_cast<unsigned long long>(Sim.tickCount()),
            Sim.speedMultiplier(),
            SimSub->IsEffectivePaused() ? TEXT("true") : TEXT("false"),
            SimSub->IsPausedByOptions() ? TEXT("true") : TEXT("false"),
            SimSub->IsBloodDripsEnabled() ? TEXT("ON") : TEXT("OFF"),
            Sim.dungeonHeartHP(),
            Sim.maxDungeonHeartHP(),
            Econ.getBalance(devil::core::ResourceType::Gold) / devil::core::kMilliScale,
            Econ.getBalance(devil::core::ResourceType::Stone) / devil::core::kMilliScale,
            Sim.activeCrewCount(),
            Sim.maxCrewCapacity(),
            static_cast<int32>(Sim.rooms().roomCount()),
            static_cast<unsigned long long>(Sim.scheduler().countByState(devil::core::JobState::Queued)),
            static_cast<unsigned long long>(Sim.scheduler().countByState(devil::core::JobState::Assigned)),
            *GetApiUrl()));
    }

    if (Cmd == TEXT("blood"))
    {
        const FString Arg = Tokens.Num() >= 2 ? Tokens[1].ToLower() : TEXT("toggle");
        if (Arg == TEXT("on") || Arg == TEXT("1") || Arg == TEXT("true"))
        {
            SimSub->SetBloodDripsEnabled(true);
            return Finish(true, TEXT("Blood Drips: ON"));
        }
        if (Arg == TEXT("off") || Arg == TEXT("0") || Arg == TEXT("false"))
        {
            SimSub->SetBloodDripsEnabled(false);
            return Finish(true, TEXT("Blood Drips: OFF"));
        }
        if (Arg == TEXT("toggle"))
        {
            const bool bNow = SimSub->ToggleBloodDrips();
            return Finish(true, bNow ? TEXT("Blood Drips: ON") : TEXT("Blood Drips: OFF"));
        }
        return Finish(false, TEXT("Usage: blood on|off|toggle"));
    }

    if (Cmd == TEXT("speed"))
    {
        if (Tokens.Num() < 2 || !Tokens[1].IsNumeric())
        {
            return Finish(false, TEXT("Usage: speed <0|1|2|4>"));
        }
        const int32 Mult = FCString::Atoi(*Tokens[1]);
        if (Mult != 0 && Mult != 1 && Mult != 2 && Mult != 4)
        {
            return Finish(false, TEXT("Invalid speed. Allowed: 0, 1, 2, 4"));
        }
        SimSub->SetSpeedMultiplier(Mult);
        if (SimSub->IsPausedByOptions())
        {
            return Finish(true, FString::Printf(TEXT("Options modal open; resume speed set to %dx (currently paused)"), Mult));
        }
        return Finish(true, FString::Printf(TEXT("Speed set to %dx"), Sim.speedMultiplier()));
    }

    if (Cmd == TEXT("pause"))
    {
        SimSub->SetSpeedMultiplier(0);
        return Finish(true, TEXT("Simulation paused (0x)"));
    }

    if (Cmd == TEXT("resume"))
    {
        if (SimSub->IsPausedByOptions())
        {
            return Finish(false, TEXT("Paused by Options modal. Close Options ('options close') to resume gameplay."));
        }
        const int32 ResumeMult = FMath::Max(1, SimSub->GetResumeSpeedMultiplier());
        SimSub->SetSpeedMultiplier(ResumeMult);
        return Finish(true, FString::Printf(TEXT("Simulation resumed (%dx)"), Sim.speedMultiplier()));
    }

    if (Cmd == TEXT("options"))
    {
        const FString Arg = Tokens.Num() >= 2 ? Tokens[1].ToLower() : TEXT("toggle");
        if (Arg == TEXT("open") || Arg == TEXT("on"))
        {
            SimSub->SetOptionsOpen(true);
            return Finish(true, TEXT("Options opened (simulation paused)"));
        }
        if (Arg == TEXT("close") || Arg == TEXT("off"))
        {
            SimSub->SetOptionsOpen(false);
            return Finish(true, FString::Printf(TEXT("Options closed (speed restored to %dx)"), Sim.speedMultiplier()));
        }
        if (Arg == TEXT("toggle"))
        {
            const bool bNext = !SimSub->IsOptionsOpen();
            SimSub->SetOptionsOpen(bNext);
            return Finish(true, bNext
                ? TEXT("Options opened (simulation paused)")
                : FString::Printf(TEXT("Options closed (speed restored to %dx)"), Sim.speedMultiplier()));
        }
        return Finish(false, TEXT("Usage: options open|close|toggle"));
    }

    if (Cmd == TEXT("sidebar"))
    {
        const FString Arg = Tokens.Num() >= 2 ? Tokens[1].ToLower() : TEXT("toggle");
        if (Arg == TEXT("open") || Arg == TEXT("expand"))
        {
            SimSub->SetSidebarCollapsed(false);
            return Finish(true, TEXT("Sidebar expanded"));
        }
        if (Arg == TEXT("close") || Arg == TEXT("collapse"))
        {
            SimSub->SetSidebarCollapsed(true);
            return Finish(true, TEXT("Sidebar collapsed"));
        }
        if (Arg == TEXT("toggle"))
        {
            SimSub->ToggleSidebarCollapsed();
            return Finish(true, SimSub->IsSidebarCollapsed() ? TEXT("Sidebar collapsed") : TEXT("Sidebar expanded"));
        }
        return Finish(false, TEXT("Usage: sidebar open|close|toggle"));
    }

    if (Cmd == TEXT("roster"))
    {
        const FString Arg = Tokens.Num() >= 2 ? Tokens[1].ToLower() : TEXT("toggle");
        bool bNextOpen = SimSub->IsCrewRosterOpen();
        if (Arg == TEXT("open") || Arg == TEXT("on"))
        {
            bNextOpen = true;
        }
        else if (Arg == TEXT("close") || Arg == TEXT("off"))
        {
            bNextOpen = false;
        }
        else if (Arg == TEXT("toggle"))
        {
            bNextOpen = !bNextOpen;
        }
        else
        {
            return Finish(false, TEXT("Usage: roster open|close|toggle"));
        }

        SimSub->SetCrewRosterOpen(bNextOpen);
        if (HUD && HUD->IsCrewRosterOpen() != bNextOpen)
        {
            HUD->ToggleCrewRoster();
        }
        return Finish(true, bNextOpen ? TEXT("Crew Roster opened") : TEXT("Crew Roster closed"));
    }

    if (Cmd == TEXT("inspect"))
    {
        if (Tokens.Num() < 2 || !Tokens[1].IsNumeric())
        {
            return Finish(false, TEXT("Usage: inspect <id>"));
        }
        const uint64 TargetId = FCString::Strtoui64(*Tokens[1], nullptr, 10);
        const auto It = Sim.creatures().find(TargetId);
        if (It == Sim.creatures().end())
        {
            return Finish(false, FString::Printf(TEXT("Unit #%llu not found"), static_cast<unsigned long long>(TargetId)));
        }
        SimSub->SetInspectedUnitId(TargetId);
        const auto& C = It->second;
        const auto& S = C.stats();
        return Finish(true, FString::Printf(
            TEXT("#%llu %s (%s | %s) Lv.%d HP=%d/%d Morale=%d%% Loyalty=%d%% Hunger=%d%% Fatigue=%d%% | "
                 "STR=%d END=%d AGI=%d PER=%d INT=%d RES=%d DIG=%d HAUL=%d CRAFT=%d RESCH=%d CMB=%d"),
            static_cast<unsigned long long>(TargetId),
            UTF8_TO_TCHAR(C.name().c_str()),
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(C.species())),
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesRoleName(C.species())),
            C.level(), S.hp, S.maxHp, C.morale(), C.loyalty(), C.hunger(), C.fatigue(),
            S.strength, S.endurance, S.agility, S.perception, S.intellect, S.resilience,
            S.digging, S.hauling, S.crafting, S.research, S.combat));
    }

    if (Cmd == TEXT("spawn"))
    {
        const FString TokenList = BuildSpeciesTokenList();
        if (Tokens.Num() < 2)
        {
            return Finish(false, FString::Printf(TEXT("Usage: spawn <%s> [free]"), *TokenList));
        }
        devil::core::SpeciesId Species = devil::core::SpeciesId::Delver;
        int64 GoldCost = 150;
        if (!TryParseSpeciesToken(Tokens[1].ToLower(), Species, GoldCost))
        {
            return Finish(false, FString::Printf(TEXT("Unknown species. Use: %s"), *TokenList));
        }
        const bool bFree = (Tokens.Num() >= 3 && Tokens[2].ToLower() == TEXT("free"));
        if (!bFree)
        {
            if (!Sim.canRecruitCreature())
            {
                return Finish(false, FString::Printf(TEXT("Crew cap reached (%d/%d). Use 'spawn <species> free' to override."),
                    Sim.activeCrewCount(), Sim.maxCrewCapacity()));
            }
            if (!Sim.economy().spend(devil::core::ResourceType::Gold, GoldCost * devil::core::kMilliScale))
            {
                return Finish(false, FString::Printf(TEXT("Insufficient Gold (need %lldG). Use 'spawn <species> free' to override."), GoldCost));
            }
        }
        const devil::core::EntityId NewId = Sim.recruitCreature(Species, devil::core::FactionId::Player, false);
        const auto It = Sim.creatures().find(NewId);
        const FString NameStr = (It != Sim.creatures().end()) ? UTF8_TO_TCHAR(It->second.name().c_str()) : TEXT("Unit");
        return Finish(true, FString::Printf(TEXT("Spawned #%llu %s (%s)%s"),
            static_cast<unsigned long long>(NewId),
            *NameStr,
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Species)),
            bFree ? TEXT(" [free]") : *FString::Printf(TEXT(" (-%lldG)"), GoldCost)));
    }

    if (Cmd == TEXT("hire"))
    {
        const FString TokenList = BuildSpeciesTokenList();
        if (Tokens.Num() < 2)
        {
            return Finish(false, FString::Printf(TEXT("Usage: hire <%s>"), *TokenList));
        }
        devil::core::SpeciesId Species = devil::core::SpeciesId::Delver;
        int64 GoldCost = 150;
        if (!TryParseSpeciesToken(Tokens[1].ToLower(), Species, GoldCost))
        {
            return Finish(false, FString::Printf(TEXT("Unknown species. Use: %s"), *TokenList));
        }
        if (!SimSub->CanQueueUnitSpawn(Species, GoldCost))
        {
            if (Sim.activeCrewCount() + Sim.queuedSpawnCount() >= Sim.maxCrewCapacity())
            {
                return Finish(false, FString::Printf(TEXT("Supply cap reached (%d/%d, %d queued)"),
                    Sim.activeCrewCount(), Sim.maxCrewCapacity(), Sim.queuedSpawnCount()));
            }
            if (Sim.economy().getBalance(devil::core::ResourceType::Food) <
                devil::core::CampaignSim::minFoodReserveForSpawn(Species))
            {
                return Finish(false, FString::Printf(TEXT("Food reserve too low (need %lld Food)"),
                    devil::core::CampaignSim::minFoodReserveForSpawn(Species) / devil::core::kMilliScale));
            }
            return Finish(false, FString::Printf(TEXT("Insufficient Gold (need %lldG)"), GoldCost));
        }
        const uint64 QueueId = SimSub->EnqueueUnitSpawn(Species, GoldCost);
        if (QueueId == 0)
        {
            return Finish(false, TEXT("Failed to enqueue unit spawn"));
        }
        const float DurSec = devil::core::RosterUtils::speciesSpawnDurationSec(Species);
        return Finish(true, FString::Printf(TEXT("Queued %s (queueId=%llu, %.0fs, -%lldG)"),
            UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Species)),
            static_cast<unsigned long long>(QueueId), DurSec, GoldCost));
    }

    if (Cmd == TEXT("build"))
    {
        if (Tokens.Num() < 4 || !Tokens[2].IsNumeric() || !Tokens[3].IsNumeric())
        {
            return Finish(false, TEXT("Usage: build <treasury|lair|pen|training|archive|stockpile> <x0> <y0> [x1 y1]"));
        }
        const FString RoomTok = Tokens[1].ToLower();
        devil::core::RoomType RoomType = devil::core::RoomType::None;
        int64 GoldPerTile = 50;
        int64 StonePerTile = 20;
        if (RoomTok == TEXT("treasury"))
        {
            RoomType = devil::core::RoomType::Treasury; GoldPerTile = 50; StonePerTile = 20;
        }
        else if (RoomTok == TEXT("lair"))
        {
            RoomType = devil::core::RoomType::Lair; GoldPerTile = 40; StonePerTile = 20;
        }
        else if (RoomTok == TEXT("pen") || RoomTok == TEXT("animalpen") || RoomTok == TEXT("animal_pen"))
        {
            RoomType = devil::core::RoomType::AnimalPen; GoldPerTile = 60; StonePerTile = 25;
        }
        else if (RoomTok == TEXT("training") || RoomTok == TEXT("trainingchamber") || RoomTok == TEXT("training_chamber"))
        {
            RoomType = devil::core::RoomType::TrainingChamber; GoldPerTile = 80; StonePerTile = 30;
        }
        else if (RoomTok == TEXT("archive"))
        {
            RoomType = devil::core::RoomType::Archive; GoldPerTile = 100; StonePerTile = 35;
        }
        else if (RoomTok == TEXT("stockpile"))
        {
            RoomType = devil::core::RoomType::Stockpile; GoldPerTile = 45; StonePerTile = 15;
        }
        else if (RoomTok == TEXT("workshop") || RoomTok == TEXT("forge"))
        {
            RoomType = devil::core::RoomType::Forge; GoldPerTile = 90; StonePerTile = 30;
        }
        else
        {
            return Finish(false, TEXT("Unknown room type. Use: treasury|lair|pen|training|archive|stockpile|workshop"));
        }

        int32 X0 = FCString::Atoi(*Tokens[2]);
        int32 Y0 = FCString::Atoi(*Tokens[3]);
        int32 X1 = X0;
        int32 Y1 = Y0;
        if (Tokens.Num() >= 6 && Tokens[4].IsNumeric() && Tokens[5].IsNumeric())
        {
            X1 = FCString::Atoi(*Tokens[4]);
            Y1 = FCString::Atoi(*Tokens[5]);
        }

        const auto& Grid = Sim.grid();
        const int32 MinX = FMath::Clamp(FMath::Min(X0, X1), 0, Grid.width() - 1);
        const int32 MaxX = FMath::Clamp(FMath::Max(X0, X1), 0, Grid.width() - 1);
        const int32 MinY = FMath::Clamp(FMath::Min(Y0, Y1), 0, Grid.height() - 1);
        const int32 MaxY = FMath::Clamp(FMath::Max(Y0, Y1), 0, Grid.height() - 1);

        std::vector<devil::core::TileCoord> ValidTiles;
        for (int32 y = MinY; y <= MaxY; ++y)
        {
            for (int32 x = MinX; x <= MaxX; ++x)
            {
                if (Grid.getMaterial(x, y) == devil::core::Material::Empty && Grid.getRoomId(x, y) == 0)
                {
                    ValidTiles.push_back({x, y});
                }
            }
        }
        if (ValidTiles.empty())
        {
            return Finish(false, TEXT("No empty unroomed floor tiles in selection"));
        }
        for (const auto& Tile : ValidTiles)
        {
            Sim.grid().claimTile(Tile.x, Tile.y, devil::core::FactionId::Player, false);
        }
        const int64 TotalGold = GoldPerTile * static_cast<int64>(ValidTiles.size());
        const int64 TotalStone = StonePerTile * static_cast<int64>(ValidTiles.size());
        const devil::core::RoomId Rid = SimSub->BuildRoomWithCost(RoomType, ValidTiles, TotalGold, TotalStone);
        if (Rid == 0)
        {
            return Finish(false, FString::Printf(TEXT("Cannot build %s (need %lldG, %lldS for %d tile(s))"),
                UTF8_TO_TCHAR(devil::core::RosterUtils::roomDisplayName(RoomType)),
                TotalGold, TotalStone, static_cast<int32>(ValidTiles.size())));
        }
        SyncWorldVisualsAfterCommand();
        return Finish(true, FString::Printf(TEXT("Built %s #%llu (%d tile(s), -%lldG -%lldS)"),
            UTF8_TO_TCHAR(devil::core::RosterUtils::roomDisplayName(RoomType)),
            static_cast<unsigned long long>(Rid),
            static_cast<int32>(ValidTiles.size()), TotalGold, TotalStone));
    }

    if (Cmd == TEXT("raid"))
    {
        int32 Budget = 20;
        if (Tokens.Num() >= 2 && Tokens[1].IsNumeric())
        {
            Budget = FMath::Clamp(FCString::Atoi(*Tokens[1]), 5, 500);
        }
        Sim.spawnTestRaid(devil::core::EncounterKind::ScoutProbe, Budget);
        if (UDungeonAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>())
        {
            AudioSub->PlaySfxCue(TEXT("SFX_RAID_HORN_01"));
            AudioSub->TransitionToMusicState(EDungeonMusicState::Combat);
        }
        return Finish(true, FString::Printf(TEXT("Spawned test raid wave (budget=%d, raiders=%d)"),
            Budget, static_cast<int32>(Sim.activeRaiders().size())));
    }

    if (Cmd == TEXT("dig"))
    {
        if (Tokens.Num() < 3 || !Tokens[1].IsNumeric() || !Tokens[2].IsNumeric())
        {
            return Finish(false, TEXT("Usage: dig <x> <y>"));
        }
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        if (!Sim.grid().inBounds(X, Y))
        {
            return Finish(false, FString::Printf(TEXT("Tile (%d, %d) out of bounds"), X, Y));
        }
        bOk = Sim.queueDigAndClaim({X, Y});
        SyncWorldVisualsAfterCommand();
        return Finish(bOk, bOk
            ? FString::Printf(TEXT("Queued Dig/Claim at (%d, %d)"), X, Y)
            : FString::Printf(TEXT("Tile (%d, %d) is not diggable/claimable"), X, Y));
    }

    if (Cmd == TEXT("fortify"))
    {
        const int32 QueuedNow = Sim.scanAndQueueAutoFortify();
        int32 ActiveFortify = 0;
        int32 CompletedFortify = 0;
        for (const auto& [Jid, Job] : Sim.scheduler().allJobs())
        {
            (void)Jid;
            if (Job.kind != devil::core::JobKind::Fortify) continue;
            if (Job.state == devil::core::JobState::Queued || Job.state == devil::core::JobState::Assigned)
            {
                ++ActiveFortify;
            }
            else if (Job.state == devil::core::JobState::Completed)
            {
                ++CompletedFortify;
            }
        }
        SyncWorldVisualsAfterCommand();
        return Finish(true, FString::Printf(TEXT("Auto-fortify queued %d new job(s) (active=%d, completed=%d)"),
            QueuedNow, ActiveFortify, CompletedFortify));
    }

    if (Cmd == TEXT("upgrade_wall"))
    {
        if (Tokens.Num() < 3 || !Tokens[1].IsNumeric() || !Tokens[2].IsNumeric())
        {
            return Finish(false, TEXT("Usage: upgrade_wall <x> <y>"));
        }
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        if (!Sim.grid().inBounds(X, Y))
        {
            return Finish(false, FString::Printf(TEXT("Tile (%d, %d) out of bounds"), X, Y));
        }
        bOk = SimSub->QueueWallUpgrade(X, Y);
        SyncWorldVisualsAfterCommand();
        return Finish(bOk, bOk
            ? FString::Printf(TEXT("Queued wall fortify/upgrade at (%d, %d)"), X, Y)
            : FString::Printf(TEXT("Tile (%d, %d) cannot be fortified or upgraded"), X, Y));
    }

    if (Cmd == TEXT("gold"))
    {
        if (Tokens.Num() < 2)
        {
            return Finish(false, TEXT("Usage: gold <amount>"));
        }
        const int64 Amount = FCString::Atoi64(*Tokens[1]);
        if (Amount == 0)
        {
            return Finish(false, TEXT("Usage: gold <nonzero amount>"));
        }
        if (Amount > 0)
        {
            Sim.economy().add(devil::core::ResourceType::Gold, Amount * devil::core::kMilliScale);
        }
        else
        {
            const int64 CurMilli = Sim.economy().getBalance(devil::core::ResourceType::Gold);
            const int64 SpendMilli = FMath::Min(CurMilli, (-Amount) * devil::core::kMilliScale);
            if (SpendMilli > 0)
            {
                Sim.economy().spend(devil::core::ResourceType::Gold, SpendMilli);
            }
        }
        const int64 NewGold = Sim.economy().getBalance(devil::core::ResourceType::Gold) / devil::core::kMilliScale;
        return Finish(true, FString::Printf(TEXT("Gold adjusted by %+lld -> %lldG"), Amount, NewGold));
    }

    if (Cmd == TEXT("craft_door"))
    {
        const bool bRes = SimSub->GetSim().craftDoor();
        return Finish(bRes, bRes ? TEXT("Crafted Door in Workshop.") : TEXT("Need Workshop (Forge), 100G + 40 Ore."));
    }
    if (Cmd == TEXT("craft_trap"))
    {
        const bool bRes = SimSub->GetSim().craftTrap(devil::core::TrapKind::Spike);
        return Finish(bRes, bRes ? TEXT("Crafted Spike Trap in Workshop.") : TEXT("Need Workshop (Forge), 80G + 30 Ore."));
    }
    if (Cmd == TEXT("place_door") && Tokens.Num() >= 3)
    {
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        const bool bRes = SimSub->GetSim().placeDoor({X, Y});
        return Finish(bRes, bRes ? TEXT("Placed Door.") : TEXT("Failed to place Door."));
    }
    if (Cmd == TEXT("lock_door") && Tokens.Num() >= 3)
    {
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        const bool bRes = SimSub->GetSim().toggleDoorLock({X, Y});
        return Finish(bRes, bRes ? TEXT("Toggled Door lock.") : TEXT("No Door at tile."));
    }
    if (Cmd == TEXT("upgrade_door") && Tokens.Num() >= 3)
    {
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        const bool bRes = SimSub->GetSim().upgradeDoor({X, Y});
        return Finish(bRes, bRes ? TEXT("Upgraded Door.") : TEXT("Failed to upgrade Door."));
    }
    if (Cmd == TEXT("place_trap") && Tokens.Num() >= 3)
    {
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        const bool bRes = SimSub->GetSim().placeTrap(devil::core::TrapKind::Spike, {X, Y});
        return Finish(bRes, bRes ? TEXT("Placed Spike Trap.") : TEXT("Failed to place Spike Trap."));
    }
    if (Cmd == TEXT("damage_door") && Tokens.Num() >= 4)
    {
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        const int32 Dmg = FCString::Atoi(*Tokens[3]);
        const bool bRes = SimSub->GetSim().damageDoor({X, Y}, Dmg);
        return Finish(bRes, bRes ? TEXT("Damaged Door (alert emitted).") : TEXT("No Door at tile."));
    }
    if (Cmd == TEXT("damage_wall") && Tokens.Num() >= 4)
    {
        const int32 X = FCString::Atoi(*Tokens[1]);
        const int32 Y = FCString::Atoi(*Tokens[2]);
        const int32 Dmg = FCString::Atoi(*Tokens[3]);
        const bool bRes = SimSub->GetSim().damageWallAt({X, Y}, Dmg);
        return Finish(bRes, bRes ? TEXT("Damaged Wall (alert emitted).") : TEXT("No damageable wall at tile."));
    }
    if (Cmd == TEXT("test_alert"))
    {
        SimSub->GetSim().emitAttackAlert(
            devil::core::AttackAlertKind::DungeonUnderAttack,
            SimSub->GetSim().genReport().heartCoord,
            "YOUR DUNGEON IS UNDER ATTACK!");
        return Finish(true, TEXT("Emitted sinister Dungeon Under Attack alert."));
    }

    if (Cmd == TEXT("res"))
    {
        if (Tokens.Num() < 3 || !Tokens[1].IsNumeric() || !Tokens[2].IsNumeric())
        {
            return Finish(false, TEXT("Usage: res <W> <H> [w|f]"));
        }
        const int32 W = FCString::Atoi(*Tokens[1]);
        const int32 H = FCString::Atoi(*Tokens[2]);
        if (W < 640 || H < 480 || W > 16384 || H > 16384)
        {
            return Finish(false, TEXT("Resolution out of range (require W >= 640, H >= 480)."));
        }

        bool bFullscreen = false;
        if (Tokens.Num() >= 4)
        {
            const FString Mode = Tokens[3].ToLower();
            if (Mode == TEXT("f") || Mode == TEXT("fullscreen"))
            {
                bFullscreen = true;
            }
            else if (Mode == TEXT("w") || Mode == TEXT("windowed"))
            {
                bFullscreen = false;
            }
            else
            {
                return Finish(false, TEXT("Usage: res <W> <H> [w|f]"));
            }
        }
        else
        {
            int32 DesktopW = 1920;
            int32 DesktopH = 1080;
            if (FSlateApplication::IsInitialized())
            {
                FDisplayMetrics Metrics;
                FSlateApplication::Get().GetDisplayMetrics(Metrics);
                if (Metrics.PrimaryDisplayWidth > 0 && Metrics.PrimaryDisplayHeight > 0)
                {
                    DesktopW = Metrics.PrimaryDisplayWidth;
                    DesktopH = Metrics.PrimaryDisplayHeight;
                }
            }
            else if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
            {
                const FIntPoint Desk = GUS->GetDesktopResolution();
                if (Desk.X > 0 && Desk.Y > 0)
                {
                    DesktopW = Desk.X;
                    DesktopH = Desk.Y;
                }
            }
            bFullscreen = (W >= DesktopW || H >= DesktopH);
        }

        if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
        {
            GUS->SetScreenResolution(FIntPoint(W, H));
            GUS->SetFullscreenMode(bFullscreen ? EWindowMode::Fullscreen : EWindowMode::Windowed);
            GUS->ApplyResolutionSettings(false);
        }
        if (GEngine && World)
        {
            const FString ExecCmd = FString::Printf(TEXT("r.SetRes %dx%d%s"), W, H, bFullscreen ? TEXT("f") : TEXT("w"));
            GEngine->Exec(World, *ExecCmd);
        }

        return Finish(true, FString::Printf(TEXT("Resolution set to %dx%d (%s)"),
            W, H, bFullscreen ? TEXT("fullscreen") : TEXT("windowed")));
    }

    if (Cmd == TEXT("dpi_probe"))
    {
        if (Tokens.Num() < 3 || !Tokens[1].IsNumeric() || !Tokens[2].IsNumeric())
        {
            return Finish(false, TEXT("Usage: dpi_probe <W> <H>"));
        }
        const int32 W = FCString::Atoi(*Tokens[1]);
        const int32 H = FCString::Atoi(*Tokens[2]);
        if (W < 320 || H < 240)
        {
            return Finish(false, TEXT("Resolution out of range for dpi_probe (require W >= 320, H >= 240)."));
        }
        const UUserInterfaceSettings* UISettings = GetDefault<UUserInterfaceSettings>();
        const float Scale = UISettings ? UISettings->GetDPIScaleBasedOnSize(FIntPoint(W, H)) : 1.0f;
        const float SafeScale = FMath::Max(0.01f, Scale);
        const float VirtualW = static_cast<float>(W) / SafeScale;
        const float VirtualH = static_cast<float>(H) / SafeScale;
        const bool bTopBarFits = (VirtualW >= 1662.0f);
        return Finish(bTopBarFits, FString::Printf(
            TEXT("dpi_probe %dx%d scale=%.3f virtualW=%.1f virtualH=%.1f topBarBudget=1662 fits=%s"),
            W, H, Scale, VirtualW, VirtualH, bTopBarFits ? TEXT("true") : TEXT("false")));
    }

    if (Cmd == TEXT("shot") && Tokens.Num() >= 2)
    {
        const FString OutPath = Tokens[1].TrimStartAndEnd();
        FScreenshotRequest::RequestScreenshot(OutPath, true, false);
        return Finish(true, FString::Printf(TEXT("Requested screenshot -> %s"), *OutPath));
    }

    return Finish(false, FString::Printf(TEXT("Unknown command '%s'. Type 'help' for commands."), *Cmd));
}
