#include "gl_compat.hpp"
#include <cmath>
#include <cstring>
#include <ctime>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

#include "types.hpp"
#include "textures.hpp"
#include "room_gen.hpp"
#include "save_system.hpp"
#include "renderer.hpp"
#include "hud.hpp"

static GameContext g_ctx;
static int g_lastTimeMs = 0;

static void clearInputs() {
    std::memset(g_ctx.keyStates, 0, sizeof(g_ctx.keyStates));
    std::memset(g_ctx.specialKeyStates, 0, sizeof(g_ctx.specialKeyStates));
}

static void centerCursor() {
    glutSetCursor(GLUT_CURSOR_NONE);
    glutWarpPointer(g_ctx.windowWidth / 2, g_ctx.windowHeight / 2);
}

static void setBanner(const std::string& msg, float dur = 3.0f) {
    g_ctx.statusBanner = msg;
    g_ctx.statusTimer = dur;
}

static void triggerFlash(float r, float g, float b, float alpha = 0.55f) {
    g_ctx.flashR = r;
    g_ctx.flashG = g;
    g_ctx.flashB = b;
    g_ctx.flashAlpha = alpha;
}

static void refreshSavePreview() {
    g_ctx.hasSaveFile = SaveSystem::checkSaveExists(g_ctx.savedChapterPreview);
}

static void startNewGame() {
    uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ 0x9E3779B9u;
    g_ctx.health = 100;
    g_ctx.maxHealth = 100;
    g_ctx.score = 0;
    RoomGen::generateChapter(g_ctx, seed, 0, true);
    g_ctx.state = STATE_PARCHMENT; // Start by showing the torn treasure hunt paper!
    clearInputs();
    glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
    setBanner("Read your Torn Parchment [T] to find the true relic!", 3.5f);
}

static void continueSavedGame() {
    if (SaveSystem::loadGame(g_ctx)) {
        g_ctx.state = STATE_PLAYING;
        clearInputs();
        centerCursor();
        setBanner("Resumed saved hunt! Press [T] to review your parchment.", 3.0f);
    } else {
        setBanner("Failed to load save file.", 2.5f);
    }
}

static void resolvePlayerCollisions() {
    // Keep inside room walls
    float maxX = g_ctx.roomHalfW - PLAYER_RADIUS - 0.05f;
    float maxZ = g_ctx.roomHalfD - PLAYER_RADIUS - 0.05f;
    g_ctx.playerX = std::max(-maxX, std::min(maxX, g_ctx.playerX));
    g_ctx.playerZ = std::max(-maxZ, std::min(maxZ, g_ctx.playerZ));

    // Circle-vs-OBB against rotated room props
    for (const RoomProp& p : g_ctx.props) {
        float rad = p.rotY * (3.14159265358979323846f / 180.0f);
        float c = std::cos(rad);
        float s = std::sin(rad);

        float relX = g_ctx.playerX - p.x;
        float relZ = g_ctx.playerZ - p.z;
        float localX = relX * c - relZ * s;
        float localZ = relX * s + relZ * c;

        float cx = std::max(-p.halfW, std::min(localX, p.halfW));
        float cz = std::max(-p.halfD, std::min(localZ, p.halfD));
        float dx = localX - cx;
        float dz = localZ - cz;
        float d2 = dx * dx + dz * dz;

        if (d2 < PLAYER_RADIUS * PLAYER_RADIUS) {
            float d = std::sqrt(d2);
            float pushLX = 0.0f;
            float pushLZ = 0.0f;
            if (d > 0.0001f) {
                float push = PLAYER_RADIUS - d;
                pushLX = (dx / d) * push;
                pushLZ = (dz / d) * push;
            } else {
                pushLZ = PLAYER_RADIUS;
            }
            g_ctx.playerX += pushLX * c + pushLZ * s;
            g_ctx.playerZ += -pushLX * s + pushLZ * c;
        }
    }
}

