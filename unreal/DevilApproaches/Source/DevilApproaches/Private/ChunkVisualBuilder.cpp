#include "ChunkVisualBuilder.h"
#include "DungeonPlayerController.h"
#include "DungeonSimSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
    constexpr int32 kMaxActiveCrumbleShards = 150;
    constexpr int32 kMaxWallLanternLights = 28;
    constexpr float kCrumbleLifetimeSeconds = 1.20f;
    constexpr float kCrumbleFadeOutSeconds = 0.45f;

    const TCHAR* kPathWallVarA     = TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_WALL_DIRT_VAR_A/ENV_WALL_DIRT_VAR_A/StaticMeshes/ENV_WALL_DIRT_VAR_A.ENV_WALL_DIRT_VAR_A");
    const TCHAR* kPathWallVarB     = TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_WALL_DIRT_VAR_B/ENV_WALL_DIRT_VAR_B/StaticMeshes/ENV_WALL_DIRT_VAR_B.ENV_WALL_DIRT_VAR_B");
    const TCHAR* kPathWallFort     = TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_WALL_FORTIFIED/ENV_WALL_FORTIFIED/StaticMeshes/ENV_WALL_FORTIFIED.ENV_WALL_FORTIFIED");
    const TCHAR* kPathBasaltPillar = TEXT("/Game/DevilApproaches/Meshes/ENV_BASALT_PILLAR_01/ENV_BASALT_PILLAR_01/StaticMeshes/ENV_BASALT_PILLAR_01.ENV_BASALT_PILLAR_01");
    const TCHAR* kPathOreVein      = TEXT("/Game/DevilApproaches/Meshes/ENV_ORE_VEIN_01/ENV_ORE_VEIN_01/StaticMeshes/ENV_ORE_VEIN_01.ENV_ORE_VEIN_01");

    const TCHAR* kPathFloorClaimed      = TEXT("/Game/DevilApproaches/Materials/M_Floor_Claimed.M_Floor_Claimed");
    const TCHAR* kPathFloorUnclaimed    = TEXT("/Game/DevilApproaches/Materials/M_Floor_Unclaimed.M_Floor_Unclaimed");
    const TCHAR* kPathFloorEnemy        = TEXT("/Game/DevilApproaches/Materials/M_Floor_Enemy.M_Floor_Enemy");
    const TCHAR* kPathFloorHeartChannel = TEXT("/Game/DevilApproaches/Materials/M_Floor_HeartChannel.M_Floor_HeartChannel");
    const TCHAR* kPathWallBasalt     = TEXT("/Game/DevilApproaches/Materials/M_Wall_Basalt.M_Wall_Basalt");
    const TCHAR* kPathWallFortified  = TEXT("/Game/DevilApproaches/Materials/M_Wall_Fortified.M_Wall_Fortified");
    const TCHAR* kPathFortifiedIron  = TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_WALL_FORTIFIED/ENV_WALL_FORTIFIED/Materials/M_Fortified_Iron.M_Fortified_Iron");
    const TCHAR* kPathHoverEmissive  = TEXT("/Game/DevilApproaches/Materials/M_Hover_Emissive.M_Hover_Emissive");
    const TCHAR* kPathQueueTick      = TEXT("/Game/DevilApproaches/Materials/M_QueueTick_Emissive.M_QueueTick_Emissive");

    UMaterialInstanceDynamic* CreateEmissiveDyn(UObject* Outer, UMaterialInterface* BaseMat, const FLinearColor& Color, float Boost, float Opacity = 1.0f, bool bSetOpacity = false)
    {
        if (!BaseMat) return nullptr;
        UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(BaseMat, Outer);
        if (Dyn)
        {
            Dyn->SetVectorParameterValue(TEXT("Color"), Color);
            Dyn->SetScalarParameterValue(TEXT("EmissiveBoost"), Boost);
            if (bSetOpacity)
            {
                Dyn->SetScalarParameterValue(TEXT("Opacity"), Opacity);
            }
        }
        return Dyn;
    }

    FLinearColor RoomLightColor(devil::core::RoomType Type)
    {
        switch (Type)
        {
            case devil::core::RoomType::Treasury:        return FLinearColor(1.00f, 0.78f, 0.24f); // Gold
            case devil::core::RoomType::Stockpile:       return FLinearColor(0.88f, 0.56f, 0.24f); // Bronze Crate
            case devil::core::RoomType::Lair:            return FLinearColor(1.00f, 0.50f, 0.16f); // Warm Amber
            case devil::core::RoomType::AnimalPen:       return FLinearColor(0.36f, 0.85f, 0.30f); // Moss Green
            case devil::core::RoomType::TrainingChamber: return FLinearColor(0.95f, 0.20f, 0.16f); // Oxblood
            case devil::core::RoomType::Archive:         return FLinearColor(0.28f, 0.55f, 1.00f); // Arcane Blue
            case devil::core::RoomType::DungeonHeart:    return FLinearColor(0.95f, 0.18f, 0.14f); // Heart Crimson
            default:                                     return FLinearColor(0.85f, 0.65f, 0.45f);
        }
    }

    uint64 HashCombineU64(uint64 Seed, uint64 Value)
    {
        Seed ^= Value + 0x9e3779b97f4a7c15ULL + (Seed << 6) + (Seed >> 2);
        return Seed;
    }

    uint64 ComputeRoomsSignature(const devil::core::RoomGraph& Rooms)
    {
        uint64 Sig = static_cast<uint64>(Rooms.roomCount());
        for (const auto& [Rid, Room] : Rooms.allRooms())
        {
            Sig = HashCombineU64(Sig, static_cast<uint64>(Rid));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Room.type));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Room.owner));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Room.level));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Room.condition));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Room.cells.size()));
            for (const auto& Cell : Room.cells)
            {
                Sig = HashCombineU64(Sig, (static_cast<uint64>(static_cast<uint32>(Cell.x)) << 32) | static_cast<uint32>(Cell.y));
            }
        }
        return Sig;
    }

    uint64 ComputeActiveJobsSignature(const devil::core::JobScheduler& Scheduler)
    {
        uint64 Sig = 0;
        uint64 Count = 0;
        for (const auto& [Jid, Job] : Scheduler.allJobs())
        {
            if (Job.state != devil::core::JobState::Queued && Job.state != devil::core::JobState::Assigned)
            {
                continue;
            }
            ++Count;
            Sig = HashCombineU64(Sig, static_cast<uint64>(Jid));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Job.state));
            Sig = HashCombineU64(Sig, static_cast<uint64>(Job.kind));
            Sig = HashCombineU64(Sig, (static_cast<uint64>(static_cast<uint32>(Job.target.x)) << 32) | static_cast<uint32>(Job.target.y));
        }
        return HashCombineU64(Sig, Count);
    }

    bool IsWallTileForHighlight(devil::core::Material Mat, devil::core::Visibility Vis)
    {
        return Mat == devil::core::Material::Bedrock ||
               Mat == devil::core::Material::SolidRock ||
               Mat == devil::core::Material::Dirt ||
               Mat == devil::core::Material::OreVein ||
               Mat == devil::core::Material::GoldSeam ||
               Vis == devil::core::Visibility::Unexplored;
    }

    bool OccludesHoverWallFace(const devil::core::WorldGrid& Grid, int32 X, int32 Y)
    {
        if (!Grid.inBounds(X, Y)) return false;
        const auto Mat = Grid.getMaterial(X, Y);
        const auto Vis = Grid.getVisibility(X, Y);
        // A revealed ore/gold deposit sits on a floor slab. The fog cap of an
        // unexplored square still covers everything below it.
        return Vis == devil::core::Visibility::Unexplored ||
            (Mat != devil::core::Material::OreVein && Mat != devil::core::Material::GoldSeam && IsWallTileForHighlight(Mat, Vis));
    }
}

AChunkVisualBuilder::AChunkVisualBuilder()
{
    PrimaryActorTick.bCanEverTick = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    FloorGoldInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("FloorGoldInstances"));
    FloorGoldInstances->SetupAttachment(RootComponent);
    FloorGoldInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FloorGoldInstances->SetCastShadow(false);

    HoverReticleComp = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("HoverReticleComp"));
    HoverReticleComp->SetupAttachment(RootComponent);
    HoverReticleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HoverReticleComp->SetCastShadow(false);

    HoverFaceComp = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("HoverFaceComp"));
    HoverFaceComp->SetupAttachment(RootComponent);
    HoverFaceComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HoverFaceComp->SetCastShadow(false);

    QueuedJobInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("QueuedJobInstances"));
    QueuedJobInstances->SetupAttachment(RootComponent);
    QueuedJobInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    QueuedJobInstances->SetCastShadow(false);

    DragSelectInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("DragSelectInstances"));
    DragSelectInstances->SetupAttachment(RootComponent);
    DragSelectInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DragSelectInstances->SetCastShadow(false);

    SelectedRoomInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("SelectedRoomInstances"));
    SelectedRoomInstances->SetupAttachment(RootComponent);
    SelectedRoomInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SelectedRoomInstances->SetCastShadow(false);

    WaterSurfaceInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("WaterSurfaceInstances"));
    WaterSurfaceInstances->SetupAttachment(RootComponent);
    WaterSurfaceInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WaterSurfaceInstances->SetCastShadow(false);

    DoorInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("DoorInstances"));
    DoorInstances->SetupAttachment(RootComponent);
    DoorInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DoorInstances->SetCastShadow(true);

    DoorLockedInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("DoorLockedInstances"));
    DoorLockedInstances->SetupAttachment(RootComponent);
    DoorLockedInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DoorLockedInstances->SetCastShadow(false);

    TrapInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("TrapInstances"));
    TrapInstances->SetupAttachment(RootComponent);
    TrapInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TrapInstances->SetCastShadow(false);

    EnemyPortalInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("EnemyPortalInstances"));
    EnemyPortalInstances->SetupAttachment(RootComponent);
    EnemyPortalInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    EnemyPortalInstances->SetCastShadow(false);

    BossNodeInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("BossNodeInstances"));
    BossNodeInstances->SetupAttachment(RootComponent);
    BossNodeInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BossNodeInstances->SetCastShadow(false);
}

void AChunkVisualBuilder::BeginPlay()
{
    Super::BeginPlay();
    EnsureCachedMaterials();
}

void AChunkVisualBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ClearCrumbleShards();
    ClearWallLanternLights();

    for (auto& Pair : RoomLights)
    {
        if (Pair.Value && IsValid(Pair.Value))
        {
            Pair.Value->Destroy();
        }
    }
    RoomLights.Empty();

    Super::EndPlay(EndPlayReason);
}

void AChunkVisualBuilder::EnsureCachedMaterials()
{
    if (bMaterialsCached) return;

    CachedCubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    CachedSphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    if (!DirtWallMesh || DirtWallMesh == CachedCubeMesh)
    {
        if (UStaticMesh* VarA = LoadObject<UStaticMesh>(nullptr, kPathWallVarA))
        {
            DirtWallMesh = VarA;
        }
    }
    if (!DirtWallVarBMesh)
    {
        DirtWallVarBMesh = LoadObject<UStaticMesh>(nullptr, kPathWallVarB);
    }
    if (!FortifiedWallMesh)
    {
        FortifiedWallMesh = LoadObject<UStaticMesh>(nullptr, kPathWallFort);
    }
    if (!BasaltPillarMesh)
    {
        BasaltPillarMesh = LoadObject<UStaticMesh>(nullptr, kPathBasaltPillar);
    }
    if (!OreVeinMesh)
    {
        OreVeinMesh = LoadObject<UStaticMesh>(nullptr, kPathOreVein);
    }
    if (!SolidRockMesh)
    {
        SolidRockMesh = CachedCubeMesh;
    }
    if (!FloorTileMesh)
    {
        FloorTileMesh = CachedCubeMesh;
    }

    if (CachedCubeMesh)
    {
        HoverReticleComp->SetStaticMesh(CachedCubeMesh);
        HoverFaceComp->SetStaticMesh(CachedCubeMesh);
        QueuedJobInstances->SetStaticMesh(CachedCubeMesh);
        DragSelectInstances->SetStaticMesh(CachedCubeMesh);
        SelectedRoomInstances->SetStaticMesh(CachedCubeMesh);
        WaterSurfaceInstances->SetStaticMesh(CachedCubeMesh);
        DoorInstances->SetStaticMesh(CachedCubeMesh);
        DoorLockedInstances->SetStaticMesh(CachedCubeMesh);
        TrapInstances->SetStaticMesh(CachedCubeMesh);
        EnemyPortalInstances->SetStaticMesh(CachedCubeMesh);
        BossNodeInstances->SetStaticMesh(CachedCubeMesh);
    }

    if (CachedSphereMesh || CachedCubeMesh)
    {
        FloorGoldInstances->SetStaticMesh(CachedSphereMesh ? CachedSphereMesh : CachedCubeMesh);
    }

    FloorClaimedPBR      = LoadObject<UMaterialInterface>(nullptr, kPathFloorClaimed);
    if (FloorClaimedPBR)
    {
        FloorClaimedDyn = UMaterialInstanceDynamic::Create(FloorClaimedPBR, this);
    }
    FloorUnclaimedPBR    = LoadObject<UMaterialInterface>(nullptr, kPathFloorUnclaimed);
    FloorEnemyPBR        = LoadObject<UMaterialInterface>(nullptr, kPathFloorEnemy);
    FloorHeartChannelPBR = LoadObject<UMaterialInterface>(nullptr, kPathFloorHeartChannel);
    WallBasaltPBR     = LoadObject<UMaterialInterface>(nullptr, kPathWallBasalt);
    WallFortifiedPBR  = LoadObject<UMaterialInterface>(nullptr, kPathWallFortified);
    FortifiedTier3Mat = LoadObject<UMaterialInterface>(nullptr, kPathFortifiedIron);
    if (WallBasaltPBR)
    {
        FortifiedTier1Mat = UMaterialInstanceDynamic::Create(WallBasaltPBR, this);
        if (FortifiedTier1Mat) FortifiedTier1Mat->SetScalarParameterValue(TEXT("UVScale"), 1.25f);
    }
    if (WallFortifiedPBR)
    {
        FortifiedTier2Mat = UMaterialInstanceDynamic::Create(WallFortifiedPBR, this);
        if (FortifiedTier2Mat) FortifiedTier2Mat->SetScalarParameterValue(TEXT("UVScale"), 1.15f);
        if (!FortifiedTier3Mat)
        {
            UMaterialInstanceDynamic* Tier3Fallback = UMaterialInstanceDynamic::Create(WallFortifiedPBR, this);
            if (Tier3Fallback) Tier3Fallback->SetScalarParameterValue(TEXT("UVScale"), 1.45f);
            FortifiedTier3Mat = Tier3Fallback;
        }
    }

    UMaterialInterface* HoverBaseMat = LoadObject<UMaterialInterface>(nullptr, kPathHoverEmissive);
    UMaterialInterface* QueueTickBaseMat = LoadObject<UMaterialInterface>(nullptr, kPathQueueTick);

    if (QueueTickBaseMat)
    {
        FogMat          = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(0.010f, 0.010f, 0.016f), 0.0f);
        BedrockMat      = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(0.045f, 0.055f, 0.085f), 0.15f);
        FloorGoldMat    = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(1.00f, 0.78f, 0.14f), 1.45f);
        SelectedRoomMat = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(0.18f, 0.92f, 1.00f), 1.85f);
        QueuedJobMat    = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(0.86f, 0.64f, 0.16f), 1.80f);
        DragSelectMat   = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(1.00f, 0.56f, 0.14f), 2.10f);
    }

    if (HoverBaseMat)
    {
        HoverMat        = CreateEmissiveDyn(this, HoverBaseMat, FLinearColor(1.00f, 0.74f, 0.20f), 0.65f, 0.20f, true);
        HoverFaceMat    = CreateEmissiveDyn(this, HoverBaseMat, FLinearColor(1.00f, 0.70f, 0.18f), 0.85f, 0.14f, true);
        WaterSurfaceMat = CreateEmissiveDyn(this, HoverBaseMat, FLinearColor(0.08f, 0.34f, 0.44f), 0.42f, 0.58f, true);
    }

    if (QueueTickBaseMat)
    {
        DoorLockedMat = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(0.95f, 0.14f, 0.10f), 2.20f);
        TrapMat       = CreateEmissiveDyn(this, QueueTickBaseMat, FLinearColor(0.82f, 0.38f, 0.12f), 0.95f);
    }

    if (FloorGoldMat)    FloorGoldInstances->SetMaterial(0, FloorGoldMat);
    if (HoverMat)        HoverReticleComp->SetMaterial(0, HoverMat);
    if (HoverFaceMat)    HoverFaceComp->SetMaterial(0, HoverFaceMat);
    if (QueuedJobMat)    QueuedJobInstances->SetMaterial(0, QueuedJobMat);
    if (DragSelectMat)   DragSelectInstances->SetMaterial(0, DragSelectMat);
    if (SelectedRoomMat) SelectedRoomInstances->SetMaterial(0, SelectedRoomMat);
    if (WaterSurfaceMat) WaterSurfaceInstances->SetMaterial(0, WaterSurfaceMat);
    if (FortifiedTier3Mat ? FortifiedTier3Mat : WallFortifiedPBR)
    {
        DoorInstances->SetMaterial(0, FortifiedTier3Mat ? FortifiedTier3Mat : WallFortifiedPBR);
    }
    if (DoorLockedMat)   DoorLockedInstances->SetMaterial(0, DoorLockedMat);
    if (TrapMat)         TrapInstances->SetMaterial(0, TrapMat);
    if (DoorLockedMat)   EnemyPortalInstances->SetMaterial(0, DoorLockedMat);
    if (HoverMat)        BossNodeInstances->SetMaterial(0, HoverMat);

    bMaterialsCached = true;
}

FChunkHISMSet& AChunkVisualBuilder::GetOrCreateChunkHISMs(const FIntPoint& ChunkKey)
{
    if (FChunkHISMSet* Existing = ChunkHISMs.Find(ChunkKey))
    {
        return *Existing;
    }

    FChunkHISMSet NewSet;
    auto CreateChunkHISM = [this, &ChunkKey](const TCHAR* Prefix, bool bBlockVisibility, bool bCastShadow) -> UHierarchicalInstancedStaticMeshComponent*
    {
        const FName BaseName(*FString::Printf(TEXT("%s_%d_%d"), Prefix, ChunkKey.X, ChunkKey.Y));
        const FName CompName = MakeUniqueObjectName(this, UHierarchicalInstancedStaticMeshComponent::StaticClass(), BaseName);
        UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, CompName);
        if (!Comp) return nullptr;

        Comp->SetupAttachment(RootComponent);
        if (bBlockVisibility)
        {
            Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Comp->SetCollisionResponseToAllChannels(ECR_Ignore);
            Comp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        }
        else
        {
            Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        Comp->SetCastShadow(bCastShadow);
        Comp->RegisterComponent();
        return Comp;
    };

    NewSet.WallInstances           = CreateChunkHISM(TEXT("ChunkWallVarA"), true, true);
    NewSet.WallVarBInstances       = CreateChunkHISM(TEXT("ChunkWallVarB"), true, true);
    NewSet.FortifiedTier1Instances = CreateChunkHISM(TEXT("ChunkWallFortifiedTier1"), true, true);
    NewSet.FortifiedTier2Instances = CreateChunkHISM(TEXT("ChunkWallFortifiedTier2"), true, true);
    NewSet.FortifiedTier3Instances = CreateChunkHISM(TEXT("ChunkWallFortifiedTier3"), true, true);
    NewSet.FortifiedTrimInstances  = CreateChunkHISM(TEXT("ChunkWallFortifiedTrim"), false, false);
    NewSet.FortifiedCrownInstances = CreateChunkHISM(TEXT("ChunkWallFortifiedCrown"), false, false);
    NewSet.SolidRockInstances      = CreateChunkHISM(TEXT("ChunkSolidRock"), true, true);
    NewSet.BedrockInstances        = CreateChunkHISM(TEXT("ChunkBedrock"), true, true);
    NewSet.GoldSeamInstances       = CreateChunkHISM(TEXT("ChunkGoldSeam"), true, true);
    NewSet.FloorInstances          = CreateChunkHISM(TEXT("ChunkFloorPlayer"), true, true);
    NewSet.UnclaimedFloorInstances = CreateChunkHISM(TEXT("ChunkFloorUnclaimed"), true, true);
    NewSet.EnemyFloorInstances     = CreateChunkHISM(TEXT("ChunkFloorEnemy"), true, true);
    NewSet.HazardFloorInstances    = CreateChunkHISM(TEXT("ChunkFloorHazard"), true, true);
    NewSet.FogInstances            = CreateChunkHISM(TEXT("ChunkFog"), false, false);
    NewSet.OreInstances            = CreateChunkHISM(TEXT("ChunkOre"), true, true);
    NewSet.RoomTreasuryInstances   = CreateChunkHISM(TEXT("ChunkRoomTreasury"), true, true);
    NewSet.RoomStockpileInstances  = CreateChunkHISM(TEXT("ChunkRoomStockpile"), true, true);
    NewSet.RoomLairInstances       = CreateChunkHISM(TEXT("ChunkRoomLair"), true, true);
    NewSet.RoomPenInstances        = CreateChunkHISM(TEXT("ChunkRoomPen"), true, true);
    NewSet.RoomTrainingInstances   = CreateChunkHISM(TEXT("ChunkRoomTraining"), true, true);
    NewSet.RoomArchiveInstances    = CreateChunkHISM(TEXT("ChunkRoomArchive"), true, true);
    NewSet.RoomHeartInstances      = CreateChunkHISM(TEXT("ChunkRoomHeart"), true, false);

    ConfigureChunkHISMs(NewSet);
    return ChunkHISMs.Add(ChunkKey, NewSet);
}

