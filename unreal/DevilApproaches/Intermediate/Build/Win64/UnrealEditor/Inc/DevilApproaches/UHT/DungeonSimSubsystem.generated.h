// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "DungeonSimSubsystem.h"

#ifdef DEVILAPPROACHES_DungeonSimSubsystem_generated_h
#error "DungeonSimSubsystem.generated.h already included, missing '#pragma once' in DungeonSimSubsystem.h"
#endif
#define DEVILAPPROACHES_DungeonSimSubsystem_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS

// ********** Begin Class UDungeonSimSubsystem *****************************************************
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execGetGoldMilli); \
	DECLARE_FUNCTION(execGetSimTimeSeconds); \
	DECLARE_FUNCTION(execSetSpeedMultiplier); \
	DECLARE_FUNCTION(execAdvanceSimulation); \
	DECLARE_FUNCTION(execRestartCampaign); \
	DECLARE_FUNCTION(execStartNewCampaign);


struct Z_Construct_UClass_UDungeonSimSubsystem_Statics;
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UDungeonSimSubsystem(ETypeConstructPhase);

#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UDungeonSimSubsystem_Statics; \
	friend DEVILAPPROACHES_API UClass* ::Z_Construct_UClass_UDungeonSimSubsystem(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UDungeonSimSubsystem, UGameInstanceSubsystem, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/DevilApproaches"), Z_Construct_UClass_UDungeonSimSubsystem) \
	DECLARE_SERIALIZER(UDungeonSimSubsystem)


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UDungeonSimSubsystem(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UDungeonSimSubsystem(UDungeonSimSubsystem&&) = delete; \
	UDungeonSimSubsystem(const UDungeonSimSubsystem&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UDungeonSimSubsystem); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UDungeonSimSubsystem); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UDungeonSimSubsystem) \
	NO_API virtual ~UDungeonSimSubsystem();


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_20_PROLOG
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_INCLASS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h_23_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UDungeonSimSubsystem;

// ********** End Class UDungeonSimSubsystem *******************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h

PRAGMA_ENABLE_DEPRECATION_WARNINGS
