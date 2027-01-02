// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
#include "DungeonAudioSubsystem.h"
#include "Engine/GameInstance.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_UOBJECT");
void EmptyLinkFunctionForGeneratedCodeDungeonAudioSubsystem() {}

// ********** Begin Cross Module References ********************************************************
COREUOBJECT_API UScriptStruct* Z_Construct_UScriptStruct_FVector(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UGameInstanceSubsystem(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_UAudioComponent(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_USoundBase(ETypeConstructPhase);
ENGINE_API UClass* Z_Construct_UClass_USoundWave(ETypeConstructPhase);
// ********** End Cross Module References **********************************************************

// ********** Begin Same Module References *********************************************************
UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UDungeonAudioSubsystem(ETypeConstructPhase);
DEVILAPPROACHES_API UScriptStruct* Z_Construct_UScriptStruct_FDungeonMusicStateSpec(ETypeConstructPhase);
DEVILAPPROACHES_API UScriptStruct* Z_Construct_UScriptStruct_FDungeonVODuckingPolicy(ETypeConstructPhase);
DEVILAPPROACHES_API UEnum* Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus(ETypeConstructPhase);
DEVILAPPROACHES_API UEnum* Z_Construct_UEnum_DevilApproaches_EDungeonMusicState(ETypeConstructPhase);
DEVILAPPROACHES_API UFunction* Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonAudioBusVolumeChanged__DelegateSignature(ETypeConstructPhase);
DEVILAPPROACHES_API UFunction* Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonMusicStateChanged__DelegateSignature(ETypeConstructPhase);
DEVILAPPROACHES_API UClass* Z_Construct_UClass_UDungeonAudioSubsystem(ETypeConstructPhase);
// ********** End Same Module References ***********************************************************
#define UHT_STRUCT_BASE(INIT) UE::CodeGen::ConstInit::TCompiledInObjectPtr<const FStructBaseChain>(UE::Private::AsStructBaseChain(INIT))

// ********** Begin Enum EDungeonMusicState ********************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UEnum_DevilApproaches_EDungeonMusicState_Statics
template<> DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<EDungeonMusicState>()
{
	return Z_Construct_UEnum_DevilApproaches_EDungeonMusicState(ETypeConstructPhase::Outer);
}
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "BlueprintType", "true" },
		{ "Calm.DisplayName", "Calm" },
		{ "Calm.Name", "EDungeonMusicState::Calm" },
		{ "Combat.DisplayName", "Combat" },
		{ "Combat.Name", "EDungeonMusicState::Combat" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Dynamic soundtrack states matching data/manifests/audio_catalog.json.\n */" },
#endif
		{ "Defeat.DisplayName", "Defeat" },
		{ "Defeat.Name", "EDungeonMusicState::Defeat" },
		{ "Explore.DisplayName", "Explore" },
		{ "Explore.Name", "EDungeonMusicState::Explore" },
		{ "Intro.DisplayName", "Intro" },
		{ "Intro.Name", "EDungeonMusicState::Intro" },
		{ "MainMenu.DisplayName", "Main Menu" },
		{ "MainMenu.Name", "EDungeonMusicState::MainMenu" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
		{ "Tension.DisplayName", "Tension" },
		{ "Tension.Name", "EDungeonMusicState::Tension" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Dynamic soundtrack states matching data/manifests/audio_catalog.json." },
#endif
		{ "Victory.DisplayName", "Victory" },
		{ "Victory.Name", "EDungeonMusicState::Victory" },
	};
#endif // WITH_METADATA
	static constexpr UECodeGen_Private::FEnumeratorParam Enumerators[] = {
		{ "EDungeonMusicState::MainMenu", (int64)EDungeonMusicState::MainMenu },
		{ "EDungeonMusicState::Intro", (int64)EDungeonMusicState::Intro },
		{ "EDungeonMusicState::Calm", (int64)EDungeonMusicState::Calm },
		{ "EDungeonMusicState::Explore", (int64)EDungeonMusicState::Explore },
		{ "EDungeonMusicState::Tension", (int64)EDungeonMusicState::Tension },
		{ "EDungeonMusicState::Combat", (int64)EDungeonMusicState::Combat },
		{ "EDungeonMusicState::Victory", (int64)EDungeonMusicState::Victory },
		{ "EDungeonMusicState::Defeat", (int64)EDungeonMusicState::Defeat },
	};
	static const UECodeGen_Private::FEnumParams EnumParams;
}; // struct UHT_STATICS 
const UECodeGen_Private::FEnumParams UHT_STATICS::EnumParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	"EDungeonMusicState",
	"EDungeonMusicState",
	UHT_STATICS::Enumerators,
	RF_Public|RF_Transient|RF_MarkAsNative,
	UE_ARRAY_COUNT(UHT_STATICS::Enumerators),
	EEnumFlags::None,
	(uint8)UEnum::ECppForm::EnumClass,
	(uint8)UEnum::EUnderlyingType::uint8,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FEnumRegistrationInfo ZRIE_EDungeonMusicState;
UEnum* Z_Construct_UEnum_DevilApproaches_EDungeonMusicState(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!ZRIE_EDungeonMusicState.OuterSingleton)
		{
			ZRIE_EDungeonMusicState.OuterSingleton = GetStaticEnum(Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("EDungeonMusicState"));
		}
		return ZRIE_EDungeonMusicState.OuterSingleton;
	}
	if (!ZRIE_EDungeonMusicState.InnerSingleton)
	{
		UECodeGen_Private::ConstructUEnum(ZRIE_EDungeonMusicState.InnerSingleton, UHT_STATICS::EnumParams);
	}
	return ZRIE_EDungeonMusicState.InnerSingleton;
}
#undef UHT_STATICS
// ********** End Enum EDungeonMusicState **********************************************************

// ********** Begin Enum EDungeonAudioBus **********************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus_Statics
template<> DEVILAPPROACHES_NON_ATTRIBUTED_API UEnum* StaticEnum<EDungeonAudioBus>()
{
	return Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus(ETypeConstructPhase::Outer);
}
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Ambience.DisplayName", "Ambience" },
		{ "Ambience.Name", "EDungeonAudioBus::Ambience" },
		{ "BlueprintType", "true" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Independent mix buses exposed to game logic and options UI.\n */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
		{ "Music.DisplayName", "Music" },
		{ "Music.Name", "EDungeonAudioBus::Music" },
		{ "SFX.DisplayName", "SFX" },
		{ "SFX.Name", "EDungeonAudioBus::SFX" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Independent mix buses exposed to game logic and options UI." },
#endif
		{ "UI.DisplayName", "UI" },
		{ "UI.Name", "EDungeonAudioBus::UI" },
		{ "VO.DisplayName", "VO" },
		{ "VO.Name", "EDungeonAudioBus::VO" },
	};
#endif // WITH_METADATA
	static constexpr UECodeGen_Private::FEnumeratorParam Enumerators[] = {
		{ "EDungeonAudioBus::SFX", (int64)EDungeonAudioBus::SFX },
		{ "EDungeonAudioBus::Ambience", (int64)EDungeonAudioBus::Ambience },
		{ "EDungeonAudioBus::Music", (int64)EDungeonAudioBus::Music },
		{ "EDungeonAudioBus::VO", (int64)EDungeonAudioBus::VO },
		{ "EDungeonAudioBus::UI", (int64)EDungeonAudioBus::UI },
	};
	static const UECodeGen_Private::FEnumParams EnumParams;
}; // struct UHT_STATICS 
const UECodeGen_Private::FEnumParams UHT_STATICS::EnumParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	"EDungeonAudioBus",
	"EDungeonAudioBus",
	UHT_STATICS::Enumerators,
	RF_Public|RF_Transient|RF_MarkAsNative,
	UE_ARRAY_COUNT(UHT_STATICS::Enumerators),
	EEnumFlags::None,
	(uint8)UEnum::ECppForm::EnumClass,
	(uint8)UEnum::EUnderlyingType::uint8,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FEnumRegistrationInfo ZRIE_EDungeonAudioBus;
UEnum* Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!ZRIE_EDungeonAudioBus.OuterSingleton)
		{
			ZRIE_EDungeonAudioBus.OuterSingleton = GetStaticEnum(Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("EDungeonAudioBus"));
		}
		return ZRIE_EDungeonAudioBus.OuterSingleton;
	}
	if (!ZRIE_EDungeonAudioBus.InnerSingleton)
	{
		UECodeGen_Private::ConstructUEnum(ZRIE_EDungeonAudioBus.InnerSingleton, UHT_STATICS::EnumParams);
	}
	return ZRIE_EDungeonAudioBus.InnerSingleton;
}
#undef UHT_STATICS
// ********** End Enum EDungeonAudioBus ************************************************************

// ********** Begin ScriptStruct FDungeonVODuckingPolicy *******************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UScriptStruct_FDungeonVODuckingPolicy_Statics
struct UHT_STATICS
{
	static inline consteval int32 GetStructSize() { return DataSizeOf<FDungeonVODuckingPolicy>(); }
	static inline consteval int16 GetStructAlignment() { return alignof(FDungeonVODuckingPolicy); }
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "BlueprintType", "true" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Policy controlling how Music and Ambience duck while dialogue/VO lines are active.\n */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Policy controlling how Music and Ambience duck while dialogue/VO lines are active." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_bEnabled_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MusicDuckGainLinear_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ClampMax", "1.0" },
		{ "ClampMin", "0.0" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Linear gain multiplier applied to Music during active VO (~-9 dB default). */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Linear gain multiplier applied to Music during active VO (~-9 dB default)." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_AmbienceDuckGainLinear_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ClampMax", "1.0" },
		{ "ClampMin", "0.0" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Linear gain multiplier applied to Ambience during active VO (~-3.7 dB default). */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Linear gain multiplier applied to Ambience during active VO (~-3.7 dB default)." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FadeDownSeconds_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ClampMax", "5.0" },
		{ "ClampMin", "0.0" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Ramp-down duration in seconds when VO begins. */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Ramp-down duration in seconds when VO begins." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FadeUpSeconds_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ClampMax", "5.0" },
		{ "ClampMin", "0.0" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Ramp-up duration in seconds after the last active VO line ends. */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Ramp-up duration in seconds after the last active VO line ends." },
#endif
	};
