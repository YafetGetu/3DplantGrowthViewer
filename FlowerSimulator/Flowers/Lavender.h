#pragma once
#include "Flower.h"

namespace FlowerSim {
class Lavender : public Flower {
public:
    Lavender(int id, float x, float z) : Flower(id, FlowerSpecies::Lavender, x, z) {}
protected:
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;
};
} // namespace FlowerSim
