#include "DevilApproachesGameMode.h"
#include "DevilApproachesHUD.h"
#include "ChunkVisualBuilder.h"
#include "DungeonPlayerController.h"
#include "DungeonSimSubsystem.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "TimerManager.h"

namespace
{
    constexpr float kHeartDaisPierHeightCm = 28.0f;
    const TCHAR* kPathHeartMPC = TEXT("/Game/DevilApproaches/Materials/MPC_DungeonHeart.MPC_DungeonHeart");
    const TCHAR* kPathBloodChannelMat = TEXT("/Game/DevilApproaches/Materials/M_BloodChannel_Flow.M_BloodChannel_Flow");

    UStaticMesh* LoadAlfredMesh(const TCHAR* AssetName)
    {
        const FString Path = FString::Printf(TEXT("/Game/DevilApproaches/Meshes/%s/%s/StaticMeshes/%s.%s"),
                                             AssetName, AssetName, AssetName, AssetName);
        return LoadObject<UStaticMesh>(nullptr, *Path);
    }

    UStaticMesh* LoadGothicMesh(const TCHAR* AssetName)
    {
        const TCHAR* Formats[] = {
            TEXT("/Game/DevilApproaches/Meshes/Gothic/%s/%s/StaticMeshes/%s.%s"),
            TEXT("/Game/DevilApproaches/Meshes/Gothic/%s/StaticMeshes/%s.%s"),
            TEXT("/Game/DevilApproaches/Meshes/Gothic/%s/%s.%s"),
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(Formats); ++i)
        {
            FString Path;
            if (i == 0)
            {
                Path = FString::Printf(TEXT("/Game/DevilApproaches/Meshes/Gothic/%s/%s/StaticMeshes/%s.%s"), AssetName, AssetName, AssetName, AssetName);
            }
            else if (i == 1)
            {
                Path = FString::Printf(TEXT("/Game/DevilApproaches/Meshes/Gothic/%s/StaticMeshes/%s.%s"), AssetName, AssetName, AssetName);
            }
            else
            {
                Path = FString::Printf(TEXT("/Game/DevilApproaches/Meshes/Gothic/%s/%s.%s"), AssetName, AssetName, AssetName);
            }
            if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path))
            {
                return Mesh;
            }
        }
        return nullptr;
    }

    float ComputeHeartPulseAlpha(float SimTime)
    {
        const float BeatPhase = FMath::Fmod(FMath::Max(SimTime, 0.0f), 1.15f);
        const float Lub = FMath::Exp(-FMath::Square((BeatPhase - 0.18f) * 12.0f));
        const float Dub = 0.6f * FMath::Exp(-FMath::Square((BeatPhase - 0.42f) * 14.0f));
        return FMath::Clamp(Lub + Dub, 0.0f, 1.0f);
    }

    void SpawnNormalizedProp(UWorld* World, const TCHAR* AssetName, const FVector& GroundPos, float TargetHeightCm, float YawDeg)
    {
        if (!World) return;
        UStaticMesh* Mesh = LoadAlfredMesh(AssetName);
        if (!Mesh) return;

        const FBox Bounds = Mesh->GetBounds().GetBox();
        const float RawHeight = FMath::Max(Bounds.GetSize().Z, 1.0f);
        const float Scale = TargetHeightCm / RawHeight;
        const float ZOffset = -Bounds.Min.Z * Scale;

        AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(GroundPos + FVector(0.0f, 0.0f, ZOffset), FRotator(0.0f, YawDeg, 0.0f));
        if (Actor && Actor->GetStaticMeshComponent())
        {
            Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
            Actor->SetActorScale3D(FVector(Scale));
        }
    }

    void SpawnSkeletalCharacterProp(UWorld* World, const TCHAR* CharacterId, const FVector& GroundPos, float TargetHeightCm, float YawDeg)
    {
        if (!World || !CharacterId) return;

        const FString MeshPath = FString::Printf(TEXT("/Game/DevilApproaches/Characters/%s/%s.%s"), CharacterId, CharacterId, CharacterId);
        USkeletalMesh* SkelMesh = LoadObject<USkeletalMesh>(nullptr, *MeshPath);
        if (!SkelMesh) return;

        const FBox Bounds = SkelMesh->GetBounds().GetBox();
        const float RawHeight = FMath::Max(Bounds.GetSize().Z, 1.0f);
        const float Scale = TargetHeightCm / RawHeight;
        const float ZOffset = -Bounds.Min.Z * Scale;

        ASkeletalMeshActor* Actor = World->SpawnActor<ASkeletalMeshActor>(GroundPos + FVector(0.0f, 0.0f, ZOffset), FRotator(0.0f, YawDeg, 0.0f));
        if (Actor && Actor->GetSkeletalMeshComponent())
        {
            USkeletalMeshComponent* SkelComp = Actor->GetSkeletalMeshComponent();
            SkelComp->SetMobility(EComponentMobility::Movable);
            SkelComp->SetSkeletalMesh(SkelMesh);
            SkelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Actor->SetActorScale3D(FVector(Scale));

            const FString AnimAsset = FString::Printf(TEXT("%s%s_Armature_Idle"), CharacterId, CharacterId);
            const FString AnimPath = FString::Printf(TEXT("/Game/DevilApproaches/Characters/%s/%s.%s"), CharacterId, *AnimAsset, *AnimAsset);
            if (UAnimSequence* IdleAnim = LoadObject<UAnimSequence>(nullptr, *AnimPath))
            {
                SkelComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                SkelComp->PlayAnimation(IdleAnim, true);
            }
        }
    }
}