#endif // WITH_METADATA

// ********** Begin ScriptStruct FDungeonVODuckingPolicy constinit property declarations ***********
	static void NewProp_bEnabled_SetBit(void* Obj)
	{
		((FDungeonVODuckingPolicy*)Obj)->bEnabled = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_bEnabled;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_MusicDuckGainLinear;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_AmbienceDuckGainLinear;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_FadeDownSeconds;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_FadeUpSeconds;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End ScriptStruct FDungeonVODuckingPolicy constinit property declarations *************
	static void* NewStructOps()
	{
		return (UScriptStruct::ICppStructOps*)new UScriptStruct::TCppStructOps<FDungeonVODuckingPolicy>();
	}
	static const UECodeGen_Private::FStructParams StructParams;
}; // struct UHT_STATICS

// ********** Begin ScriptStruct FDungeonVODuckingPolicy Property Definitions **********************
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_bEnabled = { "bEnabled", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(FDungeonVODuckingPolicy), &UHT_STATICS::NewProp_bEnabled_SetBit, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_bEnabled_MetaData), NewProp_bEnabled_MetaData) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_MusicDuckGainLinear = { "MusicDuckGainLinear", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(FDungeonVODuckingPolicy, MusicDuckGainLinear), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MusicDuckGainLinear_MetaData), NewProp_MusicDuckGainLinear_MetaData) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_AmbienceDuckGainLinear = { "AmbienceDuckGainLinear", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(FDungeonVODuckingPolicy, AmbienceDuckGainLinear), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_AmbienceDuckGainLinear_MetaData), NewProp_AmbienceDuckGainLinear_MetaData) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_FadeDownSeconds = { "FadeDownSeconds", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(FDungeonVODuckingPolicy, FadeDownSeconds), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FadeDownSeconds_MetaData), NewProp_FadeDownSeconds_MetaData) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_FadeUpSeconds = { "FadeUpSeconds", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(FDungeonVODuckingPolicy, FadeUpSeconds), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FadeUpSeconds_MetaData), NewProp_FadeUpSeconds_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_bEnabled,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MusicDuckGainLinear,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_AmbienceDuckGainLinear,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FadeDownSeconds,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FadeUpSeconds,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End ScriptStruct FDungeonVODuckingPolicy Property Definitions ************************
const UECodeGen_Private::FStructParams UHT_STATICS::StructParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	&NewStructOps,
	"DungeonVODuckingPolicy",
	UHT_STATICS::PropPointers,
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	DataSizeOf<FDungeonVODuckingPolicy>(),
	alignof(FDungeonVODuckingPolicy),
	RF_Public|RF_Transient|RF_MarkAsNative,
	EStructFlags(0x00000201),
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FStructRegistrationInfo Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy;
UScriptStruct* Z_Construct_UScriptStruct_FDungeonVODuckingPolicy(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy.OuterSingleton)
		{
			Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy.OuterSingleton = GetStaticStruct(Z_Construct_UScriptStruct_FDungeonVODuckingPolicy, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("DungeonVODuckingPolicy"));
		}
		return Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy.OuterSingleton;
	}
	if (!Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy.InnerSingleton)
	{
		UECodeGen_Private::ConstructUScriptStruct(Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy.InnerSingleton, UHT_STATICS::StructParams);
	}
	return CastChecked<UScriptStruct>(Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy.InnerSingleton);
}
#undef UHT_STATICS
// ********** End ScriptStruct FDungeonVODuckingPolicy *********************************************

// ********** Begin ScriptStruct FDungeonMusicStateSpec ********************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UScriptStruct_FDungeonMusicStateSpec_Statics
struct UHT_STATICS
{
	static inline consteval int32 GetStructSize() { return DataSizeOf<FDungeonMusicStateSpec>(); }
	static inline consteval int16 GetStructAlignment() { return alignof(FDungeonMusicStateSpec); }
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "BlueprintType", "true" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * Per-state crossfade metadata for the dynamic music state machine.\n */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Per-state crossfade metadata for the dynamic music state machine." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CueId_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_bLoop_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_DefaultCrossfadeSeconds_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ClampMax", "10.0" },
		{ "ClampMin", "0.0" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin ScriptStruct FDungeonMusicStateSpec constinit property declarations ************
	static const UECodeGen_Private::FNamePropertyParams NewProp_CueId;
	static void NewProp_bLoop_SetBit(void* Obj)
	{
		((FDungeonMusicStateSpec*)Obj)->bLoop = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_bLoop;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_DefaultCrossfadeSeconds;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End ScriptStruct FDungeonMusicStateSpec constinit property declarations **************
	static void* NewStructOps()
	{
		return (UScriptStruct::ICppStructOps*)new UScriptStruct::TCppStructOps<FDungeonMusicStateSpec>();
	}
	static const UECodeGen_Private::FStructParams StructParams;
}; // struct UHT_STATICS

// ********** Begin ScriptStruct FDungeonMusicStateSpec Property Definitions ***********************
const UECodeGen_Private::FNamePropertyParams UHT_STATICS::NewProp_CueId = { "CueId", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Name, nullptr, nullptr, 1, STRUCT_OFFSET(FDungeonMusicStateSpec, CueId), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CueId_MetaData), NewProp_CueId_MetaData) };
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_bLoop = { "bLoop", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(FDungeonMusicStateSpec), &UHT_STATICS::NewProp_bLoop_SetBit, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_bLoop_MetaData), NewProp_bLoop_MetaData) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_DefaultCrossfadeSeconds = { "DefaultCrossfadeSeconds", nullptr, (EPropertyFlags)0x0010000000000005, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(FDungeonMusicStateSpec, DefaultCrossfadeSeconds), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_DefaultCrossfadeSeconds_MetaData), NewProp_DefaultCrossfadeSeconds_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CueId,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_bLoop,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DefaultCrossfadeSeconds,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End ScriptStruct FDungeonMusicStateSpec Property Definitions *************************
const UECodeGen_Private::FStructParams UHT_STATICS::StructParams = {
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
	nullptr,
	&NewStructOps,
	"DungeonMusicStateSpec",
	UHT_STATICS::PropPointers,
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	DataSizeOf<FDungeonMusicStateSpec>(),
	alignof(FDungeonMusicStateSpec),
	RF_Public|RF_Transient|RF_MarkAsNative,
	EStructFlags(0x00000201),
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static FStructRegistrationInfo Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec;
UScriptStruct* Z_Construct_UScriptStruct_FDungeonMusicStateSpec(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Outer)
	{
		if (!Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec.OuterSingleton)
		{
			Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec.OuterSingleton = GetStaticStruct(Z_Construct_UScriptStruct_FDungeonMusicStateSpec, (UObject*)Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase::Outer), TEXT("DungeonMusicStateSpec"));
		}
		return Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec.OuterSingleton;
	}
	if (!Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec.InnerSingleton)
	{
		UECodeGen_Private::ConstructUScriptStruct(Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec.InnerSingleton, UHT_STATICS::StructParams);
	}
	return CastChecked<UScriptStruct>(Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec.InnerSingleton);
}
#undef UHT_STATICS
// ********** End ScriptStruct FDungeonMusicStateSpec **********************************************

