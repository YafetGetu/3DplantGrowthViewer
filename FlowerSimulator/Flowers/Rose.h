#pragma once
#include "Flower.h"

namespace FlowerSim {
class Rose : public Flower {
public:
    Rose(int id, float x, float z) : Flower(id, FlowerSpecies::Rose, x, z) {}
protected:
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;
};
} // namespace FlowerSim
