#include "Animation.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace FlowerSim {
namespace Anim {

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

float clamp01(float v) {
    return clampf(v, 0.0f, 1.0f);
}

float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

float smoothstep(float edge0, float edge1, float x) {
    if (edge1 <= edge0) return (x >= edge1) ? 1.0f : 0.0f;
    float t = clamp01((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

float remapClamped(float value, float inMin, float inMax) {
    return smoothstep(inMin, inMax, value);
}

float easeOutCubic(float t) {
    float u = 1.0f - clamp01(t);
    return 1.0f - u * u * u;
}

float easeOutBack(float t) {
    float x = clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float xm1 = x - 1.0f;
    return 1.0f + c3 * xm1 * xm1 * xm1 + c1 * xm1 * xm1;
}

GrowthStage stageFromProgress(float progress) {
    float p = clamp01(progress);
    if (p < 0.15f) return GrowthStage::Seed;
    if (p < 0.35f) return GrowthStage::Sprouting;
    if (p < 0.65f) return GrowthStage::Growing;
    if (p < 0.85f) return GrowthStage::Budding;
    return GrowthStage::Blooming;
}

const char* stageToString(GrowthStage stage) {
    switch (stage) {
        case GrowthStage::Seed:      return "Seed";
        case GrowthStage::Sprouting: return "Sprouting";
        case GrowthStage::Growing:   return "Growing";
        case GrowthStage::Budding:   return "Budding";
        case GrowthStage::Blooming:  return "Blooming";
    }
    return "Unknown";
}

void computeWindSway(float timeSec, float phase, float strength,
                     float& outAngleX, float& outAngleZ) {
    float primary = std::sin(timeSec * 1.6f + phase);
    float gust = 0.4f * std::sin(timeSec * 2.9f + phase * 1.7f);
    float cross = std::cos(timeSec * 1.2f + phase * 0.8f);
    outAngleX = (primary + gust) * 3.5f * strength;
    outAngleZ = cross * 2.2f * strength;
}

} // namespace Anim

static float randUnit() {
    return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
}

void WaterParticleSystem::spawnBurst(float targetX, float targetY, float targetZ, int count) {
    for (int i = 0; i < count; ++i) {
        WaterDroplet d;
        float angle = randUnit() * 6.2831853f;
        float radius = 0.05f + randUnit() * 0.25f;
        d.x = targetX + std::cos(angle) * radius;
        d.z = targetZ + std::sin(angle) * radius;
        d.y = targetY + 0.9f + randUnit() * 0.7f;
        d.vx = std::cos(angle) * (0.08f + randUnit() * 0.15f);
        d.vz = std::sin(angle) * (0.08f + randUnit() * 0.15f);
        d.vy = -0.8f - randUnit() * 0.7f;
        d.maxLife = 0.65f + randUnit() * 0.45f;
        d.life = d.maxLife;
        droplets_.push_back(d);
    }
}

void WaterParticleSystem::update(float dt) {
    if (dt <= 0.0f) return;
    for (size_t i = 0; i < droplets_.size();) {
        WaterDroplet& d = droplets_[i];
        d.x += d.vx * dt;
        d.y += d.vy * dt;
        d.z += d.vz * dt;
        d.vy -= 3.2f * dt;
        d.life -= dt;
        if (d.life <= 0.0f || d.y < 0.02f) {
            droplets_[i] = droplets_.back();
            droplets_.pop_back();
        } else {
            ++i;
        }
    }
}

void WaterParticleSystem::render() const {
    if (droplets_.empty()) return;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    GLUquadric* quad = gluNewQuadric();
    for (const auto& d : droplets_) {
        float alpha = Anim::clamp01(d.life / d.maxLife);
        glColor4f(0.32f, 0.72f, 0.98f, alpha * 0.88f);
        glPushMatrix();
        glTranslatef(d.x, d.y, d.z);
        glScalef(0.85f, 1.35f, 0.85f);
        gluSphere(quad, 0.032, 8, 8);
        glPopMatrix();
    }
    gluDeleteQuadric(quad);

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void WaterParticleSystem::clear() {
    droplets_.clear();
}

} // namespace FlowerSim
