#ifndef MAZE_PLAYER_HPP
#define MAZE_PLAYER_HPP

#include <cmath>
#include <algorithm>
#include <string>
#include <cstdio>
#include "types.hpp"
#include "maze.hpp"

namespace Player {

constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.0f;

inline void setPrompt(GameContext& ctx, const std::string& text, float duration = 2.5f) {
    ctx.promptText = text;
    ctx.promptTimer = duration;
}

inline void triggerFlash(GameContext& ctx, float r, float g, float b, float alpha = 0.35f) {
    ctx.screenFlashR = r;
    ctx.screenFlashG = g;
    ctx.screenFlashB = b;
    ctx.screenFlashAlpha = alpha;
}

inline void placeManualMarker(GameContext& ctx) {
    // Avoid stacking markers on the exact same spot
    for (const Breadcrumb& b : ctx.breadcrumbs) {
        if (b.manual) {
            float dx = b.x - ctx.playerX;
            float dz = b.z - ctx.playerZ;
            if (dx * dx + dz * dz < 0.35f * 0.35f) {
                setPrompt(ctx, "Chalk rune already placed here.", 1.5f);
                return;
            }
        }
    }
    if (ctx.breadcrumbs.size() > 160) {
        ctx.breadcrumbs.erase(ctx.breadcrumbs.begin());
    }
    ctx.breadcrumbs.push_back({ ctx.playerX, ctx.playerZ, true });
    setPrompt(ctx, "Chalk Rune Dropped [F]", 1.5f);
}

inline void triggerSonar(GameContext& ctx) {
    if (ctx.sonarCooldown > 0.0f) {
        char msg[64];
        std::snprintf(msg, sizeof(msg), "Compass Pulse recharging (%.0fs)", std::ceil(ctx.sonarCooldown));
        setPrompt(ctx, msg, 1.2f);
        return;
    }
    ctx.sonarActiveTimer = 4.5f;
    ctx.sonarCooldown = 10.0f;
    if (ctx.keysCollected >= TOTAL_KEYS) {
        setPrompt(ctx, "Compass Pulse: Exit Beacon highlighted!", 2.2f);
    } else {
        setPrompt(ctx, "Compass Pulse: Nearest Key tracked on Compass!", 2.2f);
    }
    triggerFlash(ctx, 0.25f, 0.75f, 1.0f, 0.20f);
}

inline void resolveCollisions(GameContext& ctx) {
    int pRow = static_cast<int>(std::floor(ctx.playerZ / CELL_SIZE));
    int pCol = static_cast<int>(std::floor(ctx.playerX / CELL_SIZE));

    for (int r = pRow - 1; r <= pRow + 1; ++r) {
        for (int c = pCol - 1; c <= pCol + 1; ++c) {
            bool solid = false;
            if (r < 0 || r >= ctx.rows || c < 0 || c >= ctx.cols) {
                solid = true;
            } else {
                solid = !Maze::isWalkableCell(ctx.grid[r][c], ctx.exitUnlocked);
            }
            if (!solid) continue;

            float minX = c * CELL_SIZE;
            float maxX = (c + 1) * CELL_SIZE;
            float minZ = r * CELL_SIZE;
            float maxZ = (r + 1) * CELL_SIZE;

            float closestX = std::max(minX, std::min(ctx.playerX, maxX));
            float closestZ = std::max(minZ, std::min(ctx.playerZ, maxZ));

            float dx = ctx.playerX - closestX;
            float dz = ctx.playerZ - closestZ;
            float distSq = dx * dx + dz * dz;

            if (distSq < PLAYER_RADIUS * PLAYER_RADIUS) {
                float dist = std::sqrt(distSq);
                if (dist > 0.0001f) {
                    float overlap = PLAYER_RADIUS - dist;
                    ctx.playerX += (dx / dist) * overlap;
                    ctx.playerZ += (dz / dist) * overlap;
                } else {
                    // Fallback if center is inside AABB
                    ctx.playerX += PLAYER_RADIUS;
                }
            }
        }
    }
}

inline void updateExploration(GameContext& ctx) {
    int pRow = static_cast<int>(std::floor(ctx.playerZ / CELL_SIZE));
    int pCol = static_cast<int>(std::floor(ctx.playerX / CELL_SIZE));

    for (int r = pRow - 2; r <= pRow + 2; ++r) {
        for (int c = pCol - 2; c <= pCol + 2; ++c) {
            if (r >= 0 && r < ctx.rows && c >= 0 && c < ctx.cols) {
                if (std::abs(r - pRow) + std::abs(c - pCol) <= 3) {
                    ctx.explored[r][c] = true;
                }
            }
        }
    }
}

inline void update(GameContext& ctx, float dt) {
    // Decay timers
    if (ctx.sonarCooldown > 0.0f) {
        ctx.sonarCooldown = std::max(0.0f, ctx.sonarCooldown - dt);
    }
    if (ctx.sonarActiveTimer > 0.0f) {
        ctx.sonarActiveTimer = std::max(0.0f, ctx.sonarActiveTimer - dt);
    }
    if (ctx.screenFlashAlpha > 0.0f) {
        ctx.screenFlashAlpha = std::max(0.0f, ctx.screenFlashAlpha - dt * 0.9f);
    }

    // Arrow key yaw turning support (in addition to mouse look)
    if (ctx.specialKeyStates[GLUT_KEY_LEFT]) {
        ctx.yaw -= TURN_SPEED_KEYS * dt;
    }
    if (ctx.specialKeyStates[GLUT_KEY_RIGHT]) {
        ctx.yaw += TURN_SPEED_KEYS * dt;
    }
    if (ctx.yaw >= 360.0f) ctx.yaw -= 360.0f;
    if (ctx.yaw < 0.0f) ctx.yaw += 360.0f;

    float yawRad = ctx.yaw * DEG_TO_RAD;
    float fwdX = std::sin(yawRad);
    float fwdZ = -std::cos(yawRad);
    float rightX = std::cos(yawRad);
    float rightZ = std::sin(yawRad);

    float moveForward = 0.0f;
    float moveRight = 0.0f;

    if (ctx.keyStates['w'] || ctx.keyStates['W'] || ctx.specialKeyStates[GLUT_KEY_UP]) {
        moveForward += 1.0f;
    }
    if (ctx.keyStates['s'] || ctx.keyStates['S'] || ctx.specialKeyStates[GLUT_KEY_DOWN]) {
        moveForward -= 1.0f;
    }
    if (ctx.keyStates['d'] || ctx.keyStates['D']) {
        moveRight += 1.0f;
    }
    if (ctx.keyStates['a'] || ctx.keyStates['A']) {
        moveRight -= 1.0f;
    }

    float moveX = fwdX * moveForward + rightX * moveRight;
    float moveZ = fwdZ * moveForward + rightZ * moveRight;
    float moveLen = std::sqrt(moveX * moveX + moveZ * moveZ);

    bool wantsSprint = ctx.shiftHeld && (moveLen > 0.001f);
    if (wantsSprint && ctx.stamina > 0.02f) {
        ctx.isSprinting = true;
        ctx.stamina = std::max(0.0f, ctx.stamina - dt * 0.36f);
    } else {
        ctx.isSprinting = false;
        ctx.stamina = std::min(1.0f, ctx.stamina + dt * 0.22f);
    }

    float speed = ctx.isSprinting ? SPRINT_SPEED : PLAYER_SPEED;

    if (moveLen > 0.001f) {
        moveX = (moveX / moveLen) * speed * dt;
        moveZ = (moveZ / moveLen) * speed * dt;

        // Independent X-axis then Z-axis resolution for smooth wall sliding
        ctx.playerX += moveX;
        resolveCollisions(ctx);

        ctx.playerZ += moveZ;
        resolveCollisions(ctx);

        ctx.isMoving = true;
        float bobFreq = ctx.isSprinting ? 15.0f : 11.0f;
        ctx.bobTimer += dt * bobFreq;
        ctx.bobOffset = std::sin(ctx.bobTimer) * (ctx.isSprinting ? 0.040f : 0.030f);

        // Automatic subtle breadcrumb trail every 1.6 units
        float cdx = ctx.playerX - ctx.lastAutoCrumbX;
        float cdz = ctx.playerZ - ctx.lastAutoCrumbZ;
        if (cdx * cdx + cdz * cdz >= 1.6f * 1.6f) {
            if (ctx.breadcrumbs.size() > 160) {
                ctx.breadcrumbs.erase(ctx.breadcrumbs.begin());
            }
            ctx.breadcrumbs.push_back({ ctx.playerX, ctx.playerZ, false });
            ctx.lastAutoCrumbX = ctx.playerX;
            ctx.lastAutoCrumbZ = ctx.playerZ;
        }
    } else {
        ctx.isMoving = false;
        ctx.bobOffset *= std::max(0.0f, 1.0f - dt * 10.0f);
    }

    updateExploration(ctx);

    // Key pickup check
    for (KeyItem& key : ctx.keys) {
        if (key.collected) continue;
        float dx = ctx.playerX - key.x;
        float dz = ctx.playerZ - key.z;
        if (dx * dx + dz * dz < 0.55f * 0.55f) {
            key.collected = true;
            ctx.keysCollected++;
            ctx.grid[key.row][key.col] = CELL_FLOOR;
            triggerFlash(ctx, 1.0f, 0.84f, 0.20f, 0.35f);

            if (ctx.keysCollected >= TOTAL_KEYS) {
                setPrompt(ctx, "All Keys Found! Follow Exit [E] on Compass!", 3.5f);
            } else {
                char msg[64];
                std::snprintf(msg, sizeof(msg), "Key Collected! (%d / %d)", ctx.keysCollected, TOTAL_KEYS);
                setPrompt(ctx, msg, 2.5f);
            }
        }
    }

    // Exit door interaction
    float exitCenterX = (ctx.exitCol + 0.5f) * CELL_SIZE;
    float exitCenterZ = (ctx.exitRow + 0.5f) * CELL_SIZE;
    float exDx = ctx.playerX - exitCenterX;
    float exDz = ctx.playerZ - exitCenterZ;
    float exitDist = std::sqrt(exDx * exDx + exDz * exDz);

    if (!ctx.exitUnlocked) {
        if (exitDist < 1.15f) {
            if (ctx.keysCollected < TOTAL_KEYS) {
                setPrompt(ctx, "Locked: Find all keys!", 0.4f);
            } else {
                ctx.exitUnlocked = true;
                triggerFlash(ctx, 0.20f, 0.95f, 0.40f, 0.35f);
                setPrompt(ctx, "Exit Unlocked! Step through to escape!", 3.0f);
            }
        }
    } else {
        // Animate door sliding open
        if (ctx.doorOpenProgress < 1.0f) {
            ctx.doorOpenProgress = std::min(1.0f, ctx.doorOpenProgress + dt * 1.4f);
        }
        // Check if player stepped into/through the open doorway
        if (ctx.doorOpenProgress >= 0.85f && exitDist < 0.72f) {
            if (ctx.bestTimes[ctx.currentLevel] < 0.0f ||
                ctx.levelTimeElapsed < ctx.bestTimes[ctx.currentLevel]) {
                ctx.bestTimes[ctx.currentLevel] = ctx.levelTimeElapsed;
            }

            if (ctx.currentLevel < 2) {
                int nextLevel = ctx.currentLevel + 1;
                Maze::generateLevel(ctx, nextLevel);
                char msg[64];
                std::snprintf(msg, sizeof(msg), "Level %d: %s",
                              LEVEL_CONFIGS[nextLevel].levelNumber,
                              LEVEL_CONFIGS[nextLevel].name);
                setPrompt(ctx, msg, 3.0f);
            } else {
                ctx.state = STATE_VICTORY;
                glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
            }
        }
    }
}

} // namespace Player

#endif // MAZE_PLAYER_HPP
