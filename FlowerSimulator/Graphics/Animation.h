#pragma once

#include <string>
#include <vector>

namespace FlowerSim {

enum class GrowthStage {
    Seed = 0,
    Sprouting = 1,
    Growing = 2,
    Budding = 3,
    Blooming = 4
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct ColorRGB {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
};

namespace Anim {
    float clampf(float v, float lo, float hi);
    float clamp01(float v);
    float lerpf(float a, float b, float t);
    float smoothstep(float edge0, float edge1, float x);
    float remapClamped(float value, float inMin, float inMax);
    float easeOutCubic(float t);
    float easeOutBack(float t);

    GrowthStage stageFromProgress(float progress);
    const char* stageToString(GrowthStage stage);

    // Computes gentle wind sway angles (degrees) around X and Z axes
    void computeWindSway(float timeSec, float phase, float strength,
                         float& outAngleX, float& outAngleZ);
}

struct WaterDroplet {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    float life = 0.0f;
    float maxLife = 1.0f;
};

class WaterParticleSystem {
public:
    void spawnBurst(float targetX, float targetY, float targetZ, int count = 18);
    void update(float dt);
    void render() const;
    void clear();

private:
    std::vector<WaterDroplet> droplets_;
};

} // namespace FlowerSim
