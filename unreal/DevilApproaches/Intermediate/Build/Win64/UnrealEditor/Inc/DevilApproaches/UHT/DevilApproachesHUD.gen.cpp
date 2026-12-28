// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
#include "DevilApproachesHUD.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_UOBJECT");
void EmptyLinkFunctionForGeneratedCodeDevilApproachesHUD() {}

// ********** Begin Cross Module References ********************************************************
ENGINE_API UClass* Z_Construct_UClass_AHUD(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UFont(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UMaterialInstanceDynamic(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UTexture2D(ETypeConstructPhase);
// ********** End Cross Module References **********************************************************

// ********** Begin Same Module References *********************************************************
UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_ADevilApproachesHUD(ETypeConstructPhase);
DEVILAPPROACHES_API UEnum* Z_Construct_UEnum_DevilApproaches_EHUDFlowState(ETypeConstructPhase);
DEVILAPPROACHES_API UEnum* Z_Construct_UEnum_DevilApproaches_ERosterTab(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_ADevilApproachesHUD(ETypeConstructPhase);
// ********** End Same Module References ***********************************************************
#define UHT_STRUCT_BASE(INIT) UE::CodeGen::ConstInit::TCompiledInObjectPtr<const FStructBaseChain>(UE::Private::AsStructBaseChain(INIT))

// ********** Begin Enum EHUDFlowState *************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UEnum_DevilApproaches_EHUDFlowState_Statics
template<> DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<EHUDFlowState>()
{
	return Z_Construct_UEnum_DevilApproaches_EHUDFlowState(ETypeConstructPhase::Outer);
}
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "BlueprintType", "true" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Top-level HUD presentation state for menu, intro animatic, live play, and end screens.\n * Defaults to Playing so launching the current build stays immediately playable.\n */" },
#endif
		{ "Defeat.DisplayName", "Defeat" },
		{ "Defeat.Name", "EHUDFlowState::Defeat" },
		{ "IntroAnimatic.DisplayName", "Intro Animatic" },
		{ "IntroAnimatic.Name", "EHUDFlowState::IntroAnimatic" },
		{ "MainMenu.DisplayName", "Main Menu" },
		{ "MainMenu.Name", "EHUDFlowState::MainMenu" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
		{ "Playing.DisplayName", "Playing" },
		{ "Playing.Name", "EHUDFlowState::Playing" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Top-level HUD presentation state for menu, intro animatic, live play, and end screens.\nDefaults to Playing so launching the current build stays immediately playable." },
#endif
		{ "Victory.DisplayName", "Victory" },
		{ "Victory.Name", "EHUDFlowState::Victory" },
	};
#endif // WITH_METADATA
	static constexpr UECodeGen_Private::FEnumeratorParam Enumerators[] = {
		{ "EHUDFlowState::MainMenu", (int64)EHUDFlowState::MainMenu },
		{ "EHUDFlowState::IntroAnimatic", (int64)EHUDFlowState::IntroAnimatic },
		{ "EHUDFlowState::Playing", (int64)EHUDFlowState::Playing },
		{ "EHUDFlowState::Victory", (int64)EHUDFlowState::Victory },
		{ "EHUDFlowState::Defeat", (int64)EHUDFlowState::Defeat },
	};
	static const UECodeGen_Private::FEnumParams EnumParams;
}; // struct UHT_STATICS 
const UECodeGen_Private::FEnumParams UHT_STATICS::EnumParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	"EHUDFlowState",
	"EHUDFlowState",
	UHT_STATICS::Enumerators,
	RF_Public|RF_Transient|RF_MarkAsNative,
	UE_ARRAY_COUNT(UHT_STATICS::Enumerators),
	EEnumFlags::None,
	(uint8)UEnum::ECppForm::EnumClass,
	(uint8)UEnum::EUnderlyingType::uint8,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FEnumRegistrationInfo ZRIE_EHUDFlowState;
UEnum* Z_Construct_UEnum_DevilApproaches_EHUDFlowState(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!ZRIE_EHUDFlowState.OuterSingleton)
		{
			ZRIE_EHUDFlowState.OuterSingleton = GetStaticEnum(Z_Construct_UEnum_DevilApproaches_EHUDFlowState, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("EHUDFlowState"));
		}
		return ZRIE_EHUDFlowState.OuterSingleton;
	}
	if (!ZRIE_EHUDFlowState.InnerSingleton)
	{
		UECodeGen_Private::ConstructUEnum(ZRIE_EHUDFlowState.InnerSingleton, UHT_STATICS::EnumParams);
	}
	return ZRIE_EHUDFlowState.InnerSingleton;
}
#undef UHT_STATICS
// ********** End Enum EHUDFlowState ***************************************************************

// ********** Begin Enum ERosterTab ****************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UEnum_DevilApproaches_ERosterTab_Statics
template<> DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<ERosterTab>()
{
	return Z_Construct_UEnum_DevilApproaches_ERosterTab(ETypeConstructPhase::Outer);
}
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "BlueprintType", "true" },
		{ "CrewAndInspector.DisplayName", "Crew Roster & Inspector" },
		{ "CrewAndInspector.Name", "ERosterTab::CrewAndInspector" },
		{ "Glossary.DisplayName", "Units & Rooms Glossary" },
		{ "Glossary.Name", "ERosterTab::Glossary" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA
	static constexpr UECodeGen_Private::FEnumeratorParam Enumerators[] = {
		{ "ERosterTab::CrewAndInspector", (int64)ERosterTab::CrewAndInspector },
		{ "ERosterTab::Glossary", (int64)ERosterTab::Glossary },
	};
	static const UECodeGen_Private::FEnumParams EnumParams;
}; // struct UHT_STATICS 
const UECodeGen_Private::FEnumParams UHT_STATICS::EnumParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	"ERosterTab",
	"ERosterTab",
	UHT_STATICS::Enumerators,
	RF_Public|RF_Transient|RF_MarkAsNative,
	UE_ARRAY_COUNT(UHT_STATICS::Enumerators),
	EEnumFlags::None,
	(uint8)UEnum::ECppForm::EnumClass,
	(uint8)UEnum::EUnderlyingType::uint8,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FEnumRegistrationInfo ZRIE_ERosterTab;
UEnum* Z_Construct_UEnum_DevilApproaches_ERosterTab(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!ZRIE_ERosterTab.OuterSingleton)
		{
			ZRIE_ERosterTab.OuterSingleton = GetStaticEnum(Z_Construct_UEnum_DevilApproaches_ERosterTab, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("ERosterTab"));
		}
		return ZRIE_ERosterTab.OuterSingleton;
	}
	if (!ZRIE_ERosterTab.InnerSingleton)
	{
		UECodeGen_Private::ConstructUEnum(ZRIE_ERosterTab.InnerSingleton, UHT_STATICS::EnumParams);
	}
	return ZRIE_ERosterTab.InnerSingleton;
}
#undef UHT_STATICS
// ********** End Enum ERosterTab ******************************************************************

