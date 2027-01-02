// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "DungeonAudioSubsystem.h"

#ifdef DEVILAPPROACHES_DungeonAudioSubsystem_generated_h
#error "DungeonAudioSubsystem.generated.h already included, missing '#pragma once' in DungeonAudioSubsystem.h"
#endif
#define DEVILAPPROACHES_DungeonAudioSubsystem_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
class USoundBase;
enum class EDungeonAudioBus : uint8;
enum class EDungeonMusicState : uint8;
struct FDungeonMusicStateSpec;
struct FDungeonVODuckingPolicy;

// ********** Begin ScriptStruct FDungeonVODuckingPolicy *******************************************
struct Z_Construct_UScriptStruct_FDungeonVODuckingPolicy_Statics;
DEVILAPPROACHES_API UScriptStruct* Z_Construct_UScriptStruct_FDungeonVODuckingPolicy(ETypeConstructPhase);

#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_46_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FDungeonVODuckingPolicy_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FDungeonVODuckingPolicy(ETypeConstructPhase::Inner); }


struct FDungeonVODuckingPolicy;
// ********** End ScriptStruct FDungeonVODuckingPolicy *********************************************

// ********** Begin ScriptStruct FDungeonMusicStateSpec ********************************************
struct Z_Construct_UScriptStruct_FDungeonMusicStateSpec_Statics;
DEVILAPPROACHES_API UScriptStruct* Z_Construct_UScriptStruct_FDungeonMusicStateSpec(ETypeConstructPhase);

#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_74_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FDungeonMusicStateSpec_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FDungeonMusicStateSpec(ETypeConstructPhase::Inner); }


struct FDungeonMusicStateSpec;
// ********** End ScriptStruct FDungeonMusicStateSpec **********************************************

// ********** Begin Class UDungeonAudioSubsystem ***************************************************
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execGetRecentPlayedSfx); \
	DECLARE_FUNCTION(execGetTotalSfxPlayedCount); \
	DECLARE_FUNCTION(execPlaySfxAtLocation); \
	DECLARE_FUNCTION(execPlayCharacterClickSfx); \
	DECLARE_FUNCTION(execPlaySfxCueVaried); \
	DECLARE_FUNCTION(execPlaySfxCue); \
	DECLARE_FUNCTION(execGetEffectiveBusVolume); \
	DECLARE_FUNCTION(execIsBusMuted); \
	DECLARE_FUNCTION(execSetBusMuted); \
	DECLARE_FUNCTION(execGetBusVolume); \
	DECLARE_FUNCTION(execSetBusVolume); \
	DECLARE_FUNCTION(execGetMasterVolume); \
	DECLARE_FUNCTION(execSetMasterVolume); \
	DECLARE_FUNCTION(execGetCurrentAmbienceDuckMultiplier); \
	DECLARE_FUNCTION(execGetCurrentMusicDuckMultiplier); \
	DECLARE_FUNCTION(execIsVODuckingActive); \
	DECLARE_FUNCTION(execClearAllActiveVO); \
	DECLARE_FUNCTION(execEndVOPlayback); \
	DECLARE_FUNCTION(execBeginVOPlayback); \
	DECLARE_FUNCTION(execGetVODuckingPolicy); \
	DECLARE_FUNCTION(execSetVODuckingPolicy); \
	DECLARE_FUNCTION(execRegisterMusicSound); \
	DECLARE_FUNCTION(execGetMusicStateSpec); \
	DECLARE_FUNCTION(execGetCrossfadeAlpha); \
	DECLARE_FUNCTION(execIsCrossfading); \
	DECLARE_FUNCTION(execGetPreviousMusicState); \
	DECLARE_FUNCTION(execGetCurrentMusicState); \
	DECLARE_FUNCTION(execTransitionToMusicState); \
	DECLARE_FUNCTION(execUpdateAudio);


struct Z_Construct_UClass_UDungeonAudioSubsystem_Statics;
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UDungeonAudioSubsystem(ETypeConstructPhase);

#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UDungeonAudioSubsystem_Statics; \
	friend DEVILAPPROACHES_API UClass* ::Z_Construct_UClass_UDungeonAudioSubsystem(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UDungeonAudioSubsystem, UGameInstanceSubsystem, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/DevilApproaches"), Z_Construct_UClass_UDungeonAudioSubsystem) \
	DECLARE_SERIALIZER(UDungeonAudioSubsystem)


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UDungeonAudioSubsystem(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UDungeonAudioSubsystem(UDungeonAudioSubsystem&&) = delete; \
	UDungeonAudioSubsystem(const UDungeonAudioSubsystem&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UDungeonAudioSubsystem); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UDungeonAudioSubsystem); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UDungeonAudioSubsystem) \
	NO_API virtual ~UDungeonAudioSubsystem();


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_95_PROLOG
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_INCLASS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h_98_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UDungeonAudioSubsystem;

// ********** End Class UDungeonAudioSubsystem *****************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h

// ********** Begin Enum EDungeonMusicState ********************************************************
#define FOREACH_ENUM_EDUNGEONMUSICSTATE(op) \
	op(EDungeonMusicState::MainMenu) \
	op(EDungeonMusicState::Intro) \
	op(EDungeonMusicState::Calm) \
	op(EDungeonMusicState::Explore) \
	op(EDungeonMusicState::Tension) \
	op(EDungeonMusicState::Combat) \
	op(EDungeonMusicState::Victory) \
	op(EDungeonMusicState::Defeat) 

enum class EDungeonMusicState : uint8;
template<> struct TIsUEnumClass<EDungeonMusicState> { enum { Value = true }; };
template<> UE_NODEBUG DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<EDungeonMusicState>();
// ********** End Enum EDungeonMusicState **********************************************************

// ********** Begin Enum EDungeonAudioBus **********************************************************
#define FOREACH_ENUM_EDUNGEONAUDIOBUS(op) \
	op(EDungeonAudioBus::SFX) \
	op(EDungeonAudioBus::Ambience) \
	op(EDungeonAudioBus::Music) \
	op(EDungeonAudioBus::VO) \
	op(EDungeonAudioBus::UI) 

enum class EDungeonAudioBus : uint8;
template<> struct TIsUEnumClass<EDungeonAudioBus> { enum { Value = true }; };
template<> UE_NODEBUG DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<EDungeonAudioBus>();
// ********** End Enum EDungeonAudioBus ************************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
