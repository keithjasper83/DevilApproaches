// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

#include "UObject/GeneratedCppIncludes.h"
PRAGMA_DISABLE_DEPRECATION_WARNINGS
void EmptyLinkFunctionForGeneratedCodeDevilApproaches_init() {}
static_assert(!UE_WITH_CONSTINIT_UOBJECT, "This generated code can only be compiled with !UE_WITH_CONSTINIT_OBJECT");
	DEVILAPPROACHES_API UFunction* Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonAudioBusVolumeChanged__DelegateSignature(ETypeConstructPhase);
	DEVILAPPROACHES_API UFunction* Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonMusicStateChanged__DelegateSignature(ETypeConstructPhase);
	static FPackageRegistrationInfo Z_Registration_Info_UPackage__Script_DevilApproaches;
	FORCENOINLINE UPackage* Z_Construct_UPackage__Script_DevilApproaches(ETypeConstructPhase)
	{
		if (!Z_Registration_Info_UPackage__Script_DevilApproaches.OuterSingleton)
		{
		static FTypeConstructFunc* SingletonFuncArray[] = {
			(FTypeConstructFunc*)Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonAudioBusVolumeChanged__DelegateSignature,
			(FTypeConstructFunc*)Z_Construct_UDelegateFunction_DevilApproaches_OnDungeonMusicStateChanged__DelegateSignature,
		};
		static const UECodeGen_Private::FPackageParams PackageParams = {
			"/Script/DevilApproaches",
			SingletonFuncArray,
			UE_ARRAY_COUNT(SingletonFuncArray),
			PKG_CompiledIn | 0x00000000,
			0x1045A867,
			0x5F92E31B,
			METADATA_PARAMS(0, nullptr)
		};
		UECodeGen_Private::ConstructUPackage(Z_Registration_Info_UPackage__Script_DevilApproaches.OuterSingleton, PackageParams);
	}
	return Z_Registration_Info_UPackage__Script_DevilApproaches.OuterSingleton;
}
static FRegisterCompiledInInfo Z_CompiledInDeferPackage_UPackage__Script_DevilApproaches(Z_Construct_UPackage__Script_DevilApproaches, TEXT("/Script/DevilApproaches"), Z_Registration_Info_UPackage__Script_DevilApproaches, CONSTRUCT_RELOAD_VERSION_INFO(FPackageReloadVersionInfo, 0x1045A867, 0x5F92E31B));
PRAGMA_ENABLE_DEPRECATION_WARNINGS
