#ifndef PUZZLE_HUNT_SAVE_SYSTEM_HPP
#define PUZZLE_HUNT_SAVE_SYSTEM_HPP

#include <fstream>
#include <cstdio>
#include "types.hpp"
#include "room_gen.hpp"

namespace SaveSystem {

inline bool checkSaveExists(int& outChapter) {
    std::ifstream in(SAVE_FILE_PATH);
    if (!in.is_open()) {
        outChapter = 0;
        return false;
    }
    std::string magic;
    uint32_t seed = 0;
    int chap = 0;
    if (!(in >> magic >> seed >> chap) || magic != "PUZZLEHUNT_SAVE_V1" || chap < 0 || chap >= 3) {
        outChapter = 0;
        return false;
    }
    outChapter = chap;
    return true;
}

inline bool saveGame(const GameContext& ctx) {
    std::ofstream out(SAVE_FILE_PATH, std::ios::trunc);
    if (!out.is_open()) return false;

    out << "PUZZLEHUNT_SAVE_V1\n";
    out << ctx.runSeed << " " << ctx.chapterIndex << "\n";
    out << ctx.playerX << " " << ctx.playerZ << " " << ctx.yaw << " " << ctx.pitch << "\n";
    out << ctx.health << " " << ctx.score << "\n";

    out << ctx.objects.size() << "\n";
    for (const HuntObject& obj : ctx.objects) {
        out << obj.id << " " << (obj.triggered ? 1 : 0) << "\n";
    }

    out << ctx.traps.size() << "\n";
    for (const FloorTrap& ft : ctx.traps) {
        out << ft.id << " " << (ft.sprung ? 1 : 0) << "\n";
    }

    out.flush();
    return out.good();
}

inline bool loadGame(GameContext& ctx) {
    std::ifstream in(SAVE_FILE_PATH);
    if (!in.is_open()) return false;

    std::string magic;
    uint32_t seed = 0;
    int chap = 0;
    if (!(in >> magic >> seed >> chap) || magic != "PUZZLEHUNT_SAVE_V1" || chap < 0 || chap >= 3) {
        return false;
    }

    float px = 0.0f, pz = 0.0f, pyaw = 0.0f, ppitch = 0.0f;
    int hp = 100, sc = 0;
    if (!(in >> px >> pz >> pyaw >> ppitch >> hp >> sc) || hp <= 0) {
        return false;
    }

    // Reconstruct exact deterministic room
    RoomGen::generateChapter(ctx, seed, chap, false);
    ctx.playerX = px;
    ctx.playerZ = pz;
    ctx.yaw = pyaw;
    ctx.pitch = ppitch;
    ctx.health = hp;
    ctx.score = sc;
    ctx.maxHealth = 100;

    size_t objCount = 0;
    if (in >> objCount) {
        for (size_t i = 0; i < objCount; ++i) {
            int id = 0, trig = 0;
            if (in >> id >> trig) {
                for (HuntObject& obj : ctx.objects) {
                    if (obj.id == id) {
                        obj.triggered = (trig != 0);
                    }
                }
            }
        }
    }

    size_t trapCount = 0;
    if (in >> trapCount) {
        for (size_t i = 0; i < trapCount; ++i) {
            int id = 0, spr = 0;
            if (in >> id >> spr) {
                for (FloorTrap& ft : ctx.traps) {
                    if (ft.id == id) {
                        ft.sprung = (spr != 0);
                    }
                }
            }
        }
    }

    return true;
}

inline void clearSave() {
    std::remove(SAVE_FILE_PATH);
}

} // namespace SaveSystem

#endif // PUZZLE_HUNT_SAVE_SYSTEM_HPP