ADevilApproachesGameMode::ADevilApproachesGameMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ADungeonPlayerController::StaticClass();
    HUDClass = ADevilApproachesHUD::StaticClass();
}

void ADevilApproachesGameMode::RefreshHeartMPCFromSim(UWorld* World)
{
    if (!World) return;
    UGameInstance* GI = World->GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    UMaterialParameterCollection* HeartMPC = LoadObject<UMaterialParameterCollection>(nullptr, kPathHeartMPC);
    if (!SimSub || !HeartMPC) return;

    const auto& Sim = SimSub->GetSim();
    const auto& Report = Sim.genReport();
    const float TileCm = static_cast<float>(Sim.grid().tileSizeCm());
    const FVector HeartWorld((Report.heartCoord.x + 0.5f) * TileCm, (Report.heartCoord.y + 0.5f) * TileCm, 0.0f);
    const float MaxHP = static_cast<float>(FMath::Max(1, Sim.maxDungeonHeartHP()));
    const float HealthRatio = FMath::Clamp(static_cast<float>(Sim.dungeonHeartHP()) / MaxHP, 0.0f, 1.0f);

    UKismetMaterialLibrary::SetVectorParameterValue(
        World,
        HeartMPC,
        TEXT("HeartWorldXY"),
        FLinearColor(HeartWorld.X, HeartWorld.Y, TileCm, 520.0f));
    UKismetMaterialLibrary::SetScalarParameterValue(World, HeartMPC, TEXT("HeartHealthRatio"), HealthRatio);
}

void ADevilApproachesGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HeartPulseTimerHandle);
    }
    Super::EndPlay(EndPlayReason);
}

