#include "Rose.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>

namespace FlowerSim {

void Rose::renderSpecies(float stemT, float leafT, float budT,
                         float bloomT, float timeSec) const {
    float swayX = 0.0f, swayZ = 0.0f;
    Anim::computeWindSway(timeSec, windPhase_, stemT, swayX, swayZ);

    float stemH = getMetadata(FlowerSpecies::Rose).maxHeight * stemT;
    float gr = 0.0f, gg = 0.0f, gb = 0.0f;
    getGreenColor(gr, gg, gb, 0.15f, 0.45f, 0.16f);

    drawSegmentedStem(stemH, 0.032f, 0.019f, swayX, swayZ, gr, gg, gb, 6);

    // Curved rose thorns along the stem
    if (stemT > 0.22f) {
        GLUquadric* quad = gluNewQuadric();
        glColor3f(gr * 0.90f, gg * 0.65f, gb * 0.55f);
        for (int i = 0; i < 5; ++i) {
            float frac = 0.18f + 0.15f * static_cast<float>(i);
            if (stemT < frac) break;
            glPushMatrix();
            glTranslatef(0.0f, stemH * frac, 0.0f);
            glRotatef(static_cast<float>(i * 110), 0.0f, 1.0f, 0.0f);
            glTranslatef(0.020f, 0.0f, 0.0f);
            glRotatef(108.0f, 0.0f, 0.0f, -1.0f);
            gluCylinder(quad, 0.012, 0.0, 0.044, 6, 1);
            glPopMatrix();
        }
        gluDeleteQuadric(quad);
    }

    // Compound trifoliate rose leaves (petiole + 3 leaflets)
    // Day: leaves face available light; Animation: gentle leaf movement
    if (leafT > 0.01f) {
        float lScale = Anim::easeOutCubic(leafT);
        float lx = 0.0f, ly = 1.0f, lz = 0.0f;
        getLocalLightDir(lx, ly, lz);
        float lightYawDeg = std::atan2(lx, lz) * (180.0f / 3.14159265f);

        for (int i = 0; i < 3; ++i) {
            float hFrac = 0.28f + 0.20f * static_cast<float>(i);
            float baseYaw = static_cast<float>(i * 120 + 20);
            float yawDelta = wrapAngleDeg(lightYawDeg - baseYaw);
            float phototropismYaw = yawDelta * 0.22f * dayFactor_;
            float phototropismLift = -10.0f * dayFactor_ * Anim::clamp01(ly);
            float leafFlutterX = std::sin(timeSec * 1.9f + windPhase_ + static_cast<float>(i) * 1.3f) * 3.5f;
            float leafFlutterZ = std::cos(timeSec * 1.4f + windPhase_ + static_cast<float>(i) * 0.9f) * 2.5f;

            glPushMatrix();
            glTranslatef(0.0f, stemH * hFrac, 0.0f);
            glRotatef(baseYaw + phototropismYaw, 0.0f, 1.0f, 0.0f);
            glRotatef(Anim::lerpf(74.0f, 30.0f, lScale) + phototropismLift + leafFlutterX, 1.0f, 0.0f, 0.0f);
            glRotatef(leafFlutterZ, 0.0f, 0.0f, 1.0f);

            // Petiole
            glColor3f(gr, gg, gb);
            glPushMatrix();
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            drawCylinderSegment(0.008f, 0.005f, 0.09f * lScale, 6);
            glPopMatrix();

            // Terminal leaflet
            glPushMatrix();
            glTranslatef(0.0f, 0.0f, 0.085f * lScale);
            drawLeaf(0.18f * lScale, 0.095f * lScale, 16.0f, gr * 0.9f, gg * 1.06f, gb * 0.9f);
            glPopMatrix();

            // Two lateral leaflets
            for (int side = -1; side <= 1; side += 2) {
                glPushMatrix();
                glTranslatef(0.0f, 0.0f, 0.055f * lScale);
                glRotatef(static_cast<float>(side) * 58.0f, 0.0f, 1.0f, 0.0f);
                drawLeaf(0.13f * lScale, 0.070f * lScale, 14.0f, gr * 0.92f, gg * 1.04f, gb * 0.92f);
                glPopMatrix();
            }

            glPopMatrix();
        }
    }

    // Rose head at top of stem
    if (budT > 0.01f) {
        glPushMatrix();
        glTranslatef(0.0f, stemH, 0.0f);
        glRotatef(swayX * 0.65f, 1.0f, 0.0f, 0.0f);
        glRotatef(swayZ * 0.65f, 0.0f, 0.0f, 1.0f);

        float budScale = Anim::easeOutBack(budT);
        ColorRGB col = getHydratedColor();

        // Urn-shaped green calyx hip + 5 pointed reflexing sepals
        glColor3f(gr, gg * 0.95f, gb);
        glPushMatrix();
        glTranslatef(0.0f, 0.025f * budScale, 0.0f);
        drawSphereScaled(0.046f * budScale, 0.058f * budScale, 0.046f * budScale, 12, 8);
        glPopMatrix();

        for (int s = 0; s < 5; ++s) {
            glPushMatrix();
            glRotatef(static_cast<float>(s) * 72.0f, 0.0f, 1.0f, 0.0f);
            glTranslatef(0.0f, 0.045f * budScale, 0.036f * budScale);
            float sepalOpen = Anim::lerpf(12.0f, 132.0f, bloomT);
            glRotatef(sepalOpen, 1.0f, 0.0f, 0.0f);
            drawLeaf(0.13f * budScale, 0.040f * budScale, 28.0f, gr, gg, gb);
            glPopMatrix();
        }

        // Tight spiraled inner bud cone
        glTranslatef(0.0f, 0.055f * budScale, 0.0f);
        for (int p = 0; p < 3; ++p) {
            glPushMatrix();
            glRotatef(static_cast<float>(p) * 120.0f + 15.0f, 0.0f, 1.0f, 0.0f);
            glTranslatef(0.0f, 0.0f, 0.012f * budScale);
            glRotatef(Anim::lerpf(6.0f, 12.0f, bloomT), 1.0f, 0.0f, 0.0f);
            drawCurvedPetal(0.12f * budScale, 0.085f * budScale, -34.0f, -18.0f,
                            col.r * 0.78f, col.g * 0.78f, col.b * 0.78f, 0.75f, 0.20f);
            glPopMatrix();
        }

        // 4 concentric whorls of cupped rose petals
        const int ringCounts[4] = { 5, 6, 7, 8 };
        for (int ring = 0; ring < 4; ++ring) {
            int count = ringCounts[ring];
            float ringRadius = (0.020f + 0.022f * static_cast<float>(ring)) * budScale;
            float petalLen = (0.135f + 0.032f * static_cast<float>(ring)) * budScale;
            float petalWid = (0.105f + 0.025f * static_cast<float>(ring)) * budScale;
            float closedTilt = 10.0f + static_cast<float>(ring) * 5.0f;
            float openTilt = 20.0f + static_cast<float>(ring) * 18.0f;
            float tilt = Anim::lerpf(closedTilt, openTilt, bloomT);
            float shade = 0.82f + 0.06f * static_cast<float>(ring);

            for (int p = 0; p < count; ++p) {
                float angle = (static_cast<float>(p) / static_cast<float>(count)) * 360.0f
                              + static_cast<float>(ring) * 33.0f;
                glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, 0.0f, ringRadius);
                glRotatef(tilt, 1.0f, 0.0f, 0.0f);
                drawCurvedPetal(petalLen, petalWid, -28.0f, 24.0f * bloomT,
                                col.r * shade, col.g * shade, col.b * shade, 0.78f, 0.18f);
                glPopMatrix();
            }
        }

        glPopMatrix();
    }
}

} // namespace FlowerSim