void AChunkVisualBuilder::ConfigureChunkHISMs(FChunkHISMSet& Set)
{
    UStaticMesh* ActiveWallA = DirtWallMesh ? DirtWallMesh : (SolidRockMesh ? SolidRockMesh : CachedCubeMesh);
    UStaticMesh* ActiveWallB = DirtWallVarBMesh ? DirtWallVarBMesh : ActiveWallA;
    UStaticMesh* ActiveFortWall = FortifiedWallMesh ? FortifiedWallMesh : ActiveWallA;
    UStaticMesh* ActiveTrimMesh = (FortifiedWallMesh && FortifiedWallMesh->GetName() != TEXT("Cube")) ? ActiveFortWall : ActiveWallB;
    UStaticMesh* ActiveCrownMesh = CachedCubeMesh ? CachedCubeMesh : ActiveFortWall;
    UStaticMesh* ActiveSolidRock = SolidRockMesh ? SolidRockMesh : CachedCubeMesh;
    UStaticMesh* ActiveFloor = FloorTileMesh ? FloorTileMesh : CachedCubeMesh;
    UStaticMesh* ActiveOre = OreVeinMesh ? OreVeinMesh : CachedCubeMesh;
    UStaticMesh* ActiveFog = CachedCubeMesh ? CachedCubeMesh : ActiveWallA;

    const bool bOreIsCube = ActiveOre && ActiveOre->GetName() == TEXT("Cube");

    auto ApplyMeshAndMat = [](UHierarchicalInstancedStaticMeshComponent* Comp, UStaticMesh* Mesh, UMaterialInterface* Mat, bool bApplyMat)
    {
        if (!Comp) return;
        if (Mesh && Comp->GetStaticMesh() != Mesh)
        {
            Comp->SetStaticMesh(Mesh);
        }
        if (bApplyMat && Mat && Comp->GetMaterial(0) != Mat)
        {
            Comp->SetMaterial(0, Mat);
        }
    };

    UMaterialInterface* ActiveFloorClaimed = FloorClaimedDyn ? static_cast<UMaterialInterface*>(FloorClaimedDyn) : FloorClaimedPBR;
    UMaterialInterface* ActiveTier1Mat = FortifiedTier1Mat ? static_cast<UMaterialInterface*>(FortifiedTier1Mat) : WallBasaltPBR;
    UMaterialInterface* ActiveTier2Mat = FortifiedTier2Mat ? static_cast<UMaterialInterface*>(FortifiedTier2Mat) : WallFortifiedPBR;
    UMaterialInterface* ActiveTier3Mat = FortifiedTier3Mat ? FortifiedTier3Mat : ActiveTier2Mat;

    ApplyMeshAndMat(Set.WallInstances,           ActiveWallA,     WallBasaltPBR,     WallBasaltPBR != nullptr);
    ApplyMeshAndMat(Set.WallVarBInstances,       ActiveWallB,     WallBasaltPBR,     WallBasaltPBR != nullptr);
    ApplyMeshAndMat(Set.FortifiedTier1Instances, ActiveWallB,     ActiveTier1Mat,    ActiveTier1Mat != nullptr);
    ApplyMeshAndMat(Set.FortifiedTier2Instances, ActiveFortWall,  ActiveTier2Mat,    ActiveTier2Mat != nullptr);
    ApplyMeshAndMat(Set.FortifiedTier3Instances, ActiveFortWall,  ActiveTier3Mat,    ActiveTier3Mat != nullptr);
    ApplyMeshAndMat(Set.FortifiedTrimInstances,  ActiveTrimMesh,  ActiveTier3Mat,    ActiveTier3Mat != nullptr);
    ApplyMeshAndMat(Set.FortifiedCrownInstances, ActiveCrownMesh, FloorGoldMat ? static_cast<UMaterialInterface*>(FloorGoldMat) : ActiveTier3Mat, true);
    ApplyMeshAndMat(Set.SolidRockInstances,      ActiveSolidRock, WallBasaltPBR,     WallBasaltPBR != nullptr);
    ApplyMeshAndMat(Set.BedrockInstances,        ActiveSolidRock, BedrockMat ? static_cast<UMaterialInterface*>(BedrockMat) : WallFortifiedPBR, true);
    ApplyMeshAndMat(Set.GoldSeamInstances,       ActiveOre,       FloorGoldMat,      FloorGoldMat != nullptr);

    ApplyMeshAndMat(Set.FloorInstances,          ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.UnclaimedFloorInstances, ActiveFloor,     FloorUnclaimedPBR, FloorUnclaimedPBR != nullptr);
    ApplyMeshAndMat(Set.EnemyFloorInstances,     ActiveFloor,     FloorEnemyPBR,     FloorEnemyPBR != nullptr);
    ApplyMeshAndMat(Set.HazardFloorInstances,    ActiveFloor,     FloorEnemyPBR,     FloorEnemyPBR != nullptr);

    ApplyMeshAndMat(Set.FogInstances,            ActiveFog,       FogMat,            FogMat != nullptr);
    ApplyMeshAndMat(Set.OreInstances,            ActiveOre,       WallBasaltPBR,     bOreIsCube && WallBasaltPBR != nullptr);

    ApplyMeshAndMat(Set.RoomTreasuryInstances,   ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.RoomStockpileInstances,  ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.RoomLairInstances,       ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.RoomPenInstances,        ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.RoomTrainingInstances,   ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.RoomArchiveInstances,    ActiveFloor,     ActiveFloorClaimed, ActiveFloorClaimed != nullptr);
    ApplyMeshAndMat(Set.RoomHeartInstances,      ActiveFloor,     FloorHeartChannelPBR ? FloorHeartChannelPBR : ActiveFloorClaimed, (FloorHeartChannelPBR != nullptr || ActiveFloorClaimed != nullptr));
}

void AChunkVisualBuilder::ClearChunkHISMs(FChunkHISMSet& Set)
{
    if (Set.WallInstances)           Set.WallInstances->ClearInstances();
    if (Set.WallVarBInstances)       Set.WallVarBInstances->ClearInstances();
    if (Set.FortifiedTier1Instances) Set.FortifiedTier1Instances->ClearInstances();
    if (Set.FortifiedTier2Instances) Set.FortifiedTier2Instances->ClearInstances();
    if (Set.FortifiedTier3Instances) Set.FortifiedTier3Instances->ClearInstances();
    if (Set.FortifiedTrimInstances)  Set.FortifiedTrimInstances->ClearInstances();
    if (Set.FortifiedCrownInstances) Set.FortifiedCrownInstances->ClearInstances();
    if (Set.SolidRockInstances)      Set.SolidRockInstances->ClearInstances();
    if (Set.BedrockInstances)        Set.BedrockInstances->ClearInstances();
    if (Set.GoldSeamInstances)       Set.GoldSeamInstances->ClearInstances();
    if (Set.FloorInstances)          Set.FloorInstances->ClearInstances();
    if (Set.UnclaimedFloorInstances) Set.UnclaimedFloorInstances->ClearInstances();
    if (Set.EnemyFloorInstances)     Set.EnemyFloorInstances->ClearInstances();
    if (Set.HazardFloorInstances)    Set.HazardFloorInstances->ClearInstances();
    if (Set.FogInstances)            Set.FogInstances->ClearInstances();
    if (Set.OreInstances)            Set.OreInstances->ClearInstances();
    if (Set.RoomTreasuryInstances)   Set.RoomTreasuryInstances->ClearInstances();
    if (Set.RoomStockpileInstances)  Set.RoomStockpileInstances->ClearInstances();
    if (Set.RoomLairInstances)       Set.RoomLairInstances->ClearInstances();
    if (Set.RoomPenInstances)        Set.RoomPenInstances->ClearInstances();
    if (Set.RoomTrainingInstances)   Set.RoomTrainingInstances->ClearInstances();
    if (Set.RoomArchiveInstances)    Set.RoomArchiveInstances->ClearInstances();
    if (Set.RoomHeartInstances)      Set.RoomHeartInstances->ClearInstances();
}

void AChunkVisualBuilder::AddFrameBorderInstances(UHierarchicalInstancedStaticMeshComponent* Target, float CenterX, float CenterY, float Z, float TileCm, float Thickness, float Height)
{
    if (!Target) return;
    const float Half = TileCm * 0.48f;
    const float ScaleLen = (TileCm * 0.98f) / 100.0f;
    const float ScaleThick = FMath::Max(Thickness, 4.0f) / 100.0f;
    const float ScaleH = FMath::Max(Height, 6.0f) / 100.0f;

    Target->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX, CenterY + Half, Z), FVector(ScaleLen, ScaleThick, ScaleH)));
    Target->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX, CenterY - Half, Z), FVector(ScaleLen, ScaleThick, ScaleH)));
    Target->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX + Half, CenterY, Z), FVector(ScaleThick, ScaleLen, ScaleH)));
    Target->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX - Half, CenterY, Z), FVector(ScaleThick, ScaleLen, ScaleH)));
}

