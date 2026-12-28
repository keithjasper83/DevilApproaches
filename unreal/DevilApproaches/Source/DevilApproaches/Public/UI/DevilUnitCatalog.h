#pragma once

#include "CoreMinimal.h"
#include "Core/CoreTypes.hpp"

struct FDevilUnitCatalogEntry
{
    FString SpeciesIdString;
    devil::core::SpeciesId Species = devil::core::SpeciesId::Delver;
    FString SpawnToken;
    FString DisplayName;
    FString ShortLabel;
    FString Role;
    FString HotkeyBadge;
    int64 HireCostGold = 150;
    float FoodPerMin = 6.0f;
    float SpawnDurationSec = 10.0f;
    float MoveSpeedWorkingCm = 420.0f;
    float MoveSpeedIdleCm = 240.0f;
    float TargetHeightCm = 182.0f;
    bool bCombatDefender = false;
    FLinearColor AccentColor = FLinearColor(0.95f, 0.78f, 0.30f, 1.0f);
    FName PortraitAsset;
    FName InnerAsset;
    FName RingAsset;
    float RingDiameterFraction = 0.74f;
    float InnerDiameterFraction = 0.56f;
    bool bInnerIncludesFrame = false;
    FName BreakoutAsset;
    int32 FrameCols = 4;
    int32 FrameRows = 1;
    int32 Fps = 6;
    int32 BreakoutMarginPct = 18;
};

class FDevilUnitCatalog
{
public:
    static const FDevilUnitCatalog& Get();

    const TArray<FDevilUnitCatalogEntry>& GetUnits() const { return Units; }
    int32 Num() const { return Units.Num(); }
    const FDevilUnitCatalogEntry* FindBySpecies(devil::core::SpeciesId Species) const;
    const FDevilUnitCatalogEntry* GetByIndex(int32 Index) const;

    static FString FormatIntWithCommas(int64 Value);

private:
    FDevilUnitCatalog();
    void LoadFromManifestOrFallback();
    void InitStaticFallback();

    TArray<FDevilUnitCatalogEntry> Units;
};