// ********** Begin Delegate FOnDungeonMusicStateChanged *******************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonMusicStateChanged__DelegateSignature_Statics
struct UHT_STATICS
{
	struct _Script_DevilApproaches_eventOnDungeonMusicStateChanged_Parms
	{
		EDungeonMusicState OldState;
		EDungeonMusicState NewState;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Delegate FOnDungeonMusicStateChanged constinit property declarations ***********
	static const UECodeGen_Private::FBytePropertyParams NewProp_OldState_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_OldState;
	static const UECodeGen_Private::FBytePropertyParams NewProp_NewState_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_NewState;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Delegate FOnDungeonMusicStateChanged constinit property declarations *************
	static const UECodeGen_Private::FDelegateFunctionParams FuncParams;
};

// ********** Begin Delegate FOnDungeonMusicStateChanged Property Definitions **********************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_OldState_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_OldState = { "OldState", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(_Script_DevilApproaches_eventOnDungeonMusicStateChanged_Parms, OldState), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_NewState_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_NewState = { "NewState", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(_Script_DevilApproaches_eventOnDungeonMusicStateChanged_Parms, NewState), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_OldState_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_OldState,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewState_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewState,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Delegate FOnDungeonMusicStateChanged Property Definitions ************************
const UECodeGen_Private::FDelegateFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches, nullptr, "OnDungeonMusicStateChanged__DelegateSignature", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::_Script_DevilApproaches_eventOnDungeonMusicStateChanged_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x00130000, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::_Script_DevilApproaches_eventOnDungeonMusicStateChanged_Parms) < MAX_uint16);
UFunction* Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonMusicStateChanged__DelegateSignature(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUDelegateFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
// ********** End Delegate FOnDungeonMusicStateChanged *********************************************

// ********** Begin Delegate FOnDungeonAudioBusVolumeChanged ***************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonAudioBusVolumeChanged__DelegateSignature_Statics
struct UHT_STATICS
{
	struct _Script_DevilApproaches_eventOnDungeonAudioBusVolumeChanged_Parms
	{
		EDungeonAudioBus Bus;
		float NewVolume;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Delegate FOnDungeonAudioBusVolumeChanged constinit property declarations *******
	static const UECodeGen_Private::FBytePropertyParams NewProp_Bus_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_Bus;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_NewVolume;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Delegate FOnDungeonAudioBusVolumeChanged constinit property declarations *********
	static const UECodeGen_Private::FDelegateFunctionParams FuncParams;
};

// ********** Begin Delegate FOnDungeonAudioBusVolumeChanged Property Definitions ******************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_Bus_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_Bus = { "Bus", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(_Script_DevilApproaches_eventOnDungeonAudioBusVolumeChanged_Parms, Bus), Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, METADATA_PARAMS(0, nullptr) }; // 14a530f109af3a35c05bd895593c7b7c58a9df58
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_NewVolume = { "NewVolume", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(_Script_DevilApproaches_eventOnDungeonAudioBusVolumeChanged_Parms, NewVolume), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewVolume,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Delegate FOnDungeonAudioBusVolumeChanged Property Definitions ********************
const UECodeGen_Private::FDelegateFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches, nullptr, "OnDungeonAudioBusVolumeChanged__DelegateSignature", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::_Script_DevilApproaches_eventOnDungeonAudioBusVolumeChanged_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x00130000, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::_Script_DevilApproaches_eventOnDungeonAudioBusVolumeChanged_Parms) < MAX_uint16);
UFunction* Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonAudioBusVolumeChanged__DelegateSignature(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUDelegateFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
// ********** End Delegate FOnDungeonAudioBusVolumeChanged *****************************************

// ********** Begin Class UDungeonAudioSubsystem Function BeginVOPlayback **************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_BeginVOPlayback_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventBeginVOPlayback_Parms
	{
		FName LineId;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function BeginVOPlayback constinit property declarations ***********************
	static const UECodeGen_Private::FNamePropertyParams NewProp_LineId;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function BeginVOPlayback constinit property declarations *************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function BeginVOPlayback Property Definitions **********************************
const UECodeGen_Private::FNamePropertyParams UHT_STATICS::NewProp_LineId = { "LineId", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Name, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventBeginVOPlayback_Parms, LineId), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_LineId,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function BeginVOPlayback Property Definitions ************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "BeginVOPlayback", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventBeginVOPlayback_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventBeginVOPlayback_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_BeginVOPlayback(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execBeginVOPlayback)
{
	P_GET_PROPERTY(FNameProperty,Z_Param_LineId);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->BeginVOPlayback(Z_Param_LineId);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function BeginVOPlayback ****************************

// ********** Begin Class UDungeonAudioSubsystem Function ClearAllActiveVO *************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_ClearAllActiveVO_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function ClearAllActiveVO constinit property declarations **********************
// ********** End Function ClearAllActiveVO constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "ClearAllActiveVO", nullptr, 0, 0, RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_ClearAllActiveVO(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execClearAllActiveVO)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->ClearAllActiveVO();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function ClearAllActiveVO ***************************

// ********** Begin Class UDungeonAudioSubsystem Function EndVOPlayback ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_EndVOPlayback_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventEndVOPlayback_Parms
	{
		FName LineId;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function EndVOPlayback constinit property declarations *************************
	static const UECodeGen_Private::FNamePropertyParams NewProp_LineId;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function EndVOPlayback constinit property declarations ***************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function EndVOPlayback Property Definitions ************************************
const UECodeGen_Private::FNamePropertyParams UHT_STATICS::NewProp_LineId = { "LineId", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Name, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventEndVOPlayback_Parms, LineId), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_LineId,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function EndVOPlayback Property Definitions **************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "EndVOPlayback", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventEndVOPlayback_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventEndVOPlayback_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_EndVOPlayback(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execEndVOPlayback)
{
	P_GET_PROPERTY(FNameProperty,Z_Param_LineId);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->EndVOPlayback(Z_Param_LineId);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function EndVOPlayback ******************************

// ********** Begin Class UDungeonAudioSubsystem Function GetBusVolume *****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetBusVolume_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetBusVolume_Parms
	{
		EDungeonAudioBus Bus;
		float ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetBusVolume constinit property declarations **************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_Bus_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_Bus;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetBusVolume constinit property declarations ****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetBusVolume Property Definitions *************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_Bus_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_Bus = { "Bus", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetBusVolume_Parms, Bus), Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, METADATA_PARAMS(0, nullptr) }; // 14a530f109af3a35c05bd895593c7b7c58a9df58
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetBusVolume_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetBusVolume Property Definitions ***************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetBusVolume", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetBusVolume_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetBusVolume_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetBusVolume(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetBusVolume)
{
	P_GET_ENUM(EDungeonAudioBus,Z_Param_Bus);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(float*)Z_Param__Result=P_THIS->GetBusVolume(EDungeonAudioBus(Z_Param_Bus));
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetBusVolume *******************************

// ********** Begin Class UDungeonAudioSubsystem Function GetCrossfadeAlpha ************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetCrossfadeAlpha_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetCrossfadeAlpha_Parms
	{
		float ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Linear crossfade blend [0..1] where 0 = PreviousMusicState, 1 = CurrentMusicState. */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Linear crossfade blend [0..1] where 0 = PreviousMusicState, 1 = CurrentMusicState." },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function GetCrossfadeAlpha constinit property declarations *********************
	static const UECodeGen_Private::FFloatPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetCrossfadeAlpha constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetCrossfadeAlpha Property Definitions ********************************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetCrossfadeAlpha_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetCrossfadeAlpha Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetCrossfadeAlpha", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetCrossfadeAlpha_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetCrossfadeAlpha_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetCrossfadeAlpha(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetCrossfadeAlpha)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(float*)Z_Param__Result=P_THIS->GetCrossfadeAlpha();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetCrossfadeAlpha **************************

// ********** Begin Class UDungeonAudioSubsystem Function GetCurrentAmbienceDuckMultiplier *********
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentAmbienceDuckMultiplier_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetCurrentAmbienceDuckMultiplier_Parms
	{
		float ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetCurrentAmbienceDuckMultiplier constinit property declarations ******
	static const UECodeGen_Private::FFloatPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetCurrentAmbienceDuckMultiplier constinit property declarations ********
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetCurrentAmbienceDuckMultiplier Property Definitions *****************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetCurrentAmbienceDuckMultiplier_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetCurrentAmbienceDuckMultiplier Property Definitions *******************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetCurrentAmbienceDuckMultiplier", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetCurrentAmbienceDuckMultiplier_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetCurrentAmbienceDuckMultiplier_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentAmbienceDuckMultiplier(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetCurrentAmbienceDuckMultiplier)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(float*)Z_Param__Result=P_THIS->GetCurrentAmbienceDuckMultiplier();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetCurrentAmbienceDuckMultiplier ***********

// ********** Begin Class UDungeonAudioSubsystem Function GetCurrentMusicDuckMultiplier ************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentMusicDuckMultiplier_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetCurrentMusicDuckMultiplier_Parms
	{
		float ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetCurrentMusicDuckMultiplier constinit property declarations *********
	static const UECodeGen_Private::FFloatPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetCurrentMusicDuckMultiplier constinit property declarations ***********
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetCurrentMusicDuckMultiplier Property Definitions ********************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetCurrentMusicDuckMultiplier_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetCurrentMusicDuckMultiplier Property Definitions **********************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetCurrentMusicDuckMultiplier", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetCurrentMusicDuckMultiplier_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetCurrentMusicDuckMultiplier_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentMusicDuckMultiplier(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetCurrentMusicDuckMultiplier)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(float*)Z_Param__Result=P_THIS->GetCurrentMusicDuckMultiplier();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetCurrentMusicDuckMultiplier **************

// ********** Begin Class UDungeonAudioSubsystem Function GetCurrentMusicState *********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentMusicState_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetCurrentMusicState_Parms
	{
		EDungeonMusicState ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetCurrentMusicState constinit property declarations ******************
	static const UECodeGen_Private::FBytePropertyParams NewProp_ReturnValue_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetCurrentMusicState constinit property declarations ********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetCurrentMusicState Property Definitions *****************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_ReturnValue_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetCurrentMusicState_Parms, ReturnValue), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetCurrentMusicState Property Definitions *******************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetCurrentMusicState", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetCurrentMusicState_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetCurrentMusicState_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentMusicState(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetCurrentMusicState)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(EDungeonMusicState*)Z_Param__Result=P_THIS->GetCurrentMusicState();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetCurrentMusicState ***********************

// ********** Begin Class UDungeonAudioSubsystem Function GetEffectiveBusVolume ********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetEffectiveBusVolume_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetEffectiveBusVolume_Parms
	{
		EDungeonAudioBus Bus;
		float ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "/** Effective linear gain including master volume, mute state, and VO ducking. */" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "Effective linear gain including master volume, mute state, and VO ducking." },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function GetEffectiveBusVolume constinit property declarations *****************
	static const UECodeGen_Private::FBytePropertyParams NewProp_Bus_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_Bus;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetEffectiveBusVolume constinit property declarations *******************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetEffectiveBusVolume Property Definitions ****************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_Bus_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_Bus = { "Bus", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetEffectiveBusVolume_Parms, Bus), Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, METADATA_PARAMS(0, nullptr) }; // 14a530f109af3a35c05bd895593c7b7c58a9df58
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetEffectiveBusVolume_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetEffectiveBusVolume Property Definitions ******************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetEffectiveBusVolume", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetEffectiveBusVolume_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetEffectiveBusVolume_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetEffectiveBusVolume(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetEffectiveBusVolume)
{
	P_GET_ENUM(EDungeonAudioBus,Z_Param_Bus);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(float*)Z_Param__Result=P_THIS->GetEffectiveBusVolume(EDungeonAudioBus(Z_Param_Bus));
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetEffectiveBusVolume **********************

// ********** Begin Class UDungeonAudioSubsystem Function GetMasterVolume **************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetMasterVolume_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetMasterVolume_Parms
	{
		float ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetMasterVolume constinit property declarations ***********************
	static const UECodeGen_Private::FFloatPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetMasterVolume constinit property declarations *************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetMasterVolume Property Definitions **********************************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetMasterVolume_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetMasterVolume Property Definitions ************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetMasterVolume", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetMasterVolume_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetMasterVolume_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetMasterVolume(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetMasterVolume)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(float*)Z_Param__Result=P_THIS->GetMasterVolume();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetMasterVolume ****************************

// ********** Begin Class UDungeonAudioSubsystem Function GetMusicStateSpec ************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetMusicStateSpec_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetMusicStateSpec_Parms
	{
		EDungeonMusicState State;
		FDungeonMusicStateSpec ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetMusicStateSpec constinit property declarations *********************
	static const UECodeGen_Private::FBytePropertyParams NewProp_State_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_State;
	static const UECodeGen_Private::FStructPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetMusicStateSpec constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetMusicStateSpec Property Definitions ********************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_State_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_State = { "State", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetMusicStateSpec_Parms, State), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetMusicStateSpec_Parms, ReturnValue), Z_Construct_UScriptStruct_FDungeonMusicStateSpec, METADATA_PARAMS(0, nullptr) }; // 776c3ccc603915f962fa6d8f8a503f23431f6406
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_State_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_State,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetMusicStateSpec Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetMusicStateSpec", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetMusicStateSpec_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetMusicStateSpec_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetMusicStateSpec(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetMusicStateSpec)
{
	P_GET_ENUM(EDungeonMusicState,Z_Param_State);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(FDungeonMusicStateSpec*)Z_Param__Result=P_THIS->GetMusicStateSpec(EDungeonMusicState(Z_Param_State));
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetMusicStateSpec **************************

// ********** Begin Class UDungeonAudioSubsystem Function GetPreviousMusicState ********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetPreviousMusicState_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetPreviousMusicState_Parms
	{
		EDungeonMusicState ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetPreviousMusicState constinit property declarations *****************
	static const UECodeGen_Private::FBytePropertyParams NewProp_ReturnValue_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetPreviousMusicState constinit property declarations *******************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetPreviousMusicState Property Definitions ****************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_ReturnValue_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetPreviousMusicState_Parms, ReturnValue), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetPreviousMusicState Property Definitions ******************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetPreviousMusicState", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetPreviousMusicState_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetPreviousMusicState_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetPreviousMusicState(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetPreviousMusicState)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(EDungeonMusicState*)Z_Param__Result=P_THIS->GetPreviousMusicState();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetPreviousMusicState **********************

// ********** Begin Class UDungeonAudioSubsystem Function GetRecentPlayedSfx ***********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetRecentPlayedSfx_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetRecentPlayedSfx_Parms
	{
		TArray<FString> ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetRecentPlayedSfx constinit property declarations ********************
	static const UECodeGen_Private::FStrPropertyParams NewProp_ReturnValue_Inner;
	static const UECodeGen_Private::FArrayPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetRecentPlayedSfx constinit property declarations **********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetRecentPlayedSfx Property Definitions *******************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_ReturnValue_Inner = { "ReturnValue", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FArrayPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Array, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetRecentPlayedSfx_Parms, ReturnValue), EArrayPropertyFlags::None, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue_Inner,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetRecentPlayedSfx Property Definitions *********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetRecentPlayedSfx", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetRecentPlayedSfx_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetRecentPlayedSfx_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetRecentPlayedSfx(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetRecentPlayedSfx)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(TArray<FString>*)Z_Param__Result=P_THIS->GetRecentPlayedSfx();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetRecentPlayedSfx *************************

// ********** Begin Class UDungeonAudioSubsystem Function GetTotalSfxPlayedCount *******************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetTotalSfxPlayedCount_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetTotalSfxPlayedCount_Parms
	{
		int32 ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetTotalSfxPlayedCount constinit property declarations ****************
	static const UECodeGen_Private::FIntPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetTotalSfxPlayedCount constinit property declarations ******************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetTotalSfxPlayedCount Property Definitions ***************************
const UECodeGen_Private::FIntPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Int, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetTotalSfxPlayedCount_Parms, ReturnValue), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetTotalSfxPlayedCount Property Definitions *****************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetTotalSfxPlayedCount", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetTotalSfxPlayedCount_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetTotalSfxPlayedCount_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetTotalSfxPlayedCount(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetTotalSfxPlayedCount)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(int32*)Z_Param__Result=P_THIS->GetTotalSfxPlayedCount();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetTotalSfxPlayedCount *********************

// ********** Begin Class UDungeonAudioSubsystem Function GetVODuckingPolicy ***********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_GetVODuckingPolicy_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventGetVODuckingPolicy_Parms
	{
		FDungeonVODuckingPolicy ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function GetVODuckingPolicy constinit property declarations ********************
	static const UECodeGen_Private::FStructPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function GetVODuckingPolicy constinit property declarations **********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function GetVODuckingPolicy Property Definitions *******************************
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventGetVODuckingPolicy_Parms, ReturnValue), Z_Construct_UScriptStruct_FDungeonVODuckingPolicy, METADATA_PARAMS(0, nullptr) }; // e98d9ab4059c5a152ba218852d870aa37f13bf08
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function GetVODuckingPolicy Property Definitions *********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "GetVODuckingPolicy", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventGetVODuckingPolicy_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventGetVODuckingPolicy_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_GetVODuckingPolicy(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execGetVODuckingPolicy)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(FDungeonVODuckingPolicy*)Z_Param__Result=P_THIS->GetVODuckingPolicy();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function GetVODuckingPolicy *************************

// ********** Begin Class UDungeonAudioSubsystem Function IsBusMuted *******************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_IsBusMuted_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventIsBusMuted_Parms
	{
		EDungeonAudioBus Bus;
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function IsBusMuted constinit property declarations ****************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_Bus_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_Bus;
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((DungeonAudioSubsystem_eventIsBusMuted_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function IsBusMuted constinit property declarations ******************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function IsBusMuted Property Definitions ***************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_Bus_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_Bus = { "Bus", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventIsBusMuted_Parms, Bus), Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, METADATA_PARAMS(0, nullptr) }; // 14a530f109af3a35c05bd895593c7b7c58a9df58
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(DungeonAudioSubsystem_eventIsBusMuted_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function IsBusMuted Property Definitions *****************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "IsBusMuted", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventIsBusMuted_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventIsBusMuted_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_IsBusMuted(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execIsBusMuted)
{
	P_GET_ENUM(EDungeonAudioBus,Z_Param_Bus);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->IsBusMuted(EDungeonAudioBus(Z_Param_Bus));
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function IsBusMuted *********************************

// ********** Begin Class UDungeonAudioSubsystem Function IsCrossfading ****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_IsCrossfading_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventIsCrossfading_Parms
	{
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function IsCrossfading constinit property declarations *************************
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((DungeonAudioSubsystem_eventIsCrossfading_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function IsCrossfading constinit property declarations ***************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function IsCrossfading Property Definitions ************************************
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(DungeonAudioSubsystem_eventIsCrossfading_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function IsCrossfading Property Definitions **************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "IsCrossfading", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventIsCrossfading_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventIsCrossfading_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_IsCrossfading(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execIsCrossfading)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->IsCrossfading();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function IsCrossfading ******************************

// ********** Begin Class UDungeonAudioSubsystem Function IsVODuckingActive ************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_IsVODuckingActive_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventIsVODuckingActive_Parms
	{
		bool ReturnValue;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function IsVODuckingActive constinit property declarations *********************
	static void NewProp_ReturnValue_SetBit(void* Obj)
	{
		((DungeonAudioSubsystem_eventIsVODuckingActive_Parms*)Obj)->ReturnValue = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_ReturnValue;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function IsVODuckingActive constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function IsVODuckingActive Property Definitions ********************************
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_ReturnValue = { "ReturnValue", nullptr, (EPropertyFlags)0x0010000000000580, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(DungeonAudioSubsystem_eventIsVODuckingActive_Parms), &UHT_STATICS::NewProp_ReturnValue_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ReturnValue,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function IsVODuckingActive Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "IsVODuckingActive", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventIsVODuckingActive_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x54020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventIsVODuckingActive_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_IsVODuckingActive(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execIsVODuckingActive)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)Z_Param__Result=P_THIS->IsVODuckingActive();
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function IsVODuckingActive **************************

// ********** Begin Class UDungeonAudioSubsystem Function PlayCharacterClickSfx ********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_PlayCharacterClickSfx_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventPlayCharacterClickSfx_Parms
	{
		FString CharacterFolder;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CharacterFolder_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function PlayCharacterClickSfx constinit property declarations *****************
	static const UECodeGen_Private::FStrPropertyParams NewProp_CharacterFolder;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function PlayCharacterClickSfx constinit property declarations *******************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function PlayCharacterClickSfx Property Definitions ****************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_CharacterFolder = { "CharacterFolder", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlayCharacterClickSfx_Parms, CharacterFolder), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CharacterFolder_MetaData), NewProp_CharacterFolder_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CharacterFolder,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function PlayCharacterClickSfx Property Definitions ******************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "PlayCharacterClickSfx", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventPlayCharacterClickSfx_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventPlayCharacterClickSfx_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_PlayCharacterClickSfx(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execPlayCharacterClickSfx)
{
	P_GET_PROPERTY(FStrProperty,Z_Param_CharacterFolder);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->PlayCharacterClickSfx(Z_Param_CharacterFolder);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function PlayCharacterClickSfx **********************

// ********** Begin Class UDungeonAudioSubsystem Function PlaySfxAtLocation ************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxAtLocation_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventPlaySfxAtLocation_Parms
	{
		FString CueId;
		FVector WorldLocation;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CueId_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function PlaySfxAtLocation constinit property declarations *********************
	static const UECodeGen_Private::FStrPropertyParams NewProp_CueId;
	static const UECodeGen_Private::FStructPropertyParams NewProp_WorldLocation;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function PlaySfxAtLocation constinit property declarations ***********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function PlaySfxAtLocation Property Definitions ********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_CueId = { "CueId", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxAtLocation_Parms, CueId), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CueId_MetaData), NewProp_CueId_MetaData) };
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_WorldLocation = { "WorldLocation", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxAtLocation_Parms, WorldLocation), Z_Construct_UScriptStruct_FVector, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CueId,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_WorldLocation,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function PlaySfxAtLocation Property Definitions **********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "PlaySfxAtLocation", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventPlaySfxAtLocation_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04820401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventPlaySfxAtLocation_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxAtLocation(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execPlaySfxAtLocation)
{
	P_GET_PROPERTY(FStrProperty,Z_Param_CueId);
	P_GET_STRUCT(FVector,Z_Param_WorldLocation);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->PlaySfxAtLocation(Z_Param_CueId,Z_Param_WorldLocation);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function PlaySfxAtLocation **************************

// ********** Begin Class UDungeonAudioSubsystem Function PlaySfxCue *******************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxCue_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventPlaySfxCue_Parms
	{
		FString CueId;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "// --- SFX Playback ---\n" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "--- SFX Playback ---" },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_CueId_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function PlaySfxCue constinit property declarations ****************************
	static const UECodeGen_Private::FStrPropertyParams NewProp_CueId;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function PlaySfxCue constinit property declarations ******************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function PlaySfxCue Property Definitions ***************************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_CueId = { "CueId", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxCue_Parms, CueId), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_CueId_MetaData), NewProp_CueId_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CueId,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function PlaySfxCue Property Definitions *****************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "PlaySfxCue", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventPlaySfxCue_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventPlaySfxCue_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxCue(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execPlaySfxCue)
{
	P_GET_PROPERTY(FStrProperty,Z_Param_CueId);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->PlaySfxCue(Z_Param_CueId);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function PlaySfxCue *********************************

// ********** Begin Class UDungeonAudioSubsystem Function PlaySfxCueVaried *************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxCueVaried_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms
	{
		FString BaseCuePrefix;
		int32 VariantCount;
		float PitchMin;
		float PitchMax;
		float VolumeScale;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "CPP_Default_PitchMax", "1.060000" },
		{ "CPP_Default_PitchMin", "0.940000" },
		{ "CPP_Default_VolumeScale", "1.000000" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_BaseCuePrefix_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function PlaySfxCueVaried constinit property declarations **********************
	static const UECodeGen_Private::FStrPropertyParams NewProp_BaseCuePrefix;
	static const UECodeGen_Private::FIntPropertyParams NewProp_VariantCount;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_PitchMin;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_PitchMax;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_VolumeScale;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function PlaySfxCueVaried constinit property declarations ************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function PlaySfxCueVaried Property Definitions *********************************
const UECodeGen_Private::FStrPropertyParams UHT_STATICS::NewProp_BaseCuePrefix = { "BaseCuePrefix", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Str, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms, BaseCuePrefix), METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_BaseCuePrefix_MetaData), NewProp_BaseCuePrefix_MetaData) };
const UECodeGen_Private::FIntPropertyParams UHT_STATICS::NewProp_VariantCount = { "VariantCount", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Int, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms, VariantCount), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_PitchMin = { "PitchMin", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms, PitchMin), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_PitchMax = { "PitchMax", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms, PitchMax), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_VolumeScale = { "VolumeScale", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms, VolumeScale), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_BaseCuePrefix,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_VariantCount,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_PitchMin,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_PitchMax,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_VolumeScale,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function PlaySfxCueVaried Property Definitions ***********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "PlaySfxCueVaried", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventPlaySfxCueVaried_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxCueVaried(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execPlaySfxCueVaried)
{
	P_GET_PROPERTY(FStrProperty,Z_Param_BaseCuePrefix);
	P_GET_PROPERTY(FIntProperty,Z_Param_VariantCount);
	P_GET_PROPERTY(FFloatProperty,Z_Param_PitchMin);
	P_GET_PROPERTY(FFloatProperty,Z_Param_PitchMax);
	P_GET_PROPERTY(FFloatProperty,Z_Param_VolumeScale);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->PlaySfxCueVaried(Z_Param_BaseCuePrefix,Z_Param_VariantCount,Z_Param_PitchMin,Z_Param_PitchMax,Z_Param_VolumeScale);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function PlaySfxCueVaried ***************************

// ********** Begin Class UDungeonAudioSubsystem Function RegisterMusicSound ***********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_RegisterMusicSound_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventRegisterMusicSound_Parms
	{
		EDungeonMusicState State;
		USoundBase* Sound;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function RegisterMusicSound constinit property declarations ********************
	static const UECodeGen_Private::FBytePropertyParams NewProp_State_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_State;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_Sound;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function RegisterMusicSound constinit property declarations **********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function RegisterMusicSound Property Definitions *******************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_State_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_State = { "State", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventRegisterMusicSound_Parms, State), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_Sound = { "Sound", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Object, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventRegisterMusicSound_Parms, Sound), Z_Construct_UClass_USoundBase, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_State_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_State,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Sound,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function RegisterMusicSound Property Definitions *********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "RegisterMusicSound", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventRegisterMusicSound_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventRegisterMusicSound_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_RegisterMusicSound(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execRegisterMusicSound)
{
	P_GET_ENUM(EDungeonMusicState,Z_Param_State);
	P_GET_OBJECT(USoundBase,Z_Param_Sound);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->RegisterMusicSound(EDungeonMusicState(Z_Param_State),Z_Param_Sound);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function RegisterMusicSound *************************

// ********** Begin Class UDungeonAudioSubsystem Function SetBusMuted ******************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_SetBusMuted_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventSetBusMuted_Parms
	{
		EDungeonAudioBus Bus;
		bool bMuted;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetBusMuted constinit property declarations ***************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_Bus_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_Bus;
	static void NewProp_bMuted_SetBit(void* Obj)
	{
		((DungeonAudioSubsystem_eventSetBusMuted_Parms*)Obj)->bMuted = 1;
	}
	static const UECodeGen_Private::FBoolPropertyParams NewProp_bMuted;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetBusMuted constinit property declarations *****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetBusMuted Property Definitions **************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_Bus_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_Bus = { "Bus", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventSetBusMuted_Parms, Bus), Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, METADATA_PARAMS(0, nullptr) }; // 14a530f109af3a35c05bd895593c7b7c58a9df58
const UECodeGen_Private::FBoolPropertyParams UHT_STATICS::NewProp_bMuted = { "bMuted", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Bool | UECodeGen_Private::EPropertyGenFlags::NativeBool, nullptr, nullptr, 1, sizeof(bool), sizeof(DungeonAudioSubsystem_eventSetBusMuted_Parms), &UHT_STATICS::NewProp_bMuted_SetBit, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_bMuted,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetBusMuted Property Definitions ****************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "SetBusMuted", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventSetBusMuted_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventSetBusMuted_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_SetBusMuted(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execSetBusMuted)
{
	P_GET_ENUM(EDungeonAudioBus,Z_Param_Bus);
	P_GET_UBOOL(Z_Param_bMuted);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetBusMuted(EDungeonAudioBus(Z_Param_Bus),Z_Param_bMuted);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function SetBusMuted ********************************

// ********** Begin Class UDungeonAudioSubsystem Function SetBusVolume *****************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_SetBusVolume_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventSetBusVolume_Parms
	{
		EDungeonAudioBus Bus;
		float Volume;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetBusVolume constinit property declarations **************************
	static const UECodeGen_Private::FBytePropertyParams NewProp_Bus_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_Bus;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_Volume;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetBusVolume constinit property declarations ****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetBusVolume Property Definitions *************************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_Bus_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_Bus = { "Bus", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventSetBusVolume_Parms, Bus), Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, METADATA_PARAMS(0, nullptr) }; // 14a530f109af3a35c05bd895593c7b7c58a9df58
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_Volume = { "Volume", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventSetBusVolume_Parms, Volume), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Bus,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Volume,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetBusVolume Property Definitions ***************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "SetBusVolume", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventSetBusVolume_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventSetBusVolume_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_SetBusVolume(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execSetBusVolume)
{
	P_GET_ENUM(EDungeonAudioBus,Z_Param_Bus);
	P_GET_PROPERTY(FFloatProperty,Z_Param_Volume);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetBusVolume(EDungeonAudioBus(Z_Param_Bus),Z_Param_Volume);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function SetBusVolume *******************************

// ********** Begin Class UDungeonAudioSubsystem Function SetMasterVolume **************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_SetMasterVolume_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventSetMasterVolume_Parms
	{
		float Volume;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "// --- Volume / Mute Controls ---\n" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "--- Volume / Mute Controls ---" },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function SetMasterVolume constinit property declarations ***********************
	static const UECodeGen_Private::FFloatPropertyParams NewProp_Volume;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetMasterVolume constinit property declarations *************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetMasterVolume Property Definitions **********************************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_Volume = { "Volume", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventSetMasterVolume_Parms, Volume), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_Volume,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetMasterVolume Property Definitions ************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "SetMasterVolume", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventSetMasterVolume_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventSetMasterVolume_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_SetMasterVolume(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execSetMasterVolume)
{
	P_GET_PROPERTY(FFloatProperty,Z_Param_Volume);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetMasterVolume(Z_Param_Volume);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function SetMasterVolume ****************************

// ********** Begin Class UDungeonAudioSubsystem Function SetVODuckingPolicy ***********************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_SetVODuckingPolicy_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventSetVODuckingPolicy_Parms
	{
		FDungeonVODuckingPolicy NewPolicy;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "// --- VO Ducking ---\n" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "--- VO Ducking ---" },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_NewPolicy_MetaData[] = {
		{ "NativeConst", "" },
	};
#endif // WITH_METADATA

// ********** Begin Function SetVODuckingPolicy constinit property declarations ********************
	static const UECodeGen_Private::FStructPropertyParams NewProp_NewPolicy;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function SetVODuckingPolicy constinit property declarations **********************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function SetVODuckingPolicy Property Definitions *******************************
const UECodeGen_Private::FStructPropertyParams UHT_STATICS::NewProp_NewPolicy = { "NewPolicy", nullptr, (EPropertyFlags)0x0010000008000182, UECodeGen_Private::EPropertyGenFlags::Struct, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventSetVODuckingPolicy_Parms, NewPolicy), Z_Construct_UScriptStruct_FDungeonVODuckingPolicy, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_NewPolicy_MetaData), NewProp_NewPolicy_MetaData) }; // e98d9ab4059c5a152ba218852d870aa37f13bf08
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewPolicy,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function SetVODuckingPolicy Property Definitions *********************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "SetVODuckingPolicy", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventSetVODuckingPolicy_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04420401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventSetVODuckingPolicy_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_SetVODuckingPolicy(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execSetVODuckingPolicy)
{
	P_GET_STRUCT_REF(FDungeonVODuckingPolicy,Z_Param_Out_NewPolicy);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->SetVODuckingPolicy(Z_Param_Out_NewPolicy);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function SetVODuckingPolicy *************************

// ********** Begin Class UDungeonAudioSubsystem Function TransitionToMusicState *******************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_TransitionToMusicState_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventTransitionToMusicState_Parms
	{
		EDungeonMusicState NewState;
		float CrossfadeSecondsOverride;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "// --- Music state machine ---\n" },
#endif
		{ "CPP_Default_CrossfadeSecondsOverride", "-1.000000" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "--- Music state machine ---" },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function TransitionToMusicState constinit property declarations ****************
	static const UECodeGen_Private::FBytePropertyParams NewProp_NewState_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_NewState;
	static const UECodeGen_Private::FFloatPropertyParams NewProp_CrossfadeSecondsOverride;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function TransitionToMusicState constinit property declarations ******************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function TransitionToMusicState Property Definitions ***************************
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_NewState_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_NewState = { "NewState", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventTransitionToMusicState_Parms, NewState), Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_CrossfadeSecondsOverride = { "CrossfadeSecondsOverride", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventTransitionToMusicState_Parms, CrossfadeSecondsOverride), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewState_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_NewState,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_CrossfadeSecondsOverride,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function TransitionToMusicState Property Definitions *****************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "TransitionToMusicState", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventTransitionToMusicState_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventTransitionToMusicState_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_TransitionToMusicState(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execTransitionToMusicState)
{
	P_GET_ENUM(EDungeonMusicState,Z_Param_NewState);
	P_GET_PROPERTY(FFloatProperty,Z_Param_CrossfadeSecondsOverride);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->TransitionToMusicState(EDungeonMusicState(Z_Param_NewState),Z_Param_CrossfadeSecondsOverride);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function TransitionToMusicState *********************

// ********** Begin Class UDungeonAudioSubsystem Function UpdateAudio ******************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UFunction_UDungeonAudioSubsystem_UpdateAudio_Statics
struct UHT_STATICS
{
	struct DungeonAudioSubsystem_eventUpdateAudio_Parms
	{
		float DeltaSeconds;
	};
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "// --- Tick / Update ---\n" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "--- Tick / Update ---" },
#endif
	};
#endif // WITH_METADATA

// ********** Begin Function UpdateAudio constinit property declarations ***************************
	static const UECodeGen_Private::FFloatPropertyParams NewProp_DeltaSeconds;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Function UpdateAudio constinit property declarations *****************************
	static const UECodeGen_Private::FFunctionParams FuncParams;
};

// ********** Begin Function UpdateAudio Property Definitions **************************************
const UECodeGen_Private::FFloatPropertyParams UHT_STATICS::NewProp_DeltaSeconds = { "DeltaSeconds", nullptr, (EPropertyFlags)0x0010000000000080, UECodeGen_Private::EPropertyGenFlags::Float, nullptr, nullptr, 1, STRUCT_OFFSET(DungeonAudioSubsystem_eventUpdateAudio_Parms, DeltaSeconds), METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_DeltaSeconds,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Function UpdateAudio Property Definitions ****************************************
const UECodeGen_Private::FFunctionParams UHT_STATICS::FuncParams = { { (FTypeConstructFunc*)Z_Construct_UClass_UDungeonAudioSubsystem, nullptr, "UpdateAudio", UHT_STATICS::PropPointers, UE_ARRAY_COUNT(UHT_STATICS::PropPointers), DataSizeOf<UHT_STATICS::DungeonAudioSubsystem_eventUpdateAudio_Parms>(), RF_Public|RF_Transient|RF_MarkAsNative, (EFunctionFlags)0x04020401, 0, 0, METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)},  };
static_assert(sizeof(UHT_STATICS::DungeonAudioSubsystem_eventUpdateAudio_Parms) < MAX_uint16);
UFunction* Z_Construct_UFunction_UDungeonAudioSubsystem_UpdateAudio(ETypeConstructPhase Phase)
{
	static UFunction* ReturnFunction = nullptr;
	if (!ReturnFunction)
	{
		UECodeGen_Private::ConstructUFunction(&ReturnFunction, UHT_STATICS::FuncParams);
	}
	return ReturnFunction;
}
#undef UHT_STATICS
DEFINE_FUNCTION(UDungeonAudioSubsystem::execUpdateAudio)
{
	P_GET_PROPERTY(FFloatProperty,Z_Param_DeltaSeconds);
	P_FINISH;
	P_NATIVE_BEGIN;
	P_THIS->UpdateAudio(Z_Param_DeltaSeconds);
	P_NATIVE_END;
}
// ********** End Class UDungeonAudioSubsystem Function UpdateAudio ********************************

// ********** Begin Class UDungeonAudioSubsystem ***************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_Construct_UClass_UDungeonAudioSubsystem_Statics
struct UHT_STATICS
{
#if WITH_METADATA
	static constexpr UECodeGen_Private::FMetaDataPairParam Type_MetaData[] = {
#if !UE_BUILD_SHIPPING
		{ "Comment", "/**\n * UE 5.9 GameInstanceSubsystem managing dynamic music crossfades, VO ducking policy,\n * and per-bus (SFX / Ambience / Music / VO / UI) volume and mute controls.\n *\n * Designed to operate deterministically even before cooked SoundWave assets are assigned.\n */" },
#endif
		{ "IncludePath", "DungeonAudioSubsystem.h" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "UE 5.9 GameInstanceSubsystem managing dynamic music crossfades, VO ducking policy,\nand per-bus (SFX / Ambience / Music / VO / UI) volume and mute controls.\n\nDesigned to operate deterministically even before cooked SoundWave assets are assigned." },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_OnMusicStateChanged_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
#if !UE_BUILD_SHIPPING
		{ "Comment", "// --- Events ---\n" },
#endif
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
#if !UE_BUILD_SHIPPING
		{ "ToolTip", "--- Events ---" },
#endif
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_OnBusVolumeChanged_MetaData[] = {
		{ "Category", "DevilApproaches|Audio" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_MusicSounds_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_SfxWaveCache_MetaData[] = {
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_ActiveMusicComponent_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
	static constexpr UECodeGen_Private::FMetaDataPairParam NewProp_FadingOutMusicComponent_MetaData[] = {
		{ "EditInline", "true" },
		{ "ModuleRelativePath", "Public/DungeonAudioSubsystem.h" },
	};
#endif // WITH_METADATA

// ********** Begin Class UDungeonAudioSubsystem constinit property declarations *******************
	static const UECodeGen_Private::FMulticastDelegatePropertyParams NewProp_OnMusicStateChanged;
	static const UECodeGen_Private::FMulticastDelegatePropertyParams NewProp_OnBusVolumeChanged;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_MusicSounds_ValueProp;
	static const UECodeGen_Private::FBytePropertyParams NewProp_MusicSounds_Key_KeyProp_Underlying;
	static const UECodeGen_Private::FEnumPropertyParams NewProp_MusicSounds_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_MusicSounds;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_SfxWaveCache_ValueProp;
	static const UECodeGen_Private::FNamePropertyParams NewProp_SfxWaveCache_Key_KeyProp;
	static const UECodeGen_Private::FMapPropertyParams NewProp_SfxWaveCache;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_ActiveMusicComponent;
	static const UECodeGen_Private::FObjectPropertyParams NewProp_FadingOutMusicComponent;
	static const UECodeGen_Private::FPropertyParamsBase* const PropPointers[];
// ********** End Class UDungeonAudioSubsystem constinit property declarations *********************
	static constexpr UE::CodeGen::FClassNativeFunction Funcs[] = {
		{ .NameUTF8 = UTF8TEXT("BeginVOPlayback"), .Pointer = &UDungeonAudioSubsystem::execBeginVOPlayback },
		{ .NameUTF8 = UTF8TEXT("ClearAllActiveVO"), .Pointer = &UDungeonAudioSubsystem::execClearAllActiveVO },
		{ .NameUTF8 = UTF8TEXT("EndVOPlayback"), .Pointer = &UDungeonAudioSubsystem::execEndVOPlayback },
		{ .NameUTF8 = UTF8TEXT("GetBusVolume"), .Pointer = &UDungeonAudioSubsystem::execGetBusVolume },
		{ .NameUTF8 = UTF8TEXT("GetCrossfadeAlpha"), .Pointer = &UDungeonAudioSubsystem::execGetCrossfadeAlpha },
		{ .NameUTF8 = UTF8TEXT("GetCurrentAmbienceDuckMultiplier"), .Pointer = &UDungeonAudioSubsystem::execGetCurrentAmbienceDuckMultiplier },
		{ .NameUTF8 = UTF8TEXT("GetCurrentMusicDuckMultiplier"), .Pointer = &UDungeonAudioSubsystem::execGetCurrentMusicDuckMultiplier },
		{ .NameUTF8 = UTF8TEXT("GetCurrentMusicState"), .Pointer = &UDungeonAudioSubsystem::execGetCurrentMusicState },
		{ .NameUTF8 = UTF8TEXT("GetEffectiveBusVolume"), .Pointer = &UDungeonAudioSubsystem::execGetEffectiveBusVolume },
		{ .NameUTF8 = UTF8TEXT("GetMasterVolume"), .Pointer = &UDungeonAudioSubsystem::execGetMasterVolume },
		{ .NameUTF8 = UTF8TEXT("GetMusicStateSpec"), .Pointer = &UDungeonAudioSubsystem::execGetMusicStateSpec },
		{ .NameUTF8 = UTF8TEXT("GetPreviousMusicState"), .Pointer = &UDungeonAudioSubsystem::execGetPreviousMusicState },
		{ .NameUTF8 = UTF8TEXT("GetRecentPlayedSfx"), .Pointer = &UDungeonAudioSubsystem::execGetRecentPlayedSfx },
		{ .NameUTF8 = UTF8TEXT("GetTotalSfxPlayedCount"), .Pointer = &UDungeonAudioSubsystem::execGetTotalSfxPlayedCount },
		{ .NameUTF8 = UTF8TEXT("GetVODuckingPolicy"), .Pointer = &UDungeonAudioSubsystem::execGetVODuckingPolicy },
		{ .NameUTF8 = UTF8TEXT("IsBusMuted"), .Pointer = &UDungeonAudioSubsystem::execIsBusMuted },
		{ .NameUTF8 = UTF8TEXT("IsCrossfading"), .Pointer = &UDungeonAudioSubsystem::execIsCrossfading },
		{ .NameUTF8 = UTF8TEXT("IsVODuckingActive"), .Pointer = &UDungeonAudioSubsystem::execIsVODuckingActive },
		{ .NameUTF8 = UTF8TEXT("PlayCharacterClickSfx"), .Pointer = &UDungeonAudioSubsystem::execPlayCharacterClickSfx },
		{ .NameUTF8 = UTF8TEXT("PlaySfxAtLocation"), .Pointer = &UDungeonAudioSubsystem::execPlaySfxAtLocation },
		{ .NameUTF8 = UTF8TEXT("PlaySfxCue"), .Pointer = &UDungeonAudioSubsystem::execPlaySfxCue },
		{ .NameUTF8 = UTF8TEXT("PlaySfxCueVaried"), .Pointer = &UDungeonAudioSubsystem::execPlaySfxCueVaried },
		{ .NameUTF8 = UTF8TEXT("RegisterMusicSound"), .Pointer = &UDungeonAudioSubsystem::execRegisterMusicSound },
		{ .NameUTF8 = UTF8TEXT("SetBusMuted"), .Pointer = &UDungeonAudioSubsystem::execSetBusMuted },
		{ .NameUTF8 = UTF8TEXT("SetBusVolume"), .Pointer = &UDungeonAudioSubsystem::execSetBusVolume },
		{ .NameUTF8 = UTF8TEXT("SetMasterVolume"), .Pointer = &UDungeonAudioSubsystem::execSetMasterVolume },
		{ .NameUTF8 = UTF8TEXT("SetVODuckingPolicy"), .Pointer = &UDungeonAudioSubsystem::execSetVODuckingPolicy },
		{ .NameUTF8 = UTF8TEXT("TransitionToMusicState"), .Pointer = &UDungeonAudioSubsystem::execTransitionToMusicState },
		{ .NameUTF8 = UTF8TEXT("UpdateAudio"), .Pointer = &UDungeonAudioSubsystem::execUpdateAudio },
	};
	static FTypeConstructFunc* DependentSingletons[];
	static constexpr FClassFunctionLinkInfo FuncInfo[] = {
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_BeginVOPlayback, "BeginVOPlayback" }, // 2b6411324c6f3eaa63aaf17a13a600976b4070be
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_ClearAllActiveVO, "ClearAllActiveVO" }, // 29e82c312d061dbc4ae4040092b176b3c4a27e65
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_EndVOPlayback, "EndVOPlayback" }, // 899e853600322f4d9fd574230ed59cb9bfd4da88
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetBusVolume, "GetBusVolume" }, // 454b4ac27f6b6760ffe8c5399c73e10eccf9fc2b
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetCrossfadeAlpha, "GetCrossfadeAlpha" }, // 19763e3f9f423add42dae16b72756e99bca30357
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentAmbienceDuckMultiplier, "GetCurrentAmbienceDuckMultiplier" }, // c298ec3b833cf4e1442de5029e540bc84f35044a
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentMusicDuckMultiplier, "GetCurrentMusicDuckMultiplier" }, // 0f8dab25a20630cc10678bbb85c001e2f6b05646
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetCurrentMusicState, "GetCurrentMusicState" }, // 056662103acb5014f8b383c0266e1811e31e5838
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetEffectiveBusVolume, "GetEffectiveBusVolume" }, // 4b6b33da7498d18149b63d5dfb810bd2ba11bab6
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetMasterVolume, "GetMasterVolume" }, // 6028124fec77d841dafa8c97cdbd773712ba4248
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetMusicStateSpec, "GetMusicStateSpec" }, // 7baa0dc3a6a04b1f4264a0661d7133009c75f386
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetPreviousMusicState, "GetPreviousMusicState" }, // 9e93a671740b62cfd5da408c9151a09680604fa0
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetRecentPlayedSfx, "GetRecentPlayedSfx" }, // ac5d5df74915d1d5c7bf3a15774e7ca5cbb1939c
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetTotalSfxPlayedCount, "GetTotalSfxPlayedCount" }, // b64bf2636a1a8b45624083a23c4228fab5b9d6b2
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_GetVODuckingPolicy, "GetVODuckingPolicy" }, // 7679e2efd52429321aae64dce92c1e0355b7ab83
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_IsBusMuted, "IsBusMuted" }, // cb8a65e8e6f2511221c3a7958e1954c2b2c58da7
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_IsCrossfading, "IsCrossfading" }, // b4dfd42ff45fc8654b8cd862790dfef07ae3878a
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_IsVODuckingActive, "IsVODuckingActive" }, // 36ea601f5c883c12fe68d8cc23ab1866d4c26319
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_PlayCharacterClickSfx, "PlayCharacterClickSfx" }, // 0bcf6480ae9331cde49e08c8324015a1c9d9c2ae
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxAtLocation, "PlaySfxAtLocation" }, // 42b346d22dc2811e6f0b0d2496e6c46cc7c25b6a
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxCue, "PlaySfxCue" }, // 7e692a8629f1bb2183cbf3c9cfe9fe7a590f9013
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_PlaySfxCueVaried, "PlaySfxCueVaried" }, // 1dd07b95a3431f5b0c71a372c9f16d3dc6c284e5
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_RegisterMusicSound, "RegisterMusicSound" }, // 90811a679d15bd5da4fb22849a083f07a3dc50c2
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_SetBusMuted, "SetBusMuted" }, // 2c4711bf3f0ad3bafe7d184094d0f7dcb3be3074
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_SetBusVolume, "SetBusVolume" }, // 519c39b45c11317dca73017e8521a8810004d5c1
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_SetMasterVolume, "SetMasterVolume" }, // 25e0e27791932eeaf65c38fba57bb99a496e4dcf
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_SetVODuckingPolicy, "SetVODuckingPolicy" }, // 1613f0ab4f7d016d260401d3baa50d88bb6918e1
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_TransitionToMusicState, "TransitionToMusicState" }, // 9ee37f58d997bb743ef3a45c18c3bbaf459de203
		{ &Z_Construct_UFunction_UDungeonAudioSubsystem_UpdateAudio, "UpdateAudio" }, // 4538c7f75e6752e6551540b52af8d19c2062c63e
	};
	static_assert(UE_ARRAY_COUNT(FuncInfo) < 2048);
	static constexpr FCppClassTypeInfoStatic StaticCppClassTypeInfo = {
		TCppClassTypeTraits<UDungeonAudioSubsystem>::IsAbstract,
	};
	static const UECodeGen_Private::FClassParams ClassParams;
}; // struct UHT_STATICS