static void updateLookTarget() {
    float eyeY = PLAYER_EYE_Y + g_ctx.bobOffset;
    float yawRad = g_ctx.yaw * (3.14159265358979323846f / 180.0f);
    float pitchRad = g_ctx.pitch * (3.14159265358979323846f / 180.0f);

    float dirX = std::sin(yawRad) * std::cos(pitchRad);
    float dirY = std::sin(pitchRad);
    float dirZ = -std::cos(yawRad) * std::cos(pitchRad);

    int bestIdx = -1;
    float bestDist = 2.8f;

    for (size_t i = 0; i < g_ctx.objects.size(); ++i) {
        const HuntObject& obj = g_ctx.objects[i];
        if (obj.triggered) continue;

        float vx = obj.x - g_ctx.playerX;
        float vy = obj.y - eyeY;
        float vz = obj.z - g_ctx.playerZ;
        float dist = std::sqrt(vx * vx + vy * vy + vz * vz);
        if (dist > bestDist || dist < 0.1f) continue;

        float dot = (vx * dirX + vy * dirY + vz * dirZ) / dist;
        if (dot > 0.94f) { // Within ~20 degree cone
            bestDist = dist;
            bestIdx = static_cast<int>(i);
        }
    }

    g_ctx.lookedAtObjectIdx = bestIdx;
}

static void inspectLookedAtObject() {
    if (g_ctx.lookedAtObjectIdx < 0) return;
    const HuntObject& obj = g_ctx.objects[g_ctx.lookedAtObjectIdx];
    setBanner(obj.inspectText, 4.5f);
}

static void claimLookedAtObject() {
    if (g_ctx.lookedAtObjectIdx < 0) return;
    HuntObject& obj = g_ctx.objects[g_ctx.lookedAtObjectIdx];
    if (obj.triggered) return;

    obj.triggered = true;
    g_ctx.lookedAtObjectIdx = -1;

    if (obj.isTarget) {
        g_ctx.score += 250 + g_ctx.health;
        triggerFlash(0.25f, 0.95f, 0.45f, 0.65f);

        if (g_ctx.chapterIndex + 1 < g_ctx.totalChapters) {
            int nextChap = g_ctx.chapterIndex + 1;
            RoomGen::generateChapter(g_ctx, g_ctx.runSeed, nextChap, true);
            g_ctx.state = STATE_PARCHMENT;
            clearInputs();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
            setBanner("True Relic Claimed! Next chapter unlocked - read your new parchment!", 4.0f);
        } else {
            g_ctx.state = STATE_VICTORY;
            SaveSystem::clearSave();
            refreshSavePreview();
            clearInputs();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        }
    } else {
        // Close replica trap!
        g_ctx.health = std::max(0, g_ctx.health - 30);
        triggerFlash(0.95f, 0.15f, 0.12f, 0.75f);
        setBanner("SURPRISE TRAP! That was a cursed close replica! (-30 HP)", 3.8f);
        if (g_ctx.health <= 0) {
            g_ctx.state = STATE_GAME_OVER;
            SaveSystem::clearSave();
            refreshSavePreview();
            clearInputs();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        }
    }
}

