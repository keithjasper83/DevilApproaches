#include "Core/RosterUtils.hpp"
#include <algorithm>
#include <array>
#include <cctype>

namespace devil::core::RosterUtils {

namespace {

int compareAsciiInsensitive(const std::string& a, const std::string& b) noexcept {
    const size_t n = std::min(a.size(), b.size());
    for (size_t i = 0; i < n; ++i) {
        const unsigned char ca = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(a[i])));
        const unsigned char cb = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(b[i])));
        if (ca < cb) return -1;
        if (ca > cb) return 1;
    }
    if (a.size() < b.size()) return -1;
    if (a.size() > b.size()) return 1;
    return 0;
}

int compareCStrInsensitive(const char* a, const char* b) noexcept {
    if (!a) a = "";
    if (!b) b = "";
    while (*a && *b) {
        const unsigned char ca = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(*a)));
        const unsigned char cb = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(*b)));
        if (ca < cb) return -1;
        if (ca > cb) return 1;
        ++a;
        ++b;
    }
    if (*a == '\0' && *b == '\0') return 0;
    return (*a == '\0') ? -1 : 1;
}

int32_t statusRank(const RosterRow& row) noexcept {
    if (!row.isAlive) return 3;
    if (row.hasLeft) return 2;
    if (row.isWorking) return 0;
    return 1;
}

constexpr std::array<const char*, 24> kGothicGivenNames = {
    "Vespera",   "Morgath",  "Kaelen",   "Malakor",
    "Sable",     "Dorian",   "Nyxia",    "Vorn",
    "Draven",    "Lilith",   "Theron",   "Severin",
    "Morwen",    "Cassian",  "Ravenna",  "Balthazar",
    "Isolde",    "Lucian",   "Onyxia",   "Gideon",
    "Valen",     "Seraphina","Torin",    "Zarek"
};

constexpr std::array<const char*, 10> kDelverEpithets = {
    "Ironpick",   "Deepvein",   "Stonebiter", "Tunnelward", "Grimdelve",
    "Oreseeker",  "Slatehand",  "Cinderpick", "Shaleborn",  "Cragfoot"
};

constexpr std::array<const char*, 10> kBruteEpithets = {
    "Ashshield",  "Ironhide",   "Anvilborn",  "Cragbreaker", "Bastion",
    "Greatslag",  "Doomplate",  "Wallbreaker","Grimmaul",    "Heavyfist"
};

constexpr std::array<const char*, 10> kStalkerEpithets = {
    "Shadowstep", "Veinwhisper","Duskblade",  "Silentfang",  "Gloomstalk",
    "Nightcrawl", "Obsidianeye","Blooddart",  "Darkvein",    "Voidstep"
};

constexpr std::array<const char*, 10> kScribeEpithets = {
    "Runebinder", "Ashquill",   "Sigilwright","Scrollward",  "Inkwarden",
    "Hexweaver",  "Tomekeeper", "Glyphborn",  "Voidscribe",  "Cipherhand"
};

constexpr std::array<const char*, 10> kArbalestEpithets = {
    "Emberbolt",  "Cinderstring","Sootbow",   "Pyrearm",     "Slagquarrel",
    "Flameeye",   "Scorchshaft","Brimbolt",   "Ashtrigger",  "Sparkshot"
};

constexpr std::array<const char*, 10> kMarshalEpithets = {
    "Ashbanner",  "Oathkeeper", "Hellmarshal","Cindercrest", "Dreadhelm",
    "Warbrand",   "Ironcrest",  "Vanguard",   "Pyrecommand", "Doomwarden"
};

constexpr std::array<const char*, 10> kDeepSapperEpithets = {
    "Blastsunder","Fusespark",  "Powdervein", "Caveripper",  "Minebreach",
    "Seamcracker","Slagcharge", "Brimspark",  "Deepfuse",    "Shaleblast"
};

constexpr std::array<const char*, 10> kRunesmithEpithets = {
    "Anvilglyph", "Runehammer", "Sigilforge", "Slagward",    "Ironrune",
    "Emberanvil", "Glyphsmith", "Cinderseal", "Tomeforge",   "Runeward"
};

constexpr std::array<const char*, 10> kBlightAlchemistEpithets = {
    "Vialbreach", "Blightflask","Miasmaborn", "Vitriol",     "Cinderfume",
    "Rotdistill", "Acidvein",   "Plaguebrew", "Ashvial",     "Nethertonic"
};