// ********** Begin Class ADevilApproachesHUD Function AdvanceIntroShot ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_AdvanceIntroShot_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function AdvanceIntroShot constinit property declarations **********************
// ********** End Function AdvanceIntroShot constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "AdvanceIntroShot", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_AdvanceIntroShot(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execAdvanceIntroShot)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->AdvanceIntroShot();
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function AdvanceIntroShot ******************************

// ********** Begin Class ADevilApproachesHUD Function GetFlowState ********************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_GetFlowState_Statics
struct UHT_STATICS
{
	struct DevilApproachesHUD_eventGetFlowState_Parms
	{
		EHUDFlowState ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetFlowState constinit property declarations **************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_ReturnValue_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetFlowState constinit property declarations ****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetFlowState Property Definitions *************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_ReturnValue_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DevilApproachesHUD_eventGetFlowState_Parms, ReturnValue), Z_Construct_UEnum_DevilApproaches_EHUDFlowState, METADATA_PARAMS(0, nullptr) }; // e74557e5e46f2600c17378542ae0e91258a1ebf0
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetFlowState Property Definitions ***************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "GetFlowState", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DevilApproachesHUD_eventGetFlowState_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DevilApproachesHUD_eventGetFlowState_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_GetFlowState(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execGetFlowState)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(EHUDFlowState*)Z_Param__Result=P_THIS->GetFlowState();
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function GetFlowState **********************************

