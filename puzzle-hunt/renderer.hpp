#ifndef PUZZLE_HUNT_RENDERER_HPP
#define PUZZLE_HUNT_RENDERER_HPP

#include "gl_compat.hpp"
#include <cmath>
#include <algorithm>
#include "types.hpp"

namespace Renderer {

inline void drawBox(float x0, float y0, float z0, float x1, float y1, float z1, float uvScale = 1.0f) {
    glBegin(GL_QUADS);
    // +Z
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z1);
    glTexCoord2f(uvScale, 0); glVertex3f(x1, y0, z1);
    glTexCoord2f(uvScale, uvScale); glVertex3f(x1, y1, z1);
    glTexCoord2f(0, uvScale); glVertex3f(x0, y1, z1);
    // -Z
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0); glVertex3f(x1, y0, z0);
    glTexCoord2f(uvScale, 0); glVertex3f(x0, y0, z0);
    glTexCoord2f(uvScale, uvScale); glVertex3f(x0, y1, z0);
    glTexCoord2f(0, uvScale); glVertex3f(x1, y1, z0);
    // -X
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z0);
    glTexCoord2f(uvScale, 0); glVertex3f(x0, y0, z1);
    glTexCoord2f(uvScale, uvScale); glVertex3f(x0, y1, z1);
    glTexCoord2f(0, uvScale); glVertex3f(x0, y1, z0);
    // +X
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(x1, y0, z1);
    glTexCoord2f(uvScale, 0); glVertex3f(x1, y0, z0);
    glTexCoord2f(uvScale, uvScale); glVertex3f(x1, y1, z0);
    glTexCoord2f(0, uvScale); glVertex3f(x1, y1, z1);
    // +Y
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(x0, y1, z1);
    glTexCoord2f(uvScale, 0); glVertex3f(x1, y1, z1);
    glTexCoord2f(uvScale, uvScale); glVertex3f(x1, y1, z0);
    glTexCoord2f(0, uvScale); glVertex3f(x0, y1, z0);
    // -Y
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z0);
    glTexCoord2f(uvScale, 0); glVertex3f(x1, y0, z0);
    glTexCoord2f(uvScale, uvScale); glVertex3f(x1, y0, z1);
    glTexCoord2f(0, uvScale); glVertex3f(x0, y0, z1);
    glEnd();
}

inline void setMaterialSpec(float r, float g, float b, float shininess) {
    const GLfloat spec[4] = { r, g, b, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT, GL_SHININESS, shininess);
}

inline void setupRoomLighting(const GameContext& ctx) {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    float flicker = 1.0f + 0.035f * std::sin(ctx.animTime * 9.5f) + 0.02f * std::cos(ctx.animTime * 17.0f);

    if (ctx.roomCategory == ROOM_REGULAR) {
        const GLfloat fogCol[4] = { 0.05f, 0.035f, 0.025f, 1.0f };
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogfv(GL_FOG_COLOR, fogCol);
        glFogf(GL_FOG_DENSITY, 0.042f);

        const GLfloat amb[4] = { 0.22f, 0.18f, 0.14f, 1.0f };
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);

        const GLfloat l0Pos[4] = { 0.0f, 2.80f, 0.0f, 1.0f };
        const GLfloat l0Dif[4] = { 1.0f * flicker, 0.82f * flicker, 0.56f * flicker, 1.0f };
        const GLfloat l0Spc[4] = { 0.85f, 0.70f, 0.45f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, l0Pos);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, l0Dif);
        glLightfv(GL_LIGHT0, GL_SPECULAR, l0Spc);
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.50f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.06f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.02f);
    } else {
        const GLfloat fogCol[4] = { 0.02f, 0.028f, 0.055f, 1.0f };
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogfv(GL_FOG_COLOR, fogCol);
        glFogf(GL_FOG_DENSITY, 0.068f);

        const GLfloat amb[4] = { 0.13f, 0.16f, 0.25f, 1.0f };
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);

        const GLfloat l0Pos[4] = { 0.0f, 2.80f, 0.0f, 1.0f };
        const GLfloat l0Dif[4] = { 0.52f * flicker, 0.68f * flicker, 0.96f * flicker, 1.0f };
        const GLfloat l0Spc[4] = { 0.55f, 0.70f, 0.95f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, l0Pos);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, l0Dif);
        glLightfv(GL_LIGHT0, GL_SPECULAR, l0Spc);
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.55f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.075f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.025f);
    }

    // Player brass oil-lantern light
    const GLfloat l1Pos[4] = { ctx.playerX, PLAYER_EYE_Y + ctx.bobOffset, ctx.playerZ, 1.0f };
    const GLfloat l1Dif[4] = { 0.78f, 0.65f, 0.44f, 1.0f };
    const GLfloat l1Spc[4] = { 0.50f, 0.42f, 0.28f, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, l1Pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, l1Dif);
    glLightfv(GL_LIGHT1, GL_SPECULAR, l1Spc);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.60f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.14f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.09f);
}