constexpr std::array<const char*, 10> kCryptWardenEpithets = {
    "Tombward",   "Cryptwall",  "Bonebulwark","Graveguard",  "Vaultkeep",
    "Sepulchre",  "Ossuary",    "Dreadgate",  "Ironcrypt",   "Wraithshield"
};

constexpr std::array<const char*, 10> kHoundMasterEpithets = {
    "Riftleash",  "Houndcall",  "Chainfang",  "Kennelward",  "Packmaster",
    "Snarlbrand", "Bloodleash", "Cinderfang", "Gloomhound",  "Ironcollar"
};

constexpr std::array<const char*, 10> kVeilWeaverEpithets = {
    "Veilthread", "Netherloom", "Riftweaver", "Duskshroud",  "Voidlace",
    "Gloomweave", "Astralbind", "Shadowseam", "Mistwarden",  "Abyssweb"
};

constexpr std::array<const char*, 10> kIronPionierEpithets = {
    "Sapperdrill","Ironbrace",  "Shorewright","Vaultbore",   "Pillarset",
    "Tunnelbrace","Steelstrut", "Cragbore",   "Minewright",  "Deepbrace"
};

constexpr std::array<const char*, 10> kOmenSeerEpithets = {
    "Omengaze",   "Ashaugur",   "Dreadportent","Starscry",   "Fatewhisper",
    "Voidoracle", "Cinderseer", "Riftvision", "Prophetborn", "Grimomen"
};

constexpr std::array<const char*, 10> kPyreExecutionerEpithets = {
    "Pyrecleave", "Headsman",   "Cinderblade","Flameaxe",    "Dreadedge",
    "Ashreaper",  "Brimcleave", "Doomaxe",    "Scorchedge",  "Executioner"
};

const std::array<const char*, 10>& epithetsForSpecies(SpeciesId species) noexcept {
    switch (species) {
        case SpeciesId::Delver:          return kDelverEpithets;
        case SpeciesId::IroncladBrute:   return kBruteEpithets;
        case SpeciesId::VeinStalker:     return kStalkerEpithets;
        case SpeciesId::GlyphScribe:     return kScribeEpithets;
        case SpeciesId::CinderArbalest:  return kArbalestEpithets;
        case SpeciesId::AshMarshal:      return kMarshalEpithets;
        case SpeciesId::DeepSapper:      return kDeepSapperEpithets;
        case SpeciesId::Runesmith:       return kRunesmithEpithets;
        case SpeciesId::BlightAlchemist: return kBlightAlchemistEpithets;
        case SpeciesId::CryptWarden:     return kCryptWardenEpithets;
        case SpeciesId::HoundMaster:     return kHoundMasterEpithets;
        case SpeciesId::VeilWeaver:      return kVeilWeaverEpithets;
        case SpeciesId::IronPionier:     return kIronPionierEpithets;
        case SpeciesId::OmenSeer:        return kOmenSeerEpithets;
        case SpeciesId::PyreExecutioner: return kPyreExecutionerEpithets;
        default:                         return kDelverEpithets;
    }
}

} // namespace

std::vector<RosterRow> sortRoster(
    std::vector<RosterRow> rows,
    RosterSortColumn col,
    RosterSortOrder order) {
    const bool desc = (order == RosterSortOrder::Descending);
    std::stable_sort(rows.begin(), rows.end(), [col, desc](const RosterRow& a, const RosterRow& b) {
        int cmp = 0;
        switch (col) {
            case RosterSortColumn::Id:
                cmp = (a.id < b.id) ? -1 : ((a.id > b.id) ? 1 : 0);
                break;
            case RosterSortColumn::Name:
                cmp = compareAsciiInsensitive(a.name, b.name);
                break;
            case RosterSortColumn::Species:
                cmp = compareCStrInsensitive(speciesDisplayName(a.species), speciesDisplayName(b.species));
                break;
            case RosterSortColumn::Role:
                cmp = compareCStrInsensitive(speciesRoleName(a.species), speciesRoleName(b.species));
                break;
            case RosterSortColumn::Level:
                cmp = (a.level < b.level) ? -1 : ((a.level > b.level) ? 1 : 0);
                break;
            case RosterSortColumn::Hp:
                cmp = (a.hp < b.hp) ? -1 : ((a.hp > b.hp) ? 1 : 0);
                break;
            case RosterSortColumn::Morale:
                cmp = (a.morale < b.morale) ? -1 : ((a.morale > b.morale) ? 1 : 0);
                break;
            case RosterSortColumn::Hunger:
                cmp = (a.hunger < b.hunger) ? -1 : ((a.hunger > b.hunger) ? 1 : 0);
                break;
            case RosterSortColumn::Status: {
                const int32_t ra = statusRank(a);
                const int32_t rb = statusRank(b);
                cmp = (ra < rb) ? -1 : ((ra > rb) ? 1 : 0);
                break;
            }
        }
        if (cmp != 0) {
            return desc ? (cmp > 0) : (cmp < 0);
        }
        return a.id < b.id;
    });
    return rows;
}