// ********** Begin Class ADevilApproachesHUD Function IsCrewRosterOpen ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_IsCrewRosterOpen_Statics
struct UHT_STATICS
{
	struct DevilApproachesHUD_eventIsCrewRosterOpen_Parms
	{
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function IsCrewRosterOpen constinit property declarations **********************
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((DevilApproachesHUD_eventIsCrewRosterOpen_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function IsCrewRosterOpen constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function IsCrewRosterOpen Property Definitions *********************************
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(DevilApproachesHUD_eventIsCrewRosterOpen_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function IsCrewRosterOpen Property Definitions ***********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "IsCrewRosterOpen", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DevilApproachesHUD_eventIsCrewRosterOpen_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DevilApproachesHUD_eventIsCrewRosterOpen_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_IsCrewRosterOpen(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execIsCrewRosterOpen)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->IsCrewRosterOpen();
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function IsCrewRosterOpen ******************************

// ********** Begin Class ADevilApproachesHUD Function IsDebugQueueOverlayOpen *********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_IsDebugQueueOverlayOpen_Statics
struct UHT_STATICS
{
	struct DevilApproachesHUD_eventIsDebugQueueOverlayOpen_Parms
	{
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function IsDebugQueueOverlayOpen constinit property declarations ***************
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((DevilApproachesHUD_eventIsDebugQueueOverlayOpen_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function IsDebugQueueOverlayOpen constinit property declarations *****************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function IsDebugQueueOverlayOpen Property Definitions **************************
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(DevilApproachesHUD_eventIsDebugQueueOverlayOpen_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function IsDebugQueueOverlayOpen Property Definitions ****************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "IsDebugQueueOverlayOpen", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DevilApproachesHUD_eventIsDebugQueueOverlayOpen_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DevilApproachesHUD_eventIsDebugQueueOverlayOpen_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_IsDebugQueueOverlayOpen(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execIsDebugQueueOverlayOpen)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->IsDebugQueueOverlayOpen();
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function IsDebugQueueOverlayOpen ***********************

// ********** Begin Class ADevilApproachesHUD Function SetFlowState ********************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_SetFlowState_Statics
struct UHT_STATICS
{
	struct DevilApproachesHUD_eventSetFlowState_Parms
	{
		EHUDFlowState NewState;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetFlowState constinit property declarations **************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_NewState_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_NewState;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetFlowState constinit property declarations ****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetFlowState Property Definitions *************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_NewState_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_NewState = { "NewState", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DevilApproachesHUD_eventSetFlowState_Parms, NewState), Z_Construct_UEnum_DevilApproaches_EHUDFlowState, METADATA_PARAMS(0, nullptr) }; // e74557e5e46f2600c17378542ae0e91258a1ebf0
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewState_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewState,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetFlowState Property Definitions ***************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "SetFlowState", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DevilApproachesHUD_eventSetFlowState_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DevilApproachesHUD_eventSetFlowState_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_SetFlowState(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execSetFlowState)
{
	P_GET_ENUM(EHUDFlowState,Z_Param_NewState);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetFlowState(EHUDFlowState(Z_Param_NewState));
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function SetFlowState **********************************

// ********** Begin Class ADevilApproachesHUD Function SetIntroShotIndex ***************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_SetIntroShotIndex_Statics
struct UHT_STATICS
{
	struct DevilApproachesHUD_eventSetIntroShotIndex_Parms
	{
		int32 NewShotIndex;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetIntroShotIndex constinit property declarations *********************
	static const UECodeGen_Private::FIntPropertyParams NewProp_NewShotIndex;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetIntroShotIndex constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetIntroShotIndex Property Definitions ********************************
const UECodeGen_Private::FIntPropertyParams UHT_STATICS::NewProp_NewShotIndex = { "NewShotIndex", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Int, nullptr, nullptr, 1, STRUCT_OFFSET(DevilApproachesHUD_eventSetIntroShotIndex_Parms, NewShotIndex), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewShotIndex,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetIntroShotIndex Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "SetIntroShotIndex", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DevilApproachesHUD_eventSetIntroShotIndex_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DevilApproachesHUD_eventSetIntroShotIndex_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_SetIntroShotIndex(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execSetIntroShotIndex)
{
	P_GET_PROPERTY(FIntProperty,Z_Param_NewShotIndex);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetIntroShotIndex(Z_Param_NewShotIndex);
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function SetIntroShotIndex *****************************

// ********** Begin Class ADevilApproachesHUD Function SetObjectiveText ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_SetObjectiveText_Statics
struct UHT_STATICS
{
	struct DevilApproachesHUD_eventSetObjectiveText_Parms
	{
		FString InObjectiveText;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_InObjectiveText_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetObjectiveText constinit property declarations **********************
	static const UECodeGen_Private::FStrPropertyParams NewProp_InObjectiveText;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetObjectiveText constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetObjectiveText Property Definitions *********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_InObjectiveText = { "InObjectiveText", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(DevilApproachesHUD_eventSetObjectiveText_Parms, InObjectiveText), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_InObjectiveText_MetaData), NewProp_InObjectiveText_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_InObjectiveText,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetObjectiveText Property Definitions ***********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "SetObjectiveText", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DevilApproachesHUD_eventSetObjectiveText_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DevilApproachesHUD_eventSetObjectiveText_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_SetObjectiveText(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execSetObjectiveText)
{
	P_GET_PROPERTY(FStrProperty,Z_Param_InObjectiveText);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetObjectiveText(Z_Param_InObjectiveText);
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function SetObjectiveText ******************************

// ********** Begin Class ADevilApproachesHUD Function ToggleCrewRoster ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_ToggleCrewRoster_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function ToggleCrewRoster constinit property declarations **********************
// ********** End Function ToggleCrewRoster constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "ToggleCrewRoster", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_ToggleCrewRoster(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execToggleCrewRoster)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->ToggleCrewRoster();
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function ToggleCrewRoster ******************************

// ********** Begin Class ADevilApproachesHUD Function ToggleDebugQueueOverlay *********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_ADevilApproachesHUD_ToggleDebugQueueOverlay_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|HUD" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function ToggleDebugQueueOverlay constinit property declarations ***************
// ********** End Function ToggleDebugQueueOverlay constinit property declarations *****************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_ADevilApproachesHUD, nullptr, "ToggleDebugQueueOverlay", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_ADevilApproachesHUD_ToggleDebugQueueOverlay(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(ADevilApproachesHUD::execToggleDebugQueueOverlay)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->ToggleDebugQueueOverlay();
	P_NATIVE_END;
}
// ********** End Class ADevilApproachesHUD Function ToggleDebugQueueOverlay ***********************

// ********** Begin Class ADevilApproachesHUD ******************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UClass_ADevilApproachesHUD_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Pure C++ Slate HUD for Devil Approaches:\n * - Mounted directly onto UGameViewportClient (no duplicate SDPIScaler)\n * - Continuous obsidian/bronze Top Bar (68u), 7 resource slots + Gold glimmer,\n *   iron-capped Blood-Vial Heart bar, toggleable animated Blood Drips\n * - 3-state collapsible Dungeon Command right sidebar (392u) with Deep map dynamic minimap,\n *   2x3 Build Orders (M_UI_BuildPlaque), 15-unit CREW carousel with 2.5D medallions, and Session row\n * - Bottom-left Objectives card + non-overlapping Hover Tile Pill\n * - Crew Roster & 15+15 Glossary modal [C], Pausing Options [O], Debug Console [F12], Queue Overlay [G]\n */" },
#endif
		{ "HideCategories", "Rendering Actor Input Replication" },
		{ "IncludePath", "DevilApproachesHUD.h" },
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
		{ "ShowCategories", "Input|MouseInput Input|TouchInput" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Pure C++ Slate HUD for Devil Approaches:\n- Mounted directly onto UGameViewportClient (no duplicate SDPIScaler)\n- Continuous obsidian/bronze Top Bar (68u), 7 resource slots + Gold glimmer,\n  iron-capped Blood-Vial Heart bar, toggleable animated Blood Drips\n- 3-state collapsible Dungeon Command right sidebar (392u) with Deep map dynamic minimap,\n  2x3 Build Orders (M_UI_BuildPlaque), 15-unit CREW carousel with 2.5D medallions, and Session row\n- Bottom-left Objectives card + non-overlapping Hover Tile Pill\n- Crew Roster & 15+15 Glossary modal [C], Pausing Options [O], Debug Console [F12], Queue Overlay [G]" },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GothicSerifFont_MetaData[] = {
#if !UE_BUILD_SHIPPING
		{ "Comment", "// GC-Retained Fonts, Materials, and Textures referenced by Slate brushes\n" },
#endif
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "GC-Retained Fonts, Materials, and Textures referenced by Slate brushes" },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GothicTabularFont_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_TopBarFrameMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SidebarFrameMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ObjectivesFrameMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ModalFrameMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_TooltipFrameMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_GoldGlimmerMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BloodVialMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_TopBarBloodDripMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SidebarBloodDripMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ModalBloodDripMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BuildPlaqueMIDs_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SessionButtonMIDs_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MenuPlaqueMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_TilesPlaqueMID_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MedallionPortraitMIDs_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MinimapTexture_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CachedTextures_MetaData[] = {
		{ "ModuleRelativePath", "Public/DevilApproachesHUD.h" },
	};
#endif // WITH_METADATA

// ********** Begin Class ADevilApproachesHUD constinit property declarations **********************
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GothicSerifFont;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GothicTabularFont;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_TopBarFrameMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SidebarFrameMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_ObjectivesFrameMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_ModalFrameMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_TooltipFrameMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_GoldGlimmerMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_BloodVialMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_TopBarBloodDripMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SidebarBloodDripMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_ModalBloodDripMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_BuildPlaqueMIDs_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_BuildPlaqueMIDs;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SessionButtonMIDs_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_SessionButtonMIDs;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_MenuPlaqueMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_TilesPlaqueMID;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_MedallionPortraitMIDs_ValueProp;
	static const UECodeGen_Private::FIntPropertyParams NewProp_MedallionPortraitMIDs_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_MedallionPortraitMIDs;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_MinimapTexture;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_CachedTextures_ValueProp;
	static const UECodeGen_Private::FNamePropertyParams NewProp_CachedTextures_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_CachedTextures;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Class ADevilApproachesHUD constinit property declarations ************************
	static constexpr UE::CodeGen::FClassNativeFunction Funcs[] = {
		{ .NameUTF8 = UTF8TEXT("AdvanceIntroShot"), .Pointer = &ADevilApproachesHUD::execAdvanceIntroShot },
		{ .NameUTF8 = UTF8TEXT("GetFlowState"), .Pointer = &ADevilApproachesHUD::execGetFlowState },
		{ .NameUTF8 = UTF8TEXT("IsCrewRosterOpen"), .Pointer = &ADevilApproachesHUD::execIsCrewRosterOpen },
		{ .NameUTF8 = UTF8TEXT("IsDebugQueueOverlayOpen"), .Pointer = &ADevilApproachesHUD::execIsDebugQueueOverlayOpen },
		{ .NameUTF8 = UTF8TEXT("SetFlowState"), .Pointer = &ADevilApproachesHUD::execSetFlowState },
		{ .NameUTF8 = UTF8TEXT("SetIntroShotIndex"), .Pointer = &ADevilApproachesHUD::execSetIntroShotIndex },
		{ .NameUTF8 = UTF8TEXT("SetObjectiveText"), .Pointer = &ADevilApproachesHUD::execSetObjectiveText },
		{ .NameUTF8 = UTF8TEXT("ToggleCrewRoster"), .Pointer = &ADevilApproachesHUD::execToggleCrewRoster },
		{ .NameUTF8 = UTF8TEXT("ToggleDebugQueueOverlay"), .Pointer = &ADevilApproachesHUD::execToggleDebugQueueOverlay },
	};
	static FTypeConstructFunc* DependentSingletons[];
	static constexpr FClassFunctionLinkInfo FuncInfo[] = {
		{ &Z_Construct_UFunction_ADevilApproachesHUD_AdvanceIntroShot, "AdvanceIntroShot" }, // 1acb105d233834b19856bc14f884b3fc82367ca6
		{ &Z_Construct_UFunction_ADevilApproachesHUD_GetFlowState, "GetFlowState" }, // b93db03ed7643abe39fac3ea9f10d3c82d49a11d
		{ &Z_Construct_UFunction_ADevilApproachesHUD_IsCrewRosterOpen, "IsCrewRosterOpen" }, // 2d11382112e7775ecb76eecbc488202e3487e7b2
		{ &Z_Construct_UFunction_ADevilApproachesHUD_IsDebugQueueOverlayOpen, "IsDebugQueueOverlayOpen" }, // 80cbd6d8b95e4ab77f565015e31bad167cc74368
		{ &Z_Construct_UFunction_ADevilApproachesHUD_SetFlowState, "SetFlowState" }, // e091fa1b338b294ef76efac147b25a8add9f22f6
		{ &Z_Construct_UFunction_ADevilApproachesHUD_SetIntroShotIndex, "SetIntroShotIndex" }, // 22e5060532590a41279aa2a15bf4a89093bc896e
		{ &Z_Construct_UFunction_ADevilApproachesHUD_SetObjectiveText, "SetObjectiveText" }, // 4babb4f3407dd16426dd97f4c61dd792baba67ac
		{ &Z_Construct_UFunction_ADevilApproachesHUD_ToggleCrewRoster, "ToggleCrewRoster" }, // a2b26fc324451f573950bfe27a8a84c29c96964b
		{ &Z_Construct_UFunction_ADevilApproachesHUD_ToggleDebugQueueOverlay, "ToggleDebugQueueOverlay" }, // eaeb5f2f3a309a2f7f46a7a9b39c7007935e27a1
	};
	static_assert(UE_ARRAY_COUNT(FuncInfo) < 2048);
	static constexpr FCppClassTypeInfoStatic StaticCppClassTypeInfo = {
		TCppClassTypeTraits<ADevilApproachesHUD>::IsAbstract,
	};
	static const UECodeGen_Private::FClassParams ClassParams;
}; // struct UHT_STATICS

// ********** Begin Class ADevilApproachesHUD Property Definitions *********************************
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GothicSerifFont = { "GothicSerifFont", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, GothicSerifFont), Z_Construct_UClass_UFont, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GothicSerifFont_MetaData), NewProp_GothicSerifFont_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GothicTabularFont = { "GothicTabularFont", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, GothicTabularFont), Z_Construct_UClass_UFont, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GothicTabularFont_MetaData), NewProp_GothicTabularFont_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_TopBarFrameMID = { "TopBarFrameMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, TopBarFrameMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_TopBarFrameMID_MetaData), NewProp_TopBarFrameMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SidebarFrameMID = { "SidebarFrameMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, SidebarFrameMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SidebarFrameMID_MetaData), NewProp_SidebarFrameMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_ObjectivesFrameMID = { "ObjectivesFrameMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, ObjectivesFrameMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ObjectivesFrameMID_MetaData), NewProp_ObjectivesFrameMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_ModalFrameMID = { "ModalFrameMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, ModalFrameMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ModalFrameMID_MetaData), NewProp_ModalFrameMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_TooltipFrameMID = { "TooltipFrameMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, TooltipFrameMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_TooltipFrameMID_MetaData), NewProp_TooltipFrameMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_GoldGlimmerMID = { "GoldGlimmerMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, GoldGlimmerMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_GoldGlimmerMID_MetaData), NewProp_GoldGlimmerMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_BloodVialMID = { "BloodVialMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, BloodVialMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BloodVialMID_MetaData), NewProp_BloodVialMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_TopBarBloodDripMID = { "TopBarBloodDripMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, TopBarBloodDripMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_TopBarBloodDripMID_MetaData), NewProp_TopBarBloodDripMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SidebarBloodDripMID = { "SidebarBloodDripMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, SidebarBloodDripMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SidebarBloodDripMID_MetaData), NewProp_SidebarBloodDripMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_ModalBloodDripMID = { "ModalBloodDripMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, ModalBloodDripMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ModalBloodDripMID_MetaData), NewProp_ModalBloodDripMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_BuildPlaqueMIDs_Inner = { "BuildPlaqueMIDs", nullptr, (EPropertyFlags)0x0104000000000000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, 0, Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_BuildPlaqueMIDs = { "BuildPlaqueMIDs", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, BuildPlaqueMIDs), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BuildPlaqueMIDs_MetaData), NewProp_BuildPlaqueMIDs_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SessionButtonMIDs_Inner = { "SessionButtonMIDs", nullptr, (EPropertyFlags)0x0104000000000000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, 0, Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_SessionButtonMIDs = { "SessionButtonMIDs", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, SessionButtonMIDs), EArrayPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SessionButtonMIDs_MetaData), NewProp_SessionButtonMIDs_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_MenuPlaqueMID = { "MenuPlaqueMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, MenuPlaqueMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MenuPlaqueMID_MetaData), NewProp_MenuPlaqueMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_TilesPlaqueMID = { "TilesPlaqueMID", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, TilesPlaqueMID), Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_TilesPlaqueMID_MetaData), NewProp_TilesPlaqueMID_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_MedallionPortraitMIDs_ValueProp = { "MedallionPortraitMIDs", nullptr, (EPropertyFlags)0x0104000000000000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, 1, Z_Construct_UClass_UMaterialInstanceDynamic, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FIntPropertyParams UHT_STATICS::NewProp_MedallionPortraitMIDs_Key_KeyProp = { "MedallionPortraitMIDs_Key", nullptr, (EPropertyFlags)0x0100000000000000, UECodeGen_Private::EPropertyGenFlags::Int, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_MedallionPortraitMIDs = { "MedallionPortraitMIDs", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, MedallionPortraitMIDs), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MedallionPortraitMIDs_MetaData), NewProp_MedallionPortraitMIDs_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_MinimapTexture = { "MinimapTexture", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, MinimapTexture), Z_Construct_UClass_UTexture2D, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MinimapTexture_MetaData), NewProp_MinimapTexture_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_CachedTextures_ValueProp = { "CachedTextures", nullptr, (EPropertyFlags)0x0104000000000000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, 1, Z_Construct_UClass_UTexture2D, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FNamePropertyParams UHT_STATICS::NewProp_CachedTextures_Key_KeyProp = { "CachedTextures_Key", nullptr, (EPropertyFlags)0x0100000000000000, UECodeGen_Private::EPropertyGenFlags::Name, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_CachedTextures = { "CachedTextures", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(ADevilApproachesHUD, CachedTextures), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CachedTextures_MetaData), NewProp_CachedTextures_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GothicSerifFont,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GothicTabularFont,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_TopBarFrameMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SidebarFrameMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ObjectivesFrameMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ModalFrameMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_TooltipFrameMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_GoldGlimmerMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BloodVialMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_TopBarBloodDripMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SidebarBloodDripMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ModalBloodDripMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BuildPlaqueMIDs_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BuildPlaqueMIDs,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SessionButtonMIDs_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SessionButtonMIDs,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MenuPlaqueMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_TilesPlaqueMID,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MedallionPortraitMIDs_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MedallionPortraitMIDs_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MedallionPortraitMIDs,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MinimapTexture,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CachedTextures_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CachedTextures_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CachedTextures,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Class ADevilApproachesHUD Property Definitions ***********************************
FTypeConstructFunc* UHT_STATICS::DependentSingletons[] = {
	(FTypeConstructFunc*)Z_Construct_UClass_AHUD,
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::DependentSingletons) < 16);
const UECodeGen_Private::FClassParams UHT_STATICS::ClassParams = {
	&Z_Construct_UClass_ADevilApproachesHUD,
	"Game",
	&StaticCppClassTypeInfo,
	DependentSingletons,
	FuncInfo,
	UHT_STATICS::PropPointers,
	nullptr,
	UE_ARRAY_COUNT(DependentSingletons),
	UE_ARRAY_COUNT(FuncInfo),
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	0,
	0x009002ACu,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static void ADevilApproachesHUD_StaticRegisterNativesADevilApproachesHUD()
{
	UClass* Class = ADevilApproachesHUD::StaticClass();
	FNativeFunctionRegistrar::RegisterFunctions(Class, 		MakeConstArrayView(UHT_STATICS::Funcs));
}
FClassRegistrationInfo Z_Registration_Info_UClass_ADevilApproachesHUD;
UClass* Z_Construct_UClass_ADevilApproachesHUD(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Inner)
	{
		using TClass = ADevilApproachesHUD;
		if (!Z_Registration_Info_UClass_ADevilApproachesHUD.InnerSingleton)
		{
			GetPrivateStaticClassBody(
				TClass::StaticPackage(),
				TEXT("DevilApproachesHUD"),
				Z_Registration_Info_UClass_ADevilApproachesHUD.InnerSingleton,
				ADevilApproachesHUD_StaticRegisterNativesADevilApproachesHUD,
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
		return Z_Registration_Info_UClass_ADevilApproachesHUD.InnerSingleton;
	}
	if (!Z_Registration_Info_UClass_ADevilApproachesHUD.OuterSingleton)
	{
		UECodeGen_Private::ConstructUClass(Z_Registration_Info_UClass_ADevilApproachesHUD.OuterSingleton, UHT_STATICS::ClassParams);
	}
	return Z_Registration_Info_UClass_ADevilApproachesHUD.OuterSingleton;
}
#undef UHT_STATICS
DEFINE_VTABLE_PTR_HELPER_CTOR_NS(, ADevilApproachesHUD);
ADevilApproachesHUD::~ADevilApproachesHUD() {}
// ********** End Class ADevilApproachesHUD ********************************************************

// ********** Begin Registration *******************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h__Script_DevilApproaches_Statics
struct UHT_STATICS
{
	static constexpr FEnumRegisterCompiledInInfo EnumInfo[] = {
		{ Z_Construct_UEnum_DevilApproaches_EHUDFlowState, TEXT("EHUDFlowState"), &ZRIE_EHUDFlowState, CONSTRUCT_RELOAD_VERSION_INFO(FEnumReloadVersionInfo, 3880081381U) },
		{ Z_Construct_UEnum_DevilApproaches_ERosterTab, TEXT("ERosterTab"), &ZRIE_ERosterTab, CONSTRUCT_RELOAD_VERSION_INFO(FEnumReloadVersionInfo, 2789920228U) },
	};
	static constexpr FClassRegisterCompiledInInfo ClassInfo[] = {
		{ Z_Construct_UClass_ADevilApproachesHUD, TEXT("ADevilApproachesHUD"), &Z_Registration_Info_UClass_ADevilApproachesHUD, CONSTRUCT_RELOAD_VERSION_INFO(FClassReloadVersionInfo, sizeof(ADevilApproachesHUD), 9823403U) },
	};
}; // UHT_STATICS 
static FRegisterCompiledInInfo Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DevilApproachesHUD_h__Script_DevilApproaches_f3aae9bd2d3a1c831232783ab7acde25e6730b2e{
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
