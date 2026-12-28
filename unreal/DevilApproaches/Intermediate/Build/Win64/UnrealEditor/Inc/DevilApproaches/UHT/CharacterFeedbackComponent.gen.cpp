// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
#include "CharacterFeedbackComponent.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_UOBJECT");
void EmptyLinkFunctionForGeneratedCodeCharacterFeedbackComponent() {}

// ********** Begin Cross Module References ********************************************************
ENGINE_API UClass* Z_Construct_UClass_UActorComponent(ETypeConstructPhase);
// ********** End Cross Module References **********************************************************

// ********** Begin Same Module References *********************************************************
UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UCharacterFeedbackComponent(ETypeConstructPhase);
DEVILAPPROACHES_API UEnum* Z_Construct_UEnum_DevilApproaches_ECharacterMood(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UCharacterFeedbackComponent(ETypeConstructPhase);
// ********** End Same Module References ***********************************************************
#define UHT_STRUCT_BASE(INIT) UE::CodeGen::ConstInit::TCompiledInObjectPtr<const FStructBaseChain>(UE::Private::AsStructBaseChain(INIT))

// ********** Begin Enum ECharacterMood ************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UEnum_DevilApproaches_ECharacterMood_Statics
template<> DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<ECharacterMood>()
{
	return Z_Construct_UEnum_DevilApproaches_ECharacterMood(ETypeConstructPhase::Outer);
}
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Angry.DisplayName", "Angry" },
		{ "Angry.Name", "ECharacterMood::Angry" },
		{ "Annoyed.DisplayName", "Annoyed" },
		{ "Annoyed.Name", "ECharacterMood::Annoyed" },
		{ "Approving.DisplayName", "Approving" },
		{ "Approving.Name", "ECharacterMood::Approving" },
		{ "BlueprintType", "true" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Emotional / situational feedback mood for subterranean characters.\n */" },
#endif
		{ "Exhausted.DisplayName", "Exhausted" },
		{ "Exhausted.Name", "ECharacterMood::Exhausted" },
		{ "Hungry.DisplayName", "Hungry" },
		{ "Hungry.Name", "ECharacterMood::Hungry" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
		{ "Neutral.DisplayName", "Neutral" },
		{ "Neutral.Name", "ECharacterMood::Neutral" },
		{ "Satisfied.DisplayName", "Satisfied" },
		{ "Satisfied.Name", "ECharacterMood::Satisfied" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Emotional / situational feedback mood for subterranean characters." },
#endif
		{ "Warning.DisplayName", "Warning" },
		{ "Warning.Name", "ECharacterMood::Warning" },
	};
#endif // WITH_METADATA
	static constexpr UECodeGen_Private::FEnumeratorParam Enumerators[] = {
		{ "ECharacterMood::Neutral", (int64)ECharacterMood::Neutral },
		{ "ECharacterMood::Satisfied", (int64)ECharacterMood::Satisfied },
		{ "ECharacterMood::Approving", (int64)ECharacterMood::Approving },
		{ "ECharacterMood::Annoyed", (int64)ECharacterMood::Annoyed },
		{ "ECharacterMood::Angry", (int64)ECharacterMood::Angry },
		{ "ECharacterMood::Warning", (int64)ECharacterMood::Warning },
		{ "ECharacterMood::Hungry", (int64)ECharacterMood::Hungry },
		{ "ECharacterMood::Exhausted", (int64)ECharacterMood::Exhausted },
	};
	static const UECodeGen_Private::FEnumParams EnumParams;
}; // struct UHT_STATICS 
const UECodeGen_Private::FEnumParams UHT_STATICS::EnumParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	"ECharacterMood",
	"ECharacterMood",
	UHT_STATICS::Enumerators,
	RF_Public|RF_Transient|RF_MarkAsNative,
	UE_ARRAY_COUNT(UHT_STATICS::Enumerators),
	EEnumFlags::None,
	(uint8)UEnum::ECppForm::EnumClass,
	(uint8)UEnum::EUnderlyingType::uint8,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FEnumRegistrationInfo ZRIE_ECharacterMood;
UEnum* Z_Construct_UEnum_DevilApproaches_ECharacterMood(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!ZRIE_ECharacterMood.OuterSingleton)
		{
			ZRIE_ECharacterMood.OuterSingleton = GetStaticEnum(Z_Construct_UEnum_DevilApproaches_ECharacterMood, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("ECharacterMood"));
		}
		return ZRIE_ECharacterMood.OuterSingleton;
	}
	if (!ZRIE_ECharacterMood.InnerSingleton)
	{
		UECodeGen_Private::ConstructUEnum(ZRIE_ECharacterMood.InnerSingleton, UHT_STATICS::EnumParams);
	}
	return ZRIE_ECharacterMood.InnerSingleton;
}
#undef UHT_STATICS
// ********** End Enum ECharacterMood **************************************************************

