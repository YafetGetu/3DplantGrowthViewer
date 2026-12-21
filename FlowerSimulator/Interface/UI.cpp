#include "UI.h"
#include "../Flowers/Sunflower.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/freeglut.h>

#include <cstdio>

namespace FlowerSim {

namespace {
enum ButtonId {
    BTN_SPECIES_BASE = 100, // 100..105
    BTN_TOOL_BASE    = 200, // 200..203
    BTN_COLOR_BASE   = 300, // 300..303
    BTN_WATER        = 401,
    BTN_REMOVE       = 402,
    BTN_PAUSE        = 403,
    BTN_SUN_DOWN     = 404,
    BTN_SUN_UP       = 405,
    BTN_ADD_ROCK     = 406,
    BTN_ADD_TREE     = 407,
    BTN_TOGGLE_FENCE = 408,
    BTN_ADD_BUTTERFLY= 409,
    BTN_RESET_CAM    = 410,
    BTN_RESET_GARDEN = 411,
    BTN_SPEED_CYCLE  = 412,
    BTN_DAY_NIGHT    = 413,
    BTN_TOP_VIEW     = 414,
    BTN_FREE_FLY     = 415,
    BTN_MOVE_SUN     = 416,
    BTN_SUN_LEFT     = 417,
    BTN_SUN_RIGHT    = 418
};
} // namespace

void UI::drawRect(float x, float y, float w, float h,
                  float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void UI::drawBorder(float x, float y, float w, float h,
                    float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void UI::drawText(float x, float y, const char* text, void* font,
                  float r, float g, float b) {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; ++c) {
        glutBitmapCharacter(font, *c);
    }
}

void UI::drawProgressBar(float x, float y, float w, float h,
                         float fraction, float r, float g, float b) {
    float f = Anim::clamp01(fraction);
    drawRect(x, y, w, h, 0.14f, 0.17f, 0.20f, 0.95f);
    if (f > 0.005f) {
        drawRect(x + 1.0f, y + 1.0f, (w - 2.0f) * f, h - 2.0f, r, g, b, 0.95f);
    }
    drawBorder(x, y, w, h, 0.36f, 0.42f, 0.48f, 0.85f);
}

void UI::drawButton(const UIButton& btn) const {
    if (btn.active) {
        drawRect(btn.x, btn.y, btn.w, btn.h, 0.20f, 0.48f, 0.32f, 0.95f);
        drawBorder(btn.x, btn.y, btn.w, btn.h, 0.44f, 0.88f, 0.58f, 1.0f);
    } else {
        drawRect(btn.x, btn.y, btn.w, btn.h, 0.16f, 0.20f, 0.24f, 0.90f);
        drawBorder(btn.x, btn.y, btn.w, btn.h, 0.32f, 0.38f, 0.44f, 0.85f);
    }

    float textX = btn.x + 10.0f;
    if (btn.hasBadge) {
        drawRect(btn.x + 8.0f, btn.y + 7.0f, 12.0f, btn.h - 14.0f,
                 btn.badgeColor.r, btn.badgeColor.g, btn.badgeColor.b, 1.0f);
        drawBorder(btn.x + 8.0f, btn.y + 7.0f, 12.0f, btn.h - 14.0f,
                   0.9f, 0.9f, 0.9f, 0.7f);
        textX = btn.x + 28.0f;
    }

    drawText(textX, btn.y + btn.h * 0.5f + 4.0f, btn.label.c_str(),
             GLUT_BITMAP_HELVETICA_12, 0.94f, 0.96f, 0.98f);
}

bool UI::isPointOverUI(int mouseX, int mouseY, int winW, int winH) const {
    float mx = static_cast<float>(mouseX);
    float my = static_cast<float>(mouseY);

    // Top bar
    if (my <= 44.0f) return true;
    // Bottom bar
    if (my >= static_cast<float>(winH - 86)) return true;
    // Left panel
    if (mx <= 214.0f && my >= 52.0f && my <= static_cast<float>(winH - 92)) return true;
    // Right panel
    if (mx >= static_cast<float>(winW - 246) && my >= 52.0f && my <= static_cast<float>(winH - 92)) return true;
    return false;
}

void UI::render(int winW, int winH,
                const UIState& state,
                const Garden& garden,
                const Lighting& lighting,
                const Camera& camera) const {
    buttons_.clear();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(winW), static_cast<double>(winH), 0.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // --- TOP STATUS BAR ---
    drawRect(10.0f, 8.0f, static_cast<float>(winW - 20), 34.0f, 0.08f, 0.11f, 0.14f, 0.84f);
    drawBorder(10.0f, 8.0f, static_cast<float>(winW - 20), 34.0f, 0.28f, 0.35f, 0.42f, 0.8f);
    drawText(22.0f, 29.0f, "3D FLOWER GROWING SIMULATOR", GLUT_BITMAP_HELVETICA_12, 0.62f, 0.92f, 0.72f);

    char topStats[160];
    std::snprintf(topStats, sizeof(topStats),
                  "Plants: %d   |   Sunlight: %d%%   |   Speed: %.1fx   |   %s",
                  garden.getFlowerCount(),
                  static_cast<int>(lighting.getSunlight() * 100.0f + 0.5f),
                  state.simSpeed,
                  state.statusMessage.c_str());
    drawText(245.0f, 29.0f, topStats, GLUT_BITMAP_HELVETICA_12, 0.88f, 0.92f, 0.95f);

    // --- LEFT PANEL: Species & Tools ---
    const float leftX = 10.0f;
    const float leftY = 50.0f;
    const float leftW = 200.0f;
    const float leftH = static_cast<float>(winH) - 146.0f;
    drawRect(leftX, leftY, leftW, leftH, 0.08f, 0.11f, 0.14f, 0.84f);
    drawBorder(leftX, leftY, leftW, leftH, 0.28f, 0.35f, 0.42f, 0.8f);

    drawText(leftX + 12.0f, leftY + 22.0f, "FLOWER SPECIES", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.86f, 0.74f);
    for (int i = 0; i < 6; ++i) {
        FlowerSpecies sp = static_cast<FlowerSpecies>(i);
        const auto& meta = Flower::getMetadata(sp);
        UIButton b;
        b.id = BTN_SPECIES_BASE + i;
        b.x = leftX + 12.0f;
        b.y = leftY + 32.0f + static_cast<float>(i) * 34.0f;
        b.w = leftW - 24.0f;
        b.h = 28.0f;
        b.label = meta.name;
        b.active = (state.activeSpecies == sp);
        b.hasBadge = true;
        b.badgeColor = meta.palette.front();
        buttons_.push_back(b);
        drawButton(b);
    }

    float toolsY = leftY + 252.0f;
    drawText(leftX + 12.0f, toolsY, "GARDENING TOOLS", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.86f, 0.74f);
    const char* toolNames[4] = { "Plant Seed", "Select Plant", "Water Plant", "Remove Plant" };
    for (int i = 0; i < 4; ++i) {
        UIButton b;
        b.id = BTN_TOOL_BASE + i;
        b.x = leftX + 12.0f;
        b.y = toolsY + 10.0f + static_cast<float>(i) * 34.0f;
        b.w = leftW - 24.0f;
        b.h = 28.0f;
        b.label = toolNames[i];
        b.active = (static_cast<int>(state.activeTool) == i);
        buttons_.push_back(b);
        drawButton(b);
    }

    if (leftH > 430.0f) {
        float helpY = leftY + leftH - 74.0f;
        drawText(leftX + 12.0f, helpY, "Controls:", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.72f, 0.78f);
        drawText(leftX + 12.0f, helpY + 16.0f, "Right Drag: Look / Orbit", GLUT_BITMAP_HELVETICA_12, 0.72f, 0.78f, 0.82f);
        drawText(leftX + 12.0f, helpY + 32.0f, "WASD + Q/E: Move 3D", GLUT_BITMAP_HELVETICA_12, 0.72f, 0.78f, 0.82f);
        drawText(leftX + 12.0f, helpY + 48.0f, "F: Free Fly | T: Top View", GLUT_BITMAP_HELVETICA_12, 0.72f, 0.78f, 0.82f);
        drawText(leftX + 12.0f, helpY + 64.0f, "Mid Drag: Vertical/Strafe", GLUT_BITMAP_HELVETICA_12, 0.72f, 0.78f, 0.82f);
    }

    // --- RIGHT PANEL: Selected Flower Info ---
    const float rightW = 232.0f;
    const float rightX = static_cast<float>(winW) - rightW - 10.0f;
    const float rightY = 50.0f;
    const float rightH = leftH;
    drawRect(rightX, rightY, rightW, rightH, 0.08f, 0.11f, 0.14f, 0.84f);
    drawBorder(rightX, rightY, rightW, rightH, 0.28f, 0.35f, 0.42f, 0.8f);

    drawText(rightX + 12.0f, rightY + 22.0f, "SELECTED FLOWER", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.86f, 0.74f);

    const Flower* sel = garden.getSelectedFlower();
    if (!sel) {
        drawText(rightX + 12.0f, rightY + 52.0f, "No flower selected.", GLUT_BITMAP_HELVETICA_12, 0.82f, 0.85f, 0.88f);
        drawText(rightX + 12.0f, rightY + 72.0f, "Click a flower or plant", GLUT_BITMAP_HELVETICA_12, 0.68f, 0.74f, 0.78f);
        drawText(rightX + 12.0f, rightY + 88.0f, "a seed in the soil bed.", GLUT_BITMAP_HELVETICA_12, 0.68f, 0.74f, 0.78f);
    } else {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "%s  (#%d)", sel->getSpeciesName(), sel->getId());
        drawText(rightX + 12.0f, rightY + 50.0f, buf, GLUT_BITMAP_HELVETICA_18, 0.96f, 0.98f, 1.0f);

        std::snprintf(buf, sizeof(buf), "Stage: %s", Anim::stageToString(sel->getStage()));
        drawText(rightX + 12.0f, rightY + 76.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.76f, 0.92f, 0.82f);

        // Growth progress bar
        int growthPct = static_cast<int>(sel->getGrowthProgress() * 100.0f + 0.5f);
        std::snprintf(buf, sizeof(buf), "Growth: %d%%", growthPct);
        drawText(rightX + 12.0f, rightY + 104.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.86f, 0.90f, 0.94f);
        drawProgressBar(rightX + 12.0f, rightY + 112.0f, rightW - 24.0f, 14.0f,
                        sel->getGrowthProgress(), 0.34f, 0.82f, 0.44f);

        // Water level bar
        int waterPct = static_cast<int>(sel->getWaterLevel() * 100.0f + 0.5f);
        std::snprintf(buf, sizeof(buf), "Water: %d%%", waterPct);
        drawText(rightX + 12.0f, rightY + 148.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.86f, 0.90f, 0.94f);
        drawProgressBar(rightX + 12.0f, rightY + 156.0f, rightW - 24.0f, 14.0f,
                        sel->getWaterLevel(), 0.24f, 0.68f, 0.96f);

        if (sel->isPausedByWater()) {
            drawRect(rightX + 12.0f, rightY + 178.0f, rightW - 24.0f, 22.0f, 0.52f, 0.16f, 0.16f, 0.92f);
            drawText(rightX + 20.0f, rightY + 193.0f, "GROWTH PAUSED: NEEDS WATER", GLUT_BITMAP_HELVETICA_12, 1.0f, 0.86f, 0.86f);
        } else if (sel->getGrowthProgress() >= 0.999f) {
            drawRect(rightX + 12.0f, rightY + 178.0f, rightW - 24.0f, 22.0f, 0.16f, 0.42f, 0.24f, 0.92f);
            drawText(rightX + 20.0f, rightY + 193.0f, "STATUS: FULL BLOOM", GLUT_BITMAP_HELVETICA_12, 0.88f, 1.0f, 0.90f);
        } else {
            drawText(rightX + 12.0f, rightY + 193.0f, "Status: Actively Growing", GLUT_BITMAP_HELVETICA_12, 0.72f, 0.86f, 0.76f);
        }

        std::snprintf(buf, sizeof(buf), "Growth Rate: %.3f/s", sel->getGrowthSpeed());
        drawText(rightX + 12.0f, rightY + 222.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.75f, 0.80f, 0.85f);

        if (sel->getSpecies() == FlowerSpecies::Sunflower) {
            const auto* sf = dynamic_cast<const Sunflower*>(sel);
            if (sf && sf->isTrackingSun()) {
                const char* msg = lighting.isNight()
                                      ? "Young head: turning East"
                                      : "Young head: tracking Sun";
                drawText(rightX + 12.0f, rightY + 238.0f, msg,
                         GLUT_BITMAP_HELVETICA_12, 0.98f, 0.86f, 0.36f);
            } else if (sel->getGrowthProgress() >= 0.99f) {
                drawText(rightX + 12.0f, rightY + 238.0f, "Mature head: facing East",
                         GLUT_BITMAP_HELVETICA_12, 0.72f, 0.82f, 0.88f);
            }
        }

        // Color customization swatches
        drawText(rightX + 12.0f, rightY + 252.0f, "PETAL COLOR", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.86f, 0.74f);
        const auto& pal = Flower::getMetadata(sel->getSpecies()).palette;
        for (size_t i = 0; i < pal.size() && i < 4; ++i) {
            UIButton sw;
            sw.id = BTN_COLOR_BASE + static_cast<int>(i);
            sw.x = rightX + 12.0f + static_cast<float>(i) * 48.0f;
            sw.y = rightY + 262.0f;
            sw.w = 40.0f;
            sw.h = 28.0f;
            sw.active = (sel->getColorIndex() == static_cast<int>(i));
            buttons_.push_back(sw);

            drawRect(sw.x, sw.y, sw.w, sw.h, pal[i].r, pal[i].g, pal[i].b, 1.0f);
            if (sw.active) {
                drawBorder(sw.x - 2.0f, sw.y - 2.0f, sw.w + 4.0f, sw.h + 4.0f, 1.0f, 0.95f, 0.35f, 1.0f);
            } else {
                drawBorder(sw.x, sw.y, sw.w, sw.h, 0.25f, 0.28f, 0.32f, 0.9f);
            }
        }
    }

    // --- BOTTOM PANEL: Watering, Sunlight, Decorations, Reset ---
    const float botX = 10.0f;
    const float botY = static_cast<float>(winH) - 82.0f;
    const float botW = static_cast<float>(winW) - 20.0f;
    const float botH = 72.0f;
    drawRect(botX, botY, botW, botH, 0.08f, 0.11f, 0.14f, 0.88f);
    drawBorder(botX, botY, botW, botH, 0.28f, 0.35f, 0.42f, 0.8f);

    float bx = botX + 12.0f;
    float by = botY + 10.0f;
    auto addBottomBtn = [&](int id, const char* label, float w, bool active = false) {
        UIButton b;
        b.id = id;
        b.x = bx;
        b.y = by;
        b.w = w;
        b.h = 26.0f;
        b.label = label;
        b.active = active;
        buttons_.push_back(b);
        drawButton(b);
        bx += w + 8.0f;
    };

    addBottomBtn(BTN_WATER, "Water [W]", 88.0f);
    addBottomBtn(BTN_REMOVE, "Remove [Del]", 98.0f);
    addBottomBtn(BTN_PAUSE, state.simPaused ? "Resume [Spc]" : "Pause [Spc]", 98.0f, state.simPaused);
    addBottomBtn(BTN_SPEED_CYCLE, "Speed x1/2/4", 98.0f, state.simSpeed > 1.1f);
    addBottomBtn(BTN_SUN_DOWN, "Sun -", 56.0f);
    addBottomBtn(BTN_SUN_UP, "Sun +", 56.0f);
    addBottomBtn(BTN_SUN_LEFT, "Sun <-", 64.0f);
    addBottomBtn(BTN_SUN_RIGHT, "Sun ->", 64.0f);
    addBottomBtn(BTN_MOVE_SUN, state.autoMoveSun ? "Stop Sun [M]" : "Move Sun [M]", 104.0f, state.autoMoveSun);
    addBottomBtn(BTN_DAY_NIGHT, lighting.isNight() ? "Day [N]" : "Night [N]", 92.0f, lighting.isNight());

    // Second row of bottom panel: Decorations & Resets
    bx = botX + 12.0f;
    by = botY + 41.0f;
    addBottomBtn(BTN_ADD_ROCK, "+ Rock", 74.0f);
    addBottomBtn(BTN_ADD_TREE, "+ Tree", 74.0f);
    addBottomBtn(BTN_TOGGLE_FENCE, "Fence", 70.0f, garden.getDecorations().isFenceEnabled());
    addBottomBtn(BTN_ADD_BUTTERFLY, "+ Butterfly", 92.0f);
    addBottomBtn(BTN_RESET_CAM, "Reset Cam [R]", 104.0f);
    addBottomBtn(BTN_TOP_VIEW, camera.isTopView() ? "3D View [T]" : "Top View [T]", 98.0f, camera.isTopView());
    addBottomBtn(BTN_FREE_FLY, camera.isFreeFly() ? "Orbit [F]" : "Free Fly [F]", 98.0f, camera.isFreeFly());
    addBottomBtn(BTN_RESET_GARDEN, "Reset Garden", 104.0f);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

bool UI::handleClick(int mouseX, int mouseY, int winW, int winH,
                     UIState& state, Garden& garden, Lighting& lighting,
                     Camera& camera, bool& outResetCamera) const {
    outResetCamera = false;
    float mx = static_cast<float>(mouseX);
    float my = static_cast<float>(mouseY);

    for (const auto& b : buttons_) {
        if (mx >= b.x && mx <= b.x + b.w && my >= b.y && my <= b.y + b.h) {
            if (b.id >= BTN_SPECIES_BASE && b.id < BTN_SPECIES_BASE + 6) {
                state.activeSpecies = static_cast<FlowerSpecies>(b.id - BTN_SPECIES_BASE);
                state.activeTool = GardenTool::Plant;
                state.statusMessage = std::string("Selected ") +
                                      Flower::getMetadata(state.activeSpecies).name +
                                      " - click soil to plant.";
                return true;
            }
            if (b.id >= BTN_TOOL_BASE && b.id < BTN_TOOL_BASE + 4) {
                state.activeTool = static_cast<GardenTool>(b.id - BTN_TOOL_BASE);
                state.statusMessage = std::string("Tool: ") + b.label;
                return true;
            }
            if (b.id >= BTN_COLOR_BASE && b.id < BTN_COLOR_BASE + 4) {
                int idx = b.id - BTN_COLOR_BASE;
                state.activeColorIndex = idx;
                if (garden.setSelectedColorIndex(idx)) {
                    state.statusMessage = "Updated selected flower color.";
                }
                return true;
            }
            switch (b.id) {
                case BTN_WATER:
                    if (garden.waterSelected()) {
                        state.statusMessage = "Watered selected flower.";
                    } else {
                        state.statusMessage = "Select a flower first to water it.";
                    }
                    return true;
                case BTN_REMOVE:
                    if (garden.removeSelected()) {
                        state.statusMessage = "Removed selected flower.";
                    } else {
                        state.statusMessage = "Select a flower first to remove it.";
                    }
                    return true;
                case BTN_PAUSE:
                    state.simPaused = !state.simPaused;
                    state.statusMessage = state.simPaused ? "Simulation paused." : "Simulation resumed.";
                    return true;
                case BTN_SPEED_CYCLE:
                    if (state.simSpeed < 1.5f) state.simSpeed = 2.0f;
                    else if (state.simSpeed < 3.0f) state.simSpeed = 4.0f;
                    else state.simSpeed = 1.0f;
                    state.statusMessage = "Adjusted simulation speed.";
                    return true;
                case BTN_SUN_DOWN:
                    lighting.adjustSunlight(-0.10f);
                    state.statusMessage = lighting.isNight()
                                              ? "Night has fallen - the moon is out."
                                              : "Decreased sunlight.";
                    return true;
                case BTN_SUN_UP:
                    lighting.adjustSunlight(0.10f);
                    state.statusMessage = lighting.isNight()
                                              ? "Still night - the moon is shining."
                                              : "Increased sunlight.";
                    return true;
                case BTN_DAY_NIGHT:
                    lighting.toggleDayNight();
                    state.statusMessage = lighting.isNight()
                                              ? "Night falls - the moon rises."
                                              : "Sunrise - daylight returns.";
                    return true;
                case BTN_MOVE_SUN:
                    state.autoMoveSun = !state.autoMoveSun;
                    if (state.autoMoveSun && lighting.isNight()) {
                        lighting.setSunlight(0.90f);
                    }
                    state.statusMessage = state.autoMoveSun
                                              ? "Sun moving across the sky - young sunflowers track it."
                                              : "Stopped sun movement.";
                    return true;
                case BTN_SUN_LEFT:
                    state.autoMoveSun = false;
                    if (lighting.isNight()) lighting.setSunlight(0.90f);
                    lighting.adjustSunAzimuth(0.12f);
                    state.statusMessage = "Moved sun left (West).";
                    return true;
                case BTN_SUN_RIGHT:
                    state.autoMoveSun = false;
                    if (lighting.isNight()) lighting.setSunlight(0.90f);
                    lighting.adjustSunAzimuth(-0.12f);
                    state.statusMessage = "Moved sun right (East).";
                    return true;
                case BTN_ADD_ROCK:
                    garden.getDecorations().addRock();
                    state.statusMessage = "Added a decorative rock.";
                    return true;
                case BTN_ADD_TREE:
                    garden.getDecorations().addTree();
                    state.statusMessage = "Added a tree.";
                    return true;
                case BTN_TOGGLE_FENCE:
                    garden.getDecorations().toggleFence();
                    state.statusMessage = garden.getDecorations().isFenceEnabled()
                                              ? "Garden fence enabled."
                                              : "Garden fence hidden.";
                    return true;
                case BTN_ADD_BUTTERFLY:
                    garden.getDecorations().addButterfly();
                    state.statusMessage = "Added a butterfly.";
                    return true;
                case BTN_RESET_CAM:
                    outResetCamera = true;
                    state.statusMessage = "Camera reset.";
                    return true;
                case BTN_TOP_VIEW:
                    camera.setTopView(!camera.isTopView());
                    state.statusMessage = camera.isTopView()
                                              ? "Top-down view enabled."
                                              : "3D orbit view restored.";
                    return true;
                case BTN_FREE_FLY:
                    camera.setFreeFly(!camera.isFreeFly());
                    state.statusMessage = camera.isFreeFly()
                                              ? "Free-fly 3D mode: WASD + Q/E to fly, Right-drag to look."
                                              : "Orbit mode restored.";
                    return true;
                case BTN_RESET_GARDEN:
                    garden.resetGarden();
                    state.statusMessage = "Garden reset to starter bed.";
                    return true;
                default:
                    break;
            }
        }
    }
    return isPointOverUI(mouseX, mouseY, winW, winH);
}

} // namespace FlowerSim