static void updatePlayer(float dt) {
    float yawRad = g_ctx.yaw * (3.14159265358979323846f / 180.0f);
    float fwdX = std::sin(yawRad);
    float fwdZ = -std::cos(yawRad);
    float rightX = std::cos(yawRad);
    float rightZ = std::sin(yawRad);

    float mf = 0.0f, mr = 0.0f;
    if (g_ctx.keyStates['w'] || g_ctx.keyStates['W'] || g_ctx.specialKeyStates[GLUT_KEY_UP])    mf += 1.0f;
    if (g_ctx.keyStates['s'] || g_ctx.keyStates['S'] || g_ctx.specialKeyStates[GLUT_KEY_DOWN])  mf -= 1.0f;
    if (g_ctx.keyStates['d'] || g_ctx.keyStates['D']) mr += 1.0f;
    if (g_ctx.keyStates['a'] || g_ctx.keyStates['A']) mr -= 1.0f;

    if (g_ctx.specialKeyStates[GLUT_KEY_LEFT])  g_ctx.yaw -= 120.0f * dt;
    if (g_ctx.specialKeyStates[GLUT_KEY_RIGHT]) g_ctx.yaw += 120.0f * dt;

    float mx = fwdX * mf + rightX * mr;
    float mz = fwdZ * mf + rightZ * mr;
    float len = std::sqrt(mx * mx + mz * mz);

    if (len > 0.001f) {
        g_ctx.playerX += (mx / len) * PLAYER_SPEED * dt;
        resolvePlayerCollisions();
        g_ctx.playerZ += (mz / len) * PLAYER_SPEED * dt;
        resolvePlayerCollisions();

        g_ctx.bobTimer += dt * 10.0f;
        g_ctx.bobOffset = std::sin(g_ctx.bobTimer) * 0.028f;
    } else {
        g_ctx.bobOffset *= std::max(0.0f, 1.0f - dt * 10.0f);
    }

    // Check surprise floor traps
    for (FloorTrap& ft : g_ctx.traps) {
        if (ft.sprung) continue;
        float dx = g_ctx.playerX - ft.x;
        float dz = g_ctx.playerZ - ft.z;
        if (dx * dx + dz * dz < ft.radius * ft.radius) {
            ft.sprung = true;
            g_ctx.health = std::max(0, g_ctx.health - 20);
            triggerFlash(0.95f, 0.20f, 0.12f, 0.65f);
            setBanner("FLOOR TRAP! You stepped on a rigged tile! (-20 HP)", 3.2f);
            if (g_ctx.health <= 0) {
                g_ctx.state = STATE_GAME_OVER;
                SaveSystem::clearSave();
                refreshSavePreview();
                clearInputs();
                glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
                return;
            }
        }
    }

    updateLookTarget();
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Renderer::renderWorld(g_ctx);
    HUD::render(g_ctx);
    glutSwapBuffers();
}

