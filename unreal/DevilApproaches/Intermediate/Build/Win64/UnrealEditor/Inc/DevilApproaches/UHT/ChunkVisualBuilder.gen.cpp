// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
#include "ChunkVisualBuilder.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_UOBJECT");
void EmptyLinkFunctionForGeneratedCodeChunkVisualBuilder() {}

// ********** Begin Cross Module References ********************************************************
COREUOBJECT_API UScriptStruct* Z_Construct_UScriptStruct_FIntPoint(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_AActor(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UMaterialInstanceDynamic(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UMaterialInterface(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_APointLight(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UStaticMesh(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UStaticMeshComponent(ETypeConstructPhase);
// ********** End Cross Module References **********************************************************

// ********** Begin Same Module References *********************************************************
UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase);
DEVILAPPROACHES_API UScriptStruct* Z_Construct_UScriptStruct_FChunkHISMSet(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_AChunkVisualBuilder(ETypeConstructPhase);
DEVILAPPROACHES_API UScriptStruct* Z_Construct_UScriptStruct_FCrumbleShard(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_AChunkVisualBuilder(ETypeConstructPhase);
// ********** End Same Module References ***********************************************************
#define UHT_STRUCT_BASE(INIT) UE::CodeGen::ConstInit::TCompiledInObjectPtr<const FStructBaseChain>(UE::Private::AsStructBaseChain(INIT))

// ********** Begin ScriptStruct FChunkHISMSet *****************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UScriptStruct_FChunkHISMSet_Statics
struct UHT_STATICS
{
	static inline consteval int32 GetStructSize() { return DataSizeOf<FChunkHISMSet>(); }
	static inline consteval int16 GetStructAlignment() { return alignof(FChunkHISMSet); }
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WallInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WallVarBInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTier1Instances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTier2Instances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTier3Instances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTrimInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedCrownInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SolidRockInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BedrockInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GoldSeamInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_UnclaimedFloorInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_EnemyFloorInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_HazardFloorInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FogInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_OreInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomTreasuryInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomStockpileInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomLairInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomPenInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomTrainingInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomArchiveInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomHeartInstances_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
#endif // WITH_METADATA

// ********** Begin ScriptStruct FChunkHISMSet constinit property declarations *********************
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WallInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WallVarBInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTier1Instances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTier2Instances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTier3Instances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTrimInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedCrownInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SolidRockInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_BedrockInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GoldSeamInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_UnclaimedFloorInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_EnemyFloorInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_HazardFloorInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FogInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_OreInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomTreasuryInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomStockpileInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomLairInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomPenInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomTrainingInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomArchiveInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomHeartInstances;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End ScriptStruct FChunkHISMSet constinit property declarations ***********************
	static void* NewStructOps()
	{
		return (UScriptStruct::ICppStructOps*)new UScriptStruct::TCppStructOps<FChunkHISMSet>();
	}
	static const UECodeGen_Private::FStructParams StructParams;
}; // struct UHT_STATICS

// ********** Begin ScriptStruct FChunkHISMSet Property Definitions ********************************
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WallInstances = { "WallInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, WallInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WallInstances_MetaData), NewProp_WallInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WallVarBInstances = { "WallVarBInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, WallVarBInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WallVarBInstances_MetaData), NewProp_WallVarBInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTier1Instances = { "FortifiedTier1Instances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FortifiedTier1Instances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTier1Instances_MetaData), NewProp_FortifiedTier1Instances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTier2Instances = { "FortifiedTier2Instances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FortifiedTier2Instances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTier2Instances_MetaData), NewProp_FortifiedTier2Instances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTier3Instances = { "FortifiedTier3Instances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FortifiedTier3Instances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTier3Instances_MetaData), NewProp_FortifiedTier3Instances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTrimInstances = { "FortifiedTrimInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FortifiedTrimInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTrimInstances_MetaData), NewProp_FortifiedTrimInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedCrownInstances = { "FortifiedCrownInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FortifiedCrownInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedCrownInstances_MetaData), NewProp_FortifiedCrownInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SolidRockInstances = { "SolidRockInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, SolidRockInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SolidRockInstances_MetaData), NewProp_SolidRockInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_BedrockInstances = { "BedrockInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, BedrockInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BedrockInstances_MetaData), NewProp_BedrockInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GoldSeamInstances = { "GoldSeamInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, GoldSeamInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GoldSeamInstances_MetaData), NewProp_GoldSeamInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorInstances = { "FloorInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FloorInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorInstances_MetaData), NewProp_FloorInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_UnclaimedFloorInstances = { "UnclaimedFloorInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, UnclaimedFloorInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_UnclaimedFloorInstances_MetaData), NewProp_UnclaimedFloorInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_EnemyFloorInstances = { "EnemyFloorInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, EnemyFloorInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_EnemyFloorInstances_MetaData), NewProp_EnemyFloorInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_HazardFloorInstances = { "HazardFloorInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, HazardFloorInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_HazardFloorInstances_MetaData), NewProp_HazardFloorInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FogInstances = { "FogInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, FogInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FogInstances_MetaData), NewProp_FogInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_OreInstances = { "OreInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, OreInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_OreInstances_MetaData), NewProp_OreInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomTreasuryInstances = { "RoomTreasuryInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomTreasuryInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomTreasuryInstances_MetaData), NewProp_RoomTreasuryInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomStockpileInstances = { "RoomStockpileInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomStockpileInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomStockpileInstances_MetaData), NewProp_RoomStockpileInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomLairInstances = { "RoomLairInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomLairInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomLairInstances_MetaData), NewProp_RoomLairInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomPenInstances = { "RoomPenInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomPenInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomPenInstances_MetaData), NewProp_RoomPenInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomTrainingInstances = { "RoomTrainingInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomTrainingInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomTrainingInstances_MetaData), NewProp_RoomTrainingInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomArchiveInstances = { "RoomArchiveInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomArchiveInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomArchiveInstances_MetaData), NewProp_RoomArchiveInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomHeartInstances = { "RoomHeartInstances", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FChunkHISMSet, RoomHeartInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomHeartInstances_MetaData), NewProp_RoomHeartInstances_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WallInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WallVarBInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTier1Instances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTier2Instances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTier3Instances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTrimInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedCrownInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SolidRockInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BedrockInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GoldSeamInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_UnclaimedFloorInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_EnemyFloorInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_HazardFloorInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FogInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_OreInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomTreasuryInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomStockpileInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomLairInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomPenInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomTrainingInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomArchiveInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomHeartInstances,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End ScriptStruct FChunkHISMSet Property Definitions **********************************
const UECodeGen_Private::FStructParams UHT_STATICS::StructParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	&NewStructOps,
	"ChunkHISMSet",
	UHT_STATICS::PropPointers,
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	DataSizeOf<FChunkHISMSet>(),
	alignof(FChunkHISMSet),
	RF_Public|RF_Transient|RF_MarkAsNative,
	EStructFlags(0x00000005),
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FStructRegistrationInfo Z_Registration_Info_UScriptStruct_FChunkHISMSet;
UScriptStruct* Z_Construct_UScriptStruct_FChunkHISMSet(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!Z_Registration_Info_UScriptStruct_FChunkHISMSet.OuterSingleton)
		{
			Z_Registration_Info_UScriptStruct_FChunkHISMSet.OuterSingleton = GetStaticStruct(Z_Construct_UScriptStruct_FChunkHISMSet, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("ChunkHISMSet"));
		}
		return Z_Registration_Info_UScriptStruct_FChunkHISMSet.OuterSingleton;
	}
	if (!Z_Registration_Info_UScriptStruct_FChunkHISMSet.InnerSingleton)
	{
		UECodeGen_Private::ConstructUScriptStruct(Z_Registration_Info_UScriptStruct_FChunkHISMSet.InnerSingleton, UHT_STATICS::StructParams);
	}
	return CastChecked<UScriptStruct>(Z_Registration_Info_UScriptStruct_FChunkHISMSet.InnerSingleton);
}
#undef UHT_STATICS
// ********** End ScriptStruct FChunkHISMSet *******************************************************

// ********** Begin ScriptStruct FCrumbleShard *****************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UScriptStruct_FCrumbleShard_Statics
struct UHT_STATICS
{
	static inline consteval int32 GetStructSize() { return DataSizeOf<FCrumbleShard>(); }
	static inline consteval int16 GetStructAlignment() { return alignof(FCrumbleShard); }
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MeshComp_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
#endif // WITH_METADATA

// ********** Begin ScriptStruct FCrumbleShard constinit property declarations *********************
	static const UECodeGen_Private::FObjectPropertyParams NewProp_MeshComp;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End ScriptStruct FCrumbleShard constinit property declarations ***********************
	static void* NewStructOps()
	{
		return (UScriptStruct::ICppStructOps*)new UScriptStruct::TCppStructOps<FCrumbleShard>();
	}
	static const UECodeGen_Private::FStructParams StructParams;
}; // struct UHT_STATICS

// ********** Begin ScriptStruct FCrumbleShard Property Definitions ********************************
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_MeshComp = { "MeshComp", nullptr, (EPropertyFlags)0x0010000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(FCrumbleShard, MeshComp), Z_Construct_UClass_UStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MeshComp_MetaData), NewProp_MeshComp_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MeshComp,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End ScriptStruct FCrumbleShard Property Definitions **********************************
const UECodeGen_Private::FStructParams UHT_STATICS::StructParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	&NewStructOps,
	"CrumbleShard",
	UHT_STATICS::PropPointers,
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	DataSizeOf<FCrumbleShard>(),
	alignof(FCrumbleShard),
	RF_Public|RF_Transient|RF_MarkAsNative,
	EStructFlags(0x00000005),
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FStructRegistrationInfo Z_Registration_Info_UScriptStruct_FCrumbleShard;
UScriptStruct* Z_Construct_UScriptStruct_FCrumbleShard(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!Z_Registration_Info_UScriptStruct_FCrumbleShard.OuterSingleton)
		{
			Z_Registration_Info_UScriptStruct_FCrumbleShard.OuterSingleton = GetStaticStruct(Z_Construct_UScriptStruct_FCrumbleShard, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("CrumbleShard"));
		}
		return Z_Registration_Info_UScriptStruct_FCrumbleShard.OuterSingleton;
	}
	if (!Z_Registration_Info_UScriptStruct_FCrumbleShard.InnerSingleton)
	{
		UECodeGen_Private::ConstructUScriptStruct(Z_Registration_Info_UScriptStruct_FCrumbleShard.InnerSingleton, UHT_STATICS::StructParams);
	}
	return CastChecked<UScriptStruct>(Z_Registration_Info_UScriptStruct_FCrumbleShard.InnerSingleton);
}
#undef UHT_STATICS
// ********** End ScriptStruct FCrumbleShard *******************************************************

// ********** Begin Class AChunkVisualBuilder Function SyncFromSubsystem ***************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_AChunkVisualBuilder_SyncFromSubsystem_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function SyncFromSubsystem constinit property declarations *********************
// ********** End Function SyncFromSubsystem constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_AChunkVisualBuilder, nullptr, "SyncFromSubsystem", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_AChunkVisualBuilder_SyncFromSubsystem(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(AChunkVisualBuilder::execSyncFromSubsystem)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SyncFromSubsystem();
	P_NATIVE_END;
}
// ********** End Class AChunkVisualBuilder Function SyncFromSubsystem *****************************

// ********** Begin Class AChunkVisualBuilder ******************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UClass_AChunkVisualBuilder_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Mirrors authoritative DevilCore WorldGrid + RoomGraph + JobScheduler into per-chunk HISM instances (200 cm default tile).\n * Uses imported PBR materials and sculpted wall variants (ENV_WALL_DIRT_VAR_A/B, ENV_WALL_FORTIFIED),\n * incremental dirty-chunk rebuilds, single-slab non-overlapping Z floors, SimDelta-paused crumble debris,\n * emissive hover reticle, subtle dark-gold queued corner ticks, and room gothic point lights.\n */" },
#endif
		{ "IncludePath", "ChunkVisualBuilder.h" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Mirrors authoritative DevilCore WorldGrid + RoomGraph + JobScheduler into per-chunk HISM instances (200 cm default tile).\nUses imported PBR materials and sculpted wall variants (ENV_WALL_DIRT_VAR_A/B, ENV_WALL_FORTIFIED),\nincremental dirty-chunk rebuilds, single-slab non-overlapping Z floors, SimDelta-paused crumble debris,\nemissive hover reticle, subtle dark-gold queued corner ticks, and room gothic point lights." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SolidRockMesh_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DirtWallMesh_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DirtWallVarBMesh_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedWallMesh_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_OreVeinMesh_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorTileMesh_MetaData[] = {
		{ "Category", "DevilApproaches|Visuals" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ChunkHISMs_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorGoldInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_HoverReticleComp_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_HoverFaceComp_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_QueuedJobInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DragSelectInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SelectedRoomInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WaterSurfaceInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DoorInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DoorLockedInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_TrapInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_EnemyPortalInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BossNodeInstances_MetaData[] = {
		{ "Category", "ChunkVisualBuilder" },
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CachedCubeMesh_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CachedSphereMesh_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BasaltPillarMesh_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorClaimedPBR_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorUnclaimedPBR_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorEnemyPBR_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorHeartChannelPBR_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WallBasaltPBR_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WallFortifiedPBR_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTier3Mat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTier1Mat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FortifiedTier2Mat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorClaimedDyn_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FogMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BedrockMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FloorGoldMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SelectedRoomMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WaterSurfaceMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DoorLockedMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_TrapMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_HoverMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_HoverFaceMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_QueuedJobMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DragSelectMat_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_RoomLights_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_WallLanternPool_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ActiveCrumbleShards_MetaData[] = {
		{ "ModuleRelativePath", "Public/ChunkVisualBuilder.h" },
	};
#endif // WITH_METADATA

// ********** Begin Class AChunkVisualBuilder constinit property declarations **********************
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SolidRockMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DirtWallMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DirtWallVarBMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedWallMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_OreVeinMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorTileMesh;
	static const UECodeGen_Private::FStructPropertyParams NewProp_ChunkHISMs_ValueProp;
	static const UECodeGen_Private::FStructPropertyParams NewProp_ChunkHISMs_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_ChunkHISMs;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorGoldInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_HoverReticleComp;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_HoverFaceComp;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_QueuedJobInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DragSelectInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SelectedRoomInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WaterSurfaceInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DoorInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DoorLockedInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_TrapInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_EnemyPortalInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_BossNodeInstances;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_CachedCubeMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_CachedSphereMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_BasaltPillarMesh;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorClaimedPBR;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorUnclaimedPBR;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorEnemyPBR;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorHeartChannelPBR;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WallBasaltPBR;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WallFortifiedPBR;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTier3Mat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTier1Mat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FortifiedTier2Mat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorClaimedDyn;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FogMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_BedrockMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FloorGoldMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SelectedRoomMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WaterSurfaceMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DoorLockedMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_TrapMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_HoverMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_HoverFaceMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_QueuedJobMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_DragSelectMat;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_RoomLights_ValueProp;
	static const UECodeGen_Private::FUInt64PropertyParams NewProp_RoomLights_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_RoomLights;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_WallLanternPool_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_WallLanternPool;
	static const UECodeGen_Private::FStructPropertyParams NewProp_ActiveCrumbleShards_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_ActiveCrumbleShards;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Class AChunkVisualBuilder constinit property declarations ************************
	static constexpr UE::CodeGen::FClassNativeFunction Funcs[] = {
		{ .NameUTF8 = UTF8TEXT("SyncFromSubsystem"), .Pointer = &AChunkVisualBuilder::execSyncFromSubsystem },
	};
	static FTypeConstructFunc* DependentSingletons[];
	static constexpr FClassFunctionLinkInfo FuncInfo[] = {
		{ &Z_Construct_UFunction_AChunkVisualBuilder_SyncFromSubsystem, "SyncFromSubsystem" }, // b51cda5cf5a4690987a77b3302c3ad147e14b357
	};
	static_assert(UE_ARRAY_COUNT(FuncInfo) < 2048);
	static constexpr FCppClassTypeInfoStatic StaticCppClassTypeInfo = {
		TCppClassTypeTraits<AChunkVisualBuilder>::IsAbstract,
	};
	static const UECodeGen_Private::FClassParams ClassParams;
}; // struct UHT_STATICS

// ********** Begin Class AChunkVisualBuilder Property Definitions *********************************
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SolidRockMesh = { "SolidRockMesh", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, SolidRockMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SolidRockMesh_MetaData), NewProp_SolidRockMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DirtWallMesh = { "DirtWallMesh", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DirtWallMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DirtWallMesh_MetaData), NewProp_DirtWallMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DirtWallVarBMesh = { "DirtWallVarBMesh", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DirtWallVarBMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DirtWallVarBMesh_MetaData), NewProp_DirtWallVarBMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedWallMesh = { "FortifiedWallMesh", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FortifiedWallMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedWallMesh_MetaData), NewProp_FortifiedWallMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_OreVeinMesh = { "OreVeinMesh", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, OreVeinMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_OreVeinMesh_MetaData), NewProp_OreVeinMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorTileMesh = { "FloorTileMesh", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorTileMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorTileMesh_MetaData), NewProp_FloorTileMesh_MetaData) };
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_ChunkHISMs_ValueProp = { "ChunkHISMs", nullptr, (EPropertyFlags)0x0000008000000000, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, 1, Z_Construct_UScriptStruct_FChunkHISMSet, METADATA_PARAMS(0, nullptr) }; // 61bd1a7356f2a263f1141eab599bdbbf021b3435
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_ChunkHISMs_Key_KeyProp = { "ChunkHISMs_Key", nullptr, (EPropertyFlags)0x0000008000000000, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, 0, Z_Construct_UScriptStruct_FIntPoint, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_ChunkHISMs = { "ChunkHISMs", nullptr, (EPropertyFlags)0x0040008000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, ChunkHISMs), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ChunkHISMs_MetaData), NewProp_ChunkHISMs_MetaData) }; // 61bd1a7356f2a263f1141eab599bdbbf021b3435
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorGoldInstances = { "FloorGoldInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorGoldInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorGoldInstances_MetaData), NewProp_FloorGoldInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_HoverReticleComp = { "HoverReticleComp", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, HoverReticleComp), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_HoverReticleComp_MetaData), NewProp_HoverReticleComp_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_HoverFaceComp = { "HoverFaceComp", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, HoverFaceComp), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_HoverFaceComp_MetaData), NewProp_HoverFaceComp_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_QueuedJobInstances = { "QueuedJobInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, QueuedJobInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_QueuedJobInstances_MetaData), NewProp_QueuedJobInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DragSelectInstances = { "DragSelectInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DragSelectInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DragSelectInstances_MetaData), NewProp_DragSelectInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SelectedRoomInstances = { "SelectedRoomInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, SelectedRoomInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SelectedRoomInstances_MetaData), NewProp_SelectedRoomInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WaterSurfaceInstances = { "WaterSurfaceInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, WaterSurfaceInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WaterSurfaceInstances_MetaData), NewProp_WaterSurfaceInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DoorInstances = { "DoorInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DoorInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DoorInstances_MetaData), NewProp_DoorInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DoorLockedInstances = { "DoorLockedInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DoorLockedInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DoorLockedInstances_MetaData), NewProp_DoorLockedInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_TrapInstances = { "TrapInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, TrapInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_TrapInstances_MetaData), NewProp_TrapInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_EnemyPortalInstances = { "EnemyPortalInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, EnemyPortalInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_EnemyPortalInstances_MetaData), NewProp_EnemyPortalInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_BossNodeInstances = { "BossNodeInstances", nullptr, (EPropertyFlags)0x00400000000a0009, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, BossNodeInstances), Z_Construct_UClass_UHierarchicalInstancedStaticMeshComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BossNodeInstances_MetaData), NewProp_BossNodeInstances_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_CachedCubeMesh = { "CachedCubeMesh", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, CachedCubeMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CachedCubeMesh_MetaData), NewProp_CachedCubeMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_CachedSphereMesh = { "CachedSphereMesh", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, CachedSphereMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CachedSphereMesh_MetaData), NewProp_CachedSphereMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_BasaltPillarMesh = { "BasaltPillarMesh", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, BasaltPillarMesh), Z_Construct_UClass_UStaticMesh, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BasaltPillarMesh_MetaData), NewProp_BasaltPillarMesh_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorClaimedPBR = { "FloorClaimedPBR", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorClaimedPBR), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorClaimedPBR_MetaData), NewProp_FloorClaimedPBR_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorUnclaimedPBR = { "FloorUnclaimedPBR", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorUnclaimedPBR), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorUnclaimedPBR_MetaData), NewProp_FloorUnclaimedPBR_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorEnemyPBR = { "FloorEnemyPBR", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorEnemyPBR), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorEnemyPBR_MetaData), NewProp_FloorEnemyPBR_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorHeartChannelPBR = { "FloorHeartChannelPBR", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorHeartChannelPBR), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorHeartChannelPBR_MetaData), NewProp_FloorHeartChannelPBR_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WallBasaltPBR = { "WallBasaltPBR", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, WallBasaltPBR), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WallBasaltPBR_MetaData), NewProp_WallBasaltPBR_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WallFortifiedPBR = { "WallFortifiedPBR", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, WallFortifiedPBR), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WallFortifiedPBR_MetaData), NewProp_WallFortifiedPBR_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTier3Mat = { "FortifiedTier3Mat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FortifiedTier3Mat), Z_Construct_UClass_UMaterialInterface, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTier3Mat_MetaData), NewProp_FortifiedTier3Mat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTier1Mat = { "FortifiedTier1Mat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FortifiedTier1Mat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTier1Mat_MetaData), NewProp_FortifiedTier1Mat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FortifiedTier2Mat = { "FortifiedTier2Mat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FortifiedTier2Mat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FortifiedTier2Mat_MetaData), NewProp_FortifiedTier2Mat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorClaimedDyn = { "FloorClaimedDyn", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorClaimedDyn), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorClaimedDyn_MetaData), NewProp_FloorClaimedDyn_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FogMat = { "FogMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FogMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FogMat_MetaData), NewProp_FogMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_BedrockMat = { "BedrockMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, BedrockMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BedrockMat_MetaData), NewProp_BedrockMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FloorGoldMat = { "FloorGoldMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, FloorGoldMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FloorGoldMat_MetaData), NewProp_FloorGoldMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SelectedRoomMat = { "SelectedRoomMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, SelectedRoomMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SelectedRoomMat_MetaData), NewProp_SelectedRoomMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WaterSurfaceMat = { "WaterSurfaceMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, WaterSurfaceMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WaterSurfaceMat_MetaData), NewProp_WaterSurfaceMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DoorLockedMat = { "DoorLockedMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DoorLockedMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DoorLockedMat_MetaData), NewProp_DoorLockedMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_TrapMat = { "TrapMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, TrapMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_TrapMat_MetaData), NewProp_TrapMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_HoverMat = { "HoverMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, HoverMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_HoverMat_MetaData), NewProp_HoverMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_HoverFaceMat = { "HoverFaceMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, HoverFaceMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_HoverFaceMat_MetaData), NewProp_HoverFaceMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_QueuedJobMat = { "QueuedJobMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, QueuedJobMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_QueuedJobMat_MetaData), NewProp_QueuedJobMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_DragSelectMat = { "DragSelectMat", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, DragSelectMat), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DragSelectMat_MetaData), NewProp_DragSelectMat_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_RoomLights_ValueProp = { "RoomLights", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 1, Z_Construct_UClass_APointLight, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FUInt64PropertyParams UHT_STATICS::NewProp_RoomLights_Key_KeyProp = { "RoomLights_Key", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::UInt64, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_RoomLights = { "RoomLights", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, RoomLights), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_RoomLights_MetaData), NewProp_RoomLights_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_WallLanternPool_Inner = { "WallLanternPool", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 0, Z_Construct_UClass_APointLight, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_WallLanternPool = { "WallLanternPool", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, WallLanternPool), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_WallLanternPool_MetaData), NewProp_WallLanternPool_MetaData) };
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_ActiveCrumbleShards_Inner = { "ActiveCrumbleShards", nullptr, (EPropertyFlags)0x0000008000000000, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, 0, Z_Construct_UScriptStruct_FCrumbleShard, METADATA_PARAMS(0, nullptr) }; // 753ea48d2c45afd05100fe9ccd6d4bd93f0b3ecb
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_ActiveCrumbleShards = { "ActiveCrumbleShards", nullptr, (EPropertyFlags)0x0040008000002000, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(AChunkVisualBuilder, ActiveCrumbleShards), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ActiveCrumbleShards_MetaData), NewProp_ActiveCrumbleShards_MetaData) }; // 753ea48d2c45afd05100fe9ccd6d4bd93f0b3ecb
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SolidRockMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DirtWallMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DirtWallVarBMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedWallMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_OreVeinMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorTileMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ChunkHISMs_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ChunkHISMs_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ChunkHISMs,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorGoldInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_HoverReticleComp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_HoverFaceComp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_QueuedJobInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DragSelectInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SelectedRoomInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WaterSurfaceInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DoorInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DoorLockedInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_TrapInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_EnemyPortalInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BossNodeInstances,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CachedCubeMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CachedSphereMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BasaltPillarMesh,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorClaimedPBR,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorUnclaimedPBR,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorEnemyPBR,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorHeartChannelPBR,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WallBasaltPBR,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WallFortifiedPBR,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTier3Mat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTier1Mat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FortifiedTier2Mat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorClaimedDyn,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FogMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BedrockMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FloorGoldMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SelectedRoomMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WaterSurfaceMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DoorLockedMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_TrapMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_HoverMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_HoverFaceMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_QueuedJobMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DragSelectMat,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomLights_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomLights_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_RoomLights,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WallLanternPool_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WallLanternPool,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ActiveCrumbleShards_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ActiveCrumbleShards,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Class AChunkVisualBuilder Property Definitions ***********************************
FTypeConstructFunc* UHT_STATICS::DependentSingletons[] = {
	(FTypeConstructFunc*)Z_Construct_UClass_AActor,
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::DependentSingletons) < 16);
const UECodeGen_Private::FClassParams UHT_STATICS::ClassParams = {
	&Z_Construct_UClass_AChunkVisualBuilder,
	"Engine",
	&StaticCppClassTypeInfo,
	DependentSingletons,
	FuncInfo,
	UHT_STATICS::PropPointers,
	nullptr,
	UE_ARRAY_COUNT(DependentSingletons),
	UE_ARRAY_COUNT(FuncInfo),
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	0,
	0x009000A4u,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static void AChunkVisualBuilder_StaticRegisterNativesAChunkVisualBuilder()
{
	UClass* Class = AChunkVisualBuilder::StaticClass();
	FNativeFunctionRegistrar::RegisterFunctions(Class, 		MakeConstArrayView(UHT_STATICS::Funcs));
}
FClassRegistrationInfo Z_Registration_Info_UClass_AChunkVisualBuilder;
UClass* Z_Construct_UClass_AChunkVisualBuilder(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Inner)
	{
		using TClass = AChunkVisualBuilder;
		if (!Z_Registration_Info_UClass_AChunkVisualBuilder.InnerSingleton)
		{
			GetPrivateStaticClassBody(
				TClass::StaticPackage(),
				TEXT("ChunkVisualBuilder"),
				Z_Registration_Info_UClass_AChunkVisualBuilder.InnerSingleton,
				AChunkVisualBuilder_StaticRegisterNativesAChunkVisualBuilder,
				DataSizeOf<TClass>(),
				alignof(TClass),
				TClass::StaticClassFlags,
				TClass::StaticClassCastFlags(),
				TClass::StaticConfigName(),
				(UClass::ClassConstructorType)InternalConstructor<TClass>,
				(UClass::ClassVTableHelperCtorCallerType)InternalVTableHelperCtorCaller<TClass>,
				UOBJECT_CPPCLASS_STATICFUNCTIONS_FORCLASS(TClass),
				&TClass::Super::StaticClass,
				&TClass::WithinClass::StaticClass
			);
		}
		return Z_Registration_Info_UClass_AChunkVisualBuilder.InnerSingleton;
	}
	if (!Z_Registration_Info_UClass_AChunkVisualBuilder.OuterSingleton)
	{
		UECodeGen_Private::ConstructUClass(Z_Registration_Info_UClass_AChunkVisualBuilder.OuterSingleton, UHT_STATICS::ClassParams);
	}
	return Z_Registration_Info_UClass_AChunkVisualBuilder.OuterSingleton;
}
#undef UHT_STATICS
DEFINE_VTABLE_PTR_HELPER_CTOR_NS(, AChunkVisualBuilder);
AChunkVisualBuilder::~AChunkVisualBuilder() {}
// ********** End Class AChunkVisualBuilder ********************************************************