std::string generateGothicName(
    DeterministicRng& rng,
    SpeciesId species,
    const std::set<std::string>& usedNames) {
    const auto& epithets = epithetsForSpecies(species);
    const int32_t givenCount = static_cast<int32_t>(kGothicGivenNames.size());
    const int32_t epithetCount = static_cast<int32_t>(epithets.size());

    std::string candidate;
    for (int attempt = 0; attempt < 64; ++attempt) {
        const char* given = kGothicGivenNames[static_cast<size_t>(rng.rangeInt(0, givenCount - 1))];
        const char* epithet = epithets[static_cast<size_t>(rng.rangeInt(0, epithetCount - 1))];
        candidate = std::string(given) + " " + epithet;
        if (usedNames.find(candidate) == usedNames.end()) {
            return candidate;
        }
    }

    // Deterministic fallback sweep over the full cartesian product if random attempts collide
    const int32_t startG = rng.rangeInt(0, givenCount - 1);
    const int32_t startE = rng.rangeInt(0, epithetCount - 1);
    for (int32_t gOff = 0; gOff < givenCount; ++gOff) {
        const char* given = kGothicGivenNames[static_cast<size_t>((startG + gOff) % givenCount)];
        for (int32_t eOff = 0; eOff < epithetCount; ++eOff) {
            const char* epithet = epithets[static_cast<size_t>((startE + eOff) % epithetCount)];
            candidate = std::string(given) + " " + epithet;
            if (usedNames.find(candidate) == usedNames.end()) {
                return candidate;
            }
        }
    }

    // If all combinations are already used, append deterministic ordinal suffix
    const std::string base = candidate;
    for (uint64_t suffix = 2;; ++suffix) {
        std::string numbered = base + " #" + std::to_string(suffix);
        if (usedNames.find(numbered) == usedNames.end()) {
            return numbered;
        }
    }
}

const char* speciesDisplayName(SpeciesId species) noexcept {
    switch (species) {
        case SpeciesId::Delver:          return "Delver";
        case SpeciesId::IroncladBrute:   return "Ironclad Brute";
        case SpeciesId::VeinStalker:     return "Vein Stalker";
        case SpeciesId::GlyphScribe:     return "Glyph Scribe";
        case SpeciesId::CinderArbalest:  return "Cinder Arbalest";
        case SpeciesId::AshMarshal:      return "Ash Marshal";
        case SpeciesId::DeepSapper:      return "Deep Sapper";
        case SpeciesId::Runesmith:       return "Runesmith";
        case SpeciesId::BlightAlchemist: return "Blight Alchemist";
        case SpeciesId::CryptWarden:     return "Crypt Warden";
        case SpeciesId::HoundMaster:     return "Hound Master";
        case SpeciesId::VeilWeaver:      return "Veil Weaver";
        case SpeciesId::IronPionier:     return "Iron Pionier";
        case SpeciesId::OmenSeer:        return "Omen Seer";
        case SpeciesId::PyreExecutioner: return "Pyre Executioner";
        default:                         return "Unknown";
    }
}

const char* speciesRoleName(SpeciesId species) noexcept {
    switch (species) {
        case SpeciesId::Delver:          return "Excavator";
        case SpeciesId::IroncladBrute:   return "Vanguard";
        case SpeciesId::VeinStalker:     return "Skirmisher";
        case SpeciesId::GlyphScribe:     return "Scholar";
        case SpeciesId::CinderArbalest:  return "Marksman";
        case SpeciesId::AshMarshal:      return "Commander";
        case SpeciesId::DeepSapper:      return "Demolitionist";
        case SpeciesId::Runesmith:       return "Artificer";
        case SpeciesId::BlightAlchemist: return "Alchemist";
        case SpeciesId::CryptWarden:     return "Sentinel";
        case SpeciesId::HoundMaster:     return "Beastmaster";
        case SpeciesId::VeilWeaver:      return "Arcanist";
        case SpeciesId::IronPionier:     return "Engineer";
        case SpeciesId::OmenSeer:        return "Augur";
        case SpeciesId::PyreExecutioner: return "Executioner";
        default:                         return "Thrall";
    }
}

