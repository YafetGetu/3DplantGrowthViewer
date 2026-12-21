#include "Lily.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>

namespace FlowerSim {

void Lily::renderSpecies(float stemT, float leafT, float budT,
                         float bloomT, float timeSec) const {
    float swayX = 0.0f, swayZ = 0.0f;
    Anim::computeWindSway(timeSec, windPhase_, stemT, swayX, swayZ);

    float stemH = getMetadata(FlowerSpecies::Lily).maxHeight * stemT;
    float gr = 0.0f, gg = 0.0f, gb = 0.0f;
    getGreenColor(gr, gg, gb, 0.16f, 0.52f, 0.20f);

    drawSegmentedStem(stemH, 0.032f, 0.020f, swayX, swayZ, gr, gg, gb, 6);

    // Spiraled lance-shaped leaves along the stem with gentle movement
    if (leafT > 0.01f) {
        float lScale = Anim::easeOutCubic(leafT);
        for (int i = 0; i < 6; ++i) {
            float hFrac = 0.18f + 0.10f * static_cast<float>(i);
            float leafWaveX = std::sin(timeSec * 1.7f + windPhase_ + static_cast<float>(i) * 0.9f) * 3.2f;
            float leafWaveZ = std::cos(timeSec * 1.3f + windPhase_ + static_cast<float>(i) * 1.1f) * 2.2f;
            glPushMatrix();
            glTranslatef(0.0f, stemH * hFrac, 0.0f);
            glRotatef(static_cast<float>(i * 68), 0.0f, 1.0f, 0.0f);
            glRotatef(Anim::lerpf(72.0f, 36.0f, lScale) + leafWaveX, 1.0f, 0.0f, 0.0f);
            glRotatef(leafWaveZ, 0.0f, 0.0f, 1.0f);
            drawLeaf(0.32f * lScale, 0.072f * lScale, 22.0f, gr, gg, gb);
            glPopMatrix();
        }
    }

    // Large trumpet lily bloom with 6 recurved tepals, pistil, and 6 stamens
    if (budT > 0.01f) {
        glPushMatrix();
        glTranslatef(0.0f, stemH, 0.0f);
        glRotatef(swayX * 0.65f, 1.0f, 0.0f, 0.0f);
        glRotatef(swayZ * 0.65f, 0.0f, 0.0f, 1.0f);
        glRotatef(18.0f, 1.0f, 0.0f, 0.0f);

        float budScale = Anim::easeOutBack(budT);
        ColorRGB col = getHydratedColor();

        // Trumpet throat base
        glColor3f(gr * 0.5f + col.r * 0.5f, gg * 0.5f + col.g * 0.5f, gb * 0.4f + col.b * 0.4f);
        drawCylinderSegment(0.022f * budScale, 0.038f * budScale, 0.07f * budScale, 8);
        glTranslatef(0.0f, 0.06f * budScale, 0.0f);

        // 6 large recurved tepals (3 outer + 3 inner)
        for (int whorl = 0; whorl < 2; ++whorl) {
            float angleOff = (whorl == 0) ? 0.0f : 60.0f;
            float baseTilt = (whorl == 0) ? 10.0f : 14.0f;
            float openTilt = (whorl == 0) ? 56.0f : 66.0f;
            float tilt = Anim::lerpf(baseTilt, openTilt, bloomT);
            float shade = (whorl == 0) ? 1.0f : 0.94f;
            float width = (whorl == 0) ? 0.11f : 0.125f;

            for (int p = 0; p < 3; ++p) {
                float angle = angleOff + static_cast<float>(p) * 120.0f;
                float petalWave = std::sin(timeSec * 1.5f + windPhase_
                                           + static_cast<float>(p) * 1.15f
                                           + static_cast<float>(whorl) * 0.7f) * 2.8f;
                glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, 0.0f, 0.022f * budScale);
                glRotatef(tilt + petalWave, 1.0f, 0.0f, 0.0f);
                drawCurvedPetal(0.33f * budScale, width * budScale,
                                -16.0f, 38.0f * bloomT + petalWave * 0.8f,
                                col.r * shade, col.g * shade, col.b * shade, 0.80f, 0.14f);
                glPopMatrix();
            }
        }

        // Central green pistil with 3-lobed stigma + 6 long curved stamens
        if (bloomT > 0.15f) {
            float stamenT = Anim::remapClamped(bloomT, 0.15f, 0.95f);

            // Central pistil
            float pistilLen = 0.24f * budScale * stamenT;
            glColor3f(0.55f, 0.78f, 0.38f);
            drawCylinderSegment(0.008f, 0.006f, pistilLen, 6);
            glPushMatrix();
            glTranslatef(0.0f, pistilLen, 0.0f);
            drawSphereScaled(0.018f * stamenT, 0.014f * stamenT, 0.018f * stamenT, 8, 6);
            glPopMatrix();

            // 6 stamens with T-shaped swinging anthers
            float stamenLen = 0.21f * budScale * stamenT;
            for (int s = 0; s < 6; ++s) {
                float angle = static_cast<float>(s) * 60.0f + 30.0f;
                glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glRotatef(24.0f * stamenT, 1.0f, 0.0f, 0.0f);
                glColor3f(0.86f, 0.90f, 0.56f);
                drawCylinderSegment(0.0055f, 0.0038f, stamenLen, 6);
                glTranslatef(0.0f, stamenLen, 0.0f);
                glRotatef(75.0f, 1.0f, 0.0f, 0.0f);
                glColor3f(0.76f, 0.36f, 0.10f);
                drawSphereScaled(0.012f * stamenT, 0.030f * stamenT, 0.010f * stamenT, 8, 6);
                glPopMatrix();
            }
        }

        glPopMatrix();
    }
}

} // namespace FlowerSim
