#pragma once

#include "../Flowers/Flower.h"
#include "../Garden/Garden.h"
#include "../Graphics/Camera.h"
#include "../Graphics/Lighting.h"

#include <string>
#include <vector>

namespace FlowerSim {

enum class GardenTool {
    Plant = 0,
    Select = 1,
    Water = 2,
    Remove = 3
};

struct UIState {
    FlowerSpecies activeSpecies = FlowerSpecies::Rose;
    GardenTool activeTool = GardenTool::Plant;
    int activeColorIndex = 0;
    bool simPaused = false;
    bool autoMoveSun = false;
    float simSpeed = 1.0f;
    std::string statusMessage = "Select a species and click the soil bed to plant.";
};

struct UIButton {
    int id = 0;
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    std::string label;
    bool active = false;
    ColorRGB badgeColor{0.5f, 0.5f, 0.5f};
    bool hasBadge = false;
};

class UI {
public:
    void render(int winW, int winH,
                const UIState& state,
                const Garden& garden,
                const Lighting& lighting,
                const Camera& camera) const;

    // Returns true if the click hit a UI element (consumed)
    bool handleClick(int mouseX, int mouseY, int winW, int winH,
                     UIState& state, Garden& garden, Lighting& lighting,
                     Camera& camera, bool& outResetCamera) const;

    // Returns true if mouse is over any HUD panel
    bool isPointOverUI(int mouseX, int mouseY, int winW, int winH) const;

private:
    mutable std::vector<UIButton> buttons_;

    static void drawRect(float x, float y, float w, float h,
                         float r, float g, float b, float a);
    static void drawBorder(float x, float y, float w, float h,
                           float r, float g, float b, float a);
    static void drawText(float x, float y, const char* text, void* font,
                         float r, float g, float b);
    static void drawProgressBar(float x, float y, float w, float h,
                                float fraction, float r, float g, float b);
    void drawButton(const UIButton& btn) const;
};

} // namespace FlowerSim
