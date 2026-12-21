#include "Flower.h"
#include "Rose.h"
#include "Sunflower.h"
#include "Tulip.h"
#include "Daisy.h"
#include "Lavender.h"
#include "Lily.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>

#include <cmath>

namespace FlowerSim {

const SpeciesMetadata& Flower::getMetadata(FlowerSpecies species) {
    static const SpeciesMetadata kMeta[] = {
        {
            FlowerSpecies::Rose, "Rose", 0.032f, 1.45f,
            {
                {0.86f, 0.14f, 0.22f}, // Crimson Red
                {0.96f, 0.48f, 0.60f}, // Blush Pink
                {0.96f, 0.92f, 0.86f}, // Ivory White
                {0.96f, 0.76f, 0.18f}  // Golden Yellow
            }
        },
        {
            FlowerSpecies::Sunflower, "Sunflower", 0.044f, 1.85f,
            {
                {0.98f, 0.80f, 0.10f}, // Classic Gold
                {0.96f, 0.56f, 0.12f}, // Autumn Orange
                {0.72f, 0.18f, 0.14f}, // Velvet Burgundy
                {0.99f, 0.90f, 0.42f}  // Lemon Yellow
            }
        },
        {
            FlowerSpecies::Tulip, "Tulip", 0.040f, 1.25f,
            {
                {0.92f, 0.20f, 0.30f}, // Scarlet
                {0.98f, 0.82f, 0.16f}, // Sun Yellow
                {0.74f, 0.26f, 0.76f}, // Royal Purple
                {0.98f, 0.54f, 0.66f}  // Coral Pink
            }
        },
        {
            FlowerSpecies::Daisy, "Daisy", 0.052f, 1.05f,
            {
                {0.97f, 0.97f, 0.99f}, // Pure White
                {0.98f, 0.68f, 0.78f}, // Rose Pink
                {0.68f, 0.82f, 0.98f}, // Sky Blue
                {0.98f, 0.88f, 0.36f}  // Buttercup
            }
        },
        {
            FlowerSpecies::Lavender, "Lavender", 0.038f, 1.40f,
            {
                {0.58f, 0.36f, 0.84f}, // Classic Lavender
                {0.42f, 0.26f, 0.72f}, // Deep Violet
                {0.82f, 0.62f, 0.92f}, // Soft Lilac
                {0.90f, 0.88f, 0.96f}  // Silver White
            }
        },
        {
            FlowerSpecies::Lily, "Lily", 0.035f, 1.55f,
            {
                {0.98f, 0.96f, 0.94f}, // Easter White
                {0.96f, 0.50f, 0.68f}, // Stargazer Pink
                {0.96f, 0.52f, 0.16f}, // Tiger Orange
                {0.98f, 0.86f, 0.28f}  // Canary Yellow
            }
        }
    };

    int idx = static_cast<int>(species);
    if (idx < 0 || idx >= 6) idx = 0;
    return kMeta[idx];
}

std::unique_ptr<Flower> Flower::create(int id, FlowerSpecies species, float x, float z) {
    switch (species) {
        case FlowerSpecies::Rose:      return std::make_unique<Rose>(id, x, z);
        case FlowerSpecies::Sunflower: return std::make_unique<Sunflower>(id, x, z);
        case FlowerSpecies::Tulip:     return std::make_unique<Tulip>(id, x, z);
        case FlowerSpecies::Daisy:     return std::make_unique<Daisy>(id, x, z);
        case FlowerSpecies::Lavender:  return std::make_unique<Lavender>(id, x, z);
        case FlowerSpecies::Lily:      return std::make_unique<Lily>(id, x, z);
    }
    return std::make_unique<Daisy>(id, x, z);
}

Flower::Flower(int id, FlowerSpecies species, float x, float z)
    : id_(id),
      species_(species),
      x_(x),
      z_(z),
      growthProgress_(0.04f),
      waterLevel_(0.72f),
      colorIndex_(0),
      rotationY_(static_cast<float>((id * 53) % 360)),
      windPhase_(static_cast<float>(id) * 1.17f + x * 0.45f + z * 0.35f),
      isPausedByWater_(false),
      selected_(false),
      sunlight_(0.78f),
      dayFactor_(1.0f),
      openFactor_(1.0f),
      lightDirX_(-0.52f),
      lightDirY_(0.42f),
      lightDirZ_(-0.74f),
      headYawDeg_(90.0f),
      headPitchDeg_(48.0f) {
    const auto& meta = getMetadata(species);
    color_ = meta.palette.front();
}

const char* Flower::getSpeciesName() const {
    return getMetadata(species_).name;
}

float Flower::getGrowthSpeed() const {
    return getMetadata(species_).growthSpeed;
}

float Flower::getCurrentHeight() const {
    float stemT = Anim::remapClamped(growthProgress_, 0.14f, 0.78f);
    return getMetadata(species_).maxHeight * stemT;
}

void Flower::water(float amount) {
    if (amount <= 0.0f) return;
    waterLevel_ = Anim::clamp01(waterLevel_ + amount);
    if (waterLevel_ > 0.05f) {
        isPausedByWater_ = false;
    }
}

void Flower::setColor(const ColorRGB& color) {
    color_ = color;
}

void Flower::setColorIndex(int idx) {
    const auto& pal = getMetadata(species_).palette;
    if (pal.empty()) return;
    int safeIdx = ((idx % static_cast<int>(pal.size())) + static_cast<int>(pal.size())) % static_cast<int>(pal.size());
    colorIndex_ = safeIdx;
    color_ = pal[safeIdx];
}

void Flower::cycleColor() {
    setColorIndex(colorIndex_ + 1);
}

void Flower::setLightPosition(float lx, float ly, float lz) {
    float dx = lx - x_;
    float dy = ly - getCurrentHeight();
    float dz = lz - z_;
    float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len > 1.0e-5f) {
        lightDirX_ = dx / len;
        lightDirY_ = dy / len;
        lightDirZ_ = dz / len;
    }
}

