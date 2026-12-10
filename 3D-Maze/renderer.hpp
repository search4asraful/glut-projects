#ifndef MAZE_RENDERER_HPP
#define MAZE_RENDERER_HPP

#include <GL/freeglut.h>
#include <cmath>
#include <algorithm>
#include "types.hpp"

namespace Renderer {

inline void drawBox(float x0, float y0, float z0, float x1, float y1, float z1) {
    glBegin(GL_QUADS);
    // Front (+Z)
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z1);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, y0, z1);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, y1, z1);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, y1, z1);

    // Back (-Z)
    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y0, z0);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x0, y0, z0);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x0, y1, z0);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x1, y1, z0);

    // Left (-X)
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z0);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x0, y0, z1);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x0, y1, z1);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, y1, z0);

    // Right (+X)
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y0, z1);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, y0, z0);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, y1, z0);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x1, y1, z1);

    // Top (+Y)
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y1, z1);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, y1, z1);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, y1, z0);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, y1, z0);

    // Bottom (-Y)
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z0);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, y0, z0);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, y0, z1);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, y0, z1);
    glEnd();
}

inline void setupLightingAndFog(const GameContext& ctx, float eyeY) {
    // Exponential Fog (GL_EXP2) in dark charcoal/navy
    const GLfloat fogColor[4] = { 0.03f, 0.04f, 0.07f, 1.0f };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, 0.27f);
    glHint(GL_FOG_HINT, GL_NICEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    const GLfloat globalAmbient[4] = { 0.08f, 0.08f, 0.12f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    // Subtle warm torch flicker on player light
    float flicker = 1.0f + 0.05f * std::sin(ctx.animTime * 13.0f)
                         + 0.03f * std::sin(ctx.animTime * 27.0f);

    const GLfloat light0Pos[4]      = { ctx.playerX, eyeY, ctx.playerZ, 1.0f };
    const GLfloat light0Ambient[4]  = { 0.12f, 0.10f, 0.13f, 1.0f };
    const GLfloat light0Diffuse[4]  = { 1.0f * flicker, 0.78f * flicker, 0.48f * flicker, 1.0f };
    const GLfloat light0Specular[4] = { 0.75f, 0.60f, 0.40f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  light0Ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  light0Diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0Specular);
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION,  0.45f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION,    0.14f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.24f);

    // Secondary light from nearest torch sconce
    int nearestIdx = -1;
    float bestDistSq = 1e9f;
    for (size_t i = 0; i < ctx.torches.size(); ++i) {
        float dx = ctx.torches[i].x - ctx.playerX;
        float dz = ctx.torches[i].z - ctx.playerZ;
        float d2 = dx * dx + dz * dz;
        if (d2 < bestDistSq) {
            bestDistSq = d2;
            nearestIdx = static_cast<int>(i);
        }
    }

    if (nearestIdx >= 0 && bestDistSq < 36.0f) {
        const TorchItem& t = ctx.torches[nearestIdx];
        float tx = t.x + t.wallDirCol * 0.34f;
        float tz = t.z + t.wallDirRow * 0.34f;
        float tFlicker = 1.0f + 0.08f * std::sin(ctx.animTime * 17.0f + nearestIdx);

        glEnable(GL_LIGHT1);
        const GLfloat light1Pos[4]     = { tx, 0.85f, tz, 1.0f };
        const GLfloat light1Diffuse[4] = { 0.95f * tFlicker, 0.52f * tFlicker, 0.18f * tFlicker, 1.0f };
        const GLfloat light1Amb[4]     = { 0.0f, 0.0f, 0.0f, 1.0f };
        glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
        glLightfv(GL_LIGHT1, GL_AMBIENT,  light1Amb);
        glLightfv(GL_LIGHT1, GL_DIFFUSE,  light1Diffuse);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION,  0.6f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION,    0.35f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.65f);
    } else {
        glDisable(GL_LIGHT1);
    }
}