static void reshape(int w, int h) {
    g_ctx.windowWidth = std::max(1, w);
    g_ctx.windowHeight = std::max(1, h);
    glViewport(0, 0, g_ctx.windowWidth, g_ctx.windowHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(62.0, static_cast<double>(g_ctx.windowWidth) / g_ctx.windowHeight, 0.05, 40.0);
    glMatrixMode(GL_MODELVIEW);
}

static void updateTimer(int value) {
    (void)value;
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    float dt = static_cast<float>(nowMs - g_lastTimeMs) / 1000.0f;
    g_lastTimeMs = nowMs;
    dt = std::max(0.0f, std::min(0.05f, dt));

    g_ctx.animTime += dt;
    if (g_ctx.statusTimer > 0.0f) g_ctx.statusTimer = std::max(0.0f, g_ctx.statusTimer - dt);
    if (g_ctx.flashAlpha > 0.0f)  g_ctx.flashAlpha  = std::max(0.0f, g_ctx.flashAlpha - dt * 1.1f);

    if (g_ctx.state == STATE_MENU) {
        g_ctx.yaw += 10.0f * dt;
    } else if (g_ctx.state == STATE_PLAYING) {
        updatePlayer(dt);
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateTimer, 0);
}

static void keyboardDown(unsigned char key, int x, int y) {
    (void)x; (void)y;
    g_ctx.keyStates[key] = true;

    if (g_ctx.state == STATE_MENU) {
        if (key == 'n' || key == 'N' || key == 13) {
            startNewGame();
        } else if ((key == 'c' || key == 'C') && g_ctx.hasSaveFile) {
            continueSavedGame();
        } else if (key == 27) {
            exit(0);
        }
        return;
    }

    if (g_ctx.state == STATE_PARCHMENT) {
        if (key == 't' || key == 'T' || key == 27 || key == 13 || key == ' ') {
            g_ctx.state = STATE_PLAYING;
            clearInputs();
            centerCursor();
        }
        return;
    }

    if (g_ctx.state == STATE_PAUSED) {
        if (key == 27 || key == 13) {
            g_ctx.state = STATE_PLAYING;
            clearInputs();
            centerCursor();
        } else if (key == 's' || key == 'S') {
            SaveSystem::saveGame(g_ctx);
            refreshSavePreview();
            g_ctx.state = STATE_MENU;
            clearInputs();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        } else if (key == 'q' || key == 'Q') {
            SaveSystem::saveGame(g_ctx);
            exit(0);
        }
        return;
    }

    if (g_ctx.state == STATE_VICTORY || g_ctx.state == STATE_GAME_OVER) {
        if (key == 'n' || key == 'N' || key == 13) {
            startNewGame();
        } else if (key == 'm' || key == 'M' || key == 27) {
            g_ctx.state = STATE_MENU;
            clearInputs();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        }
        return;
    }

    // STATE_PLAYING
    if (key == 27) {
        g_ctx.state = STATE_PAUSED;
        clearInputs();
        glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
    } else if (key == 't' || key == 'T') {
        g_ctx.state = STATE_PARCHMENT;
        clearInputs();
        glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
    } else if (key == 'i' || key == 'I') {
        inspectLookedAtObject();
    } else if (key == 'e' || key == 'E') {
        claimLookedAtObject();
    }
}

static void keyboardUp(unsigned char key, int x, int y) {
    (void)x; (void)y;
    g_ctx.keyStates[key] = false;
    if (std::isalpha(key)) {
        g_ctx.keyStates[static_cast<unsigned char>(std::tolower(key))] = false;
        g_ctx.keyStates[static_cast<unsigned char>(std::toupper(key))] = false;
    }
}

static void specialDown(int key, int x, int y) {
    (void)x; (void)y;
    if (key >= 0 && key < 256) g_ctx.specialKeyStates[key] = true;
}

static void specialUp(int key, int x, int y) {
    (void)x; (void)y;
    if (key >= 0 && key < 256) g_ctx.specialKeyStates[key] = false;
}

static void mouseClick(int button, int state, int x, int y) {
    (void)x; (void)y;
    if (g_ctx.state != STATE_PLAYING || state != GLUT_DOWN) return;
    if (button == GLUT_LEFT_BUTTON) {
        claimLookedAtObject();
    } else if (button == GLUT_RIGHT_BUTTON) {
        inspectLookedAtObject();
    }
}

static void mouseMove(int x, int y) {
    if (g_ctx.state != STATE_PLAYING) return;
    int cx = g_ctx.windowWidth / 2;
    int cy = g_ctx.windowHeight / 2;
    int dx = x - cx;
    int dy = y - cy;
    if (dx == 0 && dy == 0) return;

    g_ctx.yaw += dx * MOUSE_SENS;
    g_ctx.pitch = std::max(-75.0f, std::min(75.0f, g_ctx.pitch - dy * MOUSE_SENS));
    glutWarpPointer(cx, cy);
}

int main(int argc, char* argv[]) {
    g_ctx.state = STATE_MENU;
    g_ctx.windowWidth = 1024;
    g_ctx.windowHeight = 720;
    g_ctx.health = 100;
    g_ctx.maxHealth = 100;
    g_ctx.score = 0;
    g_ctx.animTime = 0.0f;
    g_ctx.statusTimer = 0.0f;
    g_ctx.flashAlpha = 0.0f;
    g_ctx.ignoreNextWarp = false;
    clearInputs();
    refreshSavePreview();
    RoomGen::generateChapter(g_ctx, 12345u, 0, true);

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(g_ctx.windowWidth, g_ctx.windowHeight);
    glutInitWindowPosition(100, 60);
    glutCreateWindow("Puzzle Hunt: The Torn Parchment");

    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);

    Textures::generateAll(g_ctx);
    glutIgnoreKeyRepeat(1);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutMouseFunc(mouseClick);
    glutPassiveMotionFunc(mouseMove);
    glutMotionFunc(mouseMove);

    g_lastTimeMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, updateTimer, 0);

    glutMainLoop();
    return 0;
}
