#ifndef PUZZLE_HUNT_ROOM_GEN_HPP
#define PUZZLE_HUNT_ROOM_GEN_HPP

#include <random>
#include <algorithm>
#include <vector>
#include <cstdio>
#include "types.hpp"

namespace RoomGen {

inline const char* artifactName(ArtifactKind k) {
    switch (k) {
        case ART_ASTROLABE: return "Mariner's Brass Astrolabe";
        case ART_CHALICE:   return "Gilt Sacramental Chalice";
        case ART_CHRONO:    return "Blackwood Pocket Chronometer";
        case ART_VIAL:      return "Sealed Laudanum Phial";
        case ART_COMPASS:   return "Surveyor's Binnacle Compass";
        case ART_CRYSTAL:   return "Mounted Iceland Spar Prism";
    }
    return "Heirloom";
}

inline const char* propName(PropKind p) {
    switch (p) {
        case PROP_DESK:          return "Walnut Writing Desk";
        case PROP_BOOKSHELF:     return "Mahogany Bookcase";
        case PROP_TELESCOPE:     return "Brass Refracting Telescope";
        case PROP_ALCHEMY_TABLE: return "Apothecary Slate Bench";
        case PROP_CLOCK:         return "Longcase Pendulum Clock";
        case PROP_CHEST:         return "Ironbound Charter Chest";
        case PROP_PEDESTAL:      return "Veined Marble Plinth";
        case PROP_GLOBE:         return "Meridian Globe Stand";
    }
    return "Fixture";
}

inline void generateChapter(GameContext& ctx, uint32_t runSeed, int chapterIdx, bool resetPlayerPos = true) {
    ctx.runSeed = runSeed;
    ctx.chapterIndex = chapterIdx;
    ctx.totalChapters = 3;

    std::mt19937 rng(runSeed ^ (static_cast<uint32_t>(chapterIdx + 1) * 2654435761u));

    ctx.roomHalfW = 5.4f;
    ctx.roomHalfD = 5.4f;
    ctx.roomHeight = 3.4f;

    // Choose Regular (warm candlelit) vs Mystery (moonlit sealed) chamber
    ctx.roomCategory = (rng() % 2 == 0) ? ROOM_REGULAR : ROOM_MYSTERY;

    static const char* regularTitles[3] = {
        "East Wing Study",
        "Horologist's Parlor",
        "Cartographer's Archive"
    };
    static const char* mysteryTitles[3] = {
        "Sealed North Observatory",
        "Late Curator's Apothecary",
        "Blackwood Strongroom"
    };

    if (ctx.roomCategory == ROOM_REGULAR) {
        ctx.roomTitle = regularTitles[rng() % 3];
    } else {
        ctx.roomTitle = mysteryTitles[rng() % 3];
    }

    if (chapterIdx == 0) {
        ctx.storyIntro = "1894. Solicitor's Seal Broken: Locate the authentic Blackwood heirloom before the estate's counter-weights lock the wing.";
    } else if (chapterIdx == 1) {
        ctx.storyIntro = "The curator's private ledger warns of poisoned-spring forgeries planted among genuine instruments.";
    } else {
        ctx.storyIntro = "The innermost vault. One final authentic piece remains amid rigged flagstones and lead-weighted decoys.";
    }

    // Build room peripherals & instruments
    ctx.props.clear();
    struct Slot { float x; float z; float rotY; };
    std::vector<Slot> slots = {
        { -3.7f, -3.7f,  35.0f },
        {  0.0f, -3.9f,   0.0f },
        {  3.7f, -3.6f, -35.0f },
        { -3.9f,  0.3f,  90.0f },
        {  3.9f,  0.3f, -90.0f },
        { -3.5f,  3.6f, 145.0f },
        {  3.5f,  3.6f, -145.0f }
    };

    std::vector<PropKind> propPool = {
        PROP_DESK, PROP_ALCHEMY_TABLE, PROP_PEDESTAL,
        PROP_CHEST, PROP_GLOBE, PROP_TELESCOPE, PROP_CLOCK
    };
    std::shuffle(propPool.begin(), propPool.end(), rng);

    for (size_t i = 0; i < slots.size(); ++i) {
        RoomProp p;
        p.kind = propPool[i];
        p.x = slots[i].x;
        p.z = slots[i].z;
        p.rotY = slots[i].rotY;

        switch (p.kind) {
            case PROP_DESK:
                p.halfW = 0.72f; p.halfD = 0.42f; p.topY = 0.78f; break;
            case PROP_ALCHEMY_TABLE:
                p.halfW = 0.75f; p.halfD = 0.42f; p.topY = 0.82f; break;
            case PROP_CHEST:
                p.halfW = 0.50f; p.halfD = 0.35f; p.topY = 0.56f; break;
            case PROP_PEDESTAL:
                p.halfW = 0.34f; p.halfD = 0.34f; p.topY = 0.96f; break;
            case PROP_GLOBE:
                p.halfW = 0.36f; p.halfD = 0.36f; p.topY = 0.92f; break;
            case PROP_TELESCOPE:
                p.halfW = 0.40f; p.halfD = 0.40f; p.topY = 1.05f; break;
            case PROP_CLOCK:
                p.halfW = 0.34f; p.halfD = 0.28f; p.topY = 1.98f; break;
            case PROP_BOOKSHELF:
                p.halfW = 0.72f; p.halfD = 0.28f; p.topY = 1.90f; break;
        }
        ctx.props.push_back(p);
    }

    // Choose target artifact type
    ArtifactKind targetKind = static_cast<ArtifactKind>(rng() % 6);

    // Choose 3 surface-friendly props for 1 Authentic Heirloom + 2 Rigged Forgeries
    std::vector<int> surfaceCandidates;
    for (size_t i = 0; i < ctx.props.size(); ++i) {
        if (ctx.props[i].kind != PROP_CLOCK && ctx.props[i].kind != PROP_BOOKSHELF) {
            surfaceCandidates.push_back(static_cast<int>(i));
        }
    }
    std::shuffle(surfaceCandidates.begin(), surfaceCandidates.end(), rng);

    int truePropIdx = surfaceCandidates[0];
    int decoy1Idx   = surfaceCandidates[1];
    int decoy2Idx   = surfaceCandidates[2];

    ctx.objects.clear();

    auto makeObject = [&](int id, int propIdx, bool isTarget, int variantTint) {
        const RoomProp& rp = ctx.props[propIdx];
        HuntObject obj;
        obj.id = id;
        obj.kind = targetKind;
        obj.displayName = artifactName(targetKind);
        obj.x = rp.x;
        obj.y = rp.topY + 0.14f;
        obj.z = rp.z;
        obj.isTarget = isTarget;
        obj.triggered = false;
        obj.variantTint = variantTint;
        obj.locationHint = propName(rp.kind);

        if (variantTint == 0) {
            obj.inspectText = std::string("Authentic hallmark: warm hand-burnished brass and crisp maker's stamp on the ") +
                              propName(rp.kind) + ".";
        } else if (variantTint == 1) {
            obj.inspectText = std::string("Forensic tell (") + propName(rp.kind) +
                              "): cold pewter core with acid-etched patina and a concealed trip-wire.";
        } else {
            obj.inspectText = std::string("Forensic tell (") + propName(rp.kind) +
                              "): brittle sand-cast seam and pale bronze lacquer - a spring-loaded forgery.";
        }
        return obj;
    };

    ctx.objects.push_back(makeObject(0, truePropIdx, true, 0));
    ctx.objects.push_back(makeObject(1, decoy1Idx, false, 1));
    ctx.objects.push_back(makeObject(2, decoy2Idx, false, 2));

    std::shuffle(ctx.objects.begin(), ctx.objects.end(), rng);

    // Build Torn Ledger / Parchment clues
    char buf1[180], buf2[180], buf3[180];
    std::snprintf(buf1, sizeof(buf1),
                  "Estate Ledger - %s: Recover the genuine %s.",
                  ctx.roomTitle.c_str(), artifactName(targetKind));
    std::snprintf(buf2, sizeof(buf2),
                  "Curator's Note: The authenticated piece was left upon the %s.",
                  propName(ctx.props[truePropIdx].kind));
    std::snprintf(buf3, sizeof(buf3),
                  "Warning: The %s and %s hold rigged forgeries.",
                  propName(ctx.props[decoy1Idx].kind),
                  propName(ctx.props[decoy2Idx].kind));
    ctx.clueLine1 = buf1;
    ctx.clueLine2 = buf2;
    ctx.clueLine3 = buf3;

    // Place pressure-plate floor traps in walkways
    ctx.traps.clear();
    std::vector<std::pair<float, float>> trapSpots = {
        { -1.8f, -1.6f },
        {  1.8f, -1.6f },
        { -1.7f,  1.7f },
        {  1.7f,  1.7f }
    };
    std::shuffle(trapSpots.begin(), trapSpots.end(), rng);
    int numTraps = (ctx.roomCategory == ROOM_MYSTERY) ? 2 : 1;
    for (int i = 0; i < numTraps; ++i) {
        FloorTrap ft;
        ft.id = i;
        ft.x = trapSpots[i].first;
        ft.z = trapSpots[i].second;
        ft.radius = 0.45f;
        ft.sprung = false;
        ft.animTimer = 0.0f;
        ctx.traps.push_back(ft);
    }

    if (resetPlayerPos) {
        ctx.playerX = 0.0f;
        ctx.playerZ = 3.3f;
        ctx.yaw = 0.0f;
        ctx.pitch = -4.0f;
        ctx.bobTimer = 0.0f;
        ctx.bobOffset = 0.0f;
    }
    ctx.lookedAtObjectIdx = -1;
    ctx.flashAlpha = 0.0f;
}

} // namespace RoomGen

#endif // PUZZLE_HUNT_ROOM_GEN_HPP
