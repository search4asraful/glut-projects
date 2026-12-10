#include "gl_compat.hpp"
#include <algorithm>
#include <cstring>
#include <cstdlib>

#include "types.hpp"
#include "textures.hpp"
#include "maze.hpp"
#include "player.hpp"
#include "renderer.hpp"
#include "hud.hpp"

static GameContext g_ctx;
static int g_lastTimeMs = 0;

static void clearInputStates() {
    std::memset(g_ctx.keyStates, 0, sizeof(g_ctx.keyStates));
    std::memset(g_ctx.specialKeyStates, 0, sizeof(g_ctx.specialKeyStates));
    g_ctx.shiftHeld = false;
}

static void centerCursorForPlay() {
    glutSetCursor(GLUT_CURSOR_NONE);
    g_ctx.ignoreNextWarp = true;
    glutWarpPointer(g_ctx.windowWidth / 2, g_ctx.windowHeight / 2);
}

static void startLevel(int levelIndex, bool resetTotalTime) {
    if (resetTotalTime) {
        g_ctx.totalTimeElapsed = 0.0f;
    }
    Maze::generateLevel(g_ctx, levelIndex);
    g_ctx.state = STATE_PLAYING;
    clearInputStates();
    centerCursorForPlay();

    char msg[64];
    std::snprintf(msg, sizeof(msg), "Level %d: %s - Find 3 Keys!",
                  LEVEL_CONFIGS[levelIndex].levelNumber,
                  LEVEL_CONFIGS[levelIndex].name);
    Player::setPrompt(g_ctx, msg, 3.0f);
}

static void initContext() {
    g_ctx.state = STATE_MENU;
    g_ctx.currentLevel = 0;
    g_ctx.menuSelectedLevel = 0;
    g_ctx.showMinimap = true;
    g_ctx.showFullMap = false;
    g_ctx.windowWidth = 1024;
    g_ctx.windowHeight = 720;
    g_ctx.ignoreNextWarp = false;
    g_ctx.animTime = 0.0f;
    g_ctx.totalTimeElapsed = 0.0f;
    g_ctx.bestTimes[0] = -1.0f;
    g_ctx.bestTimes[1] = -1.0f;
    g_ctx.bestTimes[2] = -1.0f;
    clearInputStates();

    // Generate Level 1 in background for menu backdrop
    Maze::generateLevel(g_ctx, 0);
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Renderer::renderWorld(g_ctx);
    HUD::render(g_ctx);
    glutSwapBuffers();
}

