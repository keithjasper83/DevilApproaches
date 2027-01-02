#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/WorldGrid.hpp"
#include "Core/RoomGraph.hpp"
#include <map>
#include "ChunkVisualBuilder.generated.h"

class APointLight;

USTRUCT()
struct FChunkHISMSet
{
    GENERATED_BODY()

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* WallInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* WallVarBInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FortifiedTier1Instances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FortifiedTier2Instances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FortifiedTier3Instances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FortifiedTrimInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FortifiedCrownInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* SolidRockInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* BedrockInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* GoldSeamInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FloorInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* UnclaimedFloorInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* EnemyFloorInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* HazardFloorInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* FogInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* OreInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomTreasuryInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomStockpileInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomLairInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomPenInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomTrainingInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomArchiveInstances = nullptr;

    UPROPERTY()
    UHierarchicalInstancedStaticMeshComponent* RoomHeartInstances = nullptr;
};

USTRUCT()
struct FCrumbleShard
{
    GENERATED_BODY()

    UPROPERTY()
    UStaticMeshComponent* MeshComp = nullptr;

    FVector Velocity = FVector::ZeroVector;
    FRotator AngularVelocity = FRotator::ZeroRotator;
    float InitialScale = 0.30f;
    float Elapsed = 0.0f;
    float Lifetime = 1.20f;
};

/**
 * Mirrors authoritative DevilCore WorldGrid + RoomGraph + JobScheduler into per-chunk HISM instances (200 cm default tile).
 * Uses imported PBR materials and sculpted wall variants (ENV_WALL_DIRT_VAR_A/B, ENV_WALL_FORTIFIED),
 * incremental dirty-chunk rebuilds, single-slab non-overlapping Z floors, SimDelta-paused crumble debris,
 * emissive hover reticle, subtle dark-gold queued corner ticks, and room gothic point lights.
 */
UCLASS()
class DEVILAPPROACHES_API AChunkVisualBuilder : public AActor
{
    GENERATED_BODY()

public:
    AChunkVisualBuilder();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Visuals")
    UStaticMesh* SolidRockMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Visuals")
    UStaticMesh* DirtWallMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Visuals")
    UStaticMesh* DirtWallVarBMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Visuals")
    UStaticMesh* FortifiedWallMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Visuals")
    UStaticMesh* OreVeinMesh = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DevilApproaches|Visuals")
    UStaticMesh* FloorTileMesh = nullptr;

    UFUNCTION(BlueprintCallable, Category = "DevilApproaches|Visuals")
    void SyncFromSubsystem();

    void SyncQueuedJobHighlights();
    void UpdateHoverReticle(bool bVisible, const devil::core::TileCoord& Tile, float TileCm,
        const FVector& ViewLocation, bool bRoomMode, bool bCyanHighlight);
    bool GetHoverReticleCenter(FVector& Center, int32& WallFaces) const;
    void UpdateSelectedRoomHighlight(const TArray<FIntPoint>& RoomTiles, float TileCm);
    void UpdateDragSelectionPreview(bool bActive, const devil::core::TileCoord& MinTile, const devil::core::TileCoord& MaxTile, float TileCm, bool bRoomMode);
    void TickHighlights(float WallDeltaSeconds);
    void TickCrumbleShards(float SimDeltaSeconds);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void EnsureCachedMaterials();
    FChunkHISMSet& GetOrCreateChunkHISMs(const FIntPoint& ChunkKey);
    void ConfigureChunkHISMs(FChunkHISMSet& Set);
    void ClearChunkHISMs(FChunkHISMSet& Set);
    void RebuildChunk(const devil::core::WorldGrid& Grid, const devil::core::RoomGraph& Rooms, const devil::core::ChunkCoord& Chunk, bool bSpawnCrumble);
    void SpawnCrumbleEffect(const devil::core::TileCoord& Tile, devil::core::Material PrevMat, float TileCm);
    void ClearCrumbleShards();
    void SyncFloorGold(const std::map<devil::core::TileCoord, int32_t>& FloorGold, float TileCm);
    void SyncRoomLights(const devil::core::RoomGraph& Rooms, float TileCm);
    void RebuildWallLanternCandidates(const devil::core::WorldGrid& Grid, float TileCm);
    void UpdatePooledWallLanternLights(const FVector& ViewFocus);
    void ClearWallLanternLights();
    void AddFrameBorderInstances(UHierarchicalInstancedStaticMeshComponent* Target, float CenterX, float CenterY, float Z, float TileCm, float Thickness, float Height);
    void AddCornerTickInstances(UHierarchicalInstancedStaticMeshComponent* Target, float CenterX, float CenterY, float Z, float TileCm);
    float HighlightZForTile(const devil::core::WorldGrid& Grid, int32 X, int32 Y, float FloorZ) const;

    UPROPERTY(Transient)
    TMap<FIntPoint, FChunkHISMSet> ChunkHISMs;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* FloorGoldInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* HoverReticleComp;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* HoverFaceComp;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* QueuedJobInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* DragSelectInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* SelectedRoomInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* WaterSurfaceInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* DoorInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* DoorLockedInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* TrapInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* EnemyPortalInstances;

    UPROPERTY(VisibleAnywhere)
    UHierarchicalInstancedStaticMeshComponent* BossNodeInstances;

    UPROPERTY(Transient)
    UStaticMesh* CachedCubeMesh = nullptr;

    UPROPERTY(Transient)
    UStaticMesh* CachedSphereMesh = nullptr;

    UPROPERTY(Transient)
    UStaticMesh* BasaltPillarMesh = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* FloorClaimedPBR = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* FloorUnclaimedPBR = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* FloorEnemyPBR = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* FloorHeartChannelPBR = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* WallBasaltPBR = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* WallFortifiedPBR = nullptr;

    UPROPERTY(Transient)
    UMaterialInterface* FortifiedTier3Mat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* FortifiedTier1Mat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* FortifiedTier2Mat = nullptr;

    void SetPlayerOwnerColor(const FLinearColor& NewColor);

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* FloorClaimedDyn = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* FogMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* BedrockMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* FloorGoldMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* SelectedRoomMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* WaterSurfaceMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* DoorLockedMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* TrapMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* HoverMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* HoverFaceMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* QueuedJobMat = nullptr;

    UPROPERTY(Transient)
    UMaterialInstanceDynamic* DragSelectMat = nullptr;

    UPROPERTY(Transient)
    TMap<uint64, APointLight*> RoomLights;

    UPROPERTY(Transient)
    TArray<APointLight*> WallLanternPool;

    TArray<FVector> WallLanternCandidatePositions;
    FVector LastWallLanternFocus = FVector::ZeroVector;
    bool bWallLanternsInitialized = false;

    UPROPERTY(Transient)
    TArray<FCrumbleShard> ActiveCrumbleShards;

    TArray<devil::core::Material> LastTileMaterials;
    int32 CachedGridWidth = 0;
    int32 CachedGridHeight = 0;

    std::map<devil::core::TileCoord, int32_t> LastFloorGold;
    bool bFloorGoldInitialized = false;

    uint64 LastRoomsSignature = 0;
    bool bRoomsLightsInitialized = false;

    uint64 LastJobsSignature = 0;
    bool bJobsHighlightsInitialized = false;

    float HighlightPulseTime = 0.0f;
    FVector4f HoverReticlePlacement = FVector4f(0, 0, 0, 0);
    uint8 HoverReticleWallFaces = 0;
    bool bMaterialsCached = false;
    bool bInitialSyncDone = false;
};