void AChunkVisualBuilder::AddCornerTickInstances(UHierarchicalInstancedStaticMeshComponent* Target, float CenterX, float CenterY, float Z, float TileCm)
{
    if (!Target) return;
    const float TickLen = (TileCm * 0.20f) / 100.0f;
    const float TickThick = 0.08f; // 8 cm wide
    const float TickH = 0.08f;     // 8 cm tall
    const float EdgeOff = TileCm * 0.44f;
    const float ArmOff = TileCm * 0.36f;

    for (const float Sx : {-1.0f, 1.0f})
    {
        for (const float Sy : {-1.0f, 1.0f})
        {
            Target->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX + Sx * ArmOff, CenterY + Sy * EdgeOff, Z), FVector(TickLen, TickThick, TickH)));
            Target->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX + Sx * EdgeOff, CenterY + Sy * ArmOff, Z), FVector(TickThick, TickLen, TickH)));
        }
    }
}

float AChunkVisualBuilder::HighlightZForTile(const devil::core::WorldGrid& Grid, int32 X, int32 Y, float FloorZ) const
{
    const devil::core::Material Mat = Grid.getMaterial(X, Y);
    const devil::core::Visibility Vis = Grid.getVisibility(X, Y);
    if (Vis == devil::core::Visibility::Unexplored)
    {
        return 248.0f;
    }
    if (IsWallTileForHighlight(Mat, Vis))
    {
        if (const devil::core::CellState* Cell = Grid.getCell(X, Y))
        {
            if (Cell->wallLevel >= 8)
            {
                return 264.0f;
            }
            if (Cell->wallLevel >= 4)
            {
                return 242.0f;
            }
        }
        return 226.0f;
    }
    return FloorZ;
}

void AChunkVisualBuilder::SyncFromSubsystem()
{
    UGameInstance* GI = GetGameInstance();
    if (!GI) return;
    UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>();
    if (!SimSub) return;

    EnsureCachedMaterials();

    devil::core::CampaignSim& Sim = SimSub->GetSim();
    const devil::core::WorldGrid& Grid = Sim.grid();
    const devil::core::RoomGraph& Rooms = Sim.rooms();

    const bool bFullRebuild = Sim.consumeVisualFullRebuild() || !bInitialSyncDone;
    const std::set<devil::core::ChunkCoord> DirtyChunks = Sim.consumeVisualDirtyChunks();

    const int32 Width = Grid.width();
    const int32 Height = Grid.height();
    const int32 Cxs = (Width + devil::core::kChunkSize - 1) / devil::core::kChunkSize;
    const int32 Cys = (Height + devil::core::kChunkSize - 1) / devil::core::kChunkSize;
    const float TileCm = static_cast<float>(Grid.tileSizeCm());

    if (bFullRebuild)
    {
        ClearCrumbleShards();
        ClearWallLanternLights();

        CachedGridWidth = Width;
        CachedGridHeight = Height;
        LastTileMaterials.SetNumUninitialized(Width * Height);
        for (int32 y = 0; y < Height; ++y)
        {
            for (int32 x = 0; x < Width; ++x)
            {
                LastTileMaterials[y * Width + x] = Grid.getMaterial(x, y);
            }
        }

        TArray<FIntPoint> StaleChunks;
        for (auto& Pair : ChunkHISMs)
        {
            if (Pair.Key.X < 0 || Pair.Key.X >= Cxs || Pair.Key.Y < 0 || Pair.Key.Y >= Cys)
            {
                StaleChunks.Add(Pair.Key);
            }
        }
        for (const FIntPoint& Key : StaleChunks)
        {
            FChunkHISMSet& Set = ChunkHISMs[Key];
            auto DestroyComp = [](UHierarchicalInstancedStaticMeshComponent* Comp)
            {
                if (Comp && IsValid(Comp)) Comp->DestroyComponent();
            };
            DestroyComp(Set.WallInstances);
            DestroyComp(Set.WallVarBInstances);
            DestroyComp(Set.FortifiedTier1Instances);
            DestroyComp(Set.FortifiedTier2Instances);
            DestroyComp(Set.FortifiedTier3Instances);
            DestroyComp(Set.FortifiedTrimInstances);
            DestroyComp(Set.FortifiedCrownInstances);
            DestroyComp(Set.SolidRockInstances);
            DestroyComp(Set.BedrockInstances);
            DestroyComp(Set.GoldSeamInstances);
            DestroyComp(Set.FloorInstances);
            DestroyComp(Set.UnclaimedFloorInstances);
            DestroyComp(Set.EnemyFloorInstances);
            DestroyComp(Set.HazardFloorInstances);
            DestroyComp(Set.FogInstances);
            DestroyComp(Set.OreInstances);
            DestroyComp(Set.RoomTreasuryInstances);
            DestroyComp(Set.RoomStockpileInstances);
            DestroyComp(Set.RoomLairInstances);
            DestroyComp(Set.RoomPenInstances);
            DestroyComp(Set.RoomTrainingInstances);
            DestroyComp(Set.RoomArchiveInstances);
            DestroyComp(Set.RoomHeartInstances);
            ChunkHISMs.Remove(Key);
        }

        for (int32 cy = 0; cy < Cys; ++cy)
        {
            for (int32 cx = 0; cx < Cxs; ++cx)
            {
                RebuildChunk(Grid, Rooms, {cx, cy}, false);
            }
        }

        bInitialSyncDone = true;
    }
    else if (!DirtyChunks.empty())
    {
        for (const devil::core::ChunkCoord& Chunk : DirtyChunks)
        {
            if (Chunk.cx < 0 || Chunk.cx >= Cxs || Chunk.cy < 0 || Chunk.cy >= Cys)
            {
                continue;
            }
            RebuildChunk(Grid, Rooms, Chunk, true);
        }
    }

    if (bFullRebuild || !DirtyChunks.empty() || !bWallLanternsInitialized)
    {
        RebuildWallLanternCandidates(Grid, TileCm);
        FVector Focus((Sim.genReport().heartCoord.x + 0.5f) * TileCm, (Sim.genReport().heartCoord.y + 0.5f) * TileCm, 0.0f);
        if (UWorld* World = GetWorld())
        {
            if (const ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(World->GetFirstPlayerController()))
            {
                Focus = PC->GetCameraFocusPoint();
            }
        }
        UpdatePooledWallLanternLights(Focus);

        // Sync shallow 6-inch (15 cm) translucent water surface over revealed WaterSeep tiles
        if (WaterSurfaceInstances)
        {
            WaterSurfaceInstances->ClearInstances();
            const float WaterXY = (TileCm / 100.0f) * 1.00f;
            for (int32 wy = 0; wy < Grid.height(); ++wy)
            {
                for (int32 wx = 0; wx < Grid.width(); ++wx)
                {
                    if (Grid.getMaterial(wx, wy) == devil::core::Material::WaterSeep &&
                        Grid.getVisibility(wx, wy) != devil::core::Visibility::Unexplored)
                    {
                        const FVector WPos((wx + 0.5f) * TileCm, (wy + 0.5f) * TileCm, 7.5f);
                        WaterSurfaceInstances->AddInstance(FTransform(FRotator::ZeroRotator, WPos, FVector(WaterXY, WaterXY, 0.15f)));
                    }
                }
            }
        }
    }

    // Sync placed Doors (Lv 1..10, crimson lock bar when locked) & Workshop Traps
    if (DoorInstances && DoorLockedInstances)
    {
        DoorInstances->ClearInstances();
        DoorLockedInstances->ClearInstances();
        for (const auto& [DCoord, Door] : Sim.doors())
        {
            const float CX = (DCoord.x + 0.5f) * TileCm;
            const float CY = (DCoord.y + 0.5f) * TileCm;
            const float LvRatio = FMath::Clamp(static_cast<float>(Door.level) / 10.0f, 0.1f, 1.0f);
            const float DoorH = 1.65f + 0.45f * LvRatio;
            const float DoorThick = 0.24f + 0.18f * LvRatio;
            // Orient door across corridor walls if flanked N/S vs E/W; add side posts + lintel + level-scaled crossbar
            const bool bFlankedEW = (Grid.getMaterial(DCoord.x - 1, DCoord.y) != devil::core::Material::Empty &&
                                     Grid.getMaterial(DCoord.x + 1, DCoord.y) != devil::core::Material::Empty);
            const FVector DoorScale = bFlankedEW
                ? FVector(TileCm / 100.0f * 0.92f, DoorThick, DoorH)
                : FVector(DoorThick, TileCm / 100.0f * 0.92f, DoorH);
            DoorInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, DoorH * 50.0f), DoorScale));
            const float PostOffset = TileCm * 0.44f;
            const FVector PostA = bFlankedEW ? FVector(CX - PostOffset, CY, 110.0f) : FVector(CX, CY - PostOffset, 110.0f);
            const FVector PostB = bFlankedEW ? FVector(CX + PostOffset, CY, 110.0f) : FVector(CX, CY + PostOffset, 110.0f);
            DoorInstances->AddInstance(FTransform(FRotator::ZeroRotator, PostA, FVector(0.28f, 0.28f, 2.20f)));
            DoorInstances->AddInstance(FTransform(FRotator::ZeroRotator, PostB, FVector(0.28f, 0.28f, 2.20f)));
            const FVector LintelScale = bFlankedEW ? FVector(TileCm / 100.0f * 1.02f, 0.34f, 0.26f) : FVector(0.34f, TileCm / 100.0f * 1.02f, 0.26f);
            DoorInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, 212.0f), LintelScale));
            if (Door.locked)
            {
                const FVector BarScale = bFlankedEW
                    ? FVector(TileCm / 100.0f * 0.98f, DoorThick + 0.10f, 0.14f)
                    : FVector(DoorThick + 0.10f, TileCm / 100.0f * 0.98f, 0.14f);
                DoorLockedInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, 92.0f), BarScale));
            }
        }
    }
    if (TrapInstances)
    {
        TrapInstances->ClearInstances();
        for (const auto& [TCoord, Trap] : Sim.traps())
        {
            if (Trap.charges <= 0) continue;
            const float CX = (TCoord.x + 0.5f) * TileCm;
            const float CY = (TCoord.y + 0.5f) * TileCm;
            // Iron base grate + 4 corner spikes
            TrapInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, 4.0f), FVector(1.35f, 1.35f, 0.08f)));
            for (float sx : {-38.0f, 38.0f})
            {
                for (float sy : {-38.0f, 38.0f})
                {
                    TrapInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX + sx, CY + sy, 22.0f), FVector(0.14f, 0.14f, 0.36f)));
                }
            }
        }
    }
    if (EnemyPortalInstances)
    {
        EnemyPortalInstances->ClearInstances();
        for (const auto& Portal : Sim.enemyPortals())
        {
            const float CX = (Portal.tile.x + 0.5f) * TileCm;
            const float CY = (Portal.tile.y + 0.5f) * TileCm;
            EnemyPortalInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX - 65.0f, CY, 115.0f), FVector(0.32f, 0.32f, 2.30f)));
            EnemyPortalInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX + 65.0f, CY, 115.0f), FVector(0.32f, 0.32f, 2.30f)));
            EnemyPortalInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, 110.0f), FVector(1.05f, 0.14f, 2.00f)));
        }
    }
    if (BossNodeInstances)
    {
        BossNodeInstances->ClearInstances();
        const auto& Boss = Sim.bossEncounter();
        if (Boss.missionNumber > 0 && Boss.state != devil::core::BossEncounterState::Defeated)
        {
            for (const auto& Node : Boss.arenaNodes)
            {
                if (!Node.active) continue;
                const float CX = (Node.tile.x + 0.5f) * TileCm;
                const float CY = (Node.tile.y + 0.5f) * TileCm;
                BossNodeInstances->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, 75.0f), FVector(0.65f, 0.65f, 1.50f)));
            }
        }
    }

    const auto& FloorGold = Sim.floorGold();
    if (bFullRebuild || !bFloorGoldInitialized || FloorGold != LastFloorGold)
    {
        SyncFloorGold(FloorGold, TileCm);
        LastFloorGold = FloorGold;
        bFloorGoldInitialized = true;
    }

    const uint64 RoomsSig = ComputeRoomsSignature(Rooms);
    if (bFullRebuild || !bRoomsLightsInitialized || RoomsSig != LastRoomsSignature)
    {
        SyncRoomLights(Rooms, TileCm);
        LastRoomsSignature = RoomsSig;
        bRoomsLightsInitialized = true;
    }

    const uint64 JobsSig = ComputeActiveJobsSignature(Sim.scheduler());
    if (bFullRebuild || !bJobsHighlightsInitialized || JobsSig != LastJobsSignature)
    {
        SyncQueuedJobHighlights();
        LastJobsSignature = JobsSig;
        bJobsHighlightsInitialized = true;
    }
}

