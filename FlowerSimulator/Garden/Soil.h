#pragma once

namespace FlowerSim {

class Soil {
public:
    static constexpr float kHalfWidth = 4.2f;
    static constexpr float kHalfDepth = 3.2f;

    void render(bool showPlantingGrid, float hoverX, float hoverZ, bool hoverValid) const;

    static bool isWithinSoilBounds(float x, float z);
};

} // namespace FlowerSim
