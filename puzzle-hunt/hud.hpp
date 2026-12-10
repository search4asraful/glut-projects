#ifndef PUZZLE_HUNT_HUD_HPP
#define PUZZLE_HUNT_HUD_HPP

#include "gl_compat.hpp"
#include <cstdio>
#include <cmath>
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

inline void drawCenteredText(float cx, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_18) {
    drawText(cx - textWidth(text, font) * 0.5f, y, text, font);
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

inline void drawOrnatePanel(float x, float y, float w, float h,
                            float bR = 0.78f, float bG = 0.62f, float bB = 0.28f, float alpha = 0.88f) {
    glColor4f(0.01f, 0.01f, 0.02f, 0.55f);
    drawRect(x + 3.0f, y - 3.0f, w, h);

    glBegin(GL_QUADS);
    glColor4f(0.03f, 0.04f, 0.07f, alpha);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glColor4f(0.08f, 0.10f, 0.16f, alpha);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();

    glColor4f(0.16f, 0.18f, 0.24f, 0.95f);
    drawRectOutline(x, y, w, h);
    glColor4f(bR, bG, bB, 0.85f);
    drawRectOutline(x + 3.0f, y + 3.0f, w - 6.0f, h - 6.0f);
}

inline void renderParchmentOverlay(const GameContext& ctx, float winW, float winH) {
    glColor4f(0.02f, 0.02f, 0.04f, 0.72f);
    drawRect(0, 0, winW, winH);

    int maxClueW = std::max({
        textWidth(ctx.storyIntro.c_str(), GLUT_BITMAP_HELVETICA_12),
        textWidth(ctx.clueLine1.c_str(), GLUT_BITMAP_HELVETICA_18),
        textWidth(ctx.clueLine2.c_str(), GLUT_BITMAP_HELVETICA_18),
        textWidth(ctx.clueLine3.c_str(), GLUT_BITMAP_HELVETICA_18),
        textWidth("BLACKWOOD ESTATE LEDGER FRAGMENT", GLUT_BITMAP_TIMES_ROMAN_24)
    });
    float pw = std::max(600.0f, static_cast<float>(maxClueW) + 84.0f);
    float ph = 350.0f;
    float px = (winW - pw) * 0.5f;
    float py = (winH - ph) * 0.5f;

    // Ripped / Torn Parchment fan from center (CCW, handles concave jagged edges)
    glColor4f(0.86f, 0.77f, 0.56f, 0.96f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(px + pw * 0.5f, py + ph * 0.5f);
    glVertex2f(px, py + 26.0f);
    glVertex2f(px + 14.0f, py + 6.0f);
    glVertex2f(px + pw * 0.36f, py + 22.0f);
    glVertex2f(px + pw * 0.68f, py + 8.0f);
    glVertex2f(px + pw - 6.0f, py + 18.0f);
    glVertex2f(px + pw - 22.0f, py + ph * 0.35f);
    glVertex2f(px + pw - 10.0f, py + ph * 0.65f);
    glVertex2f(px + pw, py + ph - 24.0f);
    glVertex2f(px + pw - 14.0f, py + ph);
    glVertex2f(px, py + ph);
    glVertex2f(px, py + 26.0f);
    glEnd();

    // Aged ink border
    glColor4f(0.42f, 0.30f, 0.14f, 0.85f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(px + 10.0f, py + ph - 10.0f);
    glVertex2f(px + pw - 22.0f, py + ph - 10.0f);
    glVertex2f(px + pw - 26.0f, py + 26.0f);
    glVertex2f(px + 10.0f, py + 26.0f);
    glEnd();
    glLineWidth(1.0f);

    // Crimson Wax Seal in bottom-right
    glColor4f(0.68f, 0.12f, 0.10f, 0.95f);
    float sx = px + pw - 68.0f, sy = py + 66.0f;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(sx, sy);
    for (int i = 0; i <= 16; ++i) {
        float a = i * (2.0f * 3.1415926f / 16.0f);
        glVertex2f(sx + std::cos(a) * 22.0f, sy + std::sin(a) * 22.0f);
    }
    glEnd();

    float cx = winW * 0.5f;
    glColor3f(0.22f, 0.12f, 0.05f);
    drawCenteredText(cx, py + ph - 46.0f, "BLACKWOOD ESTATE LEDGER FRAGMENT", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.38f, 0.24f, 0.12f);
    drawCenteredText(cx, py + ph - 76.0f, ctx.storyIntro.c_str(), GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.24f, 0.13f, 0.06f);
    drawCenteredText(cx, py + ph - 118.0f, ctx.clueLine1.c_str(), GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(cx, py + ph - 162.0f, ctx.clueLine2.c_str(), GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(cx, py + ph - 206.0f, ctx.clueLine3.c_str(), GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.45f, 0.16f, 0.10f);
    drawCenteredText(cx, py + 42.0f, "Press [T] or [ESC] to fold ledger and resume inspection", GLUT_BITMAP_HELVETICA_12);
}

inline void renderInGameHUD(const GameContext& ctx, float winW, float winH) {
    if (ctx.flashAlpha > 0.005f) {
        glColor4f(ctx.flashR, ctx.flashG, ctx.flashB, ctx.flashAlpha * 0.40f);
        drawRect(0, 0, winW, winH);
    }

    // Top-left status panel
    float px = 16.0f, pw = 310.0f, ph = 112.0f, py = winH - ph - 16.0f;
    drawOrnatePanel(px, py, pw, ph);

    char buf[128];
    std::snprintf(buf, sizeof(buf), "Chapter %d / %d  [%s]",
                  ctx.chapterIndex + 1, ctx.totalChapters,
                  ctx.roomCategory == ROOM_REGULAR ? "REGULAR ROOM" : "MYSTERY ROOM");
    glColor3f(ctx.roomCategory == ROOM_REGULAR ? 1.0f : 0.65f,
              ctx.roomCategory == ROOM_REGULAR ? 0.86f : 0.82f,
              ctx.roomCategory == ROOM_REGULAR ? 0.40f : 1.0f);
    drawText(px + 12.0f, py + 88.0f, buf, GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.92f, 0.94f, 0.98f);
    drawText(px + 12.0f, py + 66.0f, ctx.roomTitle.c_str(), GLUT_BITMAP_HELVETICA_18);

    // Health bar
    glColor3f(0.85f, 0.85f, 0.90f);
    std::snprintf(buf, sizeof(buf), "HP: %d/%d", ctx.health, ctx.maxHealth);
    drawText(px + 12.0f, py + 38.0f, buf, GLUT_BITMAP_HELVETICA_12);

    float bx = px + 92.0f, by = py + 38.0f, bw = 198.0f, bh = 10.0f;
    glColor4f(0.15f, 0.12f, 0.14f, 0.9f);
    drawRect(bx, by, bw, bh);
    float hpFrac = static_cast<float>(ctx.health) / static_cast<float>(ctx.maxHealth);
    glColor4f(hpFrac > 0.35f ? 0.25f : 0.95f, hpFrac > 0.35f ? 0.85f : 0.22f, 0.30f, 0.95f);
    drawRect(bx, by, bw * hpFrac, bh);

    std::snprintf(buf, sizeof(buf), "Score: %d", ctx.score);
    glColor3f(1.0f, 0.84f, 0.30f);
    drawText(px + 12.0f, py + 14.0f, buf, GLUT_BITMAP_HELVETICA_12);

    // Center crosshair
    float cx = winW * 0.5f, cy = winH * 0.5f;
    glColor4f(1.0f, 1.0f, 1.0f, 0.6f);
    drawRect(cx - 2.0f, cy - 2.0f, 4.0f, 4.0f);

    // Look-at object prompt
    if (ctx.lookedAtObjectIdx >= 0 && ctx.lookedAtObjectIdx < static_cast<int>(ctx.objects.size())) {
        const HuntObject& obj = ctx.objects[ctx.lookedAtObjectIdx];
        std::snprintf(buf, sizeof(buf), "%s (%s)", obj.displayName.c_str(), obj.locationHint.c_str());
        float boxW = std::max(320.0f, static_cast<float>(textWidth(buf, GLUT_BITMAP_HELVETICA_18)) + 40.0f);
        drawOrnatePanel(cx - boxW * 0.5f, cy - 86.0f, boxW, 56.0f, 0.95f, 0.80f, 0.30f, 0.88f);
        glColor3f(1.0f, 0.92f, 0.60f);
        drawCenteredText(cx, cy - 52.0f, buf, GLUT_BITMAP_HELVETICA_18);
        glColor3f(0.80f, 0.90f, 1.0f);
        drawCenteredText(cx, cy - 74.0f, "[I / Right-Click] Inspect Closely   |   [E / Left-Click] Claim Relic", GLUT_BITMAP_HELVETICA_12);
    }

    // Status / Inspection Banner
    if (ctx.statusTimer > 0.0f && !ctx.statusBanner.empty()) {
        float bw2 = std::max(360.0f, static_cast<float>(textWidth(ctx.statusBanner.c_str(), GLUT_BITMAP_HELVETICA_12)) + 44.0f);
        drawOrnatePanel(cx - bw2 * 0.5f, winH * 0.16f, bw2, 40.0f, 0.85f, 0.70f, 0.30f, 0.92f);
        glColor3f(1.0f, 0.95f, 0.78f);
        drawCenteredText(cx, winH * 0.16f + 14.0f, ctx.statusBanner.c_str(), GLUT_BITMAP_HELVETICA_12);
    }

    // Bottom hint
    glColor4f(0.76f, 0.80f, 0.88f, 0.80f);
    drawText(16.0f, 14.0f,
             "WASD: Move | Mouse: Look | [T] Torn Parchment Clue | [I] Inspect | [E] Claim | [ESC] Pause & Save",
             GLUT_BITMAP_HELVETICA_12);
}

inline void renderMenu(const GameContext& ctx, float winW, float winH) {
    glColor4f(0.02f, 0.02f, 0.05f, 0.82f);
    drawRect(0, 0, winW, winH);

    float cx = winW * 0.5f, cy = winH * 0.5f;
    float cw = 520.0f, ch = 340.0f;
    drawOrnatePanel(cx - cw * 0.5f, cy - ch * 0.5f, cw, ch, 0.85f, 0.68f, 0.28f, 0.94f);

    glColor3f(1.0f, 0.85f, 0.32f);
    drawCenteredText(cx, cy + 115.0f, "THE BLACKWOOD INHERITANCE", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.80f, 0.84f, 0.92f);
    drawCenteredText(cx, cy + 78.0f, "1894. Appraise antique instruments across three sealed chambers,", GLUT_BITMAP_HELVETICA_12);
    drawCenteredText(cx, cy + 58.0f, "detect rigged forgeries by their patina, and recover the estate heirlooms.", GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.35f, 0.95f, 0.55f);
    drawCenteredText(cx, cy + 5.0f, "[N / ENTER]  Start New Story Hunt (3 Chapters)", GLUT_BITMAP_HELVETICA_18);

    if (ctx.hasSaveFile) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "[C]  Continue Saved Hunt (Chapter %d / 3)", ctx.savedChapterPreview + 1);
        glColor3f(0.45f, 0.86f, 1.0f);
        drawCenteredText(cx, cy - 38.0f, buf, GLUT_BITMAP_HELVETICA_18);
    } else {
        glColor3f(0.45f, 0.48f, 0.55f);
        drawCenteredText(cx, cy - 38.0f, "(No Saved Game Available)", GLUT_BITMAP_HELVETICA_18);
    }

    glColor3f(0.82f, 0.78f, 0.72f);
    drawCenteredText(cx, cy - 95.0f, "[ESC]  Quit to Desktop", GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.65f, 0.68f, 0.76f);
    drawCenteredText(cx, cy - 140.0f, "Note: Single-slot save system - saving overwrites any previous save.", GLUT_BITMAP_HELVETICA_12);
}

inline void renderPaused(float winW, float winH) {
    glColor4f(0.02f, 0.02f, 0.05f, 0.72f);
    drawRect(0, 0, winW, winH);

    float cx = winW * 0.5f, cy = winH * 0.5f;
    drawOrnatePanel(cx - 210.0f, cy - 120.0f, 420.0f, 240.0f);

    glColor3f(1.0f, 0.86f, 0.35f);
    drawCenteredText(cx, cy + 70.0f, "HUNT PAUSED", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.92f, 0.95f, 1.0f);
    drawCenteredText(cx, cy + 20.0f, "[ESC / ENTER]  Resume Hunt", GLUT_BITMAP_HELVETICA_18);
    glColor3f(0.45f, 0.90f, 1.0f);
    drawCenteredText(cx, cy - 18.0f, "[S]  Save & Exit to Main Menu", GLUT_BITMAP_HELVETICA_18);
    glColor3f(0.95f, 0.75f, 0.35f);
    drawCenteredText(cx, cy - 56.0f, "[Q]  Save & Quit to Desktop", GLUT_BITMAP_HELVETICA_18);
}

inline void renderEndScreen(const GameContext& ctx, float winW, float winH) {
    glColor4f(0.02f, 0.02f, 0.05f, 0.82f);
    drawRect(0, 0, winW, winH);

    float cx = winW * 0.5f, cy = winH * 0.5f;
    bool win = (ctx.state == STATE_VICTORY);
    const char* title = win ? "ESTATE HEIRLOOMS AUTHENTICATED" : "CLAIMED BY THE SEALED WING";
    float panelW = std::max(480.0f, static_cast<float>(textWidth(title, GLUT_BITMAP_TIMES_ROMAN_24)) + 64.0f);
    float panelH = 260.0f;
    drawOrnatePanel(cx - panelW * 0.5f, cy - panelH * 0.5f, panelW, panelH,
                    win ? 0.30f : 0.92f, win ? 0.92f : 0.25f, win ? 0.45f : 0.25f, 0.94f);

    if (win) {
        glColor3f(0.35f, 0.98f, 0.55f);
    } else {
        glColor3f(1.0f, 0.35f, 0.30f);
    }
    drawCenteredText(cx, cy + 72.0f, title, GLUT_BITMAP_TIMES_ROMAN_24);

    char buf[64];
    std::snprintf(buf, sizeof(buf), "Final Score: %d", ctx.score);
    glColor3f(1.0f, 0.86f, 0.35f);
    drawCenteredText(cx, cy + 20.0f, buf, GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.90f, 0.94f, 1.0f);
    drawCenteredText(cx, cy - 35.0f, "[N / ENTER]  Start New Hunt", GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(cx, cy - 72.0f, "[M]  Main Menu", GLUT_BITMAP_HELVETICA_18);
}

inline void render(const GameContext& ctx) {
    float winW = static_cast<float>(std::max(1, ctx.windowWidth));
    float winH = static_cast<float>(std::max(1, ctx.windowHeight));

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, winW, 0.0, winH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    switch (ctx.state) {
        case STATE_MENU:      renderMenu(ctx, winW, winH); break;
        case STATE_PLAYING:   renderInGameHUD(ctx, winW, winH); break;
        case STATE_PARCHMENT: renderInGameHUD(ctx, winW, winH); renderParchmentOverlay(ctx, winW, winH); break;
        case STATE_PAUSED:    renderInGameHUD(ctx, winW, winH); renderPaused(winW, winH); break;
        case STATE_ROOM_CLEAR:
        case STATE_VICTORY:
        case STATE_GAME_OVER: renderEndScreen(ctx, winW, winH); break;
    }

    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

} // namespace HUD

#endif // PUZZLE_HUNT_HUD_HPP