// ********** Begin Class UDungeonAudioSubsystem Property Definitions ******************************
const UECodeGen_Private::FMulticastDelegatePropertyParams UHT_STATICS::NewProp_OnMusicStateChanged = { "OnMusicStateChanged", nullptr, (EPropertyFlags)0x0010000010080000, UECodeGen_Private::EPropertyGenFlags::InlineMulticastDelegate, nullptr, nullptr, 1, STRUCT_OFFSET(UDungeonAudioSubsystem, OnMusicStateChanged), Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonMusicStateChanged__DelegateSignature, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_OnMusicStateChanged_MetaData), NewProp_OnMusicStateChanged_MetaData) }; // 12a3c289a86e9102fc1dc16fa4fef8af67f8167f
const UECodeGen_Private::FMulticastDelegatePropertyParams UHT_STATICS::NewProp_OnBusVolumeChanged = { "OnBusVolumeChanged", nullptr, (EPropertyFlags)0x0010000010080000, UECodeGen_Private::EPropertyGenFlags::InlineMulticastDelegate, nullptr, nullptr, 1, STRUCT_OFFSET(UDungeonAudioSubsystem, OnBusVolumeChanged), Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonAudioBusVolumeChanged__DelegateSignature, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_OnBusVolumeChanged_MetaData), NewProp_OnBusVolumeChanged_MetaData) }; // 14b31e6ef08219bbf46f410c4dcae7207635837a
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_MusicSounds_ValueProp = { "MusicSounds", nullptr, (EPropertyFlags)0x0104000000000000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, 1, Z_Construct_UClass_USoundBase, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FBytePropertyParams UHT_STATICS::NewProp_MusicSounds_Key_KeyProp_Underlying = { "UnderlyingType", nullptr, (EPropertyFlags)0x0000000000000000, UECodeGen_Private::EPropertyGenFlags::Byte, nullptr, nullptr, 1, 0, nullptr, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FEnumPropertyParams UHT_STATICS::NewProp_MusicSounds_Key_KeyProp = { "MusicSounds_Key", nullptr, (EPropertyFlags)0x0100000000000000, UECodeGen_Private::EPropertyGenFlags::Enum, nullptr, nullptr, 1, 0, Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, METADATA_PARAMS(0, nullptr) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_MusicSounds = { "MusicSounds", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(UDungeonAudioSubsystem, MusicSounds), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_MusicSounds_MetaData), NewProp_MusicSounds_MetaData) }; // 135ff9c3bfc6e74019f55e10344629b47e9c3a34
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_SfxWaveCache_ValueProp = { "SfxWaveCache", nullptr, (EPropertyFlags)0x0104000000000000, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, 1, Z_Construct_UClass_USoundWave, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FNamePropertyParams UHT_STATICS::NewProp_SfxWaveCache_Key_KeyProp = { "SfxWaveCache_Key", nullptr, (EPropertyFlags)0x0100000000000000, UECodeGen_Private::EPropertyGenFlags::Name, nullptr, nullptr, 1, 0, METADATA_PARAMS(0, nullptr) };
const UECodeGen_Private::FMapPropertyParams UHT_STATICS::NewProp_SfxWaveCache = { "SfxWaveCache", nullptr, (EPropertyFlags)0x0144000000002000, UECodeGen_Private::EPropertyGenFlags::Map, nullptr, nullptr, 1, STRUCT_OFFSET(UDungeonAudioSubsystem, SfxWaveCache), EMapPropertyFlags::None, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_SfxWaveCache_MetaData), NewProp_SfxWaveCache_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_ActiveMusicComponent = { "ActiveMusicComponent", nullptr, (EPropertyFlags)0x0144000000082008, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(UDungeonAudioSubsystem, ActiveMusicComponent), Z_Construct_UClass_UAudioComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_ActiveMusicComponent_MetaData), NewProp_ActiveMusicComponent_MetaData) };
const UECodeGen_Private::FObjectPropertyParams UHT_STATICS::NewProp_FadingOutMusicComponent = { "FadingOutMusicComponent", nullptr, (EPropertyFlags)0x0144000000082008, UECodeGen_Private::EPropertyGenFlags::Object | UECodeGen_Private::EPropertyGenFlags::ObjectPtr, nullptr, nullptr, 1, STRUCT_OFFSET(UDungeonAudioSubsystem, FadingOutMusicComponent), Z_Construct_UClass_UAudioComponent, METADATA_PARAMS(UE_ARRAY_COUNT(NewProp_FadingOutMusicComponent_MetaData), NewProp_FadingOutMusicComponent_MetaData) };
const UECodeGen_Private::FPropertyParamsBase* const UHT_STATICS::PropPointers[] = {
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_OnMusicStateChanged,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_OnBusVolumeChanged,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MusicSounds_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MusicSounds_Key_KeyProp_Underlying,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MusicSounds_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_MusicSounds,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SfxWaveCache_ValueProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SfxWaveCache_Key_KeyProp,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_SfxWaveCache,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_ActiveMusicComponent,
	(const UECodeGen_Private::FPropertyParamsBase*)&UHT_STATICS::NewProp_FadingOutMusicComponent,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::PropPointers) < 2048);