inline void renderFramedPainting(const GameContext& ctx, float x, float y, float z, float rotY,
                                 float w, float h, float artR, float artG, float artB) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    // Gilt outer frame
    glDisable(GL_TEXTURE_2D);
    setMaterialSpec(0.6f, 0.5f, 0.2f, 32.0f);
    glColor3f(0.58f, 0.46f, 0.20f);
    drawBox(-w * 0.5f - 0.06f, -h * 0.5f - 0.06f, 0.0f, w * 0.5f + 0.06f, h * 0.5f + 0.06f, 0.04f);

    // Dark recessed mat
    glColor3f(0.14f, 0.12f, 0.10f);
    drawBox(-w * 0.5f, -h * 0.5f, 0.03f, w * 0.5f, h * 0.5f, 0.045f);

    // Oil canvas
    setMaterialSpec(0.08f, 0.08f, 0.08f, 8.0f);
    glColor3f(artR, artG, artB);
    drawBox(-w * 0.5f + 0.05f, -h * 0.5f + 0.05f, 0.04f, w * 0.5f - 0.05f, h * 0.5f - 0.05f, 0.052f);

    // Subtle landscape horizon / celestial motif inside canvas
    glColor3f(artR * 1.45f, artG * 1.35f, artB * 1.25f);
    drawBox(-w * 0.36f, -0.02f, 0.052f, w * 0.36f, h * 0.26f, 0.056f);
    (void)ctx;
    glPopMatrix();
}

