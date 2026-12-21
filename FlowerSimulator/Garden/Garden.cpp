#include "Garden.h"

#include <cmath>
#include <limits>

namespace FlowerSim {

Garden::Garden() : nextFlowerId_(1), selectedFlowerId_(-1) {
    seedStarterGarden();
}

void Garden::seedStarterGarden() {
    flowers_.clear();
    selectedFlowerId_ = -1;
    nextFlowerId_ = 1;

    // Plant three starter flowers so the user immediately sees progressive growth
    plantFlower(FlowerSpecies::Rose, -1.6f, -0.4f, 0);
    plantFlower(FlowerSpecies::Sunflower, 0.0f, -0.8f, 0);
    plantFlower(FlowerSpecies::Tulip, 1.6f, 0.3f, 2);

    if (!flowers_.empty()) {
        selectedFlowerId_ = flowers_.front()->getId();
        flowers_.front()->setSelected(true);
    }
}

void Garden::resetGarden() {
    waterParticles_.clear();
    decorations_.resetDefaults();
    seedStarterGarden();
}

bool Garden::plantFlower(FlowerSpecies species, float x, float z,
                         int colorIndex, std::string* outError) {
    if (!Soil::isWithinSoilBounds(x, z)) {
        if (outError) *outError = "Location is outside the soil bed.";
        return false;
    }

    const float minSpacing = 0.48f;
    for (const auto& f : flowers_) {
        float dx = f->getX() - x;
        float dz = f->getZ() - z;
        if (dx * dx + dz * dz < minSpacing * minSpacing) {
            if (outError) *outError = "Too close to another flower.";
            return false;
        }
    }

    auto flower = Flower::create(nextFlowerId_++, species, x, z);
    flower->setColorIndex(colorIndex);
    clearSelection();
    flower->setSelected(true);
    selectedFlowerId_ = flower->getId();
    flowers_.push_back(std::move(flower));
    return true;
}

int Garden::findClosestFlowerIndex(float x, float z, float maxRadius) const {
    float bestDistSq = maxRadius * maxRadius;
    int bestIdx = -1;
    for (size_t i = 0; i < flowers_.size(); ++i) {
        float dx = flowers_[i]->getX() - x;
        float dz = flowers_[i]->getZ() - z;
        float d2 = dx * dx + dz * dz;
        if (d2 <= bestDistSq) {
            bestDistSq = d2;
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

bool Garden::selectFlowerAt(float x, float z, float maxRadius) {
    int idx = findClosestFlowerIndex(x, z, maxRadius);
    clearSelection();
    if (idx < 0) return false;
    flowers_[static_cast<size_t>(idx)]->setSelected(true);
    selectedFlowerId_ = flowers_[static_cast<size_t>(idx)]->getId();
    return true;
}

void Garden::clearSelection() {
    for (auto& f : flowers_) {
        f->setSelected(false);
    }
    selectedFlowerId_ = -1;
}

Flower* Garden::getSelectedFlower() {
    for (auto& f : flowers_) {
        if (f->getId() == selectedFlowerId_) return f.get();
    }
    return nullptr;
}

const Flower* Garden::getSelectedFlower() const {
    for (const auto& f : flowers_) {
        if (f->getId() == selectedFlowerId_) return f.get();
    }
    return nullptr;
}

bool Garden::waterSelected(float amount) {
    Flower* sel = getSelectedFlower();
    if (!sel) return false;
    sel->water(amount);
    waterParticles_.spawnBurst(sel->getX(), sel->getCurrentHeight(), sel->getZ(), 20);
    return true;
}

bool Garden::waterAt(float x, float z, float amount) {
    if (!selectFlowerAt(x, z, 0.70f)) return false;
    return waterSelected(amount);
}

bool Garden::removeSelected() {
    for (size_t i = 0; i < flowers_.size(); ++i) {
        if (flowers_[i]->getId() == selectedFlowerId_) {
            flowers_.erase(flowers_.begin() + static_cast<ptrdiff_t>(i));
            selectedFlowerId_ = -1;
            return true;
        }
    }
    return false;
}

bool Garden::removeAt(float x, float z) {
    if (!selectFlowerAt(x, z, 0.65f)) return false;
    return removeSelected();
}

bool Garden::setSelectedColorIndex(int idx) {
    Flower* sel = getSelectedFlower();
    if (!sel) return false;
    sel->setColorIndex(idx);
    return true;
}

bool Garden::cycleSelectedColor() {
    Flower* sel = getSelectedFlower();
    if (!sel) return false;
    sel->cycleColor();
    return true;
}

void Garden::update(float dt, float sunlight, bool paused,
                    float lightX, float lightY, float lightZ) {
    waterParticles_.update(dt);
    decorations_.update(dt);

    std::vector<Vec3> lavenderTargets;
    for (const auto& f : flowers_) {
        if (f->getSpecies() == FlowerSpecies::Lavender &&
            f->getGrowthProgress() >= 0.55f) {
            lavenderTargets.push_back({ f->getX(), f->getCurrentHeight(), f->getZ() });
        }
        f->setLightPosition(lightX, lightY, lightZ);
    }
    decorations_.setLavenderTargets(lavenderTargets);

    if (paused) return;
    for (auto& f : flowers_) {
        f->update(dt, sunlight);
    }
}

void Garden::render(float timeSec, bool showPlantingGrid,
                    float hoverX, float hoverZ, bool hoverValid,
                    float sunlight, float lightX, float lightY, float lightZ) const {
    soil_.render(showPlantingGrid, hoverX, hoverZ, hoverValid);
    decorations_.render(timeSec, sunlight, lightX, lightY, lightZ);
    for (const auto& f : flowers_) {
        f->render(timeSec);
    }
    waterParticles_.render();
}

} // namespace FlowerSim
