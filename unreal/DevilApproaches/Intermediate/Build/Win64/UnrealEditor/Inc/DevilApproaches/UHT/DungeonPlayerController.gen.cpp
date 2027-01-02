// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
#include "DungeonPlayerController.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_UOBJECT");
void EmptyLinkFunctionForGeneratedCodeDungeonPlayerController() {}

// ********** Begin Cross Module References ********************************************************
ENGINE_API UClass* Z_Construct_UClass_APlayerController(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_AActor(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_ACameraActor(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_USceneCaptureComponent2D(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_ASkeletalMeshActor(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UStaticMeshComponent(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UTextureRenderTarget2D(ETypeConstructPhase);
// ********** End Cross Module References **********************************************************

// ********** Begin Same Module References *********************************************************
UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_ADungeonPlayerController(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_AChunkVisualBuilder(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_ADungeonPlayerController(ETypeConstructPhase);
// ********** End Same Module References ***********************************************************
#define UHT_STRUCT_BASE(INIT) UE::CodeGen::ConstInit::TCompiledInObjectPtr<const FStructBaseChain>(UE::Private::AsStructBaseChain(INIT))

// ********** Begin Class ADungeonPlayerController *************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UClass_ADungeonPlayerController_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Playable strategy controller:\n * - WASD / Arrows pan, Q/E rotate, Scroll zoom\n * - Left-click crew to pick up, right-click owned floor to drop\n * - Left-click or drag on terrain to queue Dig/Claim or paint rooms\n * - [1]-[6] active tool (Dig/Claim, Treasury, Lair, Animal Pen, Training, Archive)\n * - [R] hire Delver, [T] hire Ironclad Brute, [C] Crew Roster & Glossary\n * - [B] trigger test raid wave, [Enter] restart on Victory/Defeat\n * - [Space] pause/resume, [-]/[=] speed multiplier, [O] Options, [F12] Debug, [TAB] Sidebar\n * - [F5] Quick Save, [F9] Quick Load\n * - Drives live 20 Hz CampaignSim tick, skeletal playback, and R1 speed-0 freeze.\n */" },
#endif
		{ "HideCategories", "Collision Rendering Transformation" },
		{ "IncludePath", "DungeonPlayerController.h" },
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Playable strategy controller:\n- WASD / Arrows pan, Q/E rotate, Scroll zoom\n- Left-click crew to pick up, right-click owned floor to drop\n- Left-click or drag on terrain to queue Dig/Claim or paint rooms\n- [1]-[6] active tool (Dig/Claim, Treasury, Lair, Animal Pen, Training, Archive)\n- [R] hire Delver, [T] hire Ironclad Brute, [C] Crew Roster & Glossary\n- [B] trigger test raid wave, [Enter] restart on Victory/Defeat\n- [Space] pause/resume, [-]/[=] speed multiplier, [O] Options, [F12] Debug, [TAB] Sidebar\n- [F5] Quick Save, [F9] Quick Load\n- Drives live 20 Hz CampaignSim tick, skeletal playback, and R1 speed-0 freeze." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_StrategyCam_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ChunkBuilder_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_UnitActors_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SpatialEnemyActors_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ActiveBossActor_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GalleryRenderTarget_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GalleryCaptureComp_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GalleryStageActor_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GalleryPreviewActor_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GallerySceneActors_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GalleryHeroLights_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GallerySmokePuffs_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CreatureCamera_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonPlayerController.h" },
	};
#endif // WITH_METADATA

// ********** Begin Class ADungeonPlayerController constinit property declarations *****************
	static const UECodeGen_Private::FObjectPropertyParams NewProp_StrategyCam;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_ChunkBuilder;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_UnitActors_ValueProp;
	static const UECodeGen_Private::FUInt64PropertyParams NewProp_UnitActors_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_UnitActors;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SpatialEnemyActors_ValueProp;
	static const UECodeGen_Private::FUInt64PropertyParams NewProp_SpatialEnemyActors_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_SpatialEnemyActors;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_ActiveBossActor;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GalleryRenderTarget;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GalleryCaptureComp;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GalleryStageActor;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GalleryPreviewActor;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GallerySceneActors_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_GallerySceneActors;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GalleryHeroLights_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_GalleryHeroLights;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GallerySmokePuffs_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_GallerySmokePuffs;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_CreatureCamera;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Class ADungeonPlayerController constinit property declarations *******************
	static FTypeConstructFunc* DependentSingletons[];
	static constexpr FCppClassTypeInfoStatic StaticCppClassTypeInfo = {
		TCppClassTypeTraits<ADungeonPlayerController>::IsAbstract,
	};
	static const UECodeGen_Private::FClassParams ClassParams;
}; // struct UHT_STATICS

// ********** Begin Class ADungeonPlayerController Property Definitions ****************************
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_StrategyCam = { "StrategyCam", nullptr, (EPropertyFlags)0x0040000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, StrategyCam), Z_Construct_UClass_ACameraActor, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_StrategyCam_MetaData), NewProp_StrategyCam_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_ChunkBuilder = { "ChunkBuilder", nullptr, (EPropertyFlags)0x0040000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, ChunkBuilder), Z_Construct_UClass_AChunkVisualBuilder, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ChunkBuilder_MetaData), NewProp_ChunkBuilder_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_UnitActors_ValueProp = { "UnitActors", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 1, Z_Construct_UClass_ASkeletalMeshActor, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FUInt64PropertyParams UHT_STATICS::NewProp_UnitActors_Key_KeyProp = { "UnitActors_Key", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::UInt64, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_UnitActors = { "UnitActors", nullptr, (EPropertyFlags)0x0040000000000000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, UnitActors), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_UnitActors_MetaData), NewProp_UnitActors_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SpatialEnemyActors_ValueProp = { "SpatialEnemyActors", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 1, Z_Construct_UClass_ASkeletalMeshActor, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FUInt64PropertyParams UHT_STATICS::NewProp_SpatialEnemyActors_Key_KeyProp = { "SpatialEnemyActors_Key", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::UInt64, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_SpatialEnemyActors = { "SpatialEnemyActors", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, SpatialEnemyActors), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SpatialEnemyActors_MetaData), NewProp_SpatialEnemyActors_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_ActiveBossActor = { "ActiveBossActor", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, ActiveBossActor), Z_Construct_UClass_ASkeletalMeshActor, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ActiveBossActor_MetaData), NewProp_ActiveBossActor_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GalleryRenderTarget = { "GalleryRenderTarget", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GalleryRenderTarget), Z_Construct_UClass_UTextureRenderTarget2D, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GalleryRenderTarget_MetaData), NewProp_GalleryRenderTarget_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GalleryCaptureComp = { "GalleryCaptureComp", nullptr, (EPropertyFlags)0x0040000000082008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GalleryCaptureComp), Z_Construct_UClass_USceneCaptureComponent2D, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GalleryCaptureComp_MetaData), NewProp_GalleryCaptureComp_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GalleryStageActor = { "GalleryStageActor", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GalleryStageActor), Z_Construct_UClass_AActor, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GalleryStageActor_MetaData), NewProp_GalleryStageActor_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GalleryPreviewActor = { "GalleryPreviewActor", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GalleryPreviewActor), Z_Construct_UClass_ASkeletalMeshActor, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GalleryPreviewActor_MetaData), NewProp_GalleryPreviewActor_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GallerySceneActors_Inner = { "GallerySceneActors", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 0, Z_Construct_UClass_AActor, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_GallerySceneActors = { "GallerySceneActors", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GallerySceneActors), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GallerySceneActors_MetaData), NewProp_GallerySceneActors_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GalleryHeroLights_Inner = { "GalleryHeroLights", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 0, Z_Construct_UClass_AActor, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_GalleryHeroLights = { "GalleryHeroLights", nullptr, (EPropertyFlags)0x0040000000002000, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GalleryHeroLights), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GalleryHeroLights_MetaData), NewProp_GalleryHeroLights_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GallerySmokePuffs_Inner = { "GallerySmokePuffs", nullptr, (EPropertyFlags)0x0000000000080008, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, 0, Z_Construct_UClass_UStaticMeshComponent, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_GallerySmokePuffs = { "GallerySmokePuffs", nullptr, (EPropertyFlags)0x0040008000002008, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, GallerySmokePuffs), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GallerySmokePuffs_MetaData), NewProp_GallerySmokePuffs_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_CreatureCamera = { "CreatureCamera", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADungeonPlayerController, CreatureCamera), Z_Construct_UClass_ACameraActor, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CreatureCamera_MetaData), NewProp_CreatureCamera_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_StrategyCam,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ChunkBuilder,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_UnitActors_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_UnitActors_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_UnitActors,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SpatialEnemyActors_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SpatialEnemyActors_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SpatialEnemyActors,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ActiveBossActor,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GalleryRenderTarget,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GalleryCaptureComp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GalleryStageActor,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GalleryPreviewActor,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GallerySceneActors_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GallerySceneActors,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GalleryHeroLights_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GalleryHeroLights,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GallerySmokePuffs_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GallerySmokePuffs,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CreatureCamera,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Class ADungeonPlayerController Property Definitions ******************************
FTypeConstructFunc* UHT_STATICS::DependentSingletons[] = {
	(FTypeConstructFunc*)Z_Construct_UClass_APlayerController,
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::DependentSingletons) < 16);
const UECodeGen_Private::FClassParams UHT_STATICS::ClassParams = {
	&Z_Construct_UClass_ADungeonPlayerController,
	"Game",
	&StaticCppClassTypeInfo,
	DependentSingletons,
	nullptr,
	UHT_STATICS::PropPointers,
	nullptr,
	UE_ARRAY_COUNT(DependentSingletons),
	0,
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	0,
	0x009002A4u,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
FClassRegistrationInfo Z_Registration_Info_UClass_ADungeonPlayerController;
UClass* Z_Construct_UClass_ADungeonPlayerController(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Inner)
	{
		using TClass = ADungeonPlayerController;
		if (!Z_Registration_Info_UClass_ADungeonPlayerController.InnerSingleton)
		{
			GetPrivateStaticClassBody(
				TClass::StaticPackage(),
				TEXT("DungeonPlayerController"),
				Z_Registration_Info_UClass_ADungeonPlayerController.InnerSingleton,
				nullptr,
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
		return Z_Registration_Info_UClass_ADungeonPlayerController.InnerSingleton;
	}
	if (!Z_Registration_Info_UClass_ADungeonPlayerController.OuterSingleton)
	{
		UECodeGen_Private::ConstructUClass(Z_Registration_Info_UClass_ADungeonPlayerController.OuterSingleton, UHT_STATICS::ClassParams);
	}
	return Z_Registration_Info_UClass_ADungeonPlayerController.OuterSingleton;
}
#undef UHT_STATICS
DEFINE_VTABLE_PTR_HELPER_CTOR_NS(, ADungeonPlayerController);
ADungeonPlayerController::~ADungeonPlayerController() {}
// ********** End Class ADungeonPlayerController ***************************************************

// ********** Begin Registration *******************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonPlayerController_h__Script_DevilApproaches_Statics
struct UHT_STATICS
{
	static constexpr FClassRegisterCompiledInInfo ClassInfo[] = {
		{ Z_Construct_UClass_ADungeonPlayerController, TEXT("ADungeonPlayerController"), &Z_Registration_Info_UClass_ADungeonPlayerController, CONSTRUCT_RELOAD_VERSION_INFO(FClassReloadVersionInfo, sizeof(ADungeonPlayerController), 1478781265U) },
	};
}; // UHT_STATICS 
static FRegisterCompiledInInfo Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonPlayerController_h__Script_DevilApproaches_dcab0d9c6896f921b37a1906127120bf9120404e{
	TEXT("/Script/DevilApproaches"),
	UHT_STATICS::ClassInfo, UE_ARRAY_COUNT(UHT_STATICS::ClassInfo),
	nullptr, 0,
	nullptr, 0,
	nullptr, 0,
};
#undef UHT_STATICS
// ********** End Registration *********************************************************************
#undef UHT_STRUCT_BASE

PRAGMA_ENABLE_DEPRECATION_WARNINGS
