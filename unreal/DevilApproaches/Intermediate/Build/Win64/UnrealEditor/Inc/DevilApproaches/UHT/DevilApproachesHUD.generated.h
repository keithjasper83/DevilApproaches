// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "DevilApproachesHUD.h"

#ifdef DEVILAPPROACHES_DevilApproachesHUD_generated_h
#error "DevilApproachesHUD.generated.h already included, missing '#pragma once' in DevilApproachesHUD.h"
#endif
#define DEVILAPPROACHES_DevilApproachesHUD_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
enum class EHUDFlowState : uint8;

// ********** Begin Class ADevilApproachesHUD ******************************************************
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execIsDebugQueueOverlayOpen); \
	DECLARE_FUNCTION(execToggleDebugQueueOverlay); \
	DECLARE_FUNCTION(execIsCrewRosterOpen); \
	DECLARE_FUNCTION(execToggleCrewRoster); \
	DECLARE_FUNCTION(execSetObjectiveText); \
	DECLARE_FUNCTION(execAdvanceIntroShot); \
	DECLARE_FUNCTION(execSetIntroShotIndex); \
	DECLARE_FUNCTION(execGetFlowState); \
	DECLARE_FUNCTION(execSetFlowState);


struct Z_Construct_UClass_ADevilApproachesHUD_Statics;
DEVILAPPROACHES_API UClass* Z_Construct_UClass_ADevilApproachesHUD(ETypeConstructPhase);

#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_ADevilApproachesHUD_Statics; \
	friend DEVILAPPROACHES_API UClass* ::Z_Construct_UClass_ADevilApproachesHUD(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(ADevilApproachesHUD, AHUD, COMPILED_IN_FLAGS(0 | CLASS_Transient | CLASS_Config), CASTCLASS_None, TEXT("/Script/DevilApproaches"), Z_Construct_UClass_ADevilApproachesHUD) \
	DECLARE_SERIALIZER(ADevilApproachesHUD)


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_ENHANCED_CONSTRUCTORS \
	/** Deleted move- and copy-constructors, should never be used */ \
	ADevilApproachesHUD(ADevilApproachesHUD&&) = delete; \
	ADevilApproachesHUD(const ADevilApproachesHUD&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, ADevilApproachesHUD); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(ADevilApproachesHUD); \
	DEFINE_DEFAULT_CONSTRUCTOR_CALL(ADevilApproachesHUD) \
	NO_API virtual ~ADevilApproachesHUD();


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_76_PROLOG
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_INCLASS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h_79_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class ADevilApproachesHUD;

// ********** End Class ADevilApproachesHUD ********************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h

// ********** Begin Enum EHUDFlowState *************************************************************
#define FOREACH_ENUM_EHUDFLOWSTATE(op) \
	op(EHUDFlowState::MainMenu) \
	op(EHUDFlowState::IntroAnimatic) \
	op(EHUDFlowState::Playing) \
	op(EHUDFlowState::Victory) \
	op(EHUDFlowState::Defeat) 

enum class EHUDFlowState : uint8;
template<> struct TIsUEnumClass<EHUDFlowState> { enum { Value = true }; };
template<> UE_NODEBUG DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<EHUDFlowState>();
// ********** End Enum EHUDFlowState ***************************************************************

// ********** Begin Enum ERosterTab ****************************************************************
#define FOREACH_ENUM_EROSTERTAB(op) \
	op(ERosterTab::CrewAndInspector) \
	op(ERosterTab::Glossary) 

enum class ERosterTab : uint8;
template<> struct TIsUEnumClass<ERosterTab> { enum { Value = true }; };
template<> UE_NODEBUG DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<ERosterTab>();
// ********** End Enum ERosterTab ******************************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
