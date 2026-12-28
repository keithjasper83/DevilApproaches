// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "CharacterFeedbackComponent.h"

#ifdef DEVILAPPROACHES_CharacterFeedbackComponent_generated_h
#error "CharacterFeedbackComponent.generated.h already included, missing '#pragma once' in CharacterFeedbackComponent.h"
#endif
#define DEVILAPPROACHES_CharacterFeedbackComponent_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
enum class ECharacterMood : uint8;

// ********** Begin Class UCharacterFeedbackComponent **********************************************
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execGetLastCueText); \
	DECLARE_FUNCTION(execGetActiveIconTag); \
	DECLARE_FUNCTION(execGetCurrentMoodLabel); \
	DECLARE_FUNCTION(execGetCurrentMood); \
	DECLARE_FUNCTION(execClearMood); \
	DECLARE_FUNCTION(execTriggerMood); \
	DECLARE_FUNCTION(execTriggerFeedbackEvent); \
	DECLARE_FUNCTION(execGetArchetypeId); \
	DECLARE_FUNCTION(execSetArchetypeId);


struct Z_Construct_UClass_UCharacterFeedbackComponent_Statics;
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UCharacterFeedbackComponent(ETypeConstructPhase);

#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UCharacterFeedbackComponent_Statics; \
	friend DEVILAPPROACHES_API UClass* ::Z_Construct_UClass_UCharacterFeedbackComponent(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UCharacterFeedbackComponent, UActorComponent, COMPILED_IN_FLAGS(0 | CLASS_Config), CASTCLASS_None, TEXT("/Script/DevilApproaches"), Z_Construct_UClass_UCharacterFeedbackComponent) \
	DECLARE_SERIALIZER(UCharacterFeedbackComponent)


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_ENHANCED_CONSTRUCTORS \
	/** Deleted move- and copy-constructors, should never be used */ \
	UCharacterFeedbackComponent(UCharacterFeedbackComponent&&) = delete; \
	UCharacterFeedbackComponent(const UCharacterFeedbackComponent&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UCharacterFeedbackComponent); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UCharacterFeedbackComponent); \
	DEFINE_DEFAULT_CONSTRUCTOR_CALL(UCharacterFeedbackComponent) \
	NO_API virtual ~UCharacterFeedbackComponent();


#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_28_PROLOG
#define FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_INCLASS_NO_PURE_DECLS \
	FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h_31_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UCharacterFeedbackComponent;

// ********** End Class UCharacterFeedbackComponent ************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h

// ********** Begin Enum ECharacterMood ************************************************************
#define FOREACH_ENUM_ECHARACTERMOOD(op) \
	op(ECharacterMood::Neutral) \
	op(ECharacterMood::Satisfied) \
	op(ECharacterMood::Approving) \
	op(ECharacterMood::Annoyed) \
	op(ECharacterMood::Angry) \
	op(ECharacterMood::Warning) \
	op(ECharacterMood::Hungry) \
	op(ECharacterMood::Exhausted) 

enum class ECharacterMood : uint8;
template<> struct TIsUEnumClass<ECharacterMood> { enum { Value = true }; };
template<> UE_NODEBUG DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<ECharacterMood>();
// ********** End Enum ECharacterMood **************************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
