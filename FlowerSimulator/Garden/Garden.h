#pragma once

#include "../Flowers/Flower.h"
#include "../Graphics/Animation.h"
#include "Decorations.h"
#include "Soil.h"

#include <memory>
#include <string>
#include <vector>

namespace FlowerSim {

class Garden {
public:
    Garden();

    void update(float dt, float sunlight, bool paused,
                float lightX = -12.0f, float lightY = 12.0f, float lightZ = -17.0f);
    void render(float timeSec, bool showPlantingGrid,
                float hoverX, float hoverZ, bool hoverValid,
                float sunlight = 0.78f,
                float lightX = 12.0f, float lightY = 12.0f, float lightZ = 7.0f) const;

    bool plantFlower(FlowerSpecies species, float x, float z,
                     int colorIndex = 0, std::string* outError = nullptr);
    bool selectFlowerAt(float x, float z, float maxRadius = 0.60f);
    void clearSelection();

    bool waterSelected(float amount = 0.45f);
    bool waterAt(float x, float z, float amount = 0.45f);
    bool removeSelected();
    bool removeAt(float x, float z);
    bool setSelectedColorIndex(int idx);
    bool cycleSelectedColor();

    void resetGarden();

    Flower* getSelectedFlower();
    const Flower* getSelectedFlower() const;
    int getFlowerCount() const { return static_cast<int>(flowers_.size()); }
    const std::vector<std::unique_ptr<Flower>>& getFlowers() const { return flowers_; }

    Decorations& getDecorations() { return decorations_; }
    const Decorations& getDecorations() const { return decorations_; }

private:
    int nextFlowerId_;
    int selectedFlowerId_;
    std::vector<std::unique_ptr<Flower>> flowers_;
    Soil soil_;
    Decorations decorations_;
    WaterParticleSystem waterParticles_;

    int findClosestFlowerIndex(float x, float z, float maxRadius) const;
    void seedStarterGarden();
};

} // namespace FlowerSim