float Flower::getTargetOpenFactor(float /*sunlight*/) const {
    return 1.0f;
}

void Flower::updateSpeciesBehavior(float /*dt*/, float /*sunlight*/) {
}

void Flower::getLocalLightDir(float& outX, float& outY, float& outZ) const {
    float rad = -rotationY_ * (3.14159265f / 180.0f);
    float c = std::cos(rad);
    float s = std::sin(rad);
    outX = lightDirX_ * c + lightDirZ_ * s;
    outY = lightDirY_;
    outZ = -lightDirX_ * s + lightDirZ_ * c;
}

float Flower::wrapAngleDeg(float deg) {
    while (deg > 180.0f) deg -= 360.0f;
    while (deg < -180.0f) deg += 360.0f;
    return deg;
}

void Flower::update(float dt, float sunlight) {
    if (dt <= 0.0f) return;

    sunlight_ = Anim::clamp01(sunlight);
    dayFactor_ = Anim::smoothstep(0.10f, 0.34f, sunlight_);

    // Gradually open or close petals according to species light/warmth response
    float targetOpen = getTargetOpenFactor(sunlight_);
    float maxStep = getOpenCloseRate() * dt;
    float diff = targetOpen - openFactor_;
    if (std::abs(diff) <= maxStep) {
        openFactor_ = targetOpen;
    } else {
        openFactor_ += (diff > 0.0f ? maxStep : -maxStep);
    }
    openFactor_ = Anim::clamp01(openFactor_);

    updateSpeciesBehavior(dt, sunlight_);

    // Water evaporates over time; higher sunlight increases evaporation slightly.
    float evapRate = 0.010f + 0.016f * sunlight_;
    waterLevel_ = Anim::clamp01(waterLevel_ - evapRate * dt);

    if (waterLevel_ <= 0.05f) {
        isPausedByWater_ = true;
        return;
    }

    isPausedByWater_ = false;
    if (growthProgress_ < 1.0f) {
        float sunFactor = 0.42f + 0.88f * sunlight_;
        float waterFactor = 0.50f + 0.50f * waterLevel_;
        float delta = getGrowthSpeed() * sunFactor * waterFactor * dt;
        growthProgress_ = Anim::clamp01(growthProgress_ + delta);
    }
}

ColorRGB Flower::getHydratedColor() const {
    if (waterLevel_ > 0.25f) return color_;
    float dryT = Anim::clamp01((0.25f - waterLevel_) / 0.25f);
    float gray = 0.35f;
    return {
        Anim::lerpf(color_.r, gray, dryT * 0.45f),
        Anim::lerpf(color_.g, gray * 0.95f, dryT * 0.45f),
        Anim::lerpf(color_.b, gray * 0.85f, dryT * 0.45f)
    };
}

void Flower::getGreenColor(float& r, float& g, float& b,
                           float baseR, float baseG, float baseB) const {
    if (waterLevel_ > 0.25f) {
        r = baseR; g = baseG; b = baseB;
        return;
    }
    float dryT = Anim::clamp01((0.25f - waterLevel_) / 0.25f);
    r = Anim::lerpf(baseR, baseR + 0.22f, dryT * 0.6f);
    g = Anim::lerpf(baseG, baseG - 0.12f, dryT * 0.6f);
    b = Anim::lerpf(baseB, baseB * 0.6f, dryT * 0.6f);
}

