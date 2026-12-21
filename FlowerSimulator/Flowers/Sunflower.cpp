#include "Sunflower.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <cmath>

namespace FlowerSim {

namespace {
constexpr float kEastYawDeg = 90.0f;
constexpr float kEastPitchDeg = 48.0f;
constexpr float kMatureHoldSec = 30.0f;
}

bool Sunflower::isTrackingSun() const {
    return growthProgress_ >= 0.55f && matureAgeSec_ < kMatureHoldSec;
}

void Sunflower::updateSpeciesBehavior(float dt, float /*sunlight*/) {
    if (dt <= 0.0f) return;

    if (growthProgress_ >= 0.999f) {
        matureAgeSec_ += dt;
    }

    float targetYaw = kEastYawDeg;
    float targetPitch = kEastPitchDeg;

    // Young sunflower heads track the sun during the day and reposition east at night.
    // Mature sunflower heads stop tracking and remain facing east.
    if (isTrackingSun() && dayFactor_ >= 0.5f) {
        float horiz = std::sqrt(lightDirX_ * lightDirX_ + lightDirZ_ * lightDirZ_);
        targetYaw = std::atan2(lightDirX_, lightDirZ_) * (180.0f / 3.14159265f);
        targetPitch = Anim::clampf(std::atan2(horiz, lightDirY_) * (180.0f / 3.14159265f),
                                   20.0f, 68.0f);
    }

    // Slowly rotate the flower head toward its target orientation
    const float yawRate = 48.0f * dt;
    const float pitchRate = 24.0f * dt;

    float yawDelta = wrapAngleDeg(targetYaw - headYawDeg_);
    if (std::abs(yawDelta) <= yawRate) {
        headYawDeg_ = targetYaw;
    } else {
        headYawDeg_ = wrapAngleDeg(headYawDeg_ + (yawDelta > 0.0f ? yawRate : -yawRate));
    }

    float pitchDelta = targetPitch - headPitchDeg_;
    if (std::abs(pitchDelta) <= pitchRate) {
        headPitchDeg_ = targetPitch;
    } else {
        headPitchDeg_ += (pitchDelta > 0.0f ? pitchRate : -pitchRate);
    }
}

void Sunflower::renderSpecies(float stemT, float leafT, float budT,
                              float bloomT, float timeSec) const {
    float swayX = 0.0f, swayZ = 0.0f;
    Anim::computeWindSway(timeSec, windPhase_, stemT * 0.85f, swayX, swayZ);

    float stemH = getMetadata(FlowerSpecies::Sunflower).maxHeight * stemT;
    float gr = 0.0f, gg = 0.0f, gb = 0.0f;
    getGreenColor(gr, gg, gb, 0.22f, 0.54f, 0.16f);

    drawSegmentedStem(stemH, 0.050f, 0.034f, swayX, swayZ, gr, gg, gb, 6);

    // Large cordate (heart-shaped) alternate leaves
    if (leafT > 0.01f) {
        float lScale = Anim::easeOutCubic(leafT);
        for (int i = 0; i < 4; ++i) {
            float hFrac = 0.22f + 0.16f * static_cast<float>(i);
            glPushMatrix();
            glTranslatef(0.0f, stemH * hFrac, 0.0f);
            glRotatef(static_cast<float>(i * 115 + 15), 0.0f, 1.0f, 0.0f);
            glRotatef(Anim::lerpf(74.0f, 28.0f, lScale), 1.0f, 0.0f, 0.0f);
            drawLeaf(0.38f * lScale, 0.25f * lScale, 26.0f, gr * 0.92f, gg * 1.04f, gb);
            glPopMatrix();
        }
    }

    // Sunflower head
    if (budT > 0.01f) {
        glPushMatrix();
        glTranslatef(0.0f, stemH, 0.0f);
        glRotatef(swayX * 0.55f, 1.0f, 0.0f, 0.0f);
        glRotatef(swayZ * 0.55f, 0.0f, 0.0f, 1.0f);
        // Orient head in world space (compensate for plant's base rotationY_)
        glRotatef(-rotationY_, 0.0f, 1.0f, 0.0f);
        glRotatef(headYawDeg_, 0.0f, 1.0f, 0.0f);
        glRotatef(Anim::lerpf(14.0f, headPitchDeg_, budT), 1.0f, 0.0f, 0.0f);

        float headScale = Anim::easeOutBack(budT);
        ColorRGB col = getHydratedColor();

        // Green involucre receptacle & overlapping pointed bracts behind head
        glColor3f(gr * 0.88f, gg * 0.88f, gb);
        drawSphereScaled(0.185f * headScale, 0.055f * headScale, 0.185f * headScale, 16, 8);
        for (int b = 0; b < 14; ++b) {
            float angle = static_cast<float>(b) * (360.0f / 14.0f);
            glPushMatrix();
            glRotatef(angle, 0.0f, 1.0f, 0.0f);
            glTranslatef(0.0f, 0.010f * headScale, 0.165f * headScale);
            glRotatef(Anim::lerpf(25.0f, 96.0f, bloomT), 1.0f, 0.0f, 0.0f);
            drawLeaf(0.11f * headScale, 0.048f * headScale, 18.0f, gr * 0.85f, gg * 0.92f, gb);
            glPopMatrix();
        }

        // Dark brown seed disk
        glPushMatrix();
        glTranslatef(0.0f, 0.032f * headScale, 0.0f);
        glColor3f(0.20f, 0.12f, 0.05f);
        drawSphereScaled(0.160f * headScale, 0.042f * headScale, 0.160f * headScale, 20, 8);

        // Golden-angle Fibonacci spiral seed florets
        const int floretCount = 42;
        const float goldenAngle = 2.39996323f; // ~137.508 deg
        for (int i = 1; i <= floretCount; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(floretCount);
            float rad = 0.145f * std::sqrt(frac) * headScale;
            float theta = static_cast<float>(i) * goldenAngle;
            float fx = std::cos(theta) * rad;
            float fz = std::sin(theta) * rad;
            float fy = 0.036f * (1.0f - 0.35f * frac) * headScale;

            // Outer ring florets glow golden-amber when blooming
            if (frac > 0.45f && frac < 0.82f) {
                glColor3f(0.58f * (0.6f + 0.4f * bloomT), 0.36f * (0.6f + 0.4f * bloomT), 0.08f);
            } else {
                glColor3f(0.15f, 0.09f, 0.04f);
            }
            glPushMatrix();
            glTranslatef(fx, fy, fz);
            drawSphereScaled(0.015f * headScale, 0.012f * headScale, 0.015f * headScale, 6, 4);
            glPopMatrix();
        }
        glPopMatrix();

        // Two staggered rings of pointed ray petals (24 total)
        for (int ring = 0; ring < 2; ++ring) {
            const int petalCount = 12;
            float openAngle = Anim::lerpf(8.0f, 84.0f + static_cast<float>(ring) * 5.0f, bloomT);
            float shade = (ring == 0) ? 1.0f : 0.92f;
            float len = (ring == 0) ? 0.25f : 0.23f;
            for (int p = 0; p < petalCount; ++p) {
                float angle = static_cast<float>(p) * (360.0f / static_cast<float>(petalCount))
                              + static_cast<float>(ring) * 15.0f;
                glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, (0.028f - 0.006f * static_cast<float>(ring)) * headScale,
                             0.150f * headScale);
                glRotatef(openAngle, 1.0f, 0.0f, 0.0f);
                drawCurvedPetal(len * headScale, 0.068f * headScale, -5.0f, 12.0f * bloomT,
                                col.r * shade, col.g * shade, col.b * shade, 0.88f, 0.08f);
                glPopMatrix();
            }
        }

        glPopMatrix();
    }
}

} // namespace FlowerSim
