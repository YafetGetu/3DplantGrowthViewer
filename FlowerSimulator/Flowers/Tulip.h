#pragma once
#include "Flower.h"

namespace FlowerSim {
class Tulip : public Flower {
public:
    Tulip(int id, float x, float z) : Flower(id, FlowerSpecies::Tulip, x, z) {}
protected:
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;
};
} // namespace FlowerSim