const char* roomDisplayName(RoomType type) noexcept {
    switch (type) {
        case RoomType::None:              return "None";
        case RoomType::DungeonHeart:      return "Dungeon Heart";
        case RoomType::Treasury:          return "Treasury";
        case RoomType::Stockpile:         return "Stockpile";
        case RoomType::Lair:              return "Lair";
        case RoomType::AnimalPen:         return "Animal Pen";
        case RoomType::FeedHall:          return "Feed Hall";
        case RoomType::TrainingChamber:   return "Training Chamber";
        case RoomType::Archive:           return "Archive";
        case RoomType::Forge:             return "Forge";
        case RoomType::Infirmary:         return "Infirmary";
        case RoomType::GuardPost:         return "Guard Post";
        case RoomType::RitualChamber:     return "Ritual Chamber";
        case RoomType::Gatehouse:         return "Gatehouse";
        case RoomType::RecruitmentPortal: return "Recruitment Portal";
        case RoomType::Prison:            return "Prison";
        default:                          return "Unknown";
    }
}

const char* rosterStatusLabel(const RosterRow& row) noexcept {
    if (!row.isAlive) return "Dead";
    if (row.hasLeft) return "Deserted";
    if (row.isWorking) return "Working";
    return "Idle";
}

float speciesFoodPerMin(SpeciesId species) noexcept {
    switch (species) {
        case SpeciesId::Delver:          return 6.0f;
        case SpeciesId::DeepSapper:
        case SpeciesId::IronPionier:
        case SpeciesId::VeinStalker:     return 8.0f;
        case SpeciesId::HoundMaster:
        case SpeciesId::CinderArbalest:
        case SpeciesId::BlightAlchemist:
        case SpeciesId::GlyphScribe:
        case SpeciesId::VeilWeaver:
        case SpeciesId::OmenSeer:        return 10.0f;
        case SpeciesId::IroncladBrute:
        case SpeciesId::Runesmith:
        case SpeciesId::CryptWarden:     return 14.0f;
        case SpeciesId::AshMarshal:
        case SpeciesId::PyreExecutioner: return 18.0f;
        default:                         return 10.0f;
    }
}

float speciesSpawnDurationSec(SpeciesId species) noexcept {
    switch (species) {
        case SpeciesId::Delver:          return 10.0f;
        case SpeciesId::DeepSapper:      return 12.0f;
        case SpeciesId::IronPionier:     return 14.0f;
        case SpeciesId::VeinStalker:     return 14.0f;
        case SpeciesId::HoundMaster:     return 16.0f;
        case SpeciesId::CinderArbalest:  return 18.0f;
        case SpeciesId::BlightAlchemist: return 18.0f;
        case SpeciesId::IroncladBrute:   return 20.0f;
        case SpeciesId::OmenSeer:        return 20.0f;
        case SpeciesId::GlyphScribe:     return 22.0f;
        case SpeciesId::Runesmith:       return 22.0f;
        case SpeciesId::VeilWeaver:      return 25.0f;
        case SpeciesId::CryptWarden:     return 28.0f;
        case SpeciesId::AshMarshal:      return 32.0f;
        case SpeciesId::PyreExecutioner: return 35.0f;
        default:                         return 15.0f;
    }
}

const std::vector<SpeciesId>& allHireableSpecies() noexcept {
    static const std::vector<SpeciesId> kSpecies = {
        SpeciesId::Delver,
        SpeciesId::IroncladBrute,
        SpeciesId::VeinStalker,
        SpeciesId::GlyphScribe,
        SpeciesId::CinderArbalest,
        SpeciesId::AshMarshal,
        SpeciesId::DeepSapper,
        SpeciesId::Runesmith,
        SpeciesId::BlightAlchemist,
        SpeciesId::CryptWarden,
        SpeciesId::HoundMaster,
        SpeciesId::VeilWeaver,
        SpeciesId::IronPionier,
        SpeciesId::OmenSeer,
        SpeciesId::PyreExecutioner
    };
    return kSpecies;
}

const std::vector<RoomType>& allRoomTypes() noexcept {
    static const std::vector<RoomType> kRooms = {
        RoomType::DungeonHeart,
        RoomType::Treasury,
        RoomType::Stockpile,
        RoomType::Lair,
        RoomType::AnimalPen,
        RoomType::FeedHall,
        RoomType::TrainingChamber,
        RoomType::Archive,
        RoomType::Forge,
        RoomType::Infirmary,
        RoomType::GuardPost,
        RoomType::RitualChamber,
        RoomType::Gatehouse,
        RoomType::RecruitmentPortal,
        RoomType::Prison
    };
    return kRooms;
}

} // namespace devil::core::RosterUtils
