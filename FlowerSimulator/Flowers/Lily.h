#pragma once
#include "Flower.h"

namespace FlowerSim {
class Lily : public Flower {
public:
    Lily(int id, float x, float z) : Flower(id, FlowerSpecies::Lily, x, z) {}
protected:
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;
};
} // namespace FlowerSim
