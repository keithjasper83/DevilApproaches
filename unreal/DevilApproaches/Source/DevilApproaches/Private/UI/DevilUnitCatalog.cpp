#include "UI/DevilUnitCatalog.h"
#include "Core/RosterUtils.hpp"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    FLinearColor ParseHexColor(const FString& HexStr, const FLinearColor& Fallback)
    {
        FString Clean = HexStr.TrimStartAndEnd();
        if (Clean.StartsWith(TEXT("#")))
        {
            Clean.RightChopInline(1);
        }
        if (Clean.Len() == 6)
        {
            const FColor SRGB = FColor::FromHex(Clean);
            return FLinearColor(SRGB);
        }
        return Fallback;
    }
}

const FDevilUnitCatalog& FDevilUnitCatalog::Get()
{
    static FDevilUnitCatalog Instance;
    return Instance;
}

FDevilUnitCatalog::FDevilUnitCatalog()
{
    LoadFromManifestOrFallback();
}

const FDevilUnitCatalogEntry* FDevilUnitCatalog::FindBySpecies(devil::core::SpeciesId Species) const
{
    for (const FDevilUnitCatalogEntry& Entry : Units)
    {
        if (Entry.Species == Species)
        {
            return &Entry;
        }
    }
    return Units.Num() > 0 ? &Units[0] : nullptr;
}

const FDevilUnitCatalogEntry* FDevilUnitCatalog::GetByIndex(int32 Index) const
{
    return Units.IsValidIndex(Index) ? &Units[Index] : nullptr;
}

FString FDevilUnitCatalog::FormatIntWithCommas(int64 Value)
{
    const bool bNeg = Value < 0;
    uint64 AbsVal = bNeg ? static_cast<uint64>(-Value) : static_cast<uint64>(Value);
    FString Raw = FString::Printf(TEXT("%llu"), AbsVal);
    FString Out;
    int32 Count = 0;
    for (int32 i = Raw.Len() - 1; i >= 0; --i)
    {
        if (Count > 0 && (Count % 3) == 0)
        {
            Out.InsertAt(0, TEXT(','));
        }
        Out.InsertAt(0, Raw[i]);
        ++Count;
    }
    if (bNeg)
    {
        Out.InsertAt(0, TEXT('-'));
    }
    return Out;
}

