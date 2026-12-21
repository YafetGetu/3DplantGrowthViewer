#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/freeglut.h>

#include "Garden/Garden.h"
#include "Garden/Soil.h"
#include "Graphics/Camera.h"
#include "Graphics/Lighting.h"
#include "Interface/UI.h"

#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>

namespace {

int gWinWidth = 1280;
int gWinHeight = 760;

FlowerSim::Camera gCamera;
FlowerSim::Lighting gLighting;
FlowerSim::Garden gGarden;
FlowerSim::UI gUI;
FlowerSim::UIState gUIState;

bool gRightDragging = false;
bool gMiddleDragging = false;
int gLastMouseX = 0;
int gLastMouseY = 0;

bool gKeyHeld[256] = {};

float gHoverX = 0.0f;
float gHoverZ = 0.0f;
bool gHoverValid = false;

int gLastTimeMs = 0;
float gSimTimeSec = 0.0f;

void setup3DMatrices() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double aspect = (gWinHeight > 0) ? static_cast<double>(gWinWidth) / static_cast<double>(gWinHeight) : 1.0;
    gluPerspective(55.0, aspect, 0.1, 120.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gCamera.apply();
}

void updateHoverFromScreen(int x, int y) {
    if (gUI.isPointOverUI(x, y, gWinWidth, gWinHeight)) {
        gHoverValid = false;
        return;
    }
    setup3DMatrices();
    float gx = 0.0f, gz = 0.0f;
    if (gCamera.screenToGround(x, y, 0.0f, gx, gz) && FlowerSim::Soil::isWithinSoilBounds(gx, gz)) {
        gHoverX = gx;
        gHoverZ = gz;
        gHoverValid = true;
    } else {
        gHoverValid = false;
    }
}

void displayCallback() {
    gLighting.apply();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    setup3DMatrices();
    gLighting.renderStars();

    float lightX = 0.0f, lightY = 0.0f, lightZ = 0.0f;
    gLighting.getCelestialPosition(lightX, lightY, lightZ);

    bool showGrid = (gUIState.activeTool == FlowerSim::GardenTool::Plant);
    gGarden.render(gSimTimeSec, showGrid, gHoverX, gHoverZ, gHoverValid,
                   gLighting.getSunlight(), lightX, lightY, lightZ);

    // Draw the sun/moon last so cloud layers cannot hide the light source.
    gLighting.renderSun();

    gUI.render(gWinWidth, gWinHeight, gUIState, gGarden, gLighting, gCamera);

    glutSwapBuffers();
}

void reshapeCallback(int w, int h) {
    gWinWidth = (w > 1) ? w : 1;
    gWinHeight = (h > 1) ? h : 1;
    glViewport(0, 0, gWinWidth, gWinHeight);
}

void timerCallback(int /*value*/) {
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    float dt = static_cast<float>(nowMs - gLastTimeMs) * 0.001f;
    gLastTimeMs = nowMs;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;

    gSimTimeSec += dt;

    // Continuous 3D camera movement (WASD + Q/E vertical)
    float moveFwd = (gKeyHeld['w'] || gKeyHeld['W'] ? 1.0f : 0.0f) -
                    (gKeyHeld['s'] || gKeyHeld['S'] ? 1.0f : 0.0f);
    float moveRgt = (gKeyHeld['d'] || gKeyHeld['D'] ? 1.0f : 0.0f) -
                    (gKeyHeld['a'] || gKeyHeld['A'] ? 1.0f : 0.0f);
    float moveUp  = (gKeyHeld['e'] || gKeyHeld['E'] ? 1.0f : 0.0f) -
                    (gKeyHeld['q'] || gKeyHeld['Q'] ? 1.0f : 0.0f);
    gCamera.setMoveInput(moveFwd, moveRgt, moveUp);
    gCamera.update(dt);

    if (gUIState.autoMoveSun && !gUIState.simPaused) {
        static float sSunDir = 1.0f;
        float nextAz = gLighting.getSunAzimuth() + sSunDir * 0.12f * dt * gUIState.simSpeed;
        if (nextAz >= 1.0f) { nextAz = 1.0f; sSunDir = -1.0f; }
        if (nextAz <= 0.0f) { nextAz = 0.0f; sSunDir = 1.0f; }
        gLighting.setSunAzimuth(nextAz);
    }

    float lightX = 0.0f, lightY = 0.0f, lightZ = 0.0f;
    gLighting.getCelestialPosition(lightX, lightY, lightZ);
    gGarden.update(dt * gUIState.simSpeed, gLighting.getSunlight(), gUIState.simPaused,
                   lightX, lightY, lightZ);

    glutPostRedisplay();
    glutTimerFunc(16, timerCallback, 0);
}

void handleGardenLeftClick(int x, int y) {
    setup3DMatrices();
    float gx = 0.0f, gz = 0.0f;
    if (!gCamera.screenToGround(x, y, 0.0f, gx, gz)) {
        return;
    }

    std::string err;
    switch (gUIState.activeTool) {
        case FlowerSim::GardenTool::Plant:
            if (gGarden.plantFlower(gUIState.activeSpecies, gx, gz, gUIState.activeColorIndex, &err)) {
                gUIState.statusMessage = std::string("Planted ") +
                                         FlowerSim::Flower::getMetadata(gUIState.activeSpecies).name + ".";
            } else {
                // If clicking right on an existing flower, select it instead
                if (gGarden.selectFlowerAt(gx, gz, 0.45f)) {
                    gUIState.statusMessage = "Selected existing flower.";
                } else {
                    gUIState.statusMessage = err;
                }
            }
            break;

        case FlowerSim::GardenTool::Select:
            if (gGarden.selectFlowerAt(gx, gz)) {
                const auto* sel = gGarden.getSelectedFlower();
                gUIState.statusMessage = std::string("Selected ") + (sel ? sel->getSpeciesName() : "flower") + ".";
            } else {
                gGarden.clearSelection();
                gUIState.statusMessage = "Cleared selection.";
            }
            break;

        case FlowerSim::GardenTool::Water:
            if (gGarden.waterAt(gx, gz)) {
                gUIState.statusMessage = "Watered flower.";
            } else {
                gUIState.statusMessage = "No flower near click to water.";
            }
            break;

        case FlowerSim::GardenTool::Remove:
            if (gGarden.removeAt(gx, gz)) {
                gUIState.statusMessage = "Removed flower.";
            } else {
                gUIState.statusMessage = "No flower near click to remove.";
            }
            break;
    }
}

void mouseCallback(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        bool resetCam = false;
        if (gUI.handleClick(x, y, gWinWidth, gWinHeight, gUIState, gGarden, gLighting, gCamera, resetCam)) {
            if (resetCam) gCamera.reset();
            glutPostRedisplay();
            return;
        }
        handleGardenLeftClick(x, y);
        glutPostRedisplay();
        return;
    }