inline void renderRoomShell(const GameContext& ctx) {
    float hw = ctx.roomHalfW;
    float hd = ctx.roomHalfD;
    float h  = ctx.roomHeight;

    setMaterialSpec(0.12f, 0.10f, 0.08f, 12.0f);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    // Aged Oak Plank Floor
    glBindTexture(GL_TEXTURE_2D, ctx.texFloor);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(-hw, 0, -hd);
    glTexCoord2f(0, 4); glVertex3f(-hw, 0,  hd);
    glTexCoord2f(4, 4); glVertex3f( hw, 0,  hd);
    glTexCoord2f(4, 0); glVertex3f( hw, 0, -hd);
    glEnd();

    // Central Woven Persian Rug
    setMaterialSpec(0.03f, 0.03f, 0.03f, 4.0f);
    glBindTexture(GL_TEXTURE_2D, ctx.texRug);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0); glVertex3f(-2.65f, 0.006f, -2.45f);
    glTexCoord2f(0, 1); glVertex3f(-2.65f, 0.006f,  2.45f);
    glTexCoord2f(1, 1); glVertex3f( 2.65f, 0.006f,  2.45f);
    glTexCoord2f(1, 0); glVertex3f( 2.65f, 0.006f, -2.45f);
    glEnd();

    // Coffered Timber Ceiling
    glBindTexture(GL_TEXTURE_2D, ctx.texCeiling);
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    glTexCoord2f(0, 0); glVertex3f(-hw, h, -hd);
    glTexCoord2f(3, 0); glVertex3f( hw, h, -hd);
    glTexCoord2f(3, 3); glVertex3f( hw, h,  hd);
    glTexCoord2f(0, 3); glVertex3f(-hw, h,  hd);
    glEnd();

    // Four Wainscoted Damask Walls
    glBindTexture(GL_TEXTURE_2D, ctx.texWall);
    glBegin(GL_QUADS);
    // North (-Z)
    glNormal3f(0, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(-hw, 0, -hd);
    glTexCoord2f(4, 0); glVertex3f( hw, 0, -hd);
    glTexCoord2f(4, 1); glVertex3f( hw, h, -hd);
    glTexCoord2f(0, 1); glVertex3f(-hw, h, -hd);
    // South (+Z)
    glNormal3f(0, 0, -1);
    glTexCoord2f(0, 0); glVertex3f( hw, 0, hd);
    glTexCoord2f(4, 0); glVertex3f(-hw, 0, hd);
    glTexCoord2f(4, 1); glVertex3f(-hw, h, hd);
    glTexCoord2f(0, 1); glVertex3f( hw, h, hd);
    // West (-X)
    glNormal3f(1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(-hw, 0,  hd);
    glTexCoord2f(4, 0); glVertex3f(-hw, 0, -hd);
    glTexCoord2f(4, 1); glVertex3f(-hw, h, -hd);
    glTexCoord2f(0, 1); glVertex3f(-hw, h,  hd);
    // East (+X)
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0, 0); glVertex3f(hw, 0, -hd);
    glTexCoord2f(4, 0); glVertex3f(hw, 0,  hd);
    glTexCoord2f(4, 1); glVertex3f(hw, h,  hd);
    glTexCoord2f(0, 1); glVertex3f(hw, h, -hd);
    glEnd();

    // Architectural Trim: Baseboards, Crown Molding, Corner Pilasters, Ceiling Beams
    glBindTexture(GL_TEXTURE_2D, ctx.texWood);
    glColor3f(0.88f, 0.85f, 0.80f);
    // Baseboards
    drawBox(-hw, 0.0f, -hd, hw, 0.14f, -hd + 0.04f);
    drawBox(-hw, 0.0f, hd - 0.04f, hw, 0.14f, hd);
    drawBox(-hw, 0.0f, -hd, -hw + 0.04f, 0.14f, hd);
    drawBox(hw - 0.04f, 0.0f, -hd, hw, 0.14f, hd);
    // Crown molding
    drawBox(-hw, h - 0.12f, -hd, hw, h, -hd + 0.05f);
    drawBox(-hw, h - 0.12f, hd - 0.05f, hw, h, hd);
    drawBox(-hw, h - 0.12f, -hd, -hw + 0.05f, h, hd);
    drawBox(hw - 0.05f, h - 0.12f, -hd, hw, h, hd);
    // Corner pilasters
    drawBox(-hw, 0.0f, -hd, -hw + 0.16f, h, -hd + 0.16f);
    drawBox(hw - 0.16f, 0.0f, -hd, hw, h, -hd + 0.16f);
    drawBox(-hw, 0.0f, hd - 0.16f, -hw + 0.16f, h, hd);
    drawBox(hw - 0.16f, 0.0f, hd - 0.16f, hw, h, hd);
    // Overhead timber beams
    drawBox(-hw, h - 0.16f, -1.85f, hw, h, -1.65f);
    drawBox(-hw, h - 0.16f,  1.65f, hw, h,  1.85f);

    // Heavy Paneled Oak Door on South Wall (+Z)
    glColor3f(0.75f, 0.68f, 0.60f);
    drawBox(-0.62f, 0.0f, hd - 0.07f, 0.62f, 2.28f, hd);
    glColor3f(0.55f, 0.48f, 0.42f);
    drawBox(-0.52f, 0.08f, hd - 0.09f, 0.52f, 2.18f, hd - 0.04f);
    // Brass door handle & lockplate
    glDisable(GL_TEXTURE_2D);
    setMaterialSpec(0.8f, 0.7f, 0.3f, 48.0f);
    glColor3f(0.76f, 0.62f, 0.24f);
    drawBox(0.35f, 0.92f, hd - 0.11f, 0.42f, 1.12f, hd - 0.08f);

    // Tall Mullioned Window on North Wall (-Z)
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ctx.texWood);
    glColor3f(0.65f, 0.58f, 0.52f);
    drawBox(-0.92f, 1.05f, -hd, 0.92f, 2.75f, -hd + 0.06f);
    // Moonlit / twilight glass pane
    glDisable(GL_TEXTURE_2D);
    const GLfloat winEm[4] = {
        ctx.roomCategory == ROOM_MYSTERY ? 0.10f : 0.14f,
        ctx.roomCategory == ROOM_MYSTERY ? 0.16f : 0.15f,
        ctx.roomCategory == ROOM_MYSTERY ? 0.30f : 0.20f,
        1.0f
    };
    const GLfloat noEm[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, winEm);
    glColor3f(0.18f, 0.24f, 0.36f);
    drawBox(-0.80f, 1.15f, -hd + 0.03f, 0.80f, 2.65f, -hd + 0.05f);
    glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
    // Window mullions
    glColor3f(0.24f, 0.18f, 0.14f);
    drawBox(-0.03f, 1.15f, -hd + 0.04f, 0.03f, 2.65f, -hd + 0.07f);
    drawBox(-0.80f, 1.88f, -hd + 0.04f, 0.80f, 1.94f, -hd + 0.07f);

    // Framed Oil Paintings on West (-X) and East (+X) walls
    renderFramedPainting(ctx, -hw + 0.01f, 1.95f, -1.7f,  90.0f, 0.95f, 0.70f, 0.22f, 0.18f, 0.15f);
    renderFramedPainting(ctx, -hw + 0.01f, 1.95f,  2.1f,  90.0f, 0.80f, 0.65f, 0.16f, 0.22f, 0.26f);
    renderFramedPainting(ctx,  hw - 0.01f, 1.95f, -1.7f, -90.0f, 0.95f, 0.70f, 0.26f, 0.16f, 0.14f);
    renderFramedPainting(ctx,  hw - 0.01f, 1.95f,  2.1f, -90.0f, 0.80f, 0.65f, 0.18f, 0.22f, 0.18f);

    // Multi-tiered Wrought-Iron & Brass Chandelier
    setMaterialSpec(0.75f, 0.62f, 0.28f, 40.0f);
    glColor3f(0.32f, 0.26f, 0.18f);
    glPushMatrix();
    glTranslatef(0.0f, h - 0.48f, 0.0f);
    glRotatef(-90.0f, 1, 0, 0);
    drawSolidCylinder(0.024, 0.48, 8, 1);
    glPopMatrix();

    glColor3f(0.55f, 0.44f, 0.20f);
    glPushMatrix();
    glTranslatef(0.0f, h - 0.50f, 0.0f);
    glRotatef(-90.0f, 1, 0, 0);
    glutSolidTorus(0.024, 0.42, 8, 24);
    glPopMatrix();

    const GLfloat flameEm[4] = { 0.98f, 0.72f, 0.25f, 1.0f };
    for (int i = 0; i < 6; ++i) {
        float ang = i * (3.1415926f / 3.0f);
        float cx = std::cos(ang) * 0.42f;
        float cz = std::sin(ang) * 0.42f;
        // Wax candle taper
        glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
        glColor3f(0.88f, 0.84f, 0.74f);
        glPushMatrix();
        glTranslatef(cx, h - 0.48f, cz);
        glRotatef(-90.0f, 1, 0, 0);
        drawSolidCylinder(0.018, 0.12, 8, 1);
        glPopMatrix();
        // Candle flame
        glMaterialfv(GL_FRONT, GL_EMISSION, flameEm);
        glColor3f(1.0f, 0.86f, 0.42f);
        glPushMatrix();
        glTranslatef(cx, h - 0.34f, cz);
        glScalef(0.7f, 1.4f, 0.7f);
        glutSolidSphere(0.024, 8, 8);
        glPopMatrix();
    }
    glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
}