// ********** Begin Registration *******************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_ChunkVisualBuilder_h__Script_DevilApproaches_Statics
struct UHT_STATICS
{
	static constexpr FStructRegisterCompiledInInfo ScriptStructInfo[] = {
		{ Z_Construct_UScriptStruct_FChunkHISMSet, Z_Construct_UScriptStruct_FChunkHISMSet_Statics::NewStructOps, TEXT("ChunkHISMSet"),&Z_Registration_Info_UScriptStruct_FChunkHISMSet, CONSTRUCT_RELOAD_VERSION_INFO(FStructReloadVersionInfo, sizeof(FChunkHISMSet), 1639783027U) },
		{ Z_Construct_UScriptStruct_FCrumbleShard, Z_Construct_UScriptStruct_FCrumbleShard_Statics::NewStructOps, TEXT("CrumbleShard"),&Z_Registration_Info_UScriptStruct_FCrumbleShard, CONSTRUCT_RELOAD_VERSION_INFO(FStructReloadVersionInfo, sizeof(FCrumbleShard), 1967039629U) },
	};
	static constexpr FClassRegisterCompiledInInfo ClassInfo[] = {
		{ Z_Construct_UClass_AChunkVisualBuilder, TEXT("AChunkVisualBuilder"), &Z_Registration_Info_UClass_AChunkVisualBuilder, CONSTRUCT_RELOAD_VERSION_INFO(FClassReloadVersionInfo, sizeof(AChunkVisualBuilder), 1495089800U) },
	};
}; // UHT_STATICS 
static FRegisterCompiledInInfo Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_ChunkVisualBuilder_h__Script_DevilApproaches_11340af342995cf7739d59252210752d9f7f19a3{
	TEXT("/Script/DevilApproaches"),
	UHT_STATICS::ClassInfo, UE_ARRAY_COUNT(UHT_STATICS::ClassInfo),
	UHT_STATICS::ScriptStructInfo, UE_ARRAY_COUNT(UHT_STATICS::ScriptStructInfo),
	nullptr, 0,
	nullptr, 0,
};
#undef UHT_STATICS
// ********** End Registration *********************************************************************
#undef UHT_STRUCT_BASE

PRAGMA_ENABLE_DEPRECATION_WARNINGS