void AChunkVisualBuilder::SyncFloorGold(const std::map<devil::core::TileCoord, int32_t>& FloorGold, float TileCm)
{
    FloorGoldInstances->ClearInstances();

    for (const auto& [Coord, Amount] : FloorGold)
    {
        if (Amount <= 0) continue;
        const float CX = (Coord.x + 0.5f) * TileCm;
        const float CY = (Coord.y + 0.5f) * TileCm;
        const float SizeScale = FMath::Clamp(0.28f + static_cast<float>(Amount) * 0.004f, 0.28f, 0.58f);
        const float PrimaryZScale = FMath::Min(SizeScale * 0.48f, 0.27f);
        FloorGoldInstances->AddInstance(FTransform(
            FRotator(0.0f, static_cast<float>((Coord.x * 29 + Coord.y * 47) % 360), 0.0f),
            FVector(CX, CY, 16.0f),
            FVector(SizeScale, SizeScale * 0.92f, PrimaryZScale)));
        const float SubScale = SizeScale * 0.62f;
        const float SubZScale = FMath::Min(SubScale * 0.48f, 0.24f);
        FloorGoldInstances->AddInstance(FTransform(
            FRotator(0.0f, 35.0f, 0.0f),
            FVector(CX + TileCm * 0.14f, CY - TileCm * 0.10f, 16.0f),
            FVector(SubScale, SubScale, SubZScale)));
        FloorGoldInstances->AddInstance(FTransform(
            FRotator(0.0f, 120.0f, 0.0f),
            FVector(CX - TileCm * 0.13f, CY + TileCm * 0.11f, 16.0f),
            FVector(SubScale * 0.9f, SubScale * 1.05f, SubZScale)));
    }
}

void AChunkVisualBuilder::SyncRoomLights(const devil::core::RoomGraph& Rooms, float TileCm)
{
    UWorld* World = GetWorld();
    if (!World) return;

    TSet<uint64> ActiveIds;
    for (const auto& [rid, room] : Rooms.allRooms())
    {
        if (room.cells.empty()) continue;
        ActiveIds.Add(static_cast<uint64>(rid));

        FVector Sum = FVector::ZeroVector;
        for (const auto& c : room.cells)
        {
            Sum += FVector((c.x + 0.5f) * TileCm, (c.y + 0.5f) * TileCm, 0.0f);
        }
        const FVector Centroid = Sum / static_cast<float>(room.cells.size()) + FVector(0.0f, 0.0f, 240.0f);
        const float CellRadius = FMath::Sqrt(static_cast<float>(room.cells.size()));
        const float Radius = TileCm * FMath::Clamp(2.8f + CellRadius * 0.9f, 3.2f, 9.5f);
        const float Intensity = (room.type == devil::core::RoomType::DungeonHeart) ? 14000.0f : 9500.0f;
        const FLinearColor LightCol = RoomLightColor(room.type);

        APointLight* LightActor = nullptr;
        if (APointLight** Found = RoomLights.Find(static_cast<uint64>(rid)))
        {
            LightActor = *Found;
        }
        if (!LightActor || !IsValid(LightActor))
        {
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            LightActor = World->SpawnActor<APointLight>(Centroid, FRotator::ZeroRotator, Params);
            if (LightActor)
            {
                if (UPointLightComponent* PL = LightActor->PointLightComponent)
                {
                    PL->SetMobility(EComponentMobility::Movable);
                    PL->SetCastShadows(false);
                }
                RoomLights.Add(static_cast<uint64>(rid), LightActor);
            }
        }

        if (LightActor && LightActor->PointLightComponent)
        {
            LightActor->SetActorLocation(Centroid);
            LightActor->PointLightComponent->SetLightColor(LightCol);
            LightActor->PointLightComponent->SetIntensity(Intensity);
            LightActor->PointLightComponent->SetAttenuationRadius(Radius);
        }
    }

    TArray<uint64> Stale;
    for (auto& Pair : RoomLights)
    {
        if (!ActiveIds.Contains(Pair.Key))
        {
            if (Pair.Value && IsValid(Pair.Value))
            {
                Pair.Value->Destroy();
            }
            Stale.Add(Pair.Key);
        }
    }
    for (uint64 Id : Stale)
    {
        RoomLights.Remove(Id);
    }
}

void AChunkVisualBuilder::ClearWallLanternLights()
{
    for (APointLight* LightActor : WallLanternPool)
    {
        if (LightActor && IsValid(LightActor))
        {
            LightActor->Destroy();
        }
    }
    WallLanternPool.Empty();
    WallLanternCandidatePositions.Empty();
    bWallLanternsInitialized = false;
}

void AChunkVisualBuilder::RebuildWallLanternCandidates(const devil::core::WorldGrid& Grid, float TileCm)
{
    WallLanternCandidatePositions.Reset();
    const int32 Width = Grid.width();
    const int32 Height = Grid.height();
    constexpr int32 Dirs[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };

    for (int32 y = 0; y < Height; ++y)
    {
        for (int32 x = 0; x < Width; ++x)
        {
            if (((x + y) & 3) != 0) continue;
            if (Grid.getVisibility(x, y) == devil::core::Visibility::Unexplored) continue;

            const devil::core::Material Mat = Grid.getMaterial(x, y);
            const devil::core::CellState* Cell = Grid.getCell(x, y);
            const bool bIsWallTile =
                (Mat == devil::core::Material::Dirt ||
                 Mat == devil::core::Material::SolidRock ||
                 (Cell && Cell->fortified));
            if (!bIsWallTile) continue;

            for (int32 d = 0; d < 4; ++d)
            {
                const int32 nx = x + Dirs[d][0];
                const int32 ny = y + Dirs[d][1];
                if (Grid.inBounds(nx, ny) &&
                    Grid.getMaterial(nx, ny) == devil::core::Material::Empty &&
                    Grid.getVisibility(nx, ny) != devil::core::Visibility::Unexplored)
                {
                    WallLanternCandidatePositions.Add(FVector(
                        (x + 0.5f + Dirs[d][0] * 0.52f) * TileCm,
                        (y + 0.5f + Dirs[d][1] * 0.52f) * TileCm,
                        145.0f));
                    break;
                }
            }
        }
    }
    bWallLanternsInitialized = true;
}

void AChunkVisualBuilder::UpdatePooledWallLanternLights(const FVector& ViewFocus)
{
    UWorld* World = GetWorld();
    if (!World) return;

    LastWallLanternFocus = ViewFocus;

    TArray<FVector> Sorted = WallLanternCandidatePositions;
    if (Sorted.Num() > kMaxWallLanternLights)
    {
        Sorted.Sort([&ViewFocus](const FVector& A, const FVector& B)
        {
            return FVector::DistSquared2D(A, ViewFocus) < FVector::DistSquared2D(B, ViewFocus);
        });
        Sorted.SetNum(kMaxWallLanternLights);
    }

    const int32 ActiveCount = Sorted.Num();
    while (WallLanternPool.Num() < ActiveCount)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        APointLight* LightActor = World->SpawnActor<APointLight>(Sorted[WallLanternPool.Num()], FRotator::ZeroRotator, Params);
        if (!LightActor) break;

        LightActor->Tags.Add(TEXT("WallLanternLight"));
        if (UPointLightComponent* PL = LightActor->PointLightComponent)
        {
            PL->SetMobility(EComponentMobility::Movable);
            PL->SetCastShadows(false);
            PL->SetCastVolumetricShadow(false);
            PL->SetLightingChannels(true, false, false);
            PL->SetLightColor(FLinearColor(1.00f, 0.56f, 0.18f));
            PL->SetIntensity(2800.0f);
            PL->SetAttenuationRadius(520.0f);
            PL->SetSourceRadius(12.0f);
            PL->SetVolumetricScatteringIntensity(0.45f);
        }
        WallLanternPool.Add(LightActor);
    }

    for (int32 i = 0; i < WallLanternPool.Num(); ++i)
    {
        APointLight* LightActor = WallLanternPool[i];
        if (!LightActor || !IsValid(LightActor)) continue;
        UPointLightComponent* PL = LightActor->PointLightComponent;
        if (i < ActiveCount)
        {
            LightActor->SetActorLocation(Sorted[i]);
            if (PL)
            {
                PL->SetCastShadows(false);
                PL->SetCastVolumetricShadow(false);
                PL->SetVisibility(true);
            }
        }
        else if (PL)
        {
            PL->SetVisibility(false);
        }
    }
}

