#pragma once
#include "Flower.h"

namespace FlowerSim {
class Sunflower : public Flower {
public:
    Sunflower(int id, float x, float z)
        : Flower(id, FlowerSpecies::Sunflower, x, z), matureAgeSec_(0.0f) {}
    bool isTrackingSun() const;

protected:
    void updateSpeciesBehavior(float dt, float sunlight) override;
    void renderSpecies(float stemT, float leafT, float budT,
                       float bloomT, float timeSec) const override;

private:
    float matureAgeSec_;
};
} // namespace FlowerSim