inline void renderProp(const GameContext& ctx, const RoomProp& p) {
    glPushMatrix();
    glTranslatef(p.x, 0.0f, p.z);
    glRotatef(p.rotY, 0.0f, 1.0f, 0.0f);

    setMaterialSpec(0.22f, 0.18f, 0.14f, 18.0f);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ctx.texWood);
    glColor3f(1.0f, 1.0f, 1.0f);

    switch (p.kind) {
        case PROP_DESK: {
            // Beveled tabletop & apron with drawers
            drawBox(-0.70f, 0.72f, -0.40f, 0.70f, 0.78f, 0.40f);
            drawBox(-0.62f, 0.56f, -0.34f, 0.62f, 0.72f, 0.34f);
            // 4 legs
            drawBox(-0.62f, 0.0f, -0.32f, -0.54f, 0.56f, -0.24f);
            drawBox( 0.54f, 0.0f, -0.32f,  0.62f, 0.56f, -0.24f);
            drawBox(-0.62f, 0.0f,  0.24f, -0.54f, 0.56f,  0.32f);
            drawBox( 0.54f, 0.0f,  0.24f,  0.62f, 0.56f,  0.32f);
            // Green leather writing blotter & stacked books
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.14f, 0.28f, 0.18f);
            drawBox(-0.28f, 0.781f, -0.20f, 0.28f, 0.788f, 0.20f);
            glColor3f(0.45f, 0.14f, 0.14f);
            drawBox(-0.56f, 0.78f, -0.24f, -0.34f, 0.83f, -0.06f);
            glColor3f(0.18f, 0.24f, 0.38f);
            drawBox(-0.54f, 0.83f, -0.22f, -0.36f, 0.87f, -0.08f);
            // Brass drawer pulls
            glColor3f(0.76f, 0.62f, 0.24f);
            drawBox(-0.36f, 0.63f, 0.34f, -0.26f, 0.66f, 0.36f);
            drawBox( 0.26f, 0.63f, 0.34f,  0.36f, 0.66f, 0.36f);
            break;
        }
        case PROP_ALCHEMY_TABLE: {
            // Heavy timber frame & cross-stretcher
            drawBox(-0.64f, 0.0f, -0.32f, -0.56f, 0.74f,  0.32f);
            drawBox( 0.56f, 0.0f, -0.32f,  0.64f, 0.74f,  0.32f);
            drawBox(-0.56f, 0.18f, -0.04f,  0.56f, 0.24f,  0.04f);
            // Dark slate worktop
            glBindTexture(GL_TEXTURE_2D, ctx.texMetal);
            glColor3f(0.46f, 0.48f, 0.52f);
            drawBox(-0.72f, 0.74f, -0.40f, 0.72f, 0.82f, 0.40f);
            // Glass retorts & brass stand
            glDisable(GL_TEXTURE_2D);
            setMaterialSpec(0.8f, 0.8f, 0.85f, 64.0f);
            glColor3f(0.22f, 0.62f, 0.45f);
            glPushMatrix();
            glTranslatef(-0.48f, 0.88f, -0.18f);
            glutSolidSphere(0.065, 12, 12);
            glPopMatrix();
            glColor3f(0.35f, 0.46f, 0.78f);
            glPushMatrix();
            glTranslatef(0.48f, 0.88f, 0.18f);
            glutSolidSphere(0.055, 12, 12);
            glPopMatrix();
            // Mortar
            glColor3f(0.60f, 0.58f, 0.55f);
            drawBox(0.36f, 0.82f, -0.24f, 0.50f, 0.90f, -0.10f);
            break;
        }
        case PROP_CHEST: {
            drawBox(-0.46f, 0.0f, -0.30f, 0.46f, 0.42f, 0.30f);
            glColor3f(0.82f, 0.76f, 0.68f);
            drawBox(-0.48f, 0.42f, -0.32f, 0.48f, 0.56f, 0.32f);
            // Iron straps & brass lockplate
            glBindTexture(GL_TEXTURE_2D, ctx.texMetal);
            glColor3f(0.35f, 0.36f, 0.38f);
            drawBox(-0.38f, 0.0f, -0.33f, -0.32f, 0.57f, 0.33f);
            drawBox( 0.32f, 0.0f, -0.33f,  0.38f, 0.57f, 0.33f);
            glDisable(GL_TEXTURE_2D);
            setMaterialSpec(0.8f, 0.7f, 0.3f, 48.0f);
            glColor3f(0.76f, 0.62f, 0.24f);
            drawBox(-0.07f, 0.34f, 0.31f, 0.07f, 0.46f, 0.34f);
            break;
        }
        case PROP_PEDESTAL: {
            glBindTexture(GL_TEXTURE_2D, ctx.texMarble);
            setMaterialSpec(0.45f, 0.45f, 0.45f, 32.0f);
            glColor3f(0.90f, 0.88f, 0.85f);
            drawBox(-0.32f, 0.0f, -0.32f, 0.32f, 0.12f, 0.32f);
            drawBox(-0.24f, 0.12f, -0.24f, 0.24f, 0.20f, 0.24f);
            drawBox(-0.17f, 0.20f, -0.17f, 0.17f, 0.84f, 0.17f);
            drawBox(-0.28f, 0.84f, -0.28f, 0.28f, 0.96f, 0.28f);
            // Brass inlay ring
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.74f, 0.60f, 0.24f);
            drawBox(-0.29f, 0.90f, -0.29f, 0.29f, 0.92f, 0.29f);
            break;
        }
        case PROP_GLOBE: {
            // Stand & turned legs
            drawBox(-0.28f, 0.0f, -0.28f, 0.28f, 0.12f, 0.28f);
            drawBox(-0.22f, 0.12f, -0.22f, 0.22f, 0.92f, 0.22f);
            // Brass meridian & terrestrial globe
            glDisable(GL_TEXTURE_2D);
            setMaterialSpec(0.7f, 0.6f, 0.3f, 40.0f);
            glColor3f(0.72f, 0.58f, 0.24f);
            glPushMatrix();
            glTranslatef(0.24f, 1.12f, 0.0f);
            glutSolidTorus(0.014, 0.18, 8, 24);
            glColor3f(0.20f, 0.38f, 0.52f);
            glutSolidSphere(0.155, 16, 16);
            glPopMatrix();
            break;
        }
        case PROP_TELESCOPE: {
            // Pedestal stand
            drawBox(-0.28f, 0.0f, -0.28f, 0.28f, 0.14f, 0.28f);
            drawBox(-0.22f, 0.14f, -0.22f, 0.22f, 1.05f, 0.22f);
            // Stepped brass refractor tube
            glDisable(GL_TEXTURE_2D);
            setMaterialSpec(0.85f, 0.72f, 0.32f, 56.0f);
            glColor3f(0.78f, 0.64f, 0.24f);
            glPushMatrix();
            glTranslatef(0.22f, 1.24f, 0.0f);
            glRotatef(-28.0f, 1.0f, 0.0f, 0.0f);
            drawSolidCylinder(0.058, 0.42, 12, 2);
            glTranslatef(0.0f, 0.0f, 0.42f);
            drawSolidCylinder(0.036, 0.18, 10, 2);
            glPopMatrix();
            break;
        }
        case PROP_CLOCK: {
            // Longcase body & stepped crown
            drawBox(-0.32f, 0.0f, -0.26f, 0.32f, 0.22f, 0.26f);
            drawBox(-0.26f, 0.22f, -0.22f, 0.26f, 1.82f, 0.22f);
            drawBox(-0.32f, 1.82f, -0.26f, 0.32f, 1.98f, 0.26f);
            // Brass pendulum bob & dial face
            glDisable(GL_TEXTURE_2D);
            setMaterialSpec(0.8f, 0.7f, 0.35f, 48.0f);
            glColor3f(0.78f, 0.64f, 0.24f);
            glPushMatrix();
            glTranslatef(0.0f, 0.85f + std::sin(ctx.animTime * 2.5f) * 0.02f, 0.23f);
            glutSolidSphere(0.065, 10, 10);
            glPopMatrix();
            glColor3f(0.92f, 0.88f, 0.76f);
            glPushMatrix();
            glTranslatef(0.0f, 1.56f, 0.23f);
            drawSolidCylinder(0.15, 0.02, 16, 1);
            glPopMatrix();
            break;
        }
        case PROP_BOOKSHELF: {
            drawBox(-0.70f, 0.0f, -0.24f, 0.70f, 1.90f, 0.24f);
            glDisable(GL_TEXTURE_2D);
            for (int row = 0; row < 4; ++row) {
                float sy = 0.24f + row * 0.40f;
                glColor3f(row % 2 == 0 ? 0.42f : 0.20f, 0.16f, row % 2 == 0 ? 0.14f : 0.28f);
                drawBox(-0.60f, sy, 0.04f, 0.60f, sy + 0.26f, 0.25f);
            }
            break;
        }
    }

    glPopMatrix();
}

