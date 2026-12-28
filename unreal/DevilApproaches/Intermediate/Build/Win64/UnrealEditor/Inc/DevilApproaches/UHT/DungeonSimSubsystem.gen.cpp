// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
#include "DungeonSimSubsystem.h"
#include "Engine/GameInstance.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_UOBJECT");
void EmptyLinkFunctionForGeneratedCodeDungeonSimSubsystem() {}

// ********** Begin Cross Module References ********************************************************
ENGINE_API UClass* Z_Construct_UClass_UGameInstanceSubsystem(ETypeConstructPhase);
// ********** End Cross Module References **********************************************************

// ********** Begin Same Module References *********************************************************
UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UDungeonSimSubsystem(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UDungeonSimSubsystem(ETypeConstructPhase);
// ********** End Same Module References ***********************************************************
#define UHT_STRUCT_BASE(INIT) UE::CodeGen::ConstInit::TCompiledInObjectPtr<const FStructBaseChain>(UE::Private::AsStructBaseChain(INIT))

// ********** Begin Class UDungeonSimSubsystem Function AdvanceSimulation **************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonSimSubsystem_AdvanceSimulation_Statics
struct UHT_STATICS
{
	struct DungeonSimSubsystem_eventAdvanceSimulation_Parms
	{
		float DeltaSeconds;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Sim" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function AdvanceSimulation constinit property declarations *********************
	static const UECodeGen_Private::FFloatPropertyParams NewProp_DeltaSeconds;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function AdvanceSimulation constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function AdvanceSimulation Property Definitions ********************************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_DeltaSeconds = { "DeltaSeconds", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonSimSubsystem_eventAdvanceSimulation_Parms, DeltaSeconds), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DeltaSeconds,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function AdvanceSimulation Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonSimSubsystem, nullptr, "AdvanceSimulation", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonSimSubsystem_eventAdvanceSimulation_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonSimSubsystem_eventAdvanceSimulation_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonSimSubsystem_AdvanceSimulation(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonSimSubsystem::execAdvanceSimulation)
{
	P_GET_PROPERTY(FFloatProperty,Z_Param_DeltaSeconds);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->AdvanceSimulation(Z_Param_DeltaSeconds);
	P_NATIVE_END;
}
// ********** End Class UDungeonSimSubsystem Function AdvanceSimulation ****************************

// ********** Begin Class UDungeonSimSubsystem Function GetGoldMilli *******************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonSimSubsystem_GetGoldMilli_Statics
struct UHT_STATICS
{
	struct DungeonSimSubsystem_eventGetGoldMilli_Parms
	{
		int64 ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Sim" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetGoldMilli constinit property declarations **************************
	static const UECodeGen_Private::FInt64PropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetGoldMilli constinit property declarations ****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetGoldMilli Property Definitions *************************************
const UECodeGen_Private::FInt64PropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Int64, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonSimSubsystem_eventGetGoldMilli_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetGoldMilli Property Definitions ***************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonSimSubsystem, nullptr, "GetGoldMilli", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonSimSubsystem_eventGetGoldMilli_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonSimSubsystem_eventGetGoldMilli_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonSimSubsystem_GetGoldMilli(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonSimSubsystem::execGetGoldMilli)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(int64*)Z_Param__Result=P_THIS->GetGoldMilli();
	P_NATIVE_END;
}
// ********** End Class UDungeonSimSubsystem Function GetGoldMilli *********************************

// ********** Begin Class UDungeonSimSubsystem Function GetSimTimeSeconds **************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonSimSubsystem_GetSimTimeSeconds_Statics
struct UHT_STATICS
{
	struct DungeonSimSubsystem_eventGetSimTimeSeconds_Parms
	{
		double ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Sim" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetSimTimeSeconds constinit property declarations *********************
	static const UECodeGen_Private::FDoublePropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetSimTimeSeconds constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetSimTimeSeconds Property Definitions ********************************
const UECodeGen_Private::FDoublePropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Double, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonSimSubsystem_eventGetSimTimeSeconds_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetSimTimeSeconds Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonSimSubsystem, nullptr, "GetSimTimeSeconds", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonSimSubsystem_eventGetSimTimeSeconds_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonSimSubsystem_eventGetSimTimeSeconds_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonSimSubsystem_GetSimTimeSeconds(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonSimSubsystem::execGetSimTimeSeconds)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(double*)Z_Param__Result=P_THIS->GetSimTimeSeconds();
	P_NATIVE_END;
}
// ********** End Class UDungeonSimSubsystem Function GetSimTimeSeconds ****************************

// ********** Begin Class UDungeonSimSubsystem Function RestartCampaign ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonSimSubsystem_RestartCampaign_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Sim" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function RestartCampaign constinit property declarations ***********************
// ********** End Function RestartCampaign constinit property declarations *************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonSimSubsystem, nullptr, "RestartCampaign", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_UDungeonSimSubsystem_RestartCampaign(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonSimSubsystem::execRestartCampaign)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->RestartCampaign();
	P_NATIVE_END;
}
// ********** End Class UDungeonSimSubsystem Function RestartCampaign ******************************

// ********** Begin Class UDungeonSimSubsystem Function SetSpeedMultiplier *************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonSimSubsystem_SetSpeedMultiplier_Statics
struct UHT_STATICS
{
	struct DungeonSimSubsystem_eventSetSpeedMultiplier_Parms
	{
		int32 Multiplier;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Sim" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetSpeedMultiplier constinit property declarations ********************
	static const UECodeGen_Private::FIntPropertyParams NewProp_Multiplier;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetSpeedMultiplier constinit property declarations **********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetSpeedMultiplier Property Definitions *******************************
const UECodeGen_Private::FIntPropertyParams UHT_STATICS::NewProp_Multiplier = { "Multiplier", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Int, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonSimSubsystem_eventSetSpeedMultiplier_Parms, Multiplier), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Multiplier,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetSpeedMultiplier Property Definitions *********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonSimSubsystem, nullptr, "SetSpeedMultiplier", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonSimSubsystem_eventSetSpeedMultiplier_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonSimSubsystem_eventSetSpeedMultiplier_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonSimSubsystem_SetSpeedMultiplier(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonSimSubsystem::execSetSpeedMultiplier)
{
	P_GET_PROPERTY(FIntProperty,Z_Param_Multiplier);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetSpeedMultiplier(Z_Param_Multiplier);
	P_NATIVE_END;
}
// ********** End Class UDungeonSimSubsystem Function SetSpeedMultiplier ***************************

// ********** Begin Class UDungeonSimSubsystem Function StartNewCampaign ***************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonSimSubsystem_StartNewCampaign_Statics
struct UHT_STATICS
{
	struct DungeonSimSubsystem_eventStartNewCampaign_Parms
	{
		int64 Seed;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Sim" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function StartNewCampaign constinit property declarations **********************
	static const UECodeGen_Private::FInt64PropertyParams NewProp_Seed;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function StartNewCampaign constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function StartNewCampaign Property Definitions *********************************
const UECodeGen_Private::FInt64PropertyParams UHT_STATICS::NewProp_Seed = { "Seed", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Int64, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonSimSubsystem_eventStartNewCampaign_Parms, Seed), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Seed,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function StartNewCampaign Property Definitions ***********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonSimSubsystem, nullptr, "StartNewCampaign", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonSimSubsystem_eventStartNewCampaign_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonSimSubsystem_eventStartNewCampaign_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonSimSubsystem_StartNewCampaign(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonSimSubsystem::execStartNewCampaign)
{
	P_GET_PROPERTY(FInt64Property,Z_Param_Seed);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->StartNewCampaign(Z_Param_Seed);
	P_NATIVE_END;
}
// ********** End Class UDungeonSimSubsystem Function StartNewCampaign *****************************

// ********** Begin Class UDungeonSimSubsystem *****************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UClass_UDungeonSimSubsystem_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "IncludePath", "DungeonSimSubsystem.h" },
		{ "ModuleRelativePath", "Public/DungeonSimSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Class UDungeonSimSubsystem constinit property declarations *********************
// ********** End Class UDungeonSimSubsystem constinit property declarations ***********************
	static constexpr UE::CodeGen::FClassNativeFunction Funcs[] = {
		{ .NameUTF8 = UTF8TEXT("AdvanceSimulation"), .Pointer = &UDungeonSimSubsystem::execAdvanceSimulation },
		{ .NameUTF8 = UTF8TEXT("GetGoldMilli"), .Pointer = &UDungeonSimSubsystem::execGetGoldMilli },
		{ .NameUTF8 = UTF8TEXT("GetSimTimeSeconds"), .Pointer = &UDungeonSimSubsystem::execGetSimTimeSeconds },
		{ .NameUTF8 = UTF8TEXT("RestartCampaign"), .Pointer = &UDungeonSimSubsystem::execRestartCampaign },
		{ .NameUTF8 = UTF8TEXT("SetSpeedMultiplier"), .Pointer = &UDungeonSimSubsystem::execSetSpeedMultiplier },
		{ .NameUTF8 = UTF8TEXT("StartNewCampaign"), .Pointer = &UDungeonSimSubsystem::execStartNewCampaign },
	};
	static FTypeConstructFunc* DependentSingletons[];
	static constexpr FClassFunctionLinkInfo FuncInfo[] = {
		{ &Z_Construct_UFunction_UDungeonSimSubsystem_AdvanceSimulation, "AdvanceSimulation" }, // ef8f1e2e425dbc093f54ade45c5a12cb2786d1ea
		{ &Z_Construct_UFunction_UDungeonSimSubsystem_GetGoldMilli, "GetGoldMilli" }, // b37a1745ad7606fe0a37161844db2a6dc91cc384
		{ &Z_Construct_UFunction_UDungeonSimSubsystem_GetSimTimeSeconds, "GetSimTimeSeconds" }, // 66f1b08637911b2931090f3b600572cb68cb2418
		{ &Z_Construct_UFunction_UDungeonSimSubsystem_RestartCampaign, "RestartCampaign" }, // 988e0beaf8c8bfe8112e9015fd8fd91825f3fd42
		{ &Z_Construct_UFunction_UDungeonSimSubsystem_SetSpeedMultiplier, "SetSpeedMultiplier" }, // e3e0fdbae7d3307dc11d475775332c2451e5ae6b
		{ &Z_Construct_UFunction_UDungeonSimSubsystem_StartNewCampaign, "StartNewCampaign" }, // c2b3c340a3238b908775ddf485ad8e672688cd6c
	};
	static_assert(UE_ARRAY_COUNT(FuncInfo) < 2048);
	static constexpr FCppClassTypeInfoStatic StaticCppClassTypeInfo = {
		TCppClassTypeTraits<UDungeonSimSubsystem>::IsAbstract,
	};
	static const UECodeGen_Private::FClassParams ClassParams;
}; // struct UHT_STATICS
FTypeConstructFunc* UHT_STATICS::DependentSingletons[] = {
	(FTypeConstructFunc*)Z_Construct_UClass_UGameInstanceSubsystem,
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::DependentSingletons) < 16);
const UECodeGen_Private::FClassParams UHT_STATICS::ClassParams = {
	&Z_Construct_UClass_UDungeonSimSubsystem,
	nullptr,
	&StaticCppClassTypeInfo,
	DependentSingletons,
	FuncInfo,
	nullptr,
	nullptr,
	UE_ARRAY_COUNT(DependentSingletons),
	UE_ARRAY_COUNT(FuncInfo),
	0,
	0,
	0x001000A0u,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static void UDungeonSimSubsystem_StaticRegisterNativesUDungeonSimSubsystem()
{
	UClass* Class = UDungeonSimSubsystem::StaticClass();
	FNativeFunctionRegistrar::RegisterFunctions(Class, 		MakeConstArrayView(UHT_STATICS::Funcs));
}
FClassRegistrationInfo Z_Registration_Info_UClass_UDungeonSimSubsystem;
UClass* Z_Construct_UClass_UDungeonSimSubsystem(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Inner)
	{
		using TClass = UDungeonSimSubsystem;
		if (!Z_Registration_Info_UClass_UDungeonSimSubsystem.InnerSingleton)
		{
			GetPrivateStaticClassBody(
				TClass::StaticPackage(),
				TEXT("DungeonSimSubsystem"),
				Z_Registration_Info_UClass_UDungeonSimSubsystem.InnerSingleton,
				UDungeonSimSubsystem_StaticRegisterNativesUDungeonSimSubsystem,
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
		return Z_Registration_Info_UClass_UDungeonSimSubsystem.InnerSingleton;
	}
	if (!Z_Registration_Info_UClass_UDungeonSimSubsystem.OuterSingleton)
	{
		UECodeGen_Private::ConstructUClass(Z_Registration_Info_UClass_UDungeonSimSubsystem.OuterSingleton, UHT_STATICS::ClassParams);
	}
	return Z_Registration_Info_UClass_UDungeonSimSubsystem.OuterSingleton;
}
#undef UHT_STATICS
UDungeonSimSubsystem::UDungeonSimSubsystem(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) {}
DEFINE_VTABLE_PTR_HELPER_CTOR_NS(, UDungeonSimSubsystem);
UDungeonSimSubsystem::~UDungeonSimSubsystem() {}
// ********** End Class UDungeonSimSubsystem *******************************************************

// ********** Begin Registration *******************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h__Script_DevilApproaches_Statics
struct UHT_STATICS
{
	static constexpr FClassRegisterCompiledInInfo ClassInfo[] = {
		{ Z_Construct_UClass_UDungeonSimSubsystem, TEXT("UDungeonSimSubsystem"), &Z_Registration_Info_UClass_UDungeonSimSubsystem, CONSTRUCT_RELOAD_VERSION_INFO(FClassReloadVersionInfo, sizeof(UDungeonSimSubsystem), 4272302800U) },
	};
}; // UHT_STATICS 
static FRegisterCompiledInInfo Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonSimSubsystem_h__Script_DevilApproaches_1428521adb097977b170e1c194604c6c457d6b1b{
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