void AChunkVisualBuilder::SyncQueuedJobHighlights()
{
    EnsureCachedMaterials();
    QueuedJobInstances->ClearInstances();

    UGameInstance* GI = GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub) return;

    const auto& Sim = SimSub->GetSim();
    const auto& Grid = Sim.grid();
    const float TileCm = static_cast<float>(Grid.tileSizeCm());
    TSet<FIntPoint> Seen;

    for (const auto& [jid, job] : Sim.scheduler().allJobs())
    {
        if (job.state != devil::core::JobState::Queued && job.state != devil::core::JobState::Assigned)
        {
            continue;
        }
        const FIntPoint Key(job.target.x, job.target.y);
        if (Seen.Contains(Key)) continue;
        Seen.Add(Key);

        const float Z = HighlightZForTile(Grid, job.target.x, job.target.y, 12.0f);
        const float CX = (job.target.x + 0.5f) * TileCm;
        const float CY = (job.target.y + 0.5f) * TileCm;
        AddCornerTickInstances(QueuedJobInstances, CX, CY, Z, TileCm);
    }

    LastJobsSignature = ComputeActiveJobsSignature(Sim.scheduler());
    bJobsHighlightsInitialized = true;
}

void AChunkVisualBuilder::UpdateHoverReticle(bool bVisible, const devil::core::TileCoord& Tile, float TileCm,
    const FVector& ViewLocation, bool bRoomMode, bool bCyanHighlight)
{
    EnsureCachedMaterials();
    if (!bVisible)
    {
        if (HoverFaceComp->GetInstanceCount() != 0)
        {
            HoverReticleComp->ClearInstances();
            HoverFaceComp->ClearInstances();
        }
        return;
    }

    const float CX = (Tile.x + 0.5f) * TileCm;
    const float CY = (Tile.y + 0.5f) * TileCm;
    const FVector ToViewer = ViewLocation - FVector(CX, CY, 0.0f);
    const FIntPoint Directions[] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
    uint8 WallFaces = 0;
    bool bWall = false;
    float Z = 14.0f;
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            const auto& Grid = SimSub->GetSim().grid();
            const bool bCovered = Grid.getVisibility(Tile.x, Tile.y) == devil::core::Visibility::Unexplored;
            bWall = !bCovered && OccludesHoverWallFace(Grid, Tile.x, Tile.y);
            if (bWall || bCovered)
            {
                Z = HighlightZForTile(Grid, Tile.x, Tile.y, Z);
            }
            if (bWall)
            {
                for (int32 Side = 0; Side < UE_ARRAY_COUNT(Directions); ++Side)
                {
                    const FIntPoint Normal = Directions[Side];
                    const float Facing = ToViewer.X * Normal.X + ToViewer.Y * Normal.Y;
                    if (Facing > TileCm * 0.5f && !OccludesHoverWallFace(Grid, Tile.x + Normal.X, Tile.y + Normal.Y))
                    {
                        WallFaces |= 1 << Side;
                    }
                }
            }
        }
    }

    const FLinearColor Col = bCyanHighlight
        ? FLinearColor(0.24f, 0.90f, 1.00f)
        : (bRoomMode ? FLinearColor(0.32f, 0.94f, 0.56f) : FLinearColor(1.00f, 0.74f, 0.18f));
    if (HoverMat)
    {
        HoverMat->SetVectorParameterValue(TEXT("Color"), Col);
        HoverMat->SetScalarParameterValue(TEXT("Opacity"), bWall ? 0.28f : 0.22f);
    }
    if (HoverFaceMat)
    {
        HoverFaceMat->SetVectorParameterValue(TEXT("Color"), Col);
        HoverFaceMat->SetScalarParameterValue(TEXT("Opacity"), bWall ? 0.045f : 0.035f);
    }

    const FVector4f Placement(CX, CY, Z, TileCm);
    if (HoverFaceComp->GetInstanceCount() != 0 && HoverReticlePlacement == Placement && HoverReticleWallFaces == WallFaces)
    {
        return;
    }
    HoverReticlePlacement = Placement;
    HoverReticleWallFaces = WallFaces;
    HoverReticleComp->ClearInstances();
    HoverFaceComp->ClearInstances();

    AddFrameBorderInstances(HoverReticleComp, CX, CY, Z, TileCm, bWall ? 8.0f : 5.0f, 6.0f);

    // Translucent glowing top-face highlight
    const float FaceScale = (TileCm * 0.92f) / 100.0f;
    HoverFaceComp->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CX, CY, Z - 1.5f), FVector(FaceScale, FaceScale, 0.03f)));
    for (int32 Side = 0; Side < UE_ARRAY_COUNT(Directions); ++Side)
    {
        if ((WallFaces & (1 << Side)) == 0) continue;
        const FIntPoint Normal = Directions[Side];
        const float Offset = TileCm * 0.5f + 1.5f;
        const float Bottom = 6.0f;
        const float Top = Z - 6.0f;
        const FVector Center(CX + Normal.X * Offset, CY + Normal.Y * Offset, (Bottom + Top) * 0.5f);
        const float HeightScale = (Top - Bottom) / 100.0f;
        const FVector Scale(Normal.X ? 0.02f : FaceScale, Normal.Y ? 0.02f : FaceScale, HeightScale);
        HoverFaceComp->AddInstance(FTransform(FRotator::ZeroRotator, Center, Scale));
    }
}

bool AChunkVisualBuilder::GetHoverReticleCenter(FVector& Center, int32& WallFaces) const
{
    FTransform Face;
    if (!HoverFaceComp->GetInstanceTransform(0, Face, true)) return false;
    Center = Face.GetLocation();
    WallFaces = HoverFaceComp->GetInstanceCount() - 1;
    return true;
}

void AChunkVisualBuilder::UpdateSelectedRoomHighlight(const TArray<FIntPoint>& RoomTiles, float TileCm)
{
    EnsureCachedMaterials();
    SelectedRoomInstances->ClearInstances();
    if (RoomTiles.Num() == 0) return;

    for (const FIntPoint& Cell : RoomTiles)
    {
        const float CX = (Cell.X + 0.5f) * TileCm;
        const float CY = (Cell.Y + 0.5f) * TileCm;
        AddFrameBorderInstances(SelectedRoomInstances, CX, CY, 12.0f, TileCm, 16.0f, 10.0f);
    }
}

void AChunkVisualBuilder::UpdateDragSelectionPreview(bool bActive, const devil::core::TileCoord& MinTile, const devil::core::TileCoord& MaxTile, float TileCm, bool bRoomMode)
{
    EnsureCachedMaterials();
    DragSelectInstances->ClearInstances();
    if (!bActive) return;

    if (DragSelectMat)
    {
        const FLinearColor Col = bRoomMode
            ? FLinearColor(0.32f, 0.95f, 0.62f)
            : FLinearColor(1.00f, 0.64f, 0.16f);
        DragSelectMat->SetVectorParameterValue(TEXT("Color"), Col);
    }

    UGameInstance* GI = GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    const devil::core::WorldGrid* Grid = SimSub ? &SimSub->GetSim().grid() : nullptr;

    const float FillScaleXY = (TileCm / 100.0f) * 0.84f;

    for (int32 y = MinTile.y; y <= MaxTile.y; ++y)
    {
        for (int32 x = MinTile.x; x <= MaxTile.x; ++x)
        {
            bool bValidTarget = true;
            if (Grid)
            {
                if (!Grid->inBounds(x, y))
                {
                    bValidTarget = false;
                }
                else
                {
                    const auto Mat = Grid->getMaterial(x, y);
                    const auto Own = Grid->getOwner(x, y);
                    const auto Vis = Grid->getVisibility(x, y);
                    if (bRoomMode)
                    {
                        bValidTarget = (Own == devil::core::FactionId::Player &&
                                        Mat == devil::core::Material::Empty &&
                                        Grid->getRoomId(x, y) == 0);
                    }
                    else
                    {
                        const bool bUnbreakable = (Mat == devil::core::Material::Bedrock || Mat == devil::core::Material::SolidRock);
                        const bool bDiggable = (Vis == devil::core::Visibility::Unexplored) ||
                                               (!bUnbreakable && Mat != devil::core::Material::Empty && Mat != devil::core::Material::Rubble);
                        const bool bClaimable = (Mat == devil::core::Material::Empty && Own != devil::core::FactionId::Player);
                        bValidTarget = !bUnbreakable && (bDiggable || bClaimable);
                    }
                }
            }

            const float Z = Grid ? HighlightZForTile(*Grid, x, y, 16.0f) : 16.0f;
            const float CX = (x + 0.5f) * TileCm;
            const float CY = (y + 0.5f) * TileCm;

            if (bValidTarget)
            {
                // Crisp tile frame + acknowledged interior highlight slab for every valid tile inside the dragged boundary
                AddFrameBorderInstances(DragSelectInstances, CX, CY, Z, TileCm, 14.0f, 10.0f);
                DragSelectInstances->AddInstance(FTransform(
                    FRotator::ZeroRotator,
                    FVector(CX, CY, Z - 2.0f),
                    FVector(FillScaleXY, FillScaleXY, 0.04f)));
            }
            else if (x == MinTile.x || x == MaxTile.x || y == MinTile.y || y == MaxTile.y)
            {
                // Keep outer boundary edge faintly outlined even where a corner crosses owned/unbreakable terrain
                AddFrameBorderInstances(DragSelectInstances, CX, CY, Z, TileCm, 4.0f, 4.0f);
            }
        }
    }
}