    if (button == GLUT_RIGHT_BUTTON) {
        gRightDragging = (state == GLUT_DOWN);
        gLastMouseX = x;
        gLastMouseY = y;
    } else if (button == GLUT_MIDDLE_BUTTON) {
        gMiddleDragging = (state == GLUT_DOWN);
        gLastMouseX = x;
        gLastMouseY = y;
    } else if (button == 3 && state == GLUT_DOWN) {
        gCamera.zoom(-0.7f);
        glutPostRedisplay();
    } else if (button == 4 && state == GLUT_DOWN) {
        gCamera.zoom(0.7f);
        glutPostRedisplay();
    }
}

void motionCallback(int x, int y) {
    int dx = x - gLastMouseX;
    int dy = y - gLastMouseY;
    gLastMouseX = x;
    gLastMouseY = y;

    if (gRightDragging) {
        float pitchDelta = static_cast<float>(gCamera.isFreeFly() ? -dy : dy) * 0.35f;
        gCamera.orbit(static_cast<float>(-dx) * 0.45f, pitchDelta);
        glutPostRedisplay();
    } else if (gMiddleDragging) {
        if (gCamera.isFreeFly()) {
            gCamera.pan(static_cast<float>(-dy) * 0.02f, static_cast<float>(-dx) * 0.02f);
        } else {
            gCamera.pan(0.0f, static_cast<float>(-dx) * 0.02f, static_cast<float>(-dy) * 0.02f);
        }
        glutPostRedisplay();
    }
}

void passiveMotionCallback(int x, int y) {
    updateHoverFromScreen(x, y);
}

void mouseWheelCallback(int /*wheel*/, int direction, int /*x*/, int /*y*/) {
    gCamera.zoom(direction > 0 ? -0.7f : 0.7f);
    glutPostRedisplay();
}