static void reshape(int w, int h) {
    if (w <= 0) w = 1;
    if (h <= 0) h = 1;
    g_ctx.windowWidth = w;
    g_ctx.windowHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double aspect = static_cast<double>(w) / static_cast<double>(h);
    gluPerspective(62.0, aspect, 0.05, 50.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void updateTimer(int value) {
    (void)value;
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    float dt = static_cast<float>(nowMs - g_lastTimeMs) / 1000.0f;
    g_lastTimeMs = nowMs;

    // Clamp dt to prevent collision tunneling on frame drops
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;

    g_ctx.animTime += dt;

    if (g_ctx.state == STATE_MENU) {
        // Gentle idle camera pan for menu backdrop
        g_ctx.yaw += 8.0f * dt;
        if (g_ctx.yaw >= 360.0f) g_ctx.yaw -= 360.0f;
    } else if (g_ctx.state == STATE_PLAYING) {
        g_ctx.timeRemaining -= dt;
        g_ctx.totalTimeElapsed += dt;
        g_ctx.levelTimeElapsed += dt;

        if (g_ctx.promptTimer > 0.0f) {
            g_ctx.promptTimer = std::max(0.0f, g_ctx.promptTimer - dt);
        }

        if (g_ctx.timeRemaining <= 0.0f) {
            g_ctx.timeRemaining = 0.0f;
            g_ctx.state = STATE_GAME_OVER;
            clearInputStates();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        } else {
            Player::update(g_ctx, dt);
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateTimer, 0);
}

static void keyboardDown(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    g_ctx.keyStates[key] = true;
    g_ctx.shiftHeld = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;

    if (key == 27) { // ESC
        if (g_ctx.state == STATE_PLAYING) {
            g_ctx.showFullMap = false;
            g_ctx.state = STATE_PAUSED;
            clearInputStates();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        } else if (g_ctx.state == STATE_PAUSED) {
            g_ctx.state = STATE_PLAYING;
            clearInputStates();
            centerCursorForPlay();
        } else if (g_ctx.state == STATE_MENU) {
            exit(0);
        }
        return;
    }

    if (g_ctx.state == STATE_MENU) {
        if (key >= '1' && key <= '3') {
            g_ctx.menuSelectedLevel = key - '1';
        } else if (key == 13 || key == ' ') {
            startLevel(g_ctx.menuSelectedLevel, true);
        }
        return;
    }

    if (g_ctx.state == STATE_PAUSED) {
        if (key == 13) { // ENTER -> resume
            g_ctx.state = STATE_PLAYING;
            clearInputStates();
            centerCursorForPlay();
        } else if (key == 'r' || key == 'R') {
            startLevel(g_ctx.currentLevel, false);
        } else if (key == 'b' || key == 'B') {
            g_ctx.state = STATE_MENU;
            clearInputStates();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        }
        return;
    }

    if (g_ctx.state == STATE_VICTORY || g_ctx.state == STATE_GAME_OVER) {
        if (key == 13 || key == 'r' || key == 'R') {
            if (g_ctx.state == STATE_VICTORY) {
                startLevel(0, true);
            } else {
                startLevel(g_ctx.currentLevel, false);
            }
        } else if (key == 'b' || key == 'B') {
            g_ctx.state = STATE_MENU;
            clearInputStates();
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        }
        return;
    }

    // STATE_PLAYING hotkeys
    if (key == 'm' || key == 'M') {
        g_ctx.showMinimap = !g_ctx.showMinimap;
    } else if (key == 9) { // TAB -> Expanded Tactical Map
        g_ctx.showFullMap = !g_ctx.showFullMap;
    } else if (key == 'f' || key == 'F') {
        Player::placeManualMarker(g_ctx);
    } else if (key == 'q' || key == 'Q') {
        Player::triggerSonar(g_ctx);
    } else if (key == 'r' || key == 'R') {
        startLevel(g_ctx.currentLevel, false);
    }
}

static void keyboardUp(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    g_ctx.keyStates[key] = false;
    g_ctx.shiftHeld = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
}

static void specialDown(int key, int x, int y) {
    (void)x;
    (void)y;
    if (key >= 0 && key < 256) {
        g_ctx.specialKeyStates[key] = true;
    }
#ifdef GLUT_KEY_SHIFT_L
    if (key == GLUT_KEY_SHIFT_L || key == GLUT_KEY_SHIFT_R) {
        g_ctx.shiftHeld = true;
    } else
#endif
    {
        g_ctx.shiftHeld = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
    }

    if (g_ctx.state == STATE_MENU) {
        if (key == GLUT_KEY_UP) {
            g_ctx.menuSelectedLevel = (g_ctx.menuSelectedLevel + 2) % 3;
        } else if (key == GLUT_KEY_DOWN) {
            g_ctx.menuSelectedLevel = (g_ctx.menuSelectedLevel + 1) % 3;
        }
    }
}

static void specialUp(int key, int x, int y) {
    (void)x;
    (void)y;
    if (key >= 0 && key < 256) {
        g_ctx.specialKeyStates[key] = false;
    }
#ifdef GLUT_KEY_SHIFT_L
    if (key == GLUT_KEY_SHIFT_L || key == GLUT_KEY_SHIFT_R) {
        g_ctx.shiftHeld = false;
    } else
#endif
    {
        g_ctx.shiftHeld = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
    }
}

static void handleMouseLook(int x, int y) {
    if (g_ctx.state != STATE_PLAYING) return;

    int centerX = g_ctx.windowWidth / 2;
    int centerY = g_ctx.windowHeight / 2;

    if (g_ctx.ignoreNextWarp) {
        g_ctx.ignoreNextWarp = false;
        return;
    }

    int dx = x - centerX;
    int dy = y - centerY;
    if (dx == 0 && dy == 0) return;

    g_ctx.yaw += static_cast<float>(dx) * MOUSE_SENS;
    if (g_ctx.yaw >= 360.0f) g_ctx.yaw -= 360.0f;
    if (g_ctx.yaw < 0.0f) g_ctx.yaw += 360.0f;

    g_ctx.pitch -= static_cast<float>(dy) * MOUSE_SENS;
    if (g_ctx.pitch > 80.0f) g_ctx.pitch = 80.0f;
    if (g_ctx.pitch < -80.0f) g_ctx.pitch = -80.0f;

    g_ctx.ignoreNextWarp = true;
    glutWarpPointer(centerX, centerY);
}

static void initOpenGL() {
    glClearColor(0.03f, 0.04f, 0.07f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);

    Textures::generateAll(g_ctx);
}

int main(int argc, char* argv[]) {
    initContext();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(g_ctx.windowWidth, g_ctx.windowHeight);
    glutInitWindowPosition(100, 60);
    glutCreateWindow("Labyrinth Escape 3D");

    initOpenGL();
    glutIgnoreKeyRepeat(1);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutPassiveMotionFunc(handleMouseLook);
    glutMotionFunc(handleMouseLook);

    g_lastTimeMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, updateTimer, 0);

    glutMainLoop();
    return EXIT_SUCCESS;
}
