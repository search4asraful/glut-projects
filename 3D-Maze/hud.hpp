#ifndef MAZE_HUD_HPP
#define MAZE_HUD_HPP

#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include "types.hpp"

namespace HUD {

inline void drawText(float x, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; ++c) {
        glutBitmapCharacter(font, *c);
    }
}

inline int textWidth(const char* text, void* font = GLUT_BITMAP_HELVETICA_18) {
    return glutBitmapLength(font, reinterpret_cast<const unsigned char*>(text));
}

inline void drawCenteredText(float centerX, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_18) {
    int w = textWidth(text, font);
    drawText(centerX - w * 0.5f, y, text, font);
}

inline void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

inline void drawRectOutline(float x, float y, float w, float h) {
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

inline void drawGradientRect(float x, float y, float w, float h,
                             float rTop, float gTop, float bTop, float aTop,
                             float rBot, float gBot, float bBot, float aBot) {
    glBegin(GL_QUADS);
    glColor4f(rBot, gBot, bBot, aBot);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glColor4f(rTop, gTop, bTop, aTop);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

// Ornate beveled dungeon/brass panel with corner brackets and rivets
inline void drawOrnatePanel(float x, float y, float w, float h,
                            float borderR = 0.72f, float borderG = 0.58f, float borderB = 0.28f,
                            float bgAlpha = 0.86f) {
    // Drop shadow
    glColor4f(0.01f, 0.01f, 0.02f, 0.55f);
    drawRect(x + 3.0f, y - 3.0f, w, h);

    // Subtle vertical gradient fill
    drawGradientRect(x, y, w, h,
                     0.07f, 0.09f, 0.14f, bgAlpha,
                     0.03f, 0.04f, 0.07f, bgAlpha);

    // Outer dark iron border
    glColor4f(0.18f, 0.20f, 0.26f, 0.95f);
    drawRectOutline(x, y, w, h);

    // Inner metallic/brass bevel border
    glColor4f(borderR, borderG, borderB, 0.80f);
    drawRectOutline(x + 3.0f, y + 3.0f, w - 6.0f, h - 6.0f);

    // Corner brass brackets & rivets
    float cLen = std::min(12.0f, std::min(w, h) * 0.22f);
    glColor4f(borderR * 1.15f, borderG * 1.15f, borderB * 1.15f, 0.95f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    // Bottom-left
    glVertex2f(x, y + cLen); glVertex2f(x, y);
    glVertex2f(x, y);        glVertex2f(x + cLen, y);
    // Bottom-right
    glVertex2f(x + w - cLen, y); glVertex2f(x + w, y);
    glVertex2f(x + w, y);        glVertex2f(x + w, y + cLen);
    // Top-left
    glVertex2f(x, y + h - cLen); glVertex2f(x, y + h);
    glVertex2f(x, y + h);        glVertex2f(x + cLen, y + h);
    // Top-right
    glVertex2f(x + w - cLen, y + h); glVertex2f(x + w, y + h);
    glVertex2f(x + w, y + h);        glVertex2f(x + w, y + h - cLen);
    glEnd();
    glLineWidth(1.0f);

    // Corner rivets
    float rOff = 6.0f;
    drawRect(x + rOff - 1.5f, y + rOff - 1.5f, 3.0f, 3.0f);
    drawRect(x + w - rOff - 1.5f, y + rOff - 1.5f, 3.0f, 3.0f);
    drawRect(x + rOff - 1.5f, y + h - rOff - 1.5f, 3.0f, 3.0f);
    drawRect(x + w - rOff - 1.5f, y + h - rOff - 1.5f, 3.0f, 3.0f);
}

inline void formatTime(float seconds, char* out, size_t outSize) {
    int totalSec = std::max(0, static_cast<int>(std::ceil(seconds)));
    int mins = totalSec / 60;
    int secs = totalSec % 60;
    std::snprintf(out, outSize, "%02d:%02d", mins, secs);
}

inline float wrapAngleDiff(float targetDeg, float currentDeg) {
    float diff = targetDeg - currentDeg;
    while (diff > 180.0f) diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;
    return diff;
}

inline const char* cardinalName(float yawDeg) {
    static const char* dirs[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
    int idx = static_cast<int>(std::floor((yawDeg + 22.5f) / 45.0f)) & 7;
    return dirs[idx];
}

inline float bearingToPoint(float fromX, float fromZ, float toX, float toZ) {
    float dx = toX - fromX;
    float dz = toZ - fromZ;
    // yaw=0 is -Z, yaw=90 is +X
    float rad = std::atan2(dx, -dz);
    float deg = rad * (180.0f / 3.14159265358979323846f);
    if (deg < 0.0f) deg += 360.0f;
    return deg;
}

inline void renderCompass(const GameContext& ctx, float winW, float winH) {
    float barW = 340.0f;
    float barH = 34.0f;
    float barX = (winW - barW) * 0.5f;
    float barY = winH - barH - 16.0f;
    float cx = winW * 0.5f;

    drawOrnatePanel(barX, barY, barW, barH, 0.72f, 0.58f, 0.28f, 0.86f);

    const char* labels[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
    float halfSpan = 85.0f; // degrees visible on each side

    // Subtle degree tick marks every 15 degrees
    glColor4f(0.45f, 0.50f, 0.62f, 0.45f);
    glBegin(GL_LINES);
    for (int deg = 0; deg < 360; deg += 15) {
        float diff = wrapAngleDiff(static_cast<float>(deg), ctx.yaw);
        if (std::abs(diff) <= halfSpan) {
            float px = cx + (diff / halfSpan) * (barW * 0.45f);
            float tickH = (deg % 45 == 0) ? 6.0f : 4.0f;
            glVertex2f(px, barY + 4.0f);
            glVertex2f(px, barY + 4.0f + tickH);
        }
    }
    glEnd();

    for (int i = 0; i < 8; ++i) {
        float deg = i * 45.0f;
        float diff = wrapAngleDiff(deg, ctx.yaw);
        if (std::abs(diff) <= halfSpan) {
            float px = cx + (diff / halfSpan) * (barW * 0.45f);
            if (i == 0) {
                glColor3f(1.0f, 0.42f, 0.35f); // Highlight North
            } else {
                glColor3f(0.84f, 0.88f, 0.96f);
            }
            drawCenteredText(px, barY + 11.0f, labels[i], GLUT_BITMAP_HELVETICA_12);
        }
    }

    // Start Shrine marker [S]
    {
        float sBearing = bearingToPoint(ctx.playerX, ctx.playerZ, 1.5f * CELL_SIZE, 1.5f * CELL_SIZE);
        float diff = wrapAngleDiff(sBearing, ctx.yaw);
        if (std::abs(diff) <= halfSpan) {
            float px = cx + (diff / halfSpan) * (barW * 0.46f);
            glColor3f(0.35f, 0.80f, 1.0f);
            drawCenteredText(px, barY + 18.0f, "S", GLUT_BITMAP_HELVETICA_10);
        }
    }

    // Exit Beacon [E] when all keys collected or sonar active
    if (ctx.keysCollected >= TOTAL_KEYS || ctx.sonarActiveTimer > 0.0f) {
        float ex = (ctx.exitCol + 0.5f) * CELL_SIZE;
        float ez = (ctx.exitRow + 0.5f) * CELL_SIZE;
        float eBearing = bearingToPoint(ctx.playerX, ctx.playerZ, ex, ez);
        float diff = wrapAngleDiff(eBearing, ctx.yaw);
        if (std::abs(diff) <= halfSpan) {
            float px = cx + (diff / halfSpan) * (barW * 0.46f);
            glColor3f(0.25f, 0.98f, 0.45f);
            drawCenteredText(px, barY + 18.0f, "[E]", GLUT_BITMAP_HELVETICA_12);
        }
    }

    // Nearest Key marker [K] when Sonar Pulse is active
    if (ctx.sonarActiveTimer > 0.0f && ctx.keysCollected < TOTAL_KEYS) {
        float bestD2 = 1e9f;
        int bestIdx = -1;
        for (size_t i = 0; i < ctx.keys.size(); ++i) {
            if (ctx.keys[i].collected) continue;
            float dx = ctx.keys[i].x - ctx.playerX;
            float dz = ctx.keys[i].z - ctx.playerZ;
            float d2 = dx * dx + dz * dz;
            if (d2 < bestD2) {
                bestD2 = d2;
                bestIdx = static_cast<int>(i);
            }
        }
        if (bestIdx >= 0) {
            float kBearing = bearingToPoint(ctx.playerX, ctx.playerZ, ctx.keys[bestIdx].x, ctx.keys[bestIdx].z);
            float diff = wrapAngleDiff(kBearing, ctx.yaw);
            float clampedDiff = std::max(-halfSpan, std::min(halfSpan, diff));
            float px = cx + (clampedDiff / halfSpan) * (barW * 0.46f);
            glColor3f(1.0f, 0.86f, 0.20f);
            drawCenteredText(px, barY + 18.0f, "[K]", GLUT_BITMAP_HELVETICA_12);
        }
    }

    // Center needle & exact heading
    glColor3f(1.0f, 0.92f, 0.55f);
    glBegin(GL_TRIANGLES);
    glVertex2f(cx, barY + barH - 2.0f);
    glVertex2f(cx - 5.0f, barY + barH + 5.0f);
    glVertex2f(cx + 5.0f, barY + barH + 5.0f);
    glEnd();

    char hdgBuf[32];
    int degInt = static_cast<int>(std::round(ctx.yaw)) % 360;
    if (degInt < 0) degInt += 360;
    std::snprintf(hdgBuf, sizeof(hdgBuf), "HDG %03d (%s)", degInt, cardinalName(ctx.yaw));
    glColor3f(0.75f, 0.80f, 0.90f);
    drawCenteredText(cx, barY - 14.0f, hdgBuf, GLUT_BITMAP_HELVETICA_12);
}

inline void renderMinimap(const GameContext& ctx, float winW, float winH) {
    float mapBoxSize = 180.0f;
    float margin = 16.0f;
    float boxX = winW - mapBoxSize - margin;
    float boxY = winH - mapBoxSize - margin;

    // Ornate cartographer radar frame
    drawOrnatePanel(boxX - 10.0f, boxY - 26.0f, mapBoxSize + 20.0f, mapBoxSize + 36.0f,
                    0.55f, 0.62f, 0.78f, 0.86f);

    float cellPx = mapBoxSize / static_cast<float>(std::max(ctx.rows, ctx.cols));
    float offsetX = boxX + (mapBoxSize - ctx.cols * cellPx) * 0.5f;
    float offsetY = boxY + (mapBoxSize - ctx.rows * cellPx) * 0.5f;

    // Draw explored grid cells (top-down: row 0 at top of minimap)
    for (int r = 0; r < ctx.rows; ++r) {
        for (int c = 0; c < ctx.cols; ++c) {
            bool isExitVisible = (ctx.grid[r][c] == CELL_EXIT && ctx.keysCollected >= TOTAL_KEYS);
            if (!ctx.explored[r][c] && !isExitVisible) continue;

            float cx = offsetX + c * cellPx;
            float cy = offsetY + (ctx.rows - 1 - r) * cellPx;

            int cell = ctx.grid[r][c];
            if (cell == CELL_WALL) {
                glColor4f(0.42f, 0.46f, 0.56f, 0.95f);
            } else if (cell == CELL_EXIT) {
                if (ctx.keysCollected >= TOTAL_KEYS) {
                    glColor4f(0.18f, 0.92f, 0.35f, 1.0f);
                } else {
                    glColor4f(0.85f, 0.25f, 0.20f, 0.95f);
                }
            } else if (cell == CELL_START) {
                glColor4f(0.18f, 0.36f, 0.55f, 0.95f);
            } else {
                glColor4f(0.12f, 0.14f, 0.20f, 0.90f);
            }
            drawRect(cx, cy, cellPx, cellPx);
        }
    }

    // Draw manual chalk runes on minimap
    for (const Breadcrumb& b : ctx.breadcrumbs) {
        if (!b.manual) continue;
        float bx = offsetX + (b.x / CELL_SIZE) * cellPx;
        float by = offsetY + (static_cast<float>(ctx.rows) - (b.z / CELL_SIZE)) * cellPx;
        glColor4f(0.25f, 0.90f, 1.0f, 0.95f);
        drawRect(bx - 1.5f, by - 1.5f, 3.0f, 3.0f);
    }

    // Draw uncollected keys in explored cells
    for (const KeyItem& key : ctx.keys) {
        if (key.collected) continue;
        if (!ctx.explored[key.row][key.col]) continue;
        float kx = offsetX + (key.col + 0.5f) * cellPx;
        float ky = offsetY + (ctx.rows - 1 - key.row + 0.5f) * cellPx;
        glColor4f(1.0f, 0.85f, 0.15f, 1.0f);
        drawRect(kx - cellPx * 0.25f, ky - cellPx * 0.25f, cellPx * 0.5f, cellPx * 0.5f);
    }

    // Draw player position & facing direction arrow
    float px = offsetX + (ctx.playerX / CELL_SIZE) * cellPx;
    float py = offsetY + (static_cast<float>(ctx.rows) - (ctx.playerZ / CELL_SIZE)) * cellPx;

    float yawRad = ctx.yaw * (3.14159265358979323846f / 180.0f);
    // In minimap: +X is right, +Y is North (-Z in world)
    float dirX = std::sin(yawRad);
    float dirY = std::cos(yawRad);
    float perpX = dirY;
    float perpY = -dirX;

    float arrowLen = std::max(5.5f, cellPx * 0.55f);
    float arrowWidth = std::max(3.5f, cellPx * 0.35f);

    glColor4f(0.30f, 0.85f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(px + dirX * arrowLen, py + dirY * arrowLen);
    glVertex2f(px - dirX * (arrowLen * 0.45f) + perpX * arrowWidth,
               py - dirY * (arrowLen * 0.45f) + perpY * arrowWidth);
    glVertex2f(px - dirX * (arrowLen * 0.45f) - perpX * arrowWidth,
               py - dirY * (arrowLen * 0.45f) - perpY * arrowWidth);
    glEnd();

    // Label below minimap
    glColor3f(0.75f, 0.80f, 0.90f);
    drawCenteredText(boxX + mapBoxSize * 0.5f, boxY - 16.0f, "RADAR [M]", GLUT_BITMAP_HELVETICA_12);
}

inline void renderTacticalMap(const GameContext& ctx, float winW, float winH) {
    float mapSize = std::min(winW, winH) * 0.64f;
    float boxX = (winW - mapSize) * 0.5f;
    float boxY = (winH - mapSize) * 0.5f;

    drawOrnatePanel(boxX - 24.0f, boxY - 46.0f, mapSize + 48.0f, mapSize + 86.0f,
                    0.72f, 0.58f, 0.28f, 0.92f);

    glColor3f(1.0f, 0.88f, 0.35f);
    drawCenteredText(winW * 0.5f, boxY + mapSize + 14.0f, "TACTICAL LABYRINTH MAP [TAB]", GLUT_BITMAP_HELVETICA_18);

    float cellPx = mapSize / static_cast<float>(std::max(ctx.rows, ctx.cols));
    float offsetX = boxX + (mapSize - ctx.cols * cellPx) * 0.5f;
    float offsetY = boxY + (mapSize - ctx.rows * cellPx) * 0.5f;

    for (int r = 0; r < ctx.rows; ++r) {
        for (int c = 0; c < ctx.cols; ++c) {
            bool isExitVisible = (ctx.grid[r][c] == CELL_EXIT && ctx.keysCollected >= TOTAL_KEYS);
            if (!ctx.explored[r][c] && !isExitVisible) {
                glColor4f(0.04f, 0.05f, 0.08f, 0.90f);
                drawRect(offsetX + c * cellPx, offsetY + (ctx.rows - 1 - r) * cellPx, cellPx, cellPx);
                continue;
            }

            float cx = offsetX + c * cellPx;
            float cy = offsetY + (ctx.rows - 1 - r) * cellPx;
            int cell = ctx.grid[r][c];
            if (cell == CELL_WALL) {
                glColor4f(0.42f, 0.47f, 0.58f, 0.95f);
            } else if (cell == CELL_EXIT) {
                glColor4f(ctx.keysCollected >= TOTAL_KEYS ? 0.20f : 0.85f,
                         ctx.keysCollected >= TOTAL_KEYS ? 0.95f : 0.25f,
                         ctx.keysCollected >= TOTAL_KEYS ? 0.40f : 0.20f, 1.0f);
            } else if (cell == CELL_START) {
                glColor4f(0.18f, 0.36f, 0.55f, 0.95f);
            } else {
                glColor4f(0.12f, 0.14f, 0.21f, 0.95f);
            }
            drawRect(cx, cy, cellPx, cellPx);
        }
    }

    // Breadcrumbs on tactical map
    for (const Breadcrumb& b : ctx.breadcrumbs) {
        float bx = offsetX + (b.x / CELL_SIZE) * cellPx;
        float by = offsetY + (static_cast<float>(ctx.rows) - (b.z / CELL_SIZE)) * cellPx;
        if (b.manual) {
            glColor4f(0.25f, 0.90f, 1.0f, 0.95f);
            drawRect(bx - 2.5f, by - 2.5f, 5.0f, 5.0f);
        } else {
            glColor4f(0.75f, 0.55f, 0.20f, 0.55f);
            drawRect(bx - 1.5f, by - 1.5f, 3.0f, 3.0f);
        }
    }

    // Uncollected keys in explored cells
    for (const KeyItem& key : ctx.keys) {
        if (key.collected || !ctx.explored[key.row][key.col]) continue;
        float kx = offsetX + (key.col + 0.5f) * cellPx;
        float ky = offsetY + (ctx.rows - 1 - key.row + 0.5f) * cellPx;
        glColor4f(1.0f, 0.85f, 0.15f, 1.0f);
        drawRect(kx - cellPx * 0.26f, ky - cellPx * 0.26f, cellPx * 0.52f, cellPx * 0.52f);
    }

    // Player arrow
    float px = offsetX + (ctx.playerX / CELL_SIZE) * cellPx;
    float py = offsetY + (static_cast<float>(ctx.rows) - (ctx.playerZ / CELL_SIZE)) * cellPx;
    float yawRad = ctx.yaw * (3.14159265358979323846f / 180.0f);
    float dirX = std::sin(yawRad), dirY = std::cos(yawRad);
    float perpX = dirY, perpY = -dirX;
    float arrowLen = std::max(7.0f, cellPx * 0.55f);
    float arrowWidth = std::max(4.5f, cellPx * 0.35f);

    glColor4f(0.30f, 0.90f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(px + dirX * arrowLen, py + dirY * arrowLen);
    glVertex2f(px - dirX * (arrowLen * 0.45f) + perpX * arrowWidth,
               py - dirY * (arrowLen * 0.45f) + perpY * arrowWidth);
    glVertex2f(px - dirX * (arrowLen * 0.45f) - perpX * arrowWidth,
               py - dirY * (arrowLen * 0.45f) - perpY * arrowWidth);
    glEnd();

    glColor3f(0.78f, 0.84f, 0.94f);
    drawCenteredText(winW * 0.5f, boxY - 28.0f,
                     "Cyan: You & Chalk Runes [F]  |  Blue: Start  |  Gold: Keys  |  Green: Exit",
                     GLUT_BITMAP_HELVETICA_12);
}

inline void renderInGameHUD(const GameContext& ctx, float winW, float winH) {
    // Screen flash & low-time warning border
    if (ctx.screenFlashAlpha > 0.005f) {
        glColor4f(ctx.screenFlashR, ctx.screenFlashG, ctx.screenFlashB, ctx.screenFlashAlpha * 0.35f);
        drawRect(0.0f, 0.0f, winW, winH);
    }
    if (ctx.timeRemaining <= 15.0f && ctx.state == STATE_PLAYING) {
        float pulse = 0.12f + 0.10f * std::sin(ctx.animTime * 6.0f);
        glColor4f(0.95f, 0.12f, 0.10f, pulse);
        drawRect(0.0f, 0.0f, winW, 8.0f);
        drawRect(0.0f, winH - 8.0f, winW, 8.0f);
        drawRect(0.0f, 0.0f, 8.0f, winH);
        drawRect(winW - 8.0f, 0.0f, 8.0f, winH);
    }

    // Top-left status panel
    float panelX = 16.0f;
    float panelW = 262.0f;
    float panelH = 132.0f;
    float panelY = winH - panelH - 16.0f;

    drawOrnatePanel(panelX, panelY, panelW, panelH, 0.72f, 0.58f, 0.28f, 0.86f);

    char buf[96];
    const LevelConfig& cfg = LEVEL_CONFIGS[ctx.currentLevel];

    glColor3f(0.85f, 0.88f, 0.95f);
    std::snprintf(buf, sizeof(buf), "Level %d / 3: %s", cfg.levelNumber, cfg.name);
    drawText(panelX + 12.0f, panelY + 104.0f, buf, GLUT_BITMAP_HELVETICA_12);

    // Keys counter
    if (ctx.keysCollected >= TOTAL_KEYS) {
        glColor3f(0.30f, 0.95f, 0.45f);
    } else {
        glColor3f(1.0f, 0.84f, 0.25f);
    }
    std::snprintf(buf, sizeof(buf), "Keys: %d / %d", ctx.keysCollected, TOTAL_KEYS);
    drawText(panelX + 12.0f, panelY + 80.0f, buf, GLUT_BITMAP_HELVETICA_18);

    // Timer
    char timeBuf[16];
    formatTime(ctx.timeRemaining, timeBuf, sizeof(timeBuf));
    if (ctx.timeRemaining <= 30.0f) {
        glColor3f(1.0f, 0.30f, 0.25f);
    } else {
        glColor3f(0.90f, 0.92f, 0.96f);
    }
    std::snprintf(buf, sizeof(buf), "Time: %s", timeBuf);
    drawText(panelX + 130.0f, panelY + 80.0f, buf, GLUT_BITMAP_HELVETICA_18);

    // Grid Location & Facing ("Where am I?")
    int pRow = static_cast<int>(std::floor(ctx.playerZ / CELL_SIZE));
    int pCol = static_cast<int>(std::floor(ctx.playerX / CELL_SIZE));
    glColor3f(0.65f, 0.85f, 1.0f);
    std::snprintf(buf, sizeof(buf), "Sector: (%d, %d)  |  Facing: %s", pRow, pCol, cardinalName(ctx.yaw));
    drawText(panelX + 12.0f, panelY + 56.0f, buf, GLUT_BITMAP_HELVETICA_12);

    // Stamina bar
    glColor3f(0.75f, 0.80f, 0.90f);
    drawText(panelX + 12.0f, panelY + 34.0f, "Stamina:", GLUT_BITMAP_HELVETICA_12);
    float barX = panelX + 74.0f;
    float barY = panelY + 34.0f;
    float barW = 160.0f;
    float barH = 9.0f;
    glColor4f(0.15f, 0.18f, 0.25f, 0.90f);
    drawRect(barX, barY, barW, barH);
    glColor4f(ctx.stamina > 0.25f ? 0.28f : 0.95f,
             ctx.stamina > 0.25f ? 0.82f : 0.35f,
             ctx.stamina > 0.25f ? 0.95f : 0.20f, 0.95f);
    drawRect(barX, barY, barW * ctx.stamina, barH);
    glColor4f(0.45f, 0.55f, 0.70f, 0.80f);
    drawRectOutline(barX, barY, barW, barH);

    // Compass Pulse [Q] status
    if (ctx.sonarActiveTimer > 0.0f) {
        glColor3f(0.30f, 0.95f, 0.85f);
        std::snprintf(buf, sizeof(buf), "Pulse [Q]: TRACKING (%.1fs)", ctx.sonarActiveTimer);
    } else if (ctx.sonarCooldown > 0.0f) {
        glColor3f(0.70f, 0.72f, 0.78f);
        std::snprintf(buf, sizeof(buf), "Pulse [Q]: Recharging (%.0fs)", std::ceil(ctx.sonarCooldown));
    } else {
        glColor3f(0.55f, 0.92f, 0.65f);
        std::snprintf(buf, sizeof(buf), "Pulse [Q]: READY");
    }
    drawText(panelX + 12.0f, panelY + 12.0f, buf, GLUT_BITMAP_HELVETICA_12);

    // Top-Center Compass Bar
    renderCompass(ctx, winW, winH);

    // Subtle center crosshair
    if (ctx.state == STATE_PLAYING && !ctx.showFullMap) {
        float cx = winW * 0.5f;
        float cy = winH * 0.5f;
        glColor4f(1.0f, 1.0f, 1.0f, 0.45f);
        drawRect(cx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
    }

    // Dynamic context prompt
    if (ctx.promptTimer > 0.0f && !ctx.promptText.empty()) {
        int tw = textWidth(ctx.promptText.c_str(), GLUT_BITMAP_HELVETICA_18);
        float pw = static_cast<float>(tw) + 44.0f;
        float ph = 40.0f;
        float px = (winW - pw) * 0.5f;
        float py = winH * 0.22f;

        drawOrnatePanel(px, py, pw, ph, 0.90f, 0.72f, 0.28f, 0.90f);

        glColor3f(1.0f, 0.94f, 0.70f);
        drawCenteredText(winW * 0.5f, py + 13.0f, ctx.promptText.c_str(), GLUT_BITMAP_HELVETICA_18);
    }

    // Bottom-left controls hint
    glColor4f(0.70f, 0.74f, 0.82f, 0.75f);
    drawText(16.0f, 14.0f,
             "WASD: Move | Shift: Sprint | F: Chalk Rune | Q: Compass Pulse | M: Radar | TAB: Full Map | R: Restart | ESC: Pause",
             GLUT_BITMAP_HELVETICA_12);

    // Toggleable Minimap
    if (ctx.showMinimap && !ctx.showFullMap) {
        renderMinimap(ctx, winW, winH);
    }

    // Expanded Tactical Map
    if (ctx.showFullMap && ctx.state == STATE_PLAYING) {
        renderTacticalMap(ctx, winW, winH);
    }
}

inline void renderMenuOverlay(const GameContext& ctx, float winW, float winH) {
    glColor4f(0.02f, 0.03f, 0.06f, 0.82f);
    drawRect(0.0f, 0.0f, winW, winH);

    float cx = winW * 0.5f;
    float cy = winH * 0.5f;

    float cardW = 520.0f;
    float cardH = 390.0f;
    float cardX = cx - cardW * 0.5f;
    float cardY = cy - cardH * 0.5f;

    drawOrnatePanel(cardX, cardY, cardW, cardH, 0.85f, 0.68f, 0.25f, 0.94f);

    glColor3f(1.0f, 0.84f, 0.30f);
    drawCenteredText(cx, cardY + cardH - 52.0f, "LABYRINTH ESCAPE 3D", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.78f, 0.82f, 0.90f);
    drawCenteredText(cx, cardY + cardH - 82.0f,
                     "Find 3 golden keys and unlock the perimeter exit before time runs out.",
                     GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.92f, 0.94f, 0.98f);
    drawCenteredText(cx, cardY + cardH - 122.0f, "SELECT STARTING LEVEL (1-3 or UP/DOWN):", GLUT_BITMAP_HELVETICA_12);

    for (int i = 0; i < 3; ++i) {
        float itemY = cardY + cardH - 165.0f - i * 42.0f;
        float itemW = 380.0f;
        float itemH = 32.0f;
        float itemX = cx - itemW * 0.5f;

        if (ctx.menuSelectedLevel == i) {
            glColor4f(0.85f, 0.65f, 0.20f, 0.28f);
            drawRect(itemX, itemY, itemW, itemH);
            glColor4f(1.0f, 0.84f, 0.30f, 0.95f);
            drawRectOutline(itemX, itemY, itemW, itemH);
            glColor3f(1.0f, 0.92f, 0.55f);
        } else {
            glColor4f(0.10f, 0.12f, 0.18f, 0.80f);
            drawRect(itemX, itemY, itemW, itemH);
            glColor4f(0.35f, 0.40f, 0.52f, 0.60f);
            drawRectOutline(itemX, itemY, itemW, itemH);
            glColor3f(0.75f, 0.78f, 0.86f);
        }

        char label[96];
        std::snprintf(label, sizeof(label), "%sLevel %d: %s (%dx%d)",
                      (ctx.menuSelectedLevel == i ? "> " : "  "),
                      LEVEL_CONFIGS[i].levelNumber,
                      LEVEL_CONFIGS[i].name,
                      LEVEL_CONFIGS[i].rows,
                      LEVEL_CONFIGS[i].cols);
        drawCenteredText(cx, itemY + 9.0f, label, GLUT_BITMAP_HELVETICA_18);
    }

    glColor3f(0.35f, 0.95f, 0.55f);
    drawCenteredText(cx, cardY + 68.0f, "Press ENTER or SPACE to Begin", GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.68f, 0.72f, 0.80f);
    drawCenteredText(cx, cardY + 32.0f, "WASD: Move  |  Mouse: Look  |  M: Minimap  |  ESC: Pause / Quit", GLUT_BITMAP_HELVETICA_12);
}

inline void renderPausedOverlay(const GameContext& ctx, float winW, float winH) {
    (void)ctx;
    glColor4f(0.02f, 0.03f, 0.06f, 0.72f);
    drawRect(0.0f, 0.0f, winW, winH);

    float cx = winW * 0.5f;
    float cy = winH * 0.5f;

    float cardW = 380.0f;
    float cardH = 220.0f;
    drawOrnatePanel(cx - cardW * 0.5f, cy - cardH * 0.5f, cardW, cardH,
                    0.65f, 0.72f, 0.88f, 0.94f);

    glColor3f(1.0f, 0.88f, 0.40f);
    drawCenteredText(cx, cy + 58.0f, "GAME PAUSED", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.90f, 0.94f, 1.0f);
    drawCenteredText(cx, cy + 12.0f, "ESC / ENTER : Resume Game", GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(cx, cy - 22.0f, "R : Restart Level", GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(cx, cy - 56.0f, "B : Return to Main Menu", GLUT_BITMAP_HELVETICA_18);
}

inline void renderEndOverlay(const GameContext& ctx, float winW, float winH, bool victory) {
    glColor4f(0.02f, 0.03f, 0.06f, 0.82f);
    drawRect(0.0f, 0.0f, winW, winH);

    float cx = winW * 0.5f;
    float cy = winH * 0.5f;

    float cardW = 470.0f;
    float cardH = 250.0f;
    if (victory) {
        drawOrnatePanel(cx - cardW * 0.5f, cy - cardH * 0.5f, cardW, cardH,
                        0.25f, 0.90f, 0.45f, 0.94f);
    } else {
        drawOrnatePanel(cx - cardW * 0.5f, cy - cardH * 0.5f, cardW, cardH,
                        0.90f, 0.25f, 0.25f, 0.94f);
    }

    if (victory) {
        glColor3f(0.35f, 0.98f, 0.55f);
        drawCenteredText(cx, cy + 68.0f, "VICTORY! LABYRINTH ESCAPED!", GLUT_BITMAP_TIMES_ROMAN_24);

        char timeStr[16];
        char msg[64];
        formatTime(ctx.totalTimeElapsed, timeStr, sizeof(timeStr));
        std::snprintf(msg, sizeof(msg), "Total Completion Time: %s", timeStr);
        glColor3f(1.0f, 0.88f, 0.35f);
        drawCenteredText(cx, cy + 20.0f, msg, GLUT_BITMAP_HELVETICA_18);
    } else {
        glColor3f(1.0f, 0.35f, 0.30f);
        drawCenteredText(cx, cy + 68.0f, "TIME EXPIRED - GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);

        char msg[64];
        std::snprintf(msg, sizeof(msg), "Lost in Level %d (%s)",
                      LEVEL_CONFIGS[ctx.currentLevel].levelNumber,
                      LEVEL_CONFIGS[ctx.currentLevel].name);
        glColor3f(0.88f, 0.90f, 0.96f);
        drawCenteredText(cx, cy + 20.0f, msg, GLUT_BITMAP_HELVETICA_18);
    }

    glColor3f(0.90f, 0.94f, 1.0f);
    drawCenteredText(cx, cy - 30.0f,
                     victory ? "ENTER / R : Play Again" : "ENTER / R : Retry Level",
                     GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(cx, cy - 66.0f, "B : Main Menu", GLUT_BITMAP_HELVETICA_18);
}

inline void render(const GameContext& ctx) {
    float winW = static_cast<float>(std::max(1, ctx.windowWidth));
    float winH = static_cast<float>(std::max(1, ctx.windowHeight));

    // Switch cleanly to 2D Orthographic projection
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, winW, 0.0, winH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    switch (ctx.state) {
        case STATE_MENU:
            renderMenuOverlay(ctx, winW, winH);
            break;
        case STATE_PLAYING:
            renderInGameHUD(ctx, winW, winH);
            break;
        case STATE_PAUSED:
            renderInGameHUD(ctx, winW, winH);
            renderPausedOverlay(ctx, winW, winH);
            break;
        case STATE_VICTORY:
            renderEndOverlay(ctx, winW, winH, true);
            break;
        case STATE_GAME_OVER:
            renderEndOverlay(ctx, winW, winH, false);
            break;
    }

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
}

} // namespace HUD

#endif // MAZE_HUD_HPP