inline void renderKeys(const GameContext& ctx) {
    glDisable(GL_TEXTURE_2D);

    const GLfloat goldDiffuse[4]  = { 1.0f, 0.84f, 0.22f, 1.0f };
    const GLfloat goldSpecular[4] = { 1.0f, 0.96f, 0.65f, 1.0f };
    const GLfloat goldEmission[4] = { 0.42f, 0.30f, 0.04f, 1.0f };
    const GLfloat auraEmission[4] = { 0.35f, 0.25f, 0.04f, 1.0f };
    const GLfloat noEmission[4]   = { 0.0f, 0.0f, 0.0f, 1.0f };

    for (size_t i = 0; i < ctx.keys.size(); ++i) {
        const KeyItem& key = ctx.keys[i];
        if (key.collected) continue;

        // Subtle golden floor aura ring beneath the key
        glMaterialfv(GL_FRONT, GL_EMISSION, auraEmission);
        glColor3f(0.85f, 0.68f, 0.18f);
        glPushMatrix();
        glTranslatef(key.x, 0.012f, key.z);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidTorus(0.008, 0.16 + 0.015 * std::sin(ctx.animTime * 3.0f), 6, 20);
        glPopMatrix();

        // Ornate 3D Skeleton Key
        glMaterialfv(GL_FRONT, GL_DIFFUSE,   goldDiffuse);
        glMaterialfv(GL_FRONT, GL_SPECULAR,  goldSpecular);
        glMaterialf(GL_FRONT,  GL_SHININESS, 72.0f);
        glMaterialfv(GL_FRONT, GL_EMISSION,  goldEmission);
        glColor3f(1.0f, 0.84f, 0.22f);

        float bob = std::sin(ctx.animTime * 3.2f + static_cast<float>(i) * 1.3f) * 0.05f;
        float rot = ctx.animTime * 90.0f + static_cast<float>(i) * 45.0f;

        glPushMatrix();
        glTranslatef(key.x, 0.48f + bob, key.z);
        glRotatef(rot, 0.0f, 1.0f, 0.0f);

        // Ornate Bow (outer ring + inner filigree cross)
        glPushMatrix();
        glTranslatef(0.0f, 0.10f, 0.0f);
        glutSolidTorus(0.018, 0.068, 10, 18);
        glScalef(0.11f, 0.016f, 0.016f);
        glutSolidCube(1.0);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0.0f, 0.10f, 0.0f);
        glScalef(0.016f, 0.11f, 0.016f);
        glutSolidCube(1.0);
        glPopMatrix();

        // Decorative Collar Ring
        glPushMatrix();
        glTranslatef(0.0f, 0.025f, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidTorus(0.012, 0.022, 8, 12);
        glPopMatrix();

        // Cylindrical Shaft
        glPushMatrix();
        glTranslatef(0.0f, 0.02f, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCylinder(0.016, 0.19, 10, 2);
        glPopMatrix();

        // Key Bit / Teeth
        glPushMatrix();
        glTranslatef(0.038f, -0.11f, 0.0f);
        glScalef(0.058f, 0.022f, 0.018f);
        glutSolidCube(1.0);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0.030f, -0.15f, 0.0f);
        glScalef(0.042f, 0.022f, 0.018f);
        glutSolidCube(1.0);
        glPopMatrix();

        glPopMatrix();
    }

    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

inline void renderTorches(const GameContext& ctx) {
    glDisable(GL_TEXTURE_2D);

    const GLfloat noEmission[4]     = { 0.0f, 0.0f, 0.0f, 1.0f };
    const GLfloat outerEmission[4]  = { 0.95f, 0.42f, 0.06f, 1.0f };
    const GLfloat coreEmission[4]   = { 1.0f, 0.88f, 0.45f, 1.0f };

    for (size_t i = 0; i < ctx.torches.size(); ++i) {
        const TorchItem& t = ctx.torches[i];
        float wallX = t.x + t.wallDirCol * 0.48f;
        float wallZ = t.z + t.wallDirRow * 0.48f;
        float sconceX = t.x + t.wallDirCol * 0.34f;
        float sconceZ = t.z + t.wallDirRow * 0.34f;

        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);

        // Wrought-iron wall mounting plate
        glColor3f(0.18f, 0.18f, 0.20f);
        glPushMatrix();
        glTranslatef(wallX - t.wallDirCol * 0.01f, 0.72f, wallZ - t.wallDirRow * 0.01f);
        glScalef(t.wallDirCol != 0 ? 0.02f : 0.09f, 0.16f, t.wallDirRow != 0 ? 0.02f : 0.09f);
        glutSolidCube(1.0);
        glPopMatrix();

        // Iron bracket arm
        glPushMatrix();
        glTranslatef((wallX + sconceX) * 0.5f, 0.72f, (wallZ + sconceZ) * 0.5f);
        glScalef(t.wallDirCol != 0 ? 0.14f : 0.028f, 0.028f, t.wallDirRow != 0 ? 0.14f : 0.028f);
        glutSolidCube(1.0);
        glPopMatrix();

        // Iron torch cup/brazier
        glPushMatrix();
        glTranslatef(sconceX, 0.82f, sconceZ);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCone(0.045, 0.07, 10, 2);
        glPopMatrix();

        // Charred wooden handle
        glColor3f(0.30f, 0.20f, 0.12f);
        glPushMatrix();
        glTranslatef(sconceX, 0.74f, sconceZ);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCylinder(0.018, 0.11, 8, 1);
        glPopMatrix();

        // Two-layer animated flame
        float pulse = 1.0f + 0.16f * std::sin(ctx.animTime * 16.0f + static_cast<float>(i) * 2.1f);
        float sway  = 0.008f * std::sin(ctx.animTime * 11.0f + static_cast<float>(i));

        glMaterialfv(GL_FRONT, GL_EMISSION, outerEmission);
        glColor3f(1.0f, 0.52f, 0.10f);
        glPushMatrix();
        glTranslatef(sconceX + sway, 0.86f, sconceZ);
        glScalef(pulse, pulse * 1.15f, pulse);
        glutSolidSphere(0.036, 8, 8);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCone(0.034, 0.10, 8, 4);
        glPopMatrix();

        // Bright inner flame core
        glMaterialfv(GL_FRONT, GL_EMISSION, coreEmission);
        glColor3f(1.0f, 0.94f, 0.65f);
        glPushMatrix();
        glTranslatef(sconceX + sway * 0.5f, 0.87f, sconceZ);
        glScalef(pulse * 0.6f, pulse * 0.85f, pulse * 0.6f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCone(0.022, 0.065, 8, 2);
        glPopMatrix();
    }

    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

inline void renderStartShrine(const GameContext& ctx) {
    glDisable(GL_TEXTURE_2D);
    const GLfloat stoneColor[3]    = { 0.36f, 0.38f, 0.44f };
    const GLfloat startEmission[4] = { 0.14f, 0.42f, 0.65f, 1.0f };
    const GLfloat noEmission[4]    = { 0.0f, 0.0f, 0.0f, 1.0f };

    float sx = 1.5f * CELL_SIZE;
    float sz = 1.5f * CELL_SIZE;

    // Carved stone stepped dais
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    glColor3fv(stoneColor);
    drawBox(sx - 0.32f, 0.0f, sz - 0.32f, sx + 0.32f, 0.025f, sz + 0.32f);
    drawBox(sx - 0.24f, 0.025f, sz - 0.24f, sx + 0.24f, 0.045f, sz + 0.24f);

    // Glowing runic inlay on dais
    glMaterialfv(GL_FRONT, GL_EMISSION, startEmission);
    glColor3f(0.28f, 0.78f, 1.0f);

    glPushMatrix();
    glTranslatef(sx, 0.052f, sz);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidTorus(0.012, 0.18, 8, 24);
    glRotatef(ctx.animTime * 22.0f, 0.0f, 0.0f, 1.0f);
    glutSolidTorus(0.008, 0.09, 6, 4);
    glPopMatrix();

    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

inline void renderBreadcrumbs(const GameContext& ctx) {
    if (ctx.breadcrumbs.empty()) return;
    glDisable(GL_TEXTURE_2D);

    const GLfloat autoEmission[4]   = { 0.26f, 0.18f, 0.05f, 1.0f };
    const GLfloat manualEmission[4] = { 0.16f, 0.68f, 0.78f, 1.0f };
    const GLfloat noEmission[4]     = { 0.0f, 0.0f, 0.0f, 1.0f };

    for (const Breadcrumb& b : ctx.breadcrumbs) {
        glPushMatrix();
        if (b.manual) {
            glMaterialfv(GL_FRONT, GL_EMISSION, manualEmission);
            glColor3f(0.25f, 0.90f, 1.0f);
            glTranslatef(b.x, 0.012f, b.z);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            glutSolidTorus(0.008, 0.065, 6, 4); // Flat diamond chalk sigil on floor
        } else {
            glMaterialfv(GL_FRONT, GL_EMISSION, autoEmission);
            glColor3f(0.70f, 0.52f, 0.22f);
            glTranslatef(b.x, 0.008f, b.z);
            glScalef(1.0f, 0.35f, 1.0f);
            glutSolidSphere(0.022, 6, 6); // Subtle flat stone pebble
        }
        glPopMatrix();
    }

    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

inline void renderExitDoor(const GameContext& ctx) {
    float x0 = ctx.exitCol * CELL_SIZE;
    float z0 = ctx.exitRow * CELL_SIZE;
    float slide = ctx.doorOpenProgress * CELL_SIZE * 0.92f;

    // Stone doorway jambs & lintel framing the exit
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ctx.texWall);
    glColor3f(0.85f, 0.85f, 0.88f);
    if (ctx.exitHorizontal) {
        drawBox(x0, 0.0f, z0 + 0.28f, x0 + 0.12f, WALL_HEIGHT, z0 + 0.72f);
        drawBox(x0 + CELL_SIZE - 0.12f, 0.0f, z0 + 0.28f, x0 + CELL_SIZE, WALL_HEIGHT, z0 + 0.72f);
        drawBox(x0, WALL_HEIGHT - 0.18f, z0 + 0.26f, x0 + CELL_SIZE, WALL_HEIGHT, z0 + 0.74f);
    } else {
        drawBox(x0 + 0.28f, 0.0f, z0, x0 + 0.72f, WALL_HEIGHT, z0 + 0.12f);
        drawBox(x0 + 0.28f, 0.0f, z0 + CELL_SIZE - 0.12f, x0 + 0.72f, WALL_HEIGHT, z0 + CELL_SIZE);
        drawBox(x0 + 0.26f, WALL_HEIGHT - 0.18f, z0, x0 + 0.74f, WALL_HEIGHT, z0 + CELL_SIZE);
    }

    // Sliding oak & wrought-iron door
    glBindTexture(GL_TEXTURE_2D, ctx.texDoor);
    glColor3f(1.0f, 1.0f, 1.0f);

    if (ctx.exitHorizontal) {
        float dx0 = x0 + slide;
        float dx1 = dx0 + CELL_SIZE;
        drawBox(dx0, 0.0f, z0 + 0.38f, dx1, WALL_HEIGHT - 0.18f, z0 + 0.62f);
    } else {
        float dz0 = z0 + slide;
        float dz1 = dz0 + CELL_SIZE;
        drawBox(x0 + 0.38f, 0.0f, dz0, x0 + 0.62f, WALL_HEIGHT - 0.18f, dz1);
    }

    // Glowing lock / unlock crystal set in lintel
    glDisable(GL_TEXTURE_2D);
    const GLfloat lockEmission[4]   = { 0.85f, 0.15f, 0.10f, 1.0f };
    const GLfloat unlockEmission[4] = { 0.15f, 0.90f, 0.30f, 1.0f };
    const GLfloat noEmission[4]     = { 0.0f, 0.0f, 0.0f, 1.0f };

    if (ctx.exitUnlocked || ctx.keysCollected >= TOTAL_KEYS) {
        glMaterialfv(GL_FRONT, GL_EMISSION, unlockEmission);
        glColor3f(0.2f, 1.0f, 0.35f);
    } else {
        glMaterialfv(GL_FRONT, GL_EMISSION, lockEmission);
        glColor3f(0.95f, 0.2f, 0.15f);
    }

    glPushMatrix();
    glTranslatef(x0 + 0.5f * CELL_SIZE, WALL_HEIGHT - 0.09f, z0 + 0.5f * CELL_SIZE);
    glutSolidSphere(0.065, 10, 10);
    glPopMatrix();

    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

inline void renderWorld(const GameContext& ctx) {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float eyeY = PLAYER_EYE_Y + ctx.bobOffset;
    float yawRad = ctx.yaw * (3.14159265358979323846f / 180.0f);
    float pitchRad = ctx.pitch * (3.14159265358979323846f / 180.0f);

    float lookX = ctx.playerX + std::sin(yawRad) * std::cos(pitchRad);
    float lookY = eyeY + std::sin(pitchRad);
    float lookZ = ctx.playerZ - std::cos(yawRad) * std::cos(pitchRad);

    gluLookAt(ctx.playerX, eyeY, ctx.playerZ,
              lookX, lookY, lookZ,
              0.0f, 1.0f, 0.0f);

    setupLightingAndFog(ctx, eyeY);

    const GLfloat defaultMatDiff[4] = { 0.88f, 0.88f, 0.88f, 1.0f };
    const GLfloat defaultMatSpec[4] = { 0.15f, 0.15f, 0.15f, 1.0f };
    glMaterialfv(GL_FRONT, GL_DIFFUSE,  defaultMatDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, defaultMatSpec);
    glMaterialf(GL_FRONT,  GL_SHININESS, 16.0f);

    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    // 1. Render Floors
    glBindTexture(GL_TEXTURE_2D, ctx.texFloor);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int r = 0; r < ctx.rows; ++r) {
        for (int c = 0; c < ctx.cols; ++c) {
            if (ctx.grid[r][c] == CELL_WALL) continue;
            float x0 = c * CELL_SIZE;
            float x1 = (c + 1) * CELL_SIZE;
            float z0 = r * CELL_SIZE;
            float z1 = (r + 1) * CELL_SIZE;

            glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, 0.0f, z0);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, 0.0f, z1);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, 0.0f, z1);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, 0.0f, z0);
        }
    }
    glEnd();

    // 2. Render Ceilings
    glBindTexture(GL_TEXTURE_2D, ctx.texCeiling);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, -1.0f, 0.0f);
    for (int r = 0; r < ctx.rows; ++r) {
        for (int c = 0; c < ctx.cols; ++c) {
            if (ctx.grid[r][c] == CELL_WALL) continue;
            float x0 = c * CELL_SIZE;
            float x1 = (c + 1) * CELL_SIZE;
            float z0 = r * CELL_SIZE;
            float z1 = (r + 1) * CELL_SIZE;

            glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, WALL_HEIGHT, z0);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, WALL_HEIGHT, z0);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, WALL_HEIGHT, z1);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, WALL_HEIGHT, z1);
        }
    }
    glEnd();

    // 3. Render Stone Brick Walls (only exposed faces bordering walkable cells)
    glBindTexture(GL_TEXTURE_2D, ctx.texWall);
    glBegin(GL_QUADS);
    for (int r = 0; r < ctx.rows; ++r) {
        for (int c = 0; c < ctx.cols; ++c) {
            if (ctx.grid[r][c] != CELL_WALL) continue;

            float x0 = c * CELL_SIZE;
            float x1 = (c + 1) * CELL_SIZE;
            float z0 = r * CELL_SIZE;
            float z1 = (r + 1) * CELL_SIZE;

            // North face (-Z)
            if (r > 0 && ctx.grid[r - 1][c] != CELL_WALL) {
                glNormal3f(0.0f, 0.0f, -1.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, 0.0f, z0);
                glTexCoord2f(1.0f, 0.0f); glVertex3f(x0, 0.0f, z0);
                glTexCoord2f(1.0f, 1.0f); glVertex3f(x0, WALL_HEIGHT, z0);
                glTexCoord2f(0.0f, 1.0f); glVertex3f(x1, WALL_HEIGHT, z0);
            }
            // South face (+Z)
            if (r < ctx.rows - 1 && ctx.grid[r + 1][c] != CELL_WALL) {
                glNormal3f(0.0f, 0.0f, 1.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, 0.0f, z1);
                glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, 0.0f, z1);
                glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, WALL_HEIGHT, z1);
                glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, WALL_HEIGHT, z1);
            }
            // West face (-X)
            if (c > 0 && ctx.grid[r][c - 1] != CELL_WALL) {
                glNormal3f(-1.0f, 0.0f, 0.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, 0.0f, z0);
                glTexCoord2f(1.0f, 0.0f); glVertex3f(x0, 0.0f, z1);
                glTexCoord2f(1.0f, 1.0f); glVertex3f(x0, WALL_HEIGHT, z1);
                glTexCoord2f(0.0f, 1.0f); glVertex3f(x0, WALL_HEIGHT, z0);
            }
            // East face (+X)
            if (c < ctx.cols - 1 && ctx.grid[r][c + 1] != CELL_WALL) {
                glNormal3f(1.0f, 0.0f, 0.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, 0.0f, z1);
                glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, 0.0f, z0);
                glTexCoord2f(1.0f, 1.0f); glVertex3f(x1, WALL_HEIGHT, z0);
                glTexCoord2f(0.0f, 1.0f); glVertex3f(x1, WALL_HEIGHT, z1);
            }
        }
    }
    glEnd();

    // 4. Start Shrine, Breadcrumbs, Exit Door, Keys, and Torches
    renderStartShrine(ctx);
    renderBreadcrumbs(ctx);
    renderExitDoor(ctx);
    renderKeys(ctx);
    renderTorches(ctx);
}

} // namespace Renderer

#endif // MAZE_RENDERER_HPP