void AChunkVisualBuilder::SpawnCrumbleEffect(const devil::core::TileCoord& Tile, devil::core::Material PrevMat, float TileCm)
{
    EnsureCachedMaterials();
    if (!CachedCubeMesh) return;

    const int32 ShardCount = (PrevMat == devil::core::Material::OreVein) ? 6 : 5;
    while (ActiveCrumbleShards.Num() + ShardCount > kMaxActiveCrumbleShards && ActiveCrumbleShards.Num() > 0)
    {
        if (IsValid(ActiveCrumbleShards[0].MeshComp))
        {
            ActiveCrumbleShards[0].MeshComp->DestroyComponent();
        }
        ActiveCrumbleShards.RemoveAt(0);
    }

    const float CenterX = (Tile.x + 0.5f) * TileCm;
    const float CenterY = (Tile.y + 0.5f) * TileCm;

    for (int32 i = 0; i < ShardCount; ++i)
    {
        UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
        if (!Comp) continue;

        UMaterialInterface* ShardMat = (PrevMat == devil::core::Material::OreVein && (i % 2 == 0) && FloorGoldMat)
            ? static_cast<UMaterialInterface*>(FloorGoldMat)
            : WallBasaltPBR;

        const float OffsetX = FMath::FRandRange(-TileCm * 0.30f, TileCm * 0.30f);
        const float OffsetY = FMath::FRandRange(-TileCm * 0.30f, TileCm * 0.30f);
        const float StartZ = FMath::FRandRange(35.0f, 175.0f);
        const FVector StartPos(CenterX + OffsetX, CenterY + OffsetY, StartZ);
        const FRotator StartRot(FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(0.0f, 360.0f));
        const float Scale = FMath::FRandRange(0.24f, 0.42f);

        Comp->SetStaticMesh(CachedCubeMesh);
        if (ShardMat) Comp->SetMaterial(0, ShardMat);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->SetCastShadow(false);
        Comp->SetupAttachment(RootComponent);
        Comp->SetWorldLocationAndRotation(StartPos, StartRot);
        Comp->SetWorldScale3D(FVector(Scale));
        Comp->RegisterComponent();

        FVector OutDir(OffsetX, OffsetY, 0.0f);
        if (OutDir.IsNearlyZero())
        {
            const float Angle = (static_cast<float>(i) / static_cast<float>(ShardCount)) * (2.0f * PI);
            OutDir = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
        }
        else
        {
            OutDir.Normalize();
        }

        FCrumbleShard Shard;
        Shard.MeshComp = Comp;
        Shard.Velocity = OutDir * FMath::FRandRange(90.0f, 220.0f) + FVector(0.0f, 0.0f, FMath::FRandRange(60.0f, 200.0f));
        Shard.AngularVelocity = FRotator(FMath::FRandRange(-360.0f, 360.0f), FMath::FRandRange(-360.0f, 360.0f), FMath::FRandRange(-360.0f, 360.0f));
        Shard.InitialScale = Scale;
        Shard.Elapsed = 0.0f;
        Shard.Lifetime = kCrumbleLifetimeSeconds;
        ActiveCrumbleShards.Add(Shard);
    }
}

void AChunkVisualBuilder::ClearCrumbleShards()
{
    for (FCrumbleShard& Shard : ActiveCrumbleShards)
    {
        if (Shard.MeshComp && IsValid(Shard.MeshComp))
        {
            Shard.MeshComp->DestroyComponent();
        }
    }
    ActiveCrumbleShards.Empty();
}

void AChunkVisualBuilder::TickHighlights(float WallDeltaSeconds)
{
    HighlightPulseTime += WallDeltaSeconds;
    if (QueuedJobMat)
    {
        const float Boost = 1.45f + 0.55f * (0.5f + 0.5f * FMath::Sin(HighlightPulseTime * 3.2f));
        QueuedJobMat->SetScalarParameterValue(TEXT("EmissiveBoost"), Boost);
    }

    if (bWallLanternsInitialized && WallLanternCandidatePositions.Num() > kMaxWallLanternLights)
    {
        if (UWorld* World = GetWorld())
        {
            if (const ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(World->GetFirstPlayerController()))
            {
                const FVector Focus = PC->GetCameraFocusPoint();
                if (FVector::DistSquared2D(Focus, LastWallLanternFocus) > 400.0f * 400.0f)
                {
                    UpdatePooledWallLanternLights(Focus);
                }
            }
        }
    }
}

void AChunkVisualBuilder::TickCrumbleShards(float SimDeltaSeconds)
{
    if (SimDeltaSeconds <= 0.0f)
    {
        return;
    }

    for (int32 i = ActiveCrumbleShards.Num() - 1; i >= 0; --i)
    {
        FCrumbleShard& Shard = ActiveCrumbleShards[i];
        Shard.Elapsed += SimDeltaSeconds;
        if (Shard.Elapsed >= Shard.Lifetime || !Shard.MeshComp || !IsValid(Shard.MeshComp))
        {
            if (Shard.MeshComp && IsValid(Shard.MeshComp))
            {
                Shard.MeshComp->DestroyComponent();
            }
            ActiveCrumbleShards.RemoveAtSwap(i);
            continue;
        }

        Shard.Velocity.Z -= 980.0f * SimDeltaSeconds;
        FVector Loc = Shard.MeshComp->GetComponentLocation() + Shard.Velocity * SimDeltaSeconds;
        if (Loc.Z < 8.0f)
        {
            Loc.Z = 8.0f;
            Shard.Velocity.Z = FMath::Abs(Shard.Velocity.Z) * 0.25f;
            Shard.Velocity.X *= 0.65f;
            Shard.Velocity.Y *= 0.65f;
        }

        const FRotator Rot = Shard.MeshComp->GetComponentRotation() + Shard.AngularVelocity * SimDeltaSeconds;
        const float Remaining = Shard.Lifetime - Shard.Elapsed;
        const float ScaleFactor = (Remaining < kCrumbleFadeOutSeconds)
            ? FMath::Clamp(Remaining / kCrumbleFadeOutSeconds, 0.0f, 1.0f)
            : 1.0f;

        Shard.MeshComp->SetWorldLocationAndRotation(Loc, Rot);
        Shard.MeshComp->SetWorldScale3D(FVector(Shard.InitialScale * ScaleFactor));
    }
}

