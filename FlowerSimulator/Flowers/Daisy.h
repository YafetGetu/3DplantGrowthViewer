#pragma once
#include "Flower.h"

namespace FlowerSim {
class Daisy : public Flower {
public:
    Daisy(int id, float x, float z) : Flower(id, FlowerSpecies::Daisy, x, z) {}
protected:
    float getTargetOpenFactor(float sunlight) const override;
    float getOpenCloseRate() const override { return 0.50f; }
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;
};
} // namespace FlowerSim