void ADevilApproachesGameMode::BeginPlay()
{
    Super::BeginPlay();

    HeartSimTimeAccum = 0.0f;
    HeartFlowPhaseAccum = 0.0f;

    UWorld* World = GetWorld();
    if (!World) return;

    UGameInstance* GI = GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (SimSub)
    {
        SimSub->StartNewCampaign(20261226);
    }

    // Spawn procedural chunk visual builder mirroring DevilCore grid
    AChunkVisualBuilder* Builder = World->SpawnActor<AChunkVisualBuilder>(FVector::ZeroVector, FRotator::ZeroRotator);
    if (Builder)
    {
        UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        UStaticMesh* OreMesh = LoadAlfredMesh(TEXT("ENV_ORE_VEIN_01"));
        Builder->SolidRockMesh = CubeMesh;
        Builder->FloorTileMesh = CubeMesh;
        Builder->OreVeinMesh = OreMesh ? OreMesh : CubeMesh;
        Builder->SyncFromSubsystem();
    }

    // Compute Dungeon Heart world center matching ChunkVisualBuilder & DungeonPlayerController (200 cm tile size)
    FVector HeartWorld(6500.0f, 6500.0f, 0.0f);
    if (SimSub)
    {
        const auto& Report = SimSub->GetSim().genReport();
        const float TileCm = static_cast<float>(SimSub->GetSim().grid().tileSizeCm());
        HeartWorld = FVector((Report.heartCoord.x + 0.5f) * TileCm, (Report.heartCoord.y + 0.5f) * TileCm, 0.0f);
    }

    // Symmetrical dark gothic Dungeon Heart shrine: 2 flanking basalt pillars + 2 braziers seated on raised cardinal dais piers
    UStaticMesh* DaisMesh = LoadGothicMesh(TEXT("ENV_HEART_SHRINE_DAIS"));
    const float PierZ = DaisMesh ? kHeartDaisPierHeightCm : 0.0f;
    SpawnNormalizedProp(World, TEXT("ENV_BASALT_PILLAR_01"),          HeartWorld + FVector(-190.0f, 0.0f, PierZ), 320.0f, 0.0f);
    SpawnNormalizedProp(World, TEXT("ENV_BASALT_PILLAR_01"),          HeartWorld + FVector(190.0f, 0.0f, PierZ),  320.0f, 180.0f);
    SpawnNormalizedProp(World, TEXT("PROP_GATE_COLOSSUS_BRAZIER_01"), HeartWorld + FVector(0.0f, -190.0f, PierZ), 110.0f, 0.0f);
    SpawnNormalizedProp(World, TEXT("PROP_GATE_COLOSSUS_BRAZIER_01"), HeartWorld + FVector(0.0f, 190.0f, PierZ),  110.0f, 45.0f);

    // Spawn Dungeon Heart obsidian plinth + collar ring + sculpted pulsing M_Heart_Veined core
    UStaticMesh* HeartCubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* HeartCylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* SculptedHeartMesh = LoadGothicMesh(TEXT("ENV_HEART_SCULPTED"));
    UMaterialInterface* WallBasaltMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Wall_Basalt.M_Wall_Basalt"));
    UMaterialInterface* WallFortMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Wall_Fortified.M_Wall_Fortified"));
    UMaterialInterface* BloodChannelMat = LoadObject<UMaterialInterface>(nullptr, kPathBloodChannelMat);
    UMaterialInterface* HeartVeinedBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Heart_Veined.M_Heart_Veined"));

    if (DaisMesh)
    {
        if (AStaticMeshActor* DaisActor = World->SpawnActor<AStaticMeshActor>(HeartWorld, FRotator::ZeroRotator))
        {
            DaisActor->Tags.Add(TEXT("DungeonHeartDais"));
            if (UStaticMeshComponent* DaisComp = DaisActor->GetStaticMeshComponent())
            {
                DaisComp->SetMobility(EComponentMobility::Movable);
                DaisComp->SetStaticMesh(DaisMesh);
                DaisComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                DaisComp->SetCastShadow(false);
                DaisActor->SetActorScale3D(FVector(1.0f));

                const TArray<FName> SlotNames = DaisComp->GetMaterialSlotNames();
                for (int32 SlotIdx = 0; SlotIdx < SlotNames.Num(); ++SlotIdx)
                {
                    const FString SlotStr = SlotNames[SlotIdx].ToString();
                    if (SlotStr.Contains(TEXT("Blood"), ESearchCase::IgnoreCase) || SlotIdx == 1)
                    {
                        if (BloodChannelMat)
                        {
                            DaisComp->SetMaterial(SlotIdx, BloodChannelMat);
                        }
                    }
                    else if (WallFortMat)
                    {
                        DaisComp->SetMaterial(SlotIdx, WallFortMat);
                    }
                }
                if (SlotNames.Num() >= 1 && WallFortMat)
                {
                    DaisComp->SetMaterial(0, WallFortMat);
                }
                if (SlotNames.Num() >= 2 && BloodChannelMat)
                {
                    DaisComp->SetMaterial(1, BloodChannelMat);
                }
            }
        }
    }

    if (HeartCubeMesh)
    {
        if (AStaticMeshActor* PlinthActor = World->SpawnActor<AStaticMeshActor>(HeartWorld + FVector(0.0f, 0.0f, 18.0f), FRotator::ZeroRotator))
        {
            PlinthActor->Tags.Add(TEXT("DungeonHeartPlinth"));
            if (UStaticMeshComponent* PlinthComp = PlinthActor->GetStaticMeshComponent())
            {
                PlinthComp->SetMobility(EComponentMobility::Movable);
                PlinthComp->SetStaticMesh(HeartCubeMesh);
                PlinthComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                PlinthComp->SetCastShadow(false);
                PlinthActor->SetActorScale3D(FVector(1.55f, 1.55f, 0.36f));
                if (WallBasaltMat)
                {
                    PlinthComp->SetMaterial(0, WallBasaltMat);
                }
            }
        }
    }

    if (HeartCylinderMesh)
    {
        if (AStaticMeshActor* CollarActor = World->SpawnActor<AStaticMeshActor>(HeartWorld + FVector(0.0f, 0.0f, 42.0f), FRotator::ZeroRotator))
        {
            CollarActor->Tags.Add(TEXT("DungeonHeartCollar"));
            if (UStaticMeshComponent* CollarComp = CollarActor->GetStaticMeshComponent())
            {
                CollarComp->SetMobility(EComponentMobility::Movable);
                CollarComp->SetStaticMesh(HeartCylinderMesh);
                CollarComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                CollarComp->SetCastShadow(false);
                CollarActor->SetActorScale3D(FVector(1.22f, 1.22f, 0.14f));
                if (WallFortMat ? WallFortMat : WallBasaltMat)
                {
                    CollarComp->SetMaterial(0, WallFortMat ? WallFortMat : WallBasaltMat);
                }
            }
        }
    }

    TWeakObjectPtr<AStaticMeshActor> WeakHeartCore;
    TWeakObjectPtr<UMaterialInstanceDynamic> WeakHeartCrystalMat;
    constexpr float HeartBaseScale = 1.32f;
    constexpr float HeartBaseZ = 54.0f;

    if (SculptedHeartMesh)
    {
        if (AStaticMeshActor* HeartActor = World->SpawnActor<AStaticMeshActor>(HeartWorld + FVector(0.0f, 0.0f, HeartBaseZ), FRotator::ZeroRotator))
        {
            HeartActor->Tags.Add(TEXT("DungeonHeartCore"));
            if (UStaticMeshComponent* Comp = HeartActor->GetStaticMeshComponent())
            {
                Comp->SetMobility(EComponentMobility::Movable);
                Comp->SetStaticMesh(SculptedHeartMesh);
                Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Comp->SetCastShadow(false);
                HeartActor->SetActorScale3D(FVector(HeartBaseScale));

                if (HeartVeinedBaseMat)
                {
                    UMaterialInstanceDynamic* HeartDynMat = UMaterialInstanceDynamic::Create(HeartVeinedBaseMat, HeartActor);
                    if (HeartDynMat)
                    {
                        HeartDynMat->SetScalarParameterValue(TEXT("PulseEmissive"), 2.2f);
                        HeartDynMat->SetVectorParameterValue(TEXT("EmissiveTint"), FLinearColor(1.0f, 0.36f, 0.14f, 1.0f));

                        int32 VeinedSlot = 0;
                        const TArray<FName> SlotNames = Comp->GetMaterialSlotNames();
                        for (int32 i = 0; i < SlotNames.Num(); ++i)
                        {
                            if (SlotNames[i].ToString().Contains(TEXT("Veined"), ESearchCase::IgnoreCase))
                            {
                                VeinedSlot = i;
                                break;
                            }
                        }
                        Comp->SetMaterial(VeinedSlot, HeartDynMat);
                        WeakHeartCrystalMat = HeartDynMat;
                    }
                }
            }
            WeakHeartCore = HeartActor;
        }
    }

    // Reuse/dim existing template lights to avoid competing directional light warnings;
    // keep 1 angled directional volumetric shaft + 1 primary HeartLight shadow caster (point-light shadow budget).
    TArray<AActor*> ExistingDirLights;
    UGameplayStatics::GetAllActorsOfClass(World, ADirectionalLight::StaticClass(), ExistingDirLights);
    ADirectionalLight* DirLight = ExistingDirLights.Num() > 0
        ? Cast<ADirectionalLight>(ExistingDirLights[0])
        : World->SpawnActor<ADirectionalLight>(HeartWorld + FVector(-1500, -1500, 3000), FRotator(-44.0f, 36.0f, 0.0f));
    if (DirLight)
    {
        DirLight->SetActorRotation(FRotator(-44.0f, 36.0f, 0.0f));
        if (UDirectionalLightComponent* Comp = Cast<UDirectionalLightComponent>(DirLight->GetLightComponent()))
        {
            Comp->SetMobility(EComponentMobility::Movable);
            Comp->SetIntensity(1.65f);
            Comp->SetLightColor(FLinearColor(0.58f, 0.68f, 0.94f));
            Comp->SetCastShadows(true);
            Comp->SetCastVolumetricShadow(true);
            Comp->SetVolumetricScatteringIntensity(2.4f);
            Comp->LightingChannels.bChannel0 = true;
            Comp->LightingChannels.bChannel1 = true;
        }
    }

    // Low-height radial HeartLight (Z = 105 cm, character chest height) casting crisp radial shadows
    // from pillars, braziers, and walking characters directly through the ground-level mist
    TWeakObjectPtr<APointLight> WeakHeartLight;
    if (APointLight* HeartLight = World->SpawnActor<APointLight>(HeartWorld + FVector(0.0f, 0.0f, 105.0f), FRotator::ZeroRotator))
    {
        HeartLight->Tags.Add(TEXT("DungeonHeartLight"));
        if (UPointLightComponent* Comp = Cast<UPointLightComponent>(HeartLight->GetLightComponent()))
        {
            Comp->SetIntensity(18000.0f);
            Comp->SetAttenuationRadius(2200.0f);
            Comp->SetSourceRadius(14.0f);
            Comp->SetLightColor(FLinearColor(1.0f, 0.42f, 0.18f));
            Comp->SetMobility(EComponentMobility::Movable);
            Comp->SetCastShadows(true);
            Comp->SetCastVolumetricShadow(true);
            Comp->SetVolumetricScatteringIntensity(14.0f);
            Comp->LightingChannels.bChannel0 = true;
            Comp->LightingChannels.bChannel1 = true;
        }
        WeakHeartLight = HeartLight;
    }

    // Warm flickering ember point lights above both Dungeon Heart braziers (non-shadow-casting per 1440p point-light budget)
    auto SpawnBrazierLight = [World](const FVector& Pos) -> TWeakObjectPtr<APointLight>
    {
        APointLight* Light = World->SpawnActor<APointLight>(Pos, FRotator::ZeroRotator);
        if (Light)
        {
            Light->Tags.Add(TEXT("HeartBrazierLight"));
            if (UPointLightComponent* Comp = Cast<UPointLightComponent>(Light->GetLightComponent()))
            {
                Comp->SetIntensity(3500.0f);
                Comp->SetAttenuationRadius(1100.0f);
                Comp->SetSourceRadius(18.0f);
                Comp->SetLightColor(FLinearColor(1.0f, 0.38f, 0.09f));
                Comp->SetMobility(EComponentMobility::Movable);
                Comp->SetCastShadows(false);
                Comp->SetCastVolumetricShadow(false);
                Comp->SetVolumetricScatteringIntensity(0.9f);
            }
        }
        return Light;
    };

    const TWeakObjectPtr<APointLight> LeftBrazierLight = SpawnBrazierLight(HeartWorld + FVector(0.0f, -190.0f, 145.0f + PierZ));
    const TWeakObjectPtr<APointLight> RightBrazierLight = SpawnBrazierLight(HeartWorld + FVector(0.0f, 190.0f, 145.0f + PierZ));

    UMaterialParameterCollection* HeartMPC = LoadObject<UMaterialParameterCollection>(nullptr, kPathHeartMPC);
    if (HeartMPC)
    {
        RefreshHeartMPCFromSim(World);
        UKismetMaterialLibrary::SetScalarParameterValue(World, HeartMPC, TEXT("LubDubPulse"), ComputeHeartPulseAlpha(0.0f));
        UKismetMaterialLibrary::SetScalarParameterValue(World, HeartMPC, TEXT("HeartFlowPhase"), 0.0f);
    }

    const TWeakObjectPtr<ADevilApproachesGameMode> WeakSelf(this);
    const TWeakObjectPtr<UWorld> WeakWorld(World);
    const TWeakObjectPtr<UDungeonSimSubsystem> WeakSimSub(SimSub);
    const TWeakObjectPtr<UMaterialParameterCollection> WeakHeartMPC(HeartMPC);
    World->GetTimerManager().SetTimer(
        HeartPulseTimerHandle,
        [WeakSelf, WeakWorld, WeakSimSub, WeakHeartMPC, HeartWorld, WeakHeartCore, WeakHeartCrystalMat, WeakHeartLight, LeftBrazierLight, RightBrazierLight]()
        {
            ADevilApproachesGameMode* Self = WeakSelf.Get();
            UWorld* W = WeakWorld.Get();
            if (!Self || !W) return;

            UDungeonSimSubsystem* ActiveSimSub = WeakSimSub.Get();
            const bool bOnMainMenu = ActiveSimSub && (ActiveSimSub->GetMenuFlowPhase() != EMenuFlowPhase::InGame);
            if (!bOnMainMenu && ActiveSimSub && ActiveSimSub->IsEffectivePaused())
            {
                return;
            }

            const float SpeedMult = bOnMainMenu ? 1.0f : (ActiveSimSub ? static_cast<float>(ActiveSimSub->GetSim().speedMultiplier()) : 1.0f);
            const bool bThreatActive = ActiveSimSub ? ActiveSimSub->GetSim().isWaveActive() : false;
            constexpr float CalmHeartRateMultiplier = 0.48f;
            static float CurrentHeartRateMultiplier = CalmHeartRateMultiplier;
            CurrentHeartRateMultiplier = FMath::FInterpTo(
                CurrentHeartRateMultiplier,
                bThreatActive ? 1.0f : CalmHeartRateMultiplier,
                0.03f,
                2.5f);
            const float SimStep = 0.03f * FMath::Max(SpeedMult, 0.0f) * CurrentHeartRateMultiplier;
            Self->HeartSimTimeAccum += SimStep;
            const float T = Self->HeartSimTimeAccum;

            // Continuous inhale/exhale + double-beat lub-dub pulse curve
            const float PulseAlpha = ComputeHeartPulseAlpha(T);
            const float InhaleExhale = 0.5f + 0.5f * FMath::Sin(T * 1.4f);
            Self->HeartFlowPhaseAccum += SimStep * (0.55f + 0.95f * PulseAlpha);
            const float Beat = 1.0f + 0.045f * InhaleExhale + 0.075f * PulseAlpha;
            const float BobZ = 6.0f * FMath::Sin(T * 1.8f);
            const float SpinYaw = FMath::Fmod(T * 24.0f, 360.0f);

            if (AStaticMeshActor* Core = WeakHeartCore.Get())
            {
                Core->SetActorLocation(HeartWorld + FVector(0.0f, 0.0f, 54.0f + BobZ));
                Core->SetActorScale3D(FVector(1.32f * Beat));
                Core->SetActorRotation(FRotator(0.0f, SpinYaw, 0.0f));
            }

            if (UMaterialInstanceDynamic* CrystalMat = WeakHeartCrystalMat.Get())
            {
                CrystalMat->SetScalarParameterValue(TEXT("PulseEmissive"), FMath::Lerp(1.10f, 2.20f, PulseAlpha));
                const FLinearColor EmissiveTint = FMath::Lerp(
                    FLinearColor(0.95f, 0.16f, 0.06f, 1.0f),
                    FLinearColor(1.00f, 0.48f, 0.16f, 1.0f),
                    PulseAlpha);
                CrystalMat->SetVectorParameterValue(TEXT("EmissiveTint"), EmissiveTint);
            }

            if (APointLight* HL = WeakHeartLight.Get())
            {
                if (UPointLightComponent* Comp = Cast<UPointLightComponent>(HL->GetLightComponent()))
                {
                    const float Flicker = 0.92f
                        + 0.05f * FMath::Sin(T * 8.1f)
                        + 0.03f * FMath::Cos(T * 15.3f);
                    Comp->SetIntensity(FMath::Lerp(11500.0f, 14500.0f, PulseAlpha) * Flicker);
                    const FLinearColor LightCol = FMath::Lerp(
                        FLinearColor(1.0f, 0.34f, 0.11f),
                        FLinearColor(1.0f, 0.56f, 0.20f),
                        PulseAlpha);
                    Comp->SetLightColor(LightCol);
                }
            }

            auto UpdateFlicker = [T](const TWeakObjectPtr<APointLight>& LightPtr, float Phase)
            {
                APointLight* L = LightPtr.Get();
                if (!L) return;
                if (UPointLightComponent* Comp = Cast<UPointLightComponent>(L->GetLightComponent()))
                {
                    const float Wave = 0.85f
                        + 0.10f * FMath::Sin(T * 7.3f + Phase)
                        + 0.06f * FMath::Sin(T * 13.7f + Phase * 1.9f)
                        + 0.04f * FMath::Cos(T * 21.1f + Phase * 0.7f);
                    Comp->SetIntensity(3500.0f * FMath::Clamp(Wave, 0.65f, 1.20f));
                    const float WarmShift = FMath::Clamp(0.36f + 0.05f * FMath::Sin(T * 5.9f + Phase), 0.30f, 0.44f);
                    Comp->SetLightColor(FLinearColor(1.0f, WarmShift, 0.09f));
                }
            };
            UpdateFlicker(LeftBrazierLight, 0.0f);
            UpdateFlicker(RightBrazierLight, 2.3f);

            if (UMaterialParameterCollection* MPC = WeakHeartMPC.Get())
            {
                UKismetMaterialLibrary::SetScalarParameterValue(W, MPC, TEXT("LubDubPulse"), PulseAlpha);
                UKismetMaterialLibrary::SetScalarParameterValue(W, MPC, TEXT("HeartFlowPhase"), Self->HeartFlowPhaseAccum);
                if (ActiveSimSub)
                {
                    const auto& Sim = ActiveSimSub->GetSim();
                    const float MaxHP = static_cast<float>(FMath::Max(1, Sim.maxDungeonHeartHP()));
                    const float HealthRatio = FMath::Clamp(static_cast<float>(Sim.dungeonHeartHP()) / MaxHP, 0.0f, 1.0f);
                    UKismetMaterialLibrary::SetScalarParameterValue(W, MPC, TEXT("HeartHealthRatio"), HealthRatio);
                }
            }
        },
        0.03f,
        true);

    // Dense ground-level subterranean mist (hugs Z = 0..150 cm where characters walk, fades cleanly above)
    // so characters & pillars carve long radial 3D shadow corridors through the low-lying mist
    if (AExponentialHeightFog* FogActor = World->SpawnActor<AExponentialHeightFog>(FVector(0.0f, 0.0f, 40.0f), FRotator::ZeroRotator))
    {
        if (UExponentialHeightFogComponent* FogComp = FogActor->GetComponent())
        {
            FogComp->SetFogDensity(0.16f);
            FogComp->SetFogHeightFalloff(1.45f);
            FogComp->SetFogInscatteringColor(FLinearColor(0.08f, 0.11f, 0.18f, 1.0f));
            FogComp->SetStartDistance(520.0f);
            FogComp->SetFogMaxOpacity(0.55f);
            FogComp->bEnableVolumetricFog = true;
            FogComp->SetVolumetricFogStartDistance(0.0f);
            FogComp->SetVolumetricFogScatteringDistribution(0.76f);
            FogComp->SetVolumetricFogExtinctionScale(3.6f);
            FogComp->SetVolumetricFogDistance(4200.0f);
            FogComp->SetVolumetricFogAlbedo(FColor(195, 208, 228));
        }
    }

    // Unbound post-process volume for dark gothic filmic contrast, ember bloom, vignette, and calibrated exposure
    if (APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator))
    {
        PPV->bUnbound = true;
        FPostProcessSettings& S = PPV->Settings;

        S.bOverride_AutoExposureMethod = true;
        S.AutoExposureMethod = AEM_Histogram;
        S.bOverride_AutoExposureBias = true;
        S.AutoExposureBias = 0.30f;
        S.bOverride_AutoExposureMinBrightness = true;
        S.AutoExposureMinBrightness = 0.25f;
        S.bOverride_AutoExposureMaxBrightness = true;
        S.AutoExposureMaxBrightness = 2.0f;

        S.bOverride_BloomIntensity = true;
        S.BloomIntensity = 0.40f;
        S.bOverride_BloomThreshold = true;
        S.BloomThreshold = 0.92f;

        S.bOverride_VignetteIntensity = true;
        S.VignetteIntensity = 0.42f;

        S.bOverride_ColorContrast = true;
        S.ColorContrast = FVector4(1.06f, 1.05f, 1.04f, 1.0f);
        S.bOverride_ColorSaturation = true;
        S.ColorSaturation = FVector4(0.95f, 0.93f, 0.97f, 1.0f);
        S.bOverride_ColorGain = true;
        S.ColorGain = FVector4(1.04f, 1.00f, 0.97f, 1.0f);
        S.bOverride_ColorGamma = true;
        S.ColorGamma = FVector4(1.01f, 1.00f, 1.02f, 1.0f);

        S.bOverride_FilmSlope = true;
        S.FilmSlope = 0.86f;
        S.bOverride_FilmToe = true;
        S.FilmToe = 0.50f;
    }

    TArray<AActor*> ExistingSkyLights;
    UGameplayStatics::GetAllActorsOfClass(World, ASkyLight::StaticClass(), ExistingSkyLights);
    ASkyLight* Sky = ExistingSkyLights.Num() > 0
        ? Cast<ASkyLight>(ExistingSkyLights[0])
        : World->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator);
    if (Sky)
    {
        if (USkyLightComponent* Comp = Sky->GetLightComponent())
        {
            Comp->SetMobility(EComponentMobility::Movable);
            Comp->SetIntensity(1.15f);
            Comp->SetLightColor(FLinearColor(0.42f, 0.50f, 0.70f));
        }
    }

    // Wire interactive strategy camera & click-to-dig controller
    if (ACameraActor* Cam = World->SpawnActor<ACameraActor>(HeartWorld + FVector(-2200.0f, -2200.0f, 2600.0f), FRotator::ZeroRotator))
    {
        if (UCameraComponent* CamComp = Cam->GetCameraComponent())
        {
            CamComp->SetFieldOfView(50.0f);
        }
        if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
        {
            PC->SetChunkBuilder(Builder);
            PC->SetStrategyCamera(Cam, HeartWorld);
        }
    }
}