// ********** End Class UDungeonAudioSubsystem Property Definitions ********************************
FTypeConstructFunc* UHT_STATICS::DependentSingletons[] = {
	(FTypeConstructFunc*)Z_Construct_UClass_UGameInstanceSubsystem,
	(FTypeConstructFunc*)Z_Construct_UPackage__Script_DevilApproaches,
};
static_assert(UE_ARRAY_COUNT(UHT_STATICS::DependentSingletons) < 16);
const UECodeGen_Private::FClassParams UHT_STATICS::ClassParams = {
	&Z_Construct_UClass_UDungeonAudioSubsystem,
	nullptr,
	&StaticCppClassTypeInfo,
	DependentSingletons,
	FuncInfo,
	UHT_STATICS::PropPointers,
	nullptr,
	UE_ARRAY_COUNT(DependentSingletons),
	UE_ARRAY_COUNT(FuncInfo),
	UE_ARRAY_COUNT(UHT_STATICS::PropPointers),
	0,
	0x009000A0u,
	METADATA_PARAMS(UE_ARRAY_COUNT(UHT_STATICS::Type_MetaData), UHT_STATICS::Type_MetaData)
};
static void UDungeonAudioSubsystem_StaticRegisterNativesUDungeonAudioSubsystem()
{
	UClass* Class = UDungeonAudioSubsystem::StaticClass();
	FNativeFunctionRegistrar::RegisterFunctions(Class, 		MakeConstArrayView(UHT_STATICS::Funcs));
}
FClassRegistrationInfo Z_Registration_Info_UClass_UDungeonAudioSubsystem;
UClass* Z_Construct_UClass_UDungeonAudioSubsystem(ETypeConstructPhase Phase)
{
	if (Phase == ETypeConstructPhase::Inner)
	{
		using TClass = UDungeonAudioSubsystem;
		if (!Z_Registration_Info_UClass_UDungeonAudioSubsystem.InnerSingleton)
		{
			GetPrivateStaticClassBody(
				TClass::StaticPackage(),
				TEXT("DungeonAudioSubsystem"),
				Z_Registration_Info_UClass_UDungeonAudioSubsystem.InnerSingleton,
				UDungeonAudioSubsystem_StaticRegisterNativesUDungeonAudioSubsystem,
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
		return Z_Registration_Info_UClass_UDungeonAudioSubsystem.InnerSingleton;
	}
	if (!Z_Registration_Info_UClass_UDungeonAudioSubsystem.OuterSingleton)
	{
		UECodeGen_Private::ConstructUClass(Z_Registration_Info_UClass_UDungeonAudioSubsystem.OuterSingleton, UHT_STATICS::ClassParams);
	}
	return Z_Registration_Info_UClass_UDungeonAudioSubsystem.OuterSingleton;
}
#undef UHT_STATICS
UDungeonAudioSubsystem::UDungeonAudioSubsystem(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) {}
DEFINE_VTABLE_PTR_HELPER_CTOR_NS(, UDungeonAudioSubsystem);
UDungeonAudioSubsystem::~UDungeonAudioSubsystem() {}
// ********** End Class UDungeonAudioSubsystem *****************************************************

// ********** Begin Registration *******************************************************************
#ifdef UHT_STATICS
#error UHT_STATICS already defined
#endif
#define UHT_STATICS Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h__Script_DevilApproaches_Statics
struct UHT_STATICS
{
	static constexpr FEnumRegisterCompiledInInfo EnumInfo[] = {
		{ Z_Construct_UEnum_DevilApproaches_EDungeonMusicState, TEXT("EDungeonMusicState"), &ZRIE_EDungeonMusicState, CONSTRUCT_RELOAD_VERSION_INFO(FEnumReloadVersionInfo, 325056963U) },
		{ Z_Construct_UEnum_DevilApproaches_EDungeonAudioBus, TEXT("EDungeonAudioBus"), &ZRIE_EDungeonAudioBus, CONSTRUCT_RELOAD_VERSION_INFO(FEnumReloadVersionInfo, 346370289U) },
	};
	static constexpr FStructRegisterCompiledInInfo ScriptStructInfo[] = {
		{ Z_Construct_UScriptStruct_FDungeonVODuckingPolicy, Z_Construct_UScriptStruct_FDungeonVODuckingPolicy_Statics::NewStructOps, TEXT("DungeonVODuckingPolicy"),&Z_Registration_Info_UScriptStruct_FDungeonVODuckingPolicy, CONSTRUCT_RELOAD_VERSION_INFO(FStructReloadVersionInfo, sizeof(FDungeonVODuckingPolicy), 3918371508U) },
		{ Z_Construct_UScriptStruct_FDungeonMusicStateSpec, Z_Construct_UScriptStruct_FDungeonMusicStateSpec_Statics::NewStructOps, TEXT("DungeonMusicStateSpec"),&Z_Registration_Info_UScriptStruct_FDungeonMusicStateSpec, CONSTRUCT_RELOAD_VERSION_INFO(FStructReloadVersionInfo, sizeof(FDungeonMusicStateSpec), 2003582156U) },
	};
	static constexpr FClassRegisterCompiledInInfo ClassInfo[] = {
		{ Z_Construct_UClass_UDungeonAudioSubsystem, TEXT("UDungeonAudioSubsystem"), &Z_Registration_Info_UClass_UDungeonAudioSubsystem, CONSTRUCT_RELOAD_VERSION_INFO(FClassReloadVersionInfo, sizeof(UDungeonAudioSubsystem), 266517450U) },
	};
}; // UHT_STATICS 
static FRegisterCompiledInInfo Z_CompiledInDeferFile_FID_Dev_DevilApproaches_unreal_DevilApproaches_Source_DevilApproaches_Public_DungeonAudioSubsystem_h__Script_DevilApproaches_0ebd255c4ce379dc20c2c92b181e2cbbae80ab98{
	TEXT("/Script/DevilApproaches"),
	UHT_STATICS::ClassInfo, UE_ARRAY_COUNT(UHT_STATICS::ClassInfo),
	UHT_STATICS::ScriptStructInfo, UE_ARRAY_COUNT(UHT_STATICS::ScriptStructInfo),
	UHT_STATICS::EnumInfo, UE_ARRAY_COUNT(UHT_STATICS::EnumInfo),
	nullptr, 0,
};
#undef UHT_STATICS
// ********** End Registration *********************************************************************
#undef UHT_STRUCT_BASE

PRAGMA_ENABLE_DEPRECATION_WARNINGS