void AChunkVisualBuilder::RebuildChunk(const devil::core::WorldGrid& Grid, const devil::core::RoomGraph& Rooms, const devil::core::ChunkCoord& Chunk, bool bSpawnCrumble)
{
    const FIntPoint ChunkKey(Chunk.cx, Chunk.cy);
    FChunkHISMSet& Set = GetOrCreateChunkHISMs(ChunkKey);
    ConfigureChunkHISMs(Set);
    ClearChunkHISMs(Set);

    const float TileCm = static_cast<float>(Grid.tileSizeCm());
    const int32 X0 = Chunk.cx * devil::core::kChunkSize;
    const int32 Y0 = Chunk.cy * devil::core::kChunkSize;
    const int32 X1 = FMath::Min(X0 + devil::core::kChunkSize, Grid.width());
    const int32 Y1 = FMath::Min(Y0 + devil::core::kChunkSize, Grid.height());

    const FVector FloorScale(TileCm / 100.0f, TileCm / 100.0f, 0.20f);
    const FVector SolidRockScale(TileCm / 100.0f, TileCm / 100.0f, 2.20f);
    const FVector SculptedWallScale(TileCm / 200.0f, TileCm / 200.0f, 1.0f);
    const FVector CubeWallFallbackScale(TileCm / 100.0f, TileCm / 100.0f, 2.18f);
    const FVector FogCapScale(TileCm / 100.0f, TileCm / 100.0f, 0.10f);

    const bool bOreIsImported = OreVeinMesh && OreVeinMesh->GetName() != TEXT("Cube");
    const bool bVarAImported = DirtWallMesh && DirtWallMesh->GetName() != TEXT("Cube");
    const bool bVarBImported = DirtWallVarBMesh && DirtWallVarBMesh->GetName() != TEXT("Cube");
    const bool bFortImported = FortifiedWallMesh && FortifiedWallMesh->GetName() != TEXT("Cube");
    const bool bCanTrackMatDiff = bSpawnCrumble && (CachedGridWidth == Grid.width()) && (CachedGridHeight == Grid.height()) && (LastTileMaterials.Num() == CachedGridWidth * CachedGridHeight);

    for (int32 y = Y0; y < Y1; ++y)
    {
        for (int32 x = X0; x < X1; ++x)
        {
            const devil::core::Material Mat = Grid.getMaterial(x, y);
            if (bCanTrackMatDiff)
            {
                const int32 Idx = y * CachedGridWidth + x;
                const devil::core::Material PrevMat = LastTileMaterials[Idx];
                if (Mat == devil::core::Material::Empty &&
                    (PrevMat == devil::core::Material::Dirt ||
                     PrevMat == devil::core::Material::OreVein ||
                     PrevMat == devil::core::Material::Rubble))
                {
                    SpawnCrumbleEffect({x, y}, PrevMat, TileCm);
                }
                LastTileMaterials[Idx] = Mat;
            }

            const FVector Pos((x + 0.5f) * TileCm, (y + 0.5f) * TileCm, 0.0f);
            const devil::core::Visibility Vis = Grid.getVisibility(x, y);
            const devil::core::FactionId TileOwner = Grid.getOwner(x, y);
            const devil::core::CellState* Cell = Grid.getCell(x, y);
            const bool bUnexplored = (Vis == devil::core::Visibility::Unexplored);

            if (bUnexplored)
            {
                Set.FogInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 235.0f), FogCapScale));
            }

            const bool bFloorVisible =
                (Mat == devil::core::Material::Empty ||
                 Mat == devil::core::Material::FungalGround ||
                 Mat == devil::core::Material::Rubble ||
                 Mat == devil::core::Material::WaterSeep ||
                 Mat == devil::core::Material::Lava ||
                 Mat == devil::core::Material::Breach ||
                 (Mat == devil::core::Material::OreVein && !bUnexplored) ||
                 (Mat == devil::core::Material::GoldSeam && !bUnexplored));

            if (bFloorVisible)
            {
                UHierarchicalInstancedStaticMeshComponent* TargetFloor = nullptr;

                if (Mat == devil::core::Material::WaterSeep)
                {
                    // Submerged dark stone floor underneath the 6-inch (15 cm) translucent water surface
                    TargetFloor = Set.UnclaimedFloorInstances;
                }
                else if (Mat == devil::core::Material::Lava || Mat == devil::core::Material::Breach)
                {
                    TargetFloor = Set.HazardFloorInstances;
                }
                else
                {
                    const devil::core::RoomId Rid = Grid.getRoomId(x, y);
                    const devil::core::RoomInstance* Room = Rid ? Rooms.getRoom(Rid) : nullptr;
                    if (Room)
                    {
                        switch (Room->type)
                        {
                            case devil::core::RoomType::Treasury:        TargetFloor = Set.RoomTreasuryInstances; break;
                            case devil::core::RoomType::Stockpile:       TargetFloor = Set.RoomStockpileInstances; break;
                            case devil::core::RoomType::Lair:            TargetFloor = Set.RoomLairInstances; break;
                            case devil::core::RoomType::AnimalPen:       TargetFloor = Set.RoomPenInstances; break;
                            case devil::core::RoomType::TrainingChamber: TargetFloor = Set.RoomTrainingInstances; break;
                            case devil::core::RoomType::Archive:         TargetFloor = Set.RoomArchiveInstances; break;
                            case devil::core::RoomType::DungeonHeart:    TargetFloor = Set.RoomHeartInstances; break;
                            default: break;
                        }
                    }

                    if (!TargetFloor)
                    {
                        if (TileOwner == devil::core::FactionId::Player)
                        {
                            TargetFloor = Set.FloorInstances;
                        }
                        else if (TileOwner == devil::core::FactionId::Rival1 ||
                                 TileOwner == devil::core::FactionId::Rival2 ||
                                 TileOwner == devil::core::FactionId::Nether)
                        {
                            TargetFloor = Set.EnemyFloorInstances;
                        }
                        else
                        {
                            TargetFloor = Set.UnclaimedFloorInstances;
                        }
                    }
                }

                if (TargetFloor)
                {
                    TargetFloor->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, -10.0f), FloorScale));
                }

                if (Mat == devil::core::Material::OreVein || Mat == devil::core::Material::GoldSeam)
                {
                    auto* TargetOreHISM = (Mat == devil::core::Material::GoldSeam) ? Set.GoldSeamInstances : Set.OreInstances;
                    if (bOreIsImported)
                    {
                        const FBoxSphereBounds Bounds = OreVeinMesh->GetBounds();
                        const float MaxDim = FMath::Max(Bounds.BoxExtent.GetMax() * 2.0f, 1.0f);
                        const float UniformScale = (TileCm * 0.9f) / MaxDim;
                        const float BottomOffset = -Bounds.GetBox().Min.Z * UniformScale + 2.0f;
                        TargetOreHISM->AddInstance(FTransform(
                            FRotator(0.0f, static_cast<float>((x * 37 + y * 53) % 360), 0.0f),
                            Pos + FVector(0.0f, 0.0f, BottomOffset),
                            FVector(UniformScale)));
                    }
                    else
                    {
                        TargetOreHISM->AddInstance(FTransform(
                            FRotator::ZeroRotator,
                            Pos + FVector(0.0f, 0.0f, 72.0f),
                            FVector((TileCm / 100.0f) * 0.85f, (TileCm / 100.0f) * 0.85f, 1.40f)));
                    }
                }
            }
            else if (Mat == devil::core::Material::Bedrock)
            {
                Set.BedrockInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 110.0f), SolidRockScale));
            }
            else if (Mat == devil::core::Material::SolidRock)
            {
                Set.SolidRockInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 110.0f), SolidRockScale));
            }
            else
            {
                const float Yaw = static_cast<float>(((x * 13 + y * 29) & 3) * 90);
                const uint8 WallLv = Cell ? FMath::Clamp<uint8>(Cell->wallLevel, 0, 10) : 0;
                const bool bFortified = (Cell && (Cell->fortified || WallLv > 0));
                const uint8 EffectiveLv = bFortified ? FMath::Max<uint8>(1, WallLv) : 0;

                if (EffectiveLv >= 8)
                {
                    // Tier 3 (Lv 8..10): Sovereign Bastion with corner buttress pilasters & apex crown
                    const float StepT = static_cast<float>(EffectiveLv - 8) / 2.0f; // 0.0, 0.5, 1.0
                    const float XYScale = FMath::Lerp(1.05f, 1.08f, StepT);
                    const float ZScale = FMath::Lerp(1.12f, 1.20f, StepT);
                    const FVector Tier3Scale(SculptedWallScale.X * XYScale, SculptedWallScale.Y * XYScale, SculptedWallScale.Z * ZScale);
                    if (bFortImported)
                    {
                        Set.FortifiedTier3Instances->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Pos, Tier3Scale));
                    }
                    else
                    {
                        Set.FortifiedTier3Instances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 111.0f * ZScale), FVector(CubeWallFallbackScale.X * XYScale, CubeWallFallbackScale.Y * XYScale, CubeWallFallbackScale.Z * ZScale)));
                    }

                    // Corner buttress pilasters (BasaltPillarMesh or fallback)
                    const float CornerOff = TileCm * 0.42f;
                    const float PillarScaleXY = (TileCm / 200.0f) * (0.18f + 0.03f * StepT);
                    const float PillarScaleZ = (TileCm / 200.0f) * ZScale * 0.92f;
                    for (const float Sx : {-1.0f, 1.0f})
                    {
                        for (const float Sy : {-1.0f, 1.0f})
                        {
                            Set.FortifiedTrimInstances->AddInstance(FTransform(
                                FRotator(0.0f, Yaw, 0.0f),
                                Pos + FVector(Sx * CornerOff, Sy * CornerOff, 0.0f),
                                FVector(PillarScaleXY, PillarScaleXY, PillarScaleZ)));
                        }
                    }

                    // Gilded obsidian crown parapet for Sovereign Bastion (strongest at Lv 10)
                    const float CrownZ = 220.0f * ZScale + 6.0f;
                    const float CrownLen = (TileCm * (0.94f + 0.04f * StepT)) / 100.0f;
                    const float CrownThick = (EffectiveLv == 10) ? 0.16f : 0.10f;
                    const float CrownH = (EffectiveLv == 10) ? 0.12f : 0.07f;
                    const float HalfCrown = TileCm * 0.46f;
                    Set.FortifiedCrownInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, HalfCrown, CrownZ), FVector(CrownLen, CrownThick, CrownH)));
                    Set.FortifiedCrownInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, -HalfCrown, CrownZ), FVector(CrownLen, CrownThick, CrownH)));
                    Set.FortifiedCrownInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(HalfCrown, 0.0f, CrownZ), FVector(CrownThick, CrownLen, CrownH)));
                    Set.FortifiedCrownInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(-HalfCrown, 0.0f, CrownZ), FVector(CrownThick, CrownLen, CrownH)));
                }
                else if (EffectiveLv >= 4)
                {
                    // Tier 2 (Lv 4..7): Dressed Basalt / Fortified masonry with stepped scale & corner pilasters on Lv 6..7
                    const float StepT = static_cast<float>(EffectiveLv - 4) / 3.0f; // 0.0 .. 1.0
                    const float XYScale = FMath::Lerp(0.99f, 1.04f, StepT);
                    const float ZScale = FMath::Lerp(1.00f, 1.09f, StepT);
                    const FVector Tier2Scale(SculptedWallScale.X * XYScale, SculptedWallScale.Y * XYScale, SculptedWallScale.Z * ZScale);
                    if (bFortImported)
                    {
                        Set.FortifiedTier2Instances->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Pos, Tier2Scale));
                    }
                    else
                    {
                        Set.FortifiedTier2Instances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 111.0f * ZScale), FVector(CubeWallFallbackScale.X * XYScale, CubeWallFallbackScale.Y * XYScale, CubeWallFallbackScale.Z * ZScale)));
                    }

                    if (EffectiveLv >= 6)
                    {
                        const float CornerOff = TileCm * 0.43f;
                        const float PillarXY = (TileCm / 200.0f) * 0.13f;
                        const float PillarZ = (TileCm / 200.0f) * ZScale * 0.85f;
                        for (const float Sx : {-1.0f, 1.0f})
                        {
                            for (const float Sy : {-1.0f, 1.0f})
                            {
                                Set.FortifiedTrimInstances->AddInstance(FTransform(
                                    FRotator::ZeroRotator,
                                    Pos + FVector(Sx * CornerOff, Sy * CornerOff, 0.0f),
                                    FVector(PillarXY, PillarXY, PillarZ)));
                            }
                        }
                    }
                }
                else if (EffectiveLv >= 1)
                {
                    // Tier 1 (Lv 1..3): Reinforced Dirt / Timber-braced shoring
                    const float StepT = static_cast<float>(EffectiveLv - 1) / 2.0f; // 0.0, 0.5, 1.0
                    const float XYScale = FMath::Lerp(0.96f, 1.01f, StepT);
                    const float ZScale = FMath::Lerp(0.96f, 1.02f, StepT);
                    const FVector Tier1Scale(SculptedWallScale.X * XYScale, SculptedWallScale.Y * XYScale, SculptedWallScale.Z * ZScale);
                    if (bVarBImported || bVarAImported)
                    {
                        Set.FortifiedTier1Instances->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Pos, Tier1Scale));
                    }
                    else
                    {
                        Set.FortifiedTier1Instances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 111.0f * ZScale), FVector(CubeWallFallbackScale.X * XYScale, CubeWallFallbackScale.Y * XYScale, CubeWallFallbackScale.Z * ZScale)));
                    }

                    // Timber/iron corner bracing posts & footing band
                    const float BraceOff = TileCm * 0.44f;
                    const float BraceXY = (TileCm / 200.0f) * (0.09f + 0.03f * StepT);
                    const float BraceZ = (TileCm / 200.0f) * ZScale * 0.72f;
                    for (const float Sx : {-1.0f, 1.0f})
                    {
                        for (const float Sy : {-1.0f, 1.0f})
                        {
                            Set.FortifiedTrimInstances->AddInstance(FTransform(
                                FRotator(0.0f, 45.0f, 0.0f),
                                Pos + FVector(Sx * BraceOff, Sy * BraceOff, 0.0f),
                                FVector(BraceXY, BraceXY, BraceZ)));
                        }
                    }
                }
                else
                {
                    const bool bUseVarB = (((x * 73856093) ^ (y * 19349663)) & 1) != 0;
                    if (bUseVarB && bVarBImported)
                    {
                        Set.WallVarBInstances->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Pos, SculptedWallScale));
                    }
                    else if (bVarAImported)
                    {
                        Set.WallInstances->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), Pos, SculptedWallScale));
                    }
                    else
                    {
                        Set.WallInstances->AddInstance(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0f, 0.0f, 111.0f), CubeWallFallbackScale));
                    }
                }
            }
        }
    }
}

void AChunkVisualBuilder::SetPlayerOwnerColor(const FLinearColor& NewColor)
{
    if (FloorClaimedDyn)
    {
        FloorClaimedDyn->SetVectorParameterValue(TEXT("OwnerColor"), NewColor);
        FloorClaimedDyn->SetVectorParameterValue(TEXT("OwnerTint"), NewColor);
        FloorClaimedDyn->SetVectorParameterValue(TEXT("Color"), NewColor);
    }
}