// ********** Begin Class UCharacterFeedbackComponent Function ClearMood ***************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_ClearMood_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Reset mood back to Neutral immediately. */" },
#endif
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Reset mood back to Neutral immediately." },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function ClearMood constinit property declarations *****************************
// ********** End Function ClearMood constinit property declarations *******************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "ClearMood", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_ClearMood(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execClearMood)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->ClearMood();
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function ClearMood *****************************

// ********** Begin Class UCharacterFeedbackComponent Function GetActiveIconTag ********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_GetActiveIconTag_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventGetActiveIconTag_Parms
	{
		FString ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Icon identifier tag corresponding to the active mood state. */" },
#endif
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Icon identifier tag corresponding to the active mood state." },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function GetActiveIconTag constinit property declarations **********************
	static const UECodeGen_Private::FStrPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetActiveIconTag constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetActiveIconTag Property Definitions *********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventGetActiveIconTag_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetActiveIconTag Property Definitions ***********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "GetActiveIconTag", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventGetActiveIconTag_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventGetActiveIconTag_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_GetActiveIconTag(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execGetActiveIconTag)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(FString*)Z_Param__Result=P_THIS->GetActiveIconTag();
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function GetActiveIconTag **********************

// ********** Begin Class UCharacterFeedbackComponent Function GetArchetypeId **********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_GetArchetypeId_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventGetArchetypeId_Parms
	{
		FString ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetArchetypeId constinit property declarations ************************
	static const UECodeGen_Private::FStrPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetArchetypeId constinit property declarations **************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetArchetypeId Property Definitions ***********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventGetArchetypeId_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetArchetypeId Property Definitions *************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "GetArchetypeId", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventGetArchetypeId_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventGetArchetypeId_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_GetArchetypeId(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execGetArchetypeId)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(FString*)Z_Param__Result=P_THIS->GetArchetypeId();
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function GetArchetypeId ************************

// ********** Begin Class UCharacterFeedbackComponent Function GetCurrentMood **********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_GetCurrentMood_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventGetCurrentMood_Parms
	{
		ECharacterMood ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetCurrentMood constinit property declarations ************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_ReturnValue_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetCurrentMood constinit property declarations **************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetCurrentMood Property Definitions ***********************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_ReturnValue_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventGetCurrentMood_Parms, ReturnValue), Z_Construct_UEnum_DevilApproaches_ECharacterMood, METADATA_PARAMS(0, nullptr) }; // 999633257fc46a6949690b8c68ab93dd5278f561
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetCurrentMood Property Definitions *************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "GetCurrentMood", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventGetCurrentMood_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventGetCurrentMood_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_GetCurrentMood(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execGetCurrentMood)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(ECharacterMood*)Z_Param__Result=P_THIS->GetCurrentMood();
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function GetCurrentMood ************************

// ********** Begin Class UCharacterFeedbackComponent Function GetCurrentMoodLabel *****************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_GetCurrentMoodLabel_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventGetCurrentMoodLabel_Parms
	{
		FString ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Human-readable label for the current mood state. */" },
#endif
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Human-readable label for the current mood state." },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function GetCurrentMoodLabel constinit property declarations *******************
	static const UECodeGen_Private::FStrPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetCurrentMoodLabel constinit property declarations *********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetCurrentMoodLabel Property Definitions ******************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventGetCurrentMoodLabel_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetCurrentMoodLabel Property Definitions ********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "GetCurrentMoodLabel", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventGetCurrentMoodLabel_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventGetCurrentMoodLabel_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_GetCurrentMoodLabel(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execGetCurrentMoodLabel)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(FString*)Z_Param__Result=P_THIS->GetCurrentMoodLabel();
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function GetCurrentMoodLabel *******************

// ********** Begin Class UCharacterFeedbackComponent Function GetLastCueText **********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_GetLastCueText_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventGetLastCueText_Parms
	{
		FString ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetLastCueText constinit property declarations ************************
	static const UECodeGen_Private::FStrPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetLastCueText constinit property declarations **************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetLastCueText Property Definitions ***********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventGetLastCueText_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetLastCueText Property Definitions *************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "GetLastCueText", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventGetLastCueText_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventGetLastCueText_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_GetLastCueText(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execGetLastCueText)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(FString*)Z_Param__Result=P_THIS->GetLastCueText();
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function GetLastCueText ************************

// ********** Begin Class UCharacterFeedbackComponent Function SetArchetypeId **********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_SetArchetypeId_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventSetArchetypeId_Parms
	{
		FString InArchetypeId;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Set the character archetype identifier (e.g. \"C02\", \"C03\", \"C04\", \"C05\", \"C06\"). */" },
#endif
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Set the character archetype identifier (e.g. \"C02\", \"C03\", \"C04\", \"C05\", \"C06\")." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_InArchetypeId_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetArchetypeId constinit property declarations ************************
	static const UECodeGen_Private::FStrPropertyParams NewProp_InArchetypeId;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetArchetypeId constinit property declarations **************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetArchetypeId Property Definitions ***********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_InArchetypeId = { "InArchetypeId", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventSetArchetypeId_Parms, InArchetypeId), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_InArchetypeId_MetaData), NewProp_InArchetypeId_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_InArchetypeId,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetArchetypeId Property Definitions *************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "SetArchetypeId", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventSetArchetypeId_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventSetArchetypeId_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_SetArchetypeId(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execSetArchetypeId)
{
	P_GET_PROPERTY(FStrProperty,Z_Param_InArchetypeId);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetArchetypeId(Z_Param_InArchetypeId);
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function SetArchetypeId ************************

// ********** Begin Class UCharacterFeedbackComponent Function TriggerFeedbackEvent ****************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_TriggerFeedbackEvent_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms
	{
		ECharacterMood NewMood;
		TArray<FString> CandidateCues;
		bool bBypassGlobalCooldown;
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n     * Attempt to dispatch a mood/feedback event.\n     * Respects per-unit cooldown (clamped 8..20s) and global cooldown (4s).\n     * Returns true if the event fired and updated the active mood/cue.\n     */" },
#endif
		{ "CPP_Default_bBypassGlobalCooldown", "false" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Attempt to dispatch a mood/feedback event.\nRespects per-unit cooldown (clamped 8..20s) and global cooldown (4s).\nReturns true if the event fired and updated the active mood/cue." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CandidateCues_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function TriggerFeedbackEvent constinit property declarations ******************
	static const UECodeGen_Private::FBytePropertyParams NewProp_NewMood_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_NewMood;
	static const UECodeGen_Private::FStrPropertyParams NewProp_CandidateCues_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_CandidateCues;
	static void NewProp_bBypassGlobalCooldown_SetBit(void* Obj)
	{
		((CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms*)Obj)->bBypassGlobalCooldown = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_bBypassGlobalCooldown;
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function TriggerFeedbackEvent constinit property declarations ********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function TriggerFeedbackEvent Property Definitions *****************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_NewMood_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_NewMood = { "NewMood", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms, NewMood), Z_Construct_UEnum_DevilApproaches_ECharacterMood, METADATA_PARAMS(0, nullptr) }; // 999633257fc46a6949690b8c68ab93dd5278f561
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_CandidateCues_Inner = { "CandidateCues", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_CandidateCues = { "CandidateCues", nullptr, (EPropertyFlags)0x0010000008000182, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms, CandidateCues), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CandidateCues_MetaData), NewProp_CandidateCues_MetaData) };
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_bBypassGlobalCooldown = { "bBypassGlobalCooldown", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms), &UHT_STATICS::NewProp_bBypassGlobalCooldown_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewMood_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewMood,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CandidateCues_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CandidateCues,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_bBypassGlobalCooldown,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function TriggerFeedbackEvent Property Definitions *******************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "TriggerFeedbackEvent", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04420401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventTriggerFeedbackEvent_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_TriggerFeedbackEvent(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execTriggerFeedbackEvent)
{
	P_GET_ENUM(ECharacterMood,Z_Param_NewMood);
	P_GET_TARRAY_REF(FString,Z_Param_Out_CandidateCues);
	P_GET_UBOOL(Z_Param_bBypassGlobalCooldown);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->TriggerFeedbackEvent(ECharacterMood(Z_Param_NewMood),Z_Param_Out_CandidateCues,Z_Param_bBypassGlobalCooldown);
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function TriggerFeedbackEvent ******************

// ********** Begin Class UCharacterFeedbackComponent Function TriggerMood *************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UCharacterFeedbackComponent_TriggerMood_Statics
struct UHT_STATICS
{
	struct CharacterFeedbackComponent_eventTriggerMood_Parms
	{
		ECharacterMood NewMood;
		FString CueLine;
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Convenience overload for a single cue line. */" },
#endif
		{ "CPP_Default_CueLine", "" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Convenience overload for a single cue line." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CueLine_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function TriggerMood constinit property declarations ***************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_NewMood_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_NewMood;
	static const UECodeGen_Private::FStrPropertyParams NewProp_CueLine;
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((CharacterFeedbackComponent_eventTriggerMood_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function TriggerMood constinit property declarations *****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function TriggerMood Property Definitions **************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_NewMood_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_NewMood = { "NewMood", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventTriggerMood_Parms, NewMood), Z_Construct_UEnum_DevilApproaches_ECharacterMood, METADATA_PARAMS(0, nullptr) }; // 999633257fc46a6949690b8c68ab93dd5278f561
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_CueLine = { "CueLine", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(CharacterFeedbackComponent_eventTriggerMood_Parms, CueLine), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CueLine_MetaData), NewProp_CueLine_MetaData) };
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(CharacterFeedbackComponent_eventTriggerMood_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewMood_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewMood,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CueLine,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function TriggerMood Property Definitions ****************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UCharacterFeedbackComponent, nullptr, "TriggerMood", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::CharacterFeedbackComponent_eventTriggerMood_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::CharacterFeedbackComponent_eventTriggerMood_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UCharacterFeedbackComponent_TriggerMood(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UCharacterFeedbackComponent::execTriggerMood)
{
	P_GET_ENUM(ECharacterMood,Z_Param_NewMood);
	P_GET_PROPERTY(FStrProperty,Z_Param_CueLine);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->TriggerMood(ECharacterMood(Z_Param_NewMood),Z_Param_CueLine);
	P_NATIVE_END;
}
// ********** End Class UCharacterFeedbackComponent Function TriggerMood ***************************

// ********** Begin Class UCharacterFeedbackComponent **********************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UClass_UCharacterFeedbackComponent_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "BlueprintSpawnableComponent", "" },
		{ "ClassGroupNames", "DevilApproaches" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Cooldown-gated personality & diegetic feedback component.\n * Enforces per-unit cooldowns (8-20s) and a global cooldown (4s) with\n * shuffle-bag anti-repetition so character cues stay legible and non-spammy.\n */" },
#endif
		{ "IncludePath", "CharacterFeedbackComponent.h" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Cooldown-gated personality & diegetic feedback component.\nEnforces per-unit cooldowns (8-20s) and a global cooldown (4s) with\nshuffle-bag anti-repetition so character cues stay legible and non-spammy." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_PerUnitCooldownSeconds_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
		{ "ClampMax", "20.0" },
		{ "ClampMin", "8.0" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Per-unit cooldown duration in seconds (clamped to [8.0, 20.0]). */" },
#endif
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Per-unit cooldown duration in seconds (clamped to [8.0, 20.0])." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MoodDecaySeconds_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
		{ "ClampMax", "60.0" },
		{ "ClampMin", "2.0" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Duration before a non-Neutral mood decays back to Neutral. */" },
#endif
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Duration before a non-Neutral mood decays back to Neutral." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ArchetypeId_MetaData[] = {
		{ "Category", "DevilApproaches|Feedback" },
		{ "ModuleRelativePath", "Public/CharacterFeedbackComponent.h" },
	};
#endif // WITH_METADATA

// ********** Begin Class UCharacterFeedbackComponent constinit property declarations **************
	static const UECodeGen_Private::FFloatPropertyParams NewProp_PerUnitCooldownSeconds;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_MoodDecaySeconds;
	static const UECodeGen_Private::FStrPropertyParams NewProp_ArchetypeId;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Class UCharacterFeedbackComponent constinit property declarations ****************
	static constexpr UE::CodeGen::FClassNativeFunction Funcs[] = {
		{ .NameUTF8 = UTF8TEXT("ClearMood"), .Pointer = &UCharacterFeedbackComponent::execClearMood },
		{ .NameUTF8 = UTF8TEXT("GetActiveIconTag"), .Pointer = &UCharacterFeedbackComponent::execGetActiveIconTag },
		{ .NameUTF8 = UTF8TEXT("GetArchetypeId"), .Pointer = &UCharacterFeedbackComponent::execGetArchetypeId },
		{ .NameUTF8 = UTF8TEXT("GetCurrentMood"), .Pointer = &UCharacterFeedbackComponent::execGetCurrentMood },
		{ .NameUTF8 = UTF8TEXT("GetCurrentMoodLabel"), .Pointer = &UCharacterFeedbackComponent::execGetCurrentMoodLabel },
		{ .NameUTF8 = UTF8TEXT("GetLastCueText"), .Pointer = &UCharacterFeedbackComponent::execGetLastCueText },
		{ .NameUTF8 = UTF8TEXT("SetArchetypeId"), .Pointer = &UCharacterFeedbackComponent::execSetArchetypeId },
		{ .NameUTF8 = UTF8TEXT("TriggerFeedbackEvent"), .Pointer = &UCharacterFeedbackComponent::execTriggerFeedbackEvent },
		{ .NameUTF8 = UTF8TEXT("TriggerMood"), .Pointer = &UCharacterFeedbackComponent::execTriggerMood },
	};
	static FTypeConstructFunc* DependentSingletons[];
	static constexpr FClassFunctionLinkInfo FuncInfo[] = {
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_ClearMood, "ClearMood" }, // f63b19fb56e2dd60bb6786381c212125419991c2
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_GetActiveIconTag, "GetActiveIconTag" }, // 3353a6dd203c927c17948aeb2713789cdc2be7bf
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_GetArchetypeId, "GetArchetypeId" }, // ca418ea8db5c1c942b2fc685ba8995c6bc392682
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_GetCurrentMood, "GetCurrentMood" }, // d1b1ebbf90fb5f8f27f0259f8446e38eb7fa8d6e
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_GetCurrentMoodLabel, "GetCurrentMoodLabel" }, // ae2b1864d3f4d91fa83072db1a4e7bb57a804b62
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_GetLastCueText, "GetLastCueText" }, // 6ece4409ca98a582df17ca9219b4be0145b669ff
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_SetArchetypeId, "SetArchetypeId" }, // 63bde53f3540a25fd1187c79b1e53fa9a292e90d
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_TriggerFeedbackEvent, "TriggerFeedbackEvent" }, // be682139bd19d1c9d11631e9b080679704d82585
		{ &Z_Construct_UFunction_UCharacterFeedbackComponent_TriggerMood, "TriggerMood" }, // be6a95e289b66dea315f1dd3f4b3505d82269907
	};
	static_assert(UE_ARRAY_COUNT(FuncInfo) < 2048);
	static constexpr FCppClassTypeInfoStatic StaticCppClassTypeInfo = {
		TCppClassTypeTraits<UCharacterFeedbackComponent>::IsAbstract,
	};
	static const UECodeGen_Private::FClassParams ClassParams;
}; // struct UHT_STATICS

// ********** Begin Class UCharacterFeedbackComponent Property Definitions *************************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_PerUnitCooldownSeconds = { "PerUnitCooldownSeconds", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(UCharacterFeedbackComponent, PerUnitCooldownSeconds), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_PerUnitCooldownSeconds_MetaData), NewProp_PerUnitCooldownSeconds_MetaData) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_MoodDecaySeconds = { "MoodDecaySeconds", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(UCharacterFeedbackComponent, MoodDecaySeconds), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MoodDecaySeconds_MetaData), NewProp_MoodDecaySeconds_MetaData) };
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_ArchetypeId = { "ArchetypeId", nullptr, (EPropertyFlags)0x0020080000000015, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(UCharacterFeedbackComponent, ArchetypeId), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ArchetypeId_MetaData), NewProp_ArchetypeId_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_PerUnitCooldownSeconds,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MoodDecaySeconds,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ArchetypeId,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Class UCharacterFeedbackComponent Property Definitions ***************************
FTypeConstructFunc* UHT_STATICS::DependentSingletons[] = {
	(FTypeConstructFunc*)Z_Construct_UClass_UActorComponent,
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::DependentSingletons) < 16);
const UECodeGen_Private::FClassParams UHT_STATICS::ClassParams = {
	&Z_Construct_UClass_UCharacterFeedbackComponent,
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
	0x00B000A4u,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static void UCharacterFeedbackComponent_StaticRegisterNativesUCharacterFeedbackComponent()
{
	UClass* Class = UCharacterFeedbackComponent::StaticClass();
	FNativeFunctionRegistrar::RegisterFunctions(Class, 		MakeConstArrayView(UHT_STATICS::Funcs));
}
FClassRegistrationInfo Z_Registration_Info_UClass_UCharacterFeedbackComponent;
UClass* Z_Construct_UClass_UCharacterFeedbackComponent(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Inner)
	{
		using TClass = UCharacterFeedbackComponent;
		if (!Z_Registration_Info_UClass_UCharacterFeedbackComponent.InnerSingleton)
		{
			GetPrivateStaticClassBody(
				TClass::StaticPackage(),
				TEXT("CharacterFeedbackComponent"),
				Z_Registration_Info_UClass_UCharacterFeedbackComponent.InnerSingleton,
				UCharacterFeedbackComponent_StaticRegisterNativesUCharacterFeedbackComponent,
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
		return Z_Registration_Info_UClass_UCharacterFeedbackComponent.InnerSingleton;
	}
	if (!Z_Registration_Info_UClass_UCharacterFeedbackComponent.OuterSingleton)
	{
		UECodeGen_Private::ConstructUClass(Z_Registration_Info_UClass_UCharacterFeedbackComponent.OuterSingleton, UHT_STATICS::ClassParams);
	}
	return Z_Registration_Info_UClass_UCharacterFeedbackComponent.OuterSingleton;
}
#undef UHT_STATICS
DEFINE_VTABLE_PTR_HELPER_CTOR_NS(, UCharacterFeedbackComponent);
UCharacterFeedbackComponent::~UCharacterFeedbackComponent() {}
// ********** End Class UCharacterFeedbackComponent ************************************************

// ********** Begin Registration *******************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h__Script_DevilApproaches_Statics
struct UHT_STATICS
{
	static constexpr FEnumRegisterCompiledInInfo EnumInfo[] = {
		{ Z_Construct_UEnum_DevilApproaches_ECharacterMood, TEXT("ECharacterMood"), &ZRIE_ECharacterMood, CONSTRUCT_RELOAD_VERSION_INFO(FEnumReloadVersionInfo, 2576757541U) },
	};
	static constexpr FClassRegisterCompiledInInfo ClassInfo[] = {
		{ Z_Construct_UClass_UCharacterFeedbackComponent, TEXT("UCharacterFeedbackComponent"), &Z_Registration_Info_UClass_UCharacterFeedbackComponent, CONSTRUCT_RELOAD_VERSION_INFO(FClassReloadVersionInfo, sizeof(UCharacterFeedbackComponent), 3745512821U) },
	};
}; // UHT_STATICS 
static FRegisterCompiledInInfo Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_CharacterFeedbackComponent_h__Script_DevilApproaches_88f693c627f703b9b7efaba0a8977de6645366d2{
	TEXT("/Script/DevilApproaches"),
	UHT_STATICS::ClassInfo, UE_ARRAY_COUNT(UHT_STATICS::ClassInfo),
	nullptr, 0,
	UHT_STATICS::EnumInfo, UE_ARRAY_COUNT(UHT_STATICS::EnumInfo),
	nullptr, 0,
};
#undef UHT_STATICS
// ********** End Registration *********************************************************************
#undef UHT_STRUCT_BASE

PRAGMA_ENABLE_DEPRECATION_WARNINGS