void Flower::render(float timeSec) const {
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);

    // Selection indicator ring on the soil
    if (selected_) {
        glDisable(GL_LIGHTING);
        glColor3f(0.98f, 0.88f, 0.30f);
        glLineWidth(2.2f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 32; ++i) {
            float a = static_cast<float>(i) * 6.2831853f / 32.0f;
            glVertex3f(std::cos(a) * 0.34f, 0.018f, std::sin(a) * 0.34f);
        }
        glEnd();
        glLineWidth(1.0f);
        glEnable(GL_LIGHTING);
    }

    glRotatef(rotationY_, 0.0f, 1.0f, 0.0f);

    float seedVis = 1.0f - Anim::remapClamped(growthProgress_, 0.12f, 0.28f);
    float sproutT = Anim::remapClamped(growthProgress_, 0.10f, 0.34f);
    float stemT   = Anim::remapClamped(growthProgress_, 0.15f, 0.72f);
    float leafT   = Anim::remapClamped(growthProgress_, 0.30f, 0.65f);
    float budT    = Anim::remapClamped(growthProgress_, 0.60f, 0.85f);
    float bloomT  = Anim::remapClamped(growthProgress_, 0.80f, 1.00f);

    // Draw soil mound & germinating seed
    drawSeedMound(seedVis, sproutT);

    // Slight droop when dehydrated
    if (isPausedByWater_ && stemT > 0.1f) {
        glRotatef(8.0f, 1.0f, 0.0f, 0.0f);
    }

    if (stemT > 0.01f) {
        renderSpecies(stemT, leafT, budT, bloomT, timeSec);
    }

    glPopMatrix();
}

void Flower::drawCylinderSegment(float rBottom, float rTop, float height, int slices) {
    GLUquadric* quad = gluNewQuadric();
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, rBottom, rTop, height, slices, 1);
    glPopMatrix();
    gluDeleteQuadric(quad);
}

void Flower::drawSegmentedStem(float height, float rBase, float rTop,
                               float swayX, float swayZ,
                               float r, float g, float b, int segments) {
    if (height <= 0.001f || segments < 1) return;
    glColor3f(r, g, b);
    float segH = height / static_cast<float>(segments);
    glPushMatrix();
    for (int i = 0; i < segments; ++i) {
        float t0 = static_cast<float>(i) / static_cast<float>(segments);
        float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
        float rb = Anim::lerpf(rBase, rTop, t0);
        float rt = Anim::lerpf(rBase, rTop, t1);
        float bendFactor = (t0 + 0.5f / static_cast<float>(segments));
        glRotatef(swayX * bendFactor / static_cast<float>(segments), 1.0f, 0.0f, 0.0f);
        glRotatef(swayZ * bendFactor / static_cast<float>(segments), 0.0f, 0.0f, 1.0f);
        drawCylinderSegment(rb, rt, segH, 10);
        glTranslatef(0.0f, segH, 0.0f);
    }
    glPopMatrix();
}

void Flower::drawLeaf(float length, float width, float bendDeg,
                      float r, float g, float b) {
    if (length <= 0.001f || width <= 0.001f) return;
    const int steps = 6;
    float segLen = length / static_cast<float>(steps);

    glPushMatrix();
    for (int i = 0; i < steps; ++i) {
        float t0 = static_cast<float>(i) / static_cast<float>(steps);
        float t1 = static_cast<float>(i + 1) / static_cast<float>(steps);
        float w0 = width * std::sin(std::pow(t0, 0.75f) * 3.1415926f);
        float w1 = width * std::sin(std::pow(t1, 0.75f) * 3.1415926f);
        if (i == 0) w0 = width * 0.14f;

        float shade0 = 0.84f + 0.16f * t0;
        float shade1 = 0.84f + 0.16f * t1;
        float vLift0 = 0.08f * w0;
        float vLift1 = 0.08f * w1;

        glBegin(GL_TRIANGLES);
        // Left blade with slight V-crease along midrib
        glNormal3f(-0.30f, 0.94f, 0.10f);
        glColor3f(r * shade0, g * shade0, b * shade0);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(-w0 * 0.5f, vLift0, 0.0f);
        glColor3f(r * shade1, g * shade1, b * shade1);
        glVertex3f(-w1 * 0.5f, vLift1, segLen);

        glColor3f(r * shade0, g * shade0, b * shade0);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glColor3f(r * shade1, g * shade1, b * shade1);
        glVertex3f(-w1 * 0.5f, vLift1, segLen);
        glVertex3f(0.0f, 0.0f, segLen);

        // Right blade
        glNormal3f(0.30f, 0.94f, 0.10f);
        glColor3f(r * shade0, g * shade0, b * shade0);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glColor3f(r * shade1, g * shade1, b * shade1);
        glVertex3f(0.0f, 0.0f, segLen);
        glVertex3f(w1 * 0.5f, vLift1, segLen);

        glColor3f(r * shade0, g * shade0, b * shade0);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glColor3f(r * shade1, g * shade1, b * shade1);
        glVertex3f(w1 * 0.5f, vLift1, segLen);
        glColor3f(r * shade0, g * shade0, b * shade0);
        glVertex3f(w0 * 0.5f, vLift0, 0.0f);
        glEnd();

        glTranslatef(0.0f, 0.0f, segLen);
        glRotatef(bendDeg / static_cast<float>(steps), 1.0f, 0.0f, 0.0f);
    }
    glPopMatrix();
}