void FDevilUnitCatalog::LoadFromManifestOrFallback()
{
    InitStaticFallback();

    const FString UfsPath = FPaths::ProjectContentDir() / TEXT("DevilApproaches/Data/unit_portraits.json");
    FString JsonStr;
    if (!FFileHelper::LoadFileToString(JsonStr, *UfsPath))
    {
        // Editor/source-tree fallback path
        const FString RepoPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("../../data/manifests/unit_portraits.json"));
        if (!FFileHelper::LoadFileToString(JsonStr, *RepoPath))
        {
            return;
        }
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        return;
    }

    const TArray<TSharedPtr<FJsonValue>>* UnitsArr = nullptr;
    if (!Root->TryGetArrayField(TEXT("units"), UnitsArr) || !UnitsArr || UnitsArr->Num() < 15)
    {
        return;
    }

    TArray<FDevilUnitCatalogEntry> Parsed;
    Parsed.Reserve(UnitsArr->Num());
    for (const TSharedPtr<FJsonValue>& Val : *UnitsArr)
    {
        const TSharedPtr<FJsonObject> Obj = Val.IsValid() ? Val->AsObject() : nullptr;
        if (!Obj.IsValid()) continue;

        int32 SpeciesEnumInt = 0;
        if (!Obj->TryGetNumberField(TEXT("species_enum"), SpeciesEnumInt)) continue;
        if (SpeciesEnumInt < 0 || SpeciesEnumInt >= static_cast<int32>(devil::core::SpeciesId::Count)) continue;

        FDevilUnitCatalogEntry E;
        E.Species = static_cast<devil::core::SpeciesId>(SpeciesEnumInt);
        Obj->TryGetStringField(TEXT("species_id"), E.SpeciesIdString);
        Obj->TryGetStringField(TEXT("spawn_token"), E.SpawnToken);
        Obj->TryGetStringField(TEXT("display_name"), E.DisplayName);
        Obj->TryGetStringField(TEXT("short_label"), E.ShortLabel);
        Obj->TryGetStringField(TEXT("role"), E.Role);
        Obj->TryGetStringField(TEXT("hotkey_badge"), E.HotkeyBadge);

        double CostD = 150.0;
        if (Obj->TryGetNumberField(TEXT("hire_cost_gold"), CostD)) E.HireCostGold = static_cast<int64>(CostD);
        double FoodPerMinD = static_cast<double>(devil::core::RosterUtils::speciesFoodPerMin(E.Species));
        Obj->TryGetNumberField(TEXT("food_per_min"), FoodPerMinD);
        E.FoodPerMin = static_cast<float>(FoodPerMinD);
        double SpawnDurD = static_cast<double>(devil::core::RosterUtils::speciesSpawnDurationSec(E.Species));
        Obj->TryGetNumberField(TEXT("spawn_duration_sec"), SpawnDurD);
        E.SpawnDurationSec = static_cast<float>(SpawnDurD);
        double SpeedW = 420.0;
        if (Obj->TryGetNumberField(TEXT("move_speed_working_cm"), SpeedW)) E.MoveSpeedWorkingCm = static_cast<float>(SpeedW);
        double SpeedI = 240.0;
        if (Obj->TryGetNumberField(TEXT("move_speed_idle_cm"), SpeedI)) E.MoveSpeedIdleCm = static_cast<float>(SpeedI);
        double TargetH = 182.0;
        if (Obj->TryGetNumberField(TEXT("target_height_cm"), TargetH)) E.TargetHeightCm = static_cast<float>(TargetH);
        Obj->TryGetBoolField(TEXT("combat_defender"), E.bCombatDefender);

        FString AccentHex;
        if (Obj->TryGetStringField(TEXT("accent_color"), AccentHex))
        {
            E.AccentColor = ParseHexColor(AccentHex, E.AccentColor);
        }

        FString PortraitStr, InnerStr, RingStr, BreakoutStr;
        if (Obj->TryGetStringField(TEXT("portrait_asset"), PortraitStr)) E.PortraitAsset = FName(*PortraitStr);
        if (Obj->TryGetStringField(TEXT("inner_asset"), InnerStr)) E.InnerAsset = FName(*InnerStr);
        if (Obj->TryGetStringField(TEXT("ring_asset"), RingStr)) E.RingAsset = FName(*RingStr);
        if (Obj->TryGetStringField(TEXT("frame_asset"), RingStr) && !RingStr.IsEmpty()) E.RingAsset = FName(*RingStr);
        double RingDiameter = 0.74;
        if (Obj->TryGetNumberField(TEXT("ring_diameter_fraction"), RingDiameter) &&
            RingDiameter > 0.0 && RingDiameter <= 1.0)
        {
            E.RingDiameterFraction = static_cast<float>(RingDiameter);
        }
        double InnerDiameter = 0.56;
        if (Obj->TryGetNumberField(TEXT("inner_diameter_fraction"), InnerDiameter) &&
            InnerDiameter > 0.0 && InnerDiameter <= 1.0)
        {
            E.InnerDiameterFraction = static_cast<float>(InnerDiameter);
        }
        Obj->TryGetBoolField(TEXT("inner_includes_frame"), E.bInnerIncludesFrame);
        if (Obj->TryGetStringField(TEXT("breakout_asset"), BreakoutStr)) E.BreakoutAsset = FName(*BreakoutStr);

        int32 Cols = 4, Rows = 1, Fps = 6, MarginPct = 18;
        if (Obj->TryGetNumberField(TEXT("frame_cols"), Cols)) E.FrameCols = FMath::Max(1, Cols);
        if (Obj->TryGetNumberField(TEXT("frame_rows"), Rows)) E.FrameRows = FMath::Max(1, Rows);
        if (Obj->TryGetNumberField(TEXT("fps"), Fps)) E.Fps = FMath::Max(1, Fps);
        if (Obj->TryGetNumberField(TEXT("breakout_margin_pct"), MarginPct)) E.BreakoutMarginPct = FMath::Max(0, MarginPct);

        Parsed.Add(MoveTemp(E));
    }

    if (Parsed.Num() >= 15)
    {
        Parsed.Sort([](const FDevilUnitCatalogEntry& A, const FDevilUnitCatalogEntry& B)
        {
            return static_cast<uint8>(A.Species) < static_cast<uint8>(B.Species);
        });
        Units = MoveTemp(Parsed);
    }
}