inline void renderHuntObjects(const GameContext& ctx) {
    glDisable(GL_TEXTURE_2D);
    setMaterialSpec(0.90f, 0.82f, 0.45f, 64.0f);
    const GLfloat noEm[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

    for (size_t i = 0; i < ctx.objects.size(); ++i) {
        const HuntObject& obj = ctx.objects[i];
        if (obj.triggered) continue;

        bool isLookedAt = (static_cast<int>(i) == ctx.lookedAtObjectIdx);

        GLfloat em[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        if (obj.variantTint == 0) {
            glColor3f(0.95f, 0.78f, 0.28f);
            em[0] = 0.22f; em[1] = 0.16f; em[2] = 0.03f;
        } else if (obj.variantTint == 1) {
            glColor3f(0.74f, 0.78f, 0.84f);
            em[0] = 0.05f; em[1] = 0.07f; em[2] = 0.12f;
        } else {
            glColor3f(0.70f, 0.54f, 0.40f);
            em[0] = 0.08f; em[1] = 0.05f; em[2] = 0.03f;
        }

        if (isLookedAt) {
            em[0] += 0.22f; em[1] += 0.20f; em[2] += 0.12f;
        }
        glMaterialfv(GL_FRONT, GL_EMISSION, em);

        float bob = std::sin(ctx.animTime * 2.2f + static_cast<float>(i)) * 0.018f;
        glPushMatrix();
        glTranslatef(obj.x, obj.y + bob, obj.z);
        glRotatef(ctx.animTime * 28.0f, 0.0f, 1.0f, 0.0f);

        switch (obj.kind) {
            case ART_ASTROLABE:
                glutSolidTorus(0.014, 0.11, 10, 22);
                glRotatef(90.0f, 0, 1, 0);
                glutSolidTorus(0.011, 0.085, 8, 18);
                glutSolidSphere(0.025, 10, 10);
                break;
            case ART_CHALICE:
                glPushMatrix();
                glRotatef(-90.0f, 1, 0, 0);
                glutSolidCone(0.070, 0.09, 14, 2);
                glTranslatef(0, 0, 0.07f);
                drawSolidCylinder(0.020, 0.08, 10, 1);
                glTranslatef(0, 0, 0.13f);
                glRotatef(180.0f, 1, 0, 0);
                glutSolidCone(0.085, 0.11, 14, 2);
                glPopMatrix();
                break;
            case ART_CHRONO:
                drawSolidCylinder(0.095, 0.032, 16, 1);
                glutSolidTorus(0.014, 0.105, 8, 18);
                break;
            case ART_VIAL:
                glPushMatrix();
                glRotatef(-90.0f, 1, 0, 0);
                drawSolidCylinder(0.050, 0.14, 12, 2);
                glTranslatef(0, 0, 0.14f);
                drawSolidCylinder(0.028, 0.035, 10, 1);
                glPopMatrix();
                break;
            case ART_COMPASS:
                glutSolidTorus(0.018, 0.095, 10, 18);
                drawSolidCylinder(0.085, 0.025, 14, 1);
                glScalef(0.14f, 0.035f, 0.025f);
                glutSolidCube(1.0);
                break;
            case ART_CRYSTAL:
                glScalef(0.075f, 0.15f, 0.075f);
                glutSolidOctahedron();
                break;
        }
        glPopMatrix();
    }

    glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
}

inline void renderFloorTraps(const GameContext& ctx) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ctx.texMetal);
    setMaterialSpec(0.35f, 0.35f, 0.35f, 24.0f);

    for (const FloorTrap& ft : ctx.traps) {
        glPushMatrix();
        glTranslatef(ft.x, 0.008f, ft.z);
        if (ft.sprung) {
            glColor3f(0.55f, 0.16f, 0.14f);
            drawBox(-0.29f, 0.0f, -0.29f, 0.29f, 0.016f, 0.29f);
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.45f, 0.45f, 0.48f);
            for (int sx = -1; sx <= 1; sx += 2) {
                for (int sz = -1; sz <= 1; sz += 2) {
                    glPushMatrix();
                    glTranslatef(sx * 0.14f, 0.016f, sz * 0.14f);
                    glRotatef(-90.0f, 1, 0, 0);
                    glutSolidCone(0.025, 0.12, 8, 1);
                    glPopMatrix();
                }
            }
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, ctx.texMetal);
        } else {
            // Subtle recessed pressure flagstone
            glColor3f(0.36f, 0.34f, 0.32f);
            drawBox(-0.27f, 0.0f, -0.27f, 0.27f, 0.012f, 0.27f);
        }
        glPopMatrix();
    }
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

    gluLookAt(ctx.playerX, eyeY, ctx.playerZ, lookX, lookY, lookZ, 0.0f, 1.0f, 0.0f);

    setupRoomLighting(ctx);
    renderRoomShell(ctx);

    for (const RoomProp& p : ctx.props) {
        renderProp(ctx, p);
    }
    renderFloorTraps(ctx);
    renderHuntObjects(ctx);
}

} // namespace Renderer

#endif // PUZZLE_HUNT_RENDERER_HPP
