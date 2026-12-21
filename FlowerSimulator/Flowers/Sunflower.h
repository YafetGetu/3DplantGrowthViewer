#pragma once
#include "Flower.h"

namespace FlowerSim {
class Sunflower : public Flower {
public:
    Sunflower(int id, float x, float z) : Flower(id, FlowerSpecies::Sunflower, x, z) {}
protected:
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;
};
} // namespace FlowerSim