void FDevilUnitCatalog::InitStaticFallback()
{
    Units.Reset();
    auto Add = [this](
        const TCHAR* Id, devil::core::SpeciesId Sp, const TCHAR* Token,
        const TCHAR* Display, const TCHAR* ShortLbl, const TCHAR* Role, const TCHAR* Hotkey,
        int64 Cost, float SpdW, float SpdI, float H, bool bDef, const TCHAR* Hex,
        const TCHAR* Port, const TCHAR* Inn, const TCHAR* Ring, const TCHAR* Brk)
    {
        FDevilUnitCatalogEntry E;
        E.SpeciesIdString = Id;
        E.Species = Sp;
        E.SpawnToken = Token;
        E.DisplayName = Display;
        E.ShortLabel = ShortLbl;
        E.Role = Role;
        E.HotkeyBadge = Hotkey;
        E.HireCostGold = Cost;
        E.FoodPerMin = devil::core::RosterUtils::speciesFoodPerMin(Sp);
        E.SpawnDurationSec = devil::core::RosterUtils::speciesSpawnDurationSec(Sp);
        E.MoveSpeedWorkingCm = SpdW;
        E.MoveSpeedIdleCm = SpdI;
        E.TargetHeightCm = H;
        E.bCombatDefender = bDef;
        E.AccentColor = ParseHexColor(Hex, FLinearColor::White);
        E.PortraitAsset = FName(Port);
        E.InnerAsset = FName(Inn);
        E.RingAsset = FName(Ring);
        E.BreakoutAsset = FName(Brk);
        E.FrameCols = 4;
        E.FrameRows = 1;
        E.Fps = 6;
        E.BreakoutMarginPct = 18;
        Units.Add(MoveTemp(E));
    };

    using S = devil::core::SpeciesId;
    Add(TEXT("sp_delver"), S::Delver, TEXT("delver"), TEXT("Delver"), TEXT("Delver"), TEXT("Excavator"), TEXT("R"), 150, 420.0f, 240.0f, 182.0f, false, TEXT("#F2C74D"),
        TEXT("ICO_ANIM_Unit_Delver"), TEXT("PORTRAIT_INNER_Delver"), TEXT("PORTRAIT_RING_Delver"), TEXT("PORTRAIT_BREAKOUT_Delver"));
    Add(TEXT("sp_ironclad"), S::IroncladBrute, TEXT("brute"), TEXT("Ironclad Brute"), TEXT("Brute"), TEXT("Vanguard"), TEXT("T"), 300, 190.0f, 100.0f, 195.0f, true, TEXT("#D82A2A"),
        TEXT("ICO_ANIM_Unit_Brute"), TEXT("PORTRAIT_INNER_Brute"), TEXT("PORTRAIT_RING_Brute"), TEXT("PORTRAIT_BREAKOUT_Brute"));
    Add(TEXT("sp_nightrunner"), S::VeinStalker, TEXT("stalker"), TEXT("Vein Stalker"), TEXT("Stalker"), TEXT("Skirmisher"), TEXT(""), 220, 420.0f, 240.0f, 182.0f, false, TEXT("#9EE858"),
        TEXT("ICO_ANIM_Unit_VeinStalker"), TEXT("PORTRAIT_INNER_VeinStalker"), TEXT("PORTRAIT_RING_VeinStalker"), TEXT("PORTRAIT_BREAKOUT_VeinStalker"));
    Add(TEXT("sp_scourge_scribe"), S::GlyphScribe, TEXT("scribe"), TEXT("Glyph Scribe"), TEXT("Scribe"), TEXT("Scholar"), TEXT(""), 260, 300.0f, 160.0f, 188.0f, false, TEXT("#6FD4FF"),
        TEXT("ICO_ANIM_Unit_GlyphScribe"), TEXT("PORTRAIT_INNER_GlyphScribe"), TEXT("PORTRAIT_RING_GlyphScribe"), TEXT("PORTRAIT_BREAKOUT_GlyphScribe"));
    Add(TEXT("sp_bolt_hunter"), S::CinderArbalest, TEXT("arbalest"), TEXT("Cinder Arbalest"), TEXT("Arbalest"), TEXT("Marksman"), TEXT(""), 240, 300.0f, 160.0f, 182.0f, true, TEXT("#FFA52A"),
        TEXT("ICO_ANIM_Unit_CinderArbalest"), TEXT("PORTRAIT_INNER_CinderArbalest"), TEXT("PORTRAIT_RING_CinderArbalest"), TEXT("PORTRAIT_BREAKOUT_CinderArbalest"));
    Add(TEXT("sp_war_marshal"), S::AshMarshal, TEXT("marshal"), TEXT("Ash Marshal"), TEXT("Marshal"), TEXT("Commander"), TEXT(""), 420, 190.0f, 100.0f, 195.0f, true, TEXT("#FF9124"),
        TEXT("ICO_ANIM_Unit_AshMarshal"), TEXT("PORTRAIT_INNER_AshMarshal"), TEXT("PORTRAIT_RING_AshMarshal"), TEXT("PORTRAIT_BREAKOUT_AshMarshal"));
    Add(TEXT("sp_deep_sapper"), S::DeepSapper, TEXT("deep_sapper"), TEXT("Deep Sapper"), TEXT("Sapper"), TEXT("Demolitionist"), TEXT(""), 180, 390.0f, 220.0f, 176.0f, false, TEXT("#FF7A2E"),
        TEXT("ICO_ANIM_Unit_DeepSapper"), TEXT("PORTRAIT_INNER_DeepSapper"), TEXT("PORTRAIT_RING_DeepSapper"), TEXT("PORTRAIT_BREAKOUT_DeepSapper"));
    Add(TEXT("sp_runesmith"), S::Runesmith, TEXT("runesmith"), TEXT("Runesmith"), TEXT("Runesmith"), TEXT("Artificer"), TEXT(""), 290, 240.0f, 140.0f, 186.0f, true, TEXT("#FFB84D"),
        TEXT("ICO_ANIM_Unit_Runesmith"), TEXT("PORTRAIT_INNER_Runesmith"), TEXT("PORTRAIT_RING_Runesmith"), TEXT("PORTRAIT_BREAKOUT_Runesmith"));
    Add(TEXT("sp_blight_alchemist"), S::BlightAlchemist, TEXT("blight_alchemist"), TEXT("Blight Alchemist"), TEXT("Alchemist"), TEXT("Alchemist"), TEXT(""), 250, 310.0f, 175.0f, 182.0f, false, TEXT("#7CE650"),
        TEXT("ICO_ANIM_Unit_BlightAlchemist"), TEXT("PORTRAIT_INNER_BlightAlchemist"), TEXT("PORTRAIT_RING_BlightAlchemist"), TEXT("PORTRAIT_BREAKOUT_BlightAlchemist"));
    Add(TEXT("sp_crypt_warden"), S::CryptWarden, TEXT("crypt_warden"), TEXT("Crypt Warden"), TEXT("Warden"), TEXT("Sentinel"), TEXT(""), 340, 185.0f, 100.0f, 196.0f, true, TEXT("#8BA8D6"),
        TEXT("ICO_ANIM_Unit_CryptWarden"), TEXT("PORTRAIT_INNER_CryptWarden"), TEXT("PORTRAIT_RING_CryptWarden"), TEXT("PORTRAIT_BREAKOUT_CryptWarden"));
    Add(TEXT("sp_hound_master"), S::HoundMaster, TEXT("hound_master"), TEXT("Hound Master"), TEXT("Houndmaster"), TEXT("Beastmaster"), TEXT(""), 230, 350.0f, 200.0f, 184.0f, true, TEXT("#E0783A"),
        TEXT("ICO_ANIM_Unit_HoundMaster"), TEXT("PORTRAIT_INNER_HoundMaster"), TEXT("PORTRAIT_RING_HoundMaster"), TEXT("PORTRAIT_BREAKOUT_HoundMaster"));
    Add(TEXT("sp_veil_weaver"), S::VeilWeaver, TEXT("veil_weaver"), TEXT("Veil Weaver"), TEXT("Weaver"), TEXT("Arcanist"), TEXT(""), 310, 290.0f, 165.0f, 188.0f, false, TEXT("#B97BFF"),
        TEXT("ICO_ANIM_Unit_VeilWeaver"), TEXT("PORTRAIT_INNER_VeilWeaver"), TEXT("PORTRAIT_RING_VeilWeaver"), TEXT("PORTRAIT_BREAKOUT_VeilWeaver"));
    Add(TEXT("sp_iron_pionier"), S::IronPionier, TEXT("iron_pionier"), TEXT("Iron Pionier"), TEXT("Pionier"), TEXT("Engineer"), TEXT(""), 210, 360.0f, 210.0f, 180.0f, false, TEXT("#D9B25F"),
        TEXT("ICO_ANIM_Unit_IronPionier"), TEXT("PORTRAIT_INNER_IronPionier"), TEXT("PORTRAIT_RING_IronPionier"), TEXT("PORTRAIT_BREAKOUT_IronPionier"));
    Add(TEXT("sp_omen_seer"), S::OmenSeer, TEXT("omen_seer"), TEXT("Omen Seer"), TEXT("Seer"), TEXT("Augur"), TEXT(""), 280, 285.0f, 160.0f, 186.0f, false, TEXT("#68C2FF"),
        TEXT("ICO_ANIM_Unit_OmenSeer"), TEXT("PORTRAIT_INNER_OmenSeer"), TEXT("PORTRAIT_RING_OmenSeer"), TEXT("PORTRAIT_BREAKOUT_OmenSeer"));
    Add(TEXT("sp_pyre_executioner"), S::PyreExecutioner, TEXT("pyre_executioner"), TEXT("Pyre Executioner"), TEXT("Executioner"), TEXT("Executioner"), TEXT(""), 390, 215.0f, 120.0f, 198.0f, true, TEXT("#FF4D1A"),
        TEXT("ICO_ANIM_Unit_PyreExecutioner"), TEXT("PORTRAIT_INNER_PyreExecutioner"), TEXT("PORTRAIT_RING_PyreExecutioner"), TEXT("PORTRAIT_BREAKOUT_PyreExecutioner"));
}