void Flower::drawCurvedPetal(float length, float width, float cupDeg,
                             float tipCurlDeg, float r, float g, float b,
                             float baseShade, float concav) {
    if (length <= 0.001f || width <= 0.001f) return;
    const int steps = 6;
    float segLen = length / static_cast<float>(steps);

    glPushMatrix();
    for (int i = 0; i < steps; ++i) {
        float t0 = static_cast<float>(i) / static_cast<float>(steps);
        float t1 = static_cast<float>(i + 1) / static_cast<float>(steps);
        float w0 = width * std::sin(std::pow(t0, 0.68f) * 3.1415926f);
        float w1 = width * std::sin(std::pow(t1, 0.68f) * 3.1415926f);
        if (i == 0) w0 = width * 0.20f;

        float s0 = Anim::lerpf(baseShade, 1.0f, t0);
        float s1 = Anim::lerpf(baseShade, 1.0f, t1);
        float zEdge0 = concav * w0;
        float zEdge1 = concav * w1;

        // 2-strip concave cross-section (left half + right half) for 3D cupping
        glBegin(GL_QUADS);
        glNormal3f(-0.28f, 0.05f, 0.96f);
        glColor3f(r * s0, g * s0, b * s0);
        glVertex3f(-w0 * 0.5f, 0.0f, zEdge0);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glColor3f(r * s1, g * s1, b * s1);
        glVertex3f(0.0f, segLen, 0.0f);
        glVertex3f(-w1 * 0.5f, segLen, zEdge1);

        glNormal3f(0.28f, 0.05f, 0.96f);
        glColor3f(r * s0, g * s0, b * s0);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(w0 * 0.5f, 0.0f, zEdge0);
        glColor3f(r * s1, g * s1, b * s1);
        glVertex3f(w1 * 0.5f, segLen, zEdge1);
        glVertex3f(0.0f, segLen, 0.0f);
        glEnd();

        glTranslatef(0.0f, segLen, 0.0f);
        float bend = (t0 < 0.55f) ? cupDeg : tipCurlDeg;
        glRotatef(bend / static_cast<float>(steps), 1.0f, 0.0f, 0.0f);
    }
    glPopMatrix();
}

void Flower::drawSphereScaled(float rx, float ry, float rz, int slices, int stacks) {
    GLUquadric* quad = gluNewQuadric();
    glPushMatrix();
    glScalef(rx, ry, rz);
    gluSphere(quad, 1.0, slices, stacks);
    glPopMatrix();
    gluDeleteQuadric(quad);
}

void Flower::drawSeedMound(float seedVisibleT, float sproutT) {
    // Small dark soil mound around base
    glColor3f(0.24f, 0.16f, 0.10f);
    glPushMatrix();
    glTranslatef(0.0f, 0.005f, 0.0f);
    drawSphereScaled(0.11f, 0.032f, 0.11f, 10, 6);
    glPopMatrix();

    // Seed visible during Seed & early Sprouting
    if (seedVisibleT > 0.02f) {
        glColor3f(0.56f, 0.42f, 0.22f);
        glPushMatrix();
        glTranslatef(0.0f, 0.022f + 0.015f * sproutT, 0.0f);
        float s = 0.038f * seedVisibleT;
        drawSphereScaled(s, s * 1.35f, s * 0.85f, 8, 8);
        glPopMatrix();
    }
}

} // namespace FlowerSim