void keyboardCallback(unsigned char key, int /*x*/, int /*y*/) {
    gKeyHeld[key] = true;
    gCamera.setMoveBoost((glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0);

    if (key >= '1' && key <= '6') {
        gUIState.activeSpecies = static_cast<FlowerSim::FlowerSpecies>(key - '1');
        gUIState.activeTool = FlowerSim::GardenTool::Plant;
        gUIState.statusMessage = std::string("Selected ") +
                                 FlowerSim::Flower::getMetadata(gUIState.activeSpecies).name + ".";
        glutPostRedisplay();
        return;
    }

    switch (key) {
        case 'f': case 'F':
            gCamera.setFreeFly(!gCamera.isFreeFly());
            gUIState.statusMessage = gCamera.isFreeFly()
                                         ? "Free-fly 3D mode: WASD + Q/E to fly, Right-drag to look."
                                         : "Orbit mode restored.";
            break;
        case 'c': case 'C':
            if (gGarden.cycleSelectedColor()) gUIState.statusMessage = "Changed flower color.";
            break;
        case 'x': case 'X': case 127: // Delete
            if (gGarden.removeSelected()) gUIState.statusMessage = "Removed selected flower.";
            break;
        case 'r': case 'R':
            gCamera.reset();
            gUIState.statusMessage = "Camera reset.";
            break;
        case 't': case 'T':
            gCamera.setTopView(!gCamera.isTopView());
            gUIState.statusMessage = gCamera.isTopView()
                                         ? "Top-down view enabled."
                                         : "3D orbit view restored.";
            break;
        case ' ':
            gUIState.simPaused = !gUIState.simPaused;
            gUIState.statusMessage = gUIState.simPaused ? "Simulation paused." : "Simulation resumed.";
            break;
        case '+': case '=':
            gLighting.adjustSunlight(0.10f);
            gUIState.statusMessage = gLighting.isNight()
                                         ? "Dimming toward night - the moon will appear."
                                         : "Brightening daylight.";
            break;
        case '-': case '_':
            gLighting.adjustSunlight(-0.10f);
            gUIState.statusMessage = gLighting.isNight()
                                         ? "Night has fallen - the moon is out."
                                         : "Dimming the sunlight.";
            break;
        case 'n': case 'N':
            gLighting.toggleDayNight();
            gUIState.statusMessage = gLighting.isNight()
                                         ? "Night falls - the moon rises."
                                         : "Sunrise - daylight returns.";
            break;
        case 'm': case 'M':
            gUIState.autoMoveSun = !gUIState.autoMoveSun;
            if (gUIState.autoMoveSun && gLighting.isNight()) {
                gLighting.setSunlight(0.90f);
            }
            gUIState.statusMessage = gUIState.autoMoveSun
                                         ? "Sun moving across the sky - young sunflowers track it."
                                         : "Stopped sun movement.";
            break;
        case 27: // Escape
            glutLeaveMainLoop();
            return;
        default:
            break;
    }
    glutPostRedisplay();
}

void keyboardUpCallback(unsigned char key, int /*x*/, int /*y*/) {
    gKeyHeld[key] = false;
    // Also clear opposite case in case Shift state changed while key was held
    if (key >= 'a' && key <= 'z') gKeyHeld[key - 'a' + 'A'] = false;
    if (key >= 'A' && key <= 'Z') gKeyHeld[key - 'A' + 'a'] = false;
    gCamera.setMoveBoost((glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0);
}

void specialKeysCallback(int key, int /*x*/, int /*y*/) {
    switch (key) {
        case GLUT_KEY_LEFT:  gCamera.orbit(-6.0f, 0.0f); break;
        case GLUT_KEY_RIGHT: gCamera.orbit(6.0f, 0.0f); break;
        case GLUT_KEY_UP:    gCamera.orbit(0.0f, 4.0f); break;
        case GLUT_KEY_DOWN:  gCamera.orbit(0.0f, -4.0f); break;
        default: break;
    }
    glutPostRedisplay();
}

} // namespace

int main(int argc, char** argv) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(gWinWidth, gWinHeight);
    glutCreateWindow("3D Interactive Flower Growing Simulator");

    glEnable(GL_DEPTH_TEST);
    gLighting.init();

    gLastTimeMs = glutGet(GLUT_ELAPSED_TIME);

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
    glutPassiveMotionFunc(passiveMotionCallback);
    glutMouseWheelFunc(mouseWheelCallback);
    glutKeyboardFunc(keyboardCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialKeysCallback);
    glutTimerFunc(16, timerCallback, 0);

    glutMainLoop();
    return 0;
}
