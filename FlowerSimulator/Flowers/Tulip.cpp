#include "Tulip.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>

namespace FlowerSim {

float Tulip::getTargetOpenFactor(float sunlight) const {
    // Opens in suitable light and warmth; closes as light/temperature decrease
    return Anim::lerpf(0.06f, 1.0f, Anim::smoothstep(0.18f, 0.52f, sunlight));
}

void Tulip::renderSpecies(float stemT, float leafT, float budT,
                          float bloomT, float timeSec) const {
    float swayX = 0.0f, swayZ = 0.0f;
    Anim::computeWindSway(timeSec, windPhase_, stemT, swayX, swayZ);

    float stemH = getMetadata(FlowerSpecies::Tulip).maxHeight * stemT;
    float gr = 0.0f, gg = 0.0f, gb = 0.0f;
    // Glaucous blue-green tulip foliage
    getGreenColor(gr, gg, gb, 0.18f, 0.56f, 0.28f);

    drawSegmentedStem(stemH, 0.030f, 0.022f, swayX, swayZ, gr, gg, gb, 5);

    // Broad, upright clasping tulip leaves wrapping the base
    if (leafT > 0.01f) {
        float lScale = Anim::easeOutCubic(leafT);
        for (int i = 0; i < 3; ++i) {
            glPushMatrix();
            glTranslatef(0.0f, 0.03f, 0.0f);
            glRotatef(static_cast<float>(i * 120 + 20), 0.0f, 1.0f, 0.0f);
            glRotatef(Anim::lerpf(-82.0f, -56.0f, lScale), 1.0f, 0.0f, 0.0f);
            drawLeaf(0.58f * lScale, 0.145f * lScale, 18.0f, gr * 0.94f, gg * 1.04f, gb * 1.08f);
            glPopMatrix();
        }
    }

    // Goblet-shaped tulip flower with 6 overlapping tepals + central pistil/stamens
    if (budT > 0.01f) {
        glPushMatrix();
        glTranslatef(0.0f, stemH, 0.0f);
        glRotatef(swayX * 0.7f, 1.0f, 0.0f, 0.0f);
        glRotatef(swayZ * 0.7f, 0.0f, 0.0f, 1.0f);

        float budScale = Anim::easeOutBack(budT);
        float effectiveBloom = bloomT * openFactor_;
        ColorRGB col = getHydratedColor();

        // Central pistil & 6 dark-tipped stamens visible as the goblet opens
        if (effectiveBloom > 0.15f) {
            float stT = Anim::remapClamped(effectiveBloom, 0.15f, 0.85f);
            glColor3f(0.84f, 0.88f, 0.42f);
            drawCylinderSegment(0.012f * stT, 0.008f * stT, 0.11f * budScale * stT, 6);
            for (int s = 0; s < 6; ++s) {
                glPushMatrix();
                glRotatef(static_cast<float>(s) * 60.0f, 0.0f, 1.0f, 0.0f);
                glRotatef(14.0f, 1.0f, 0.0f, 0.0f);
                glColor3f(0.92f, 0.86f, 0.35f);
                drawCylinderSegment(0.005f, 0.004f, 0.09f * budScale * stT, 5);
                glTranslatef(0.0f, 0.09f * budScale * stT, 0.0f);
                glColor3f(0.22f, 0.16f, 0.14f);
                drawSphereScaled(0.008f * stT, 0.018f * stT, 0.008f * stT, 6, 5);
                glPopMatrix();
            }
        }

        // Inner & outer 3 tepals forming a tight egg/goblet
        for (int layer = 0; layer < 2; ++layer) {
            float angleOffset = (layer == 0) ? 0.0f : 60.0f;
            float baseTilt = (layer == 0) ? 5.0f : 8.0f;
            float openTilt = (layer == 0) ? 24.0f : 34.0f;
            float tilt = Anim::lerpf(baseTilt, openTilt, effectiveBloom);
            float shade = (layer == 0) ? 0.93f : 1.0f;
            float rOff = (layer == 0) ? 0.020f : 0.030f;

            for (int p = 0; p < 3; ++p) {
                float angle = angleOffset + static_cast<float>(p) * 120.0f;
                glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, 0.0f, rOff * budScale);
                glRotatef(tilt, 1.0f, 0.0f, 0.0f);
                drawCurvedPetal(0.25f * budScale, 0.155f * budScale, -28.0f, -12.0f,
                                col.r * shade, col.g * shade, col.b * shade, 0.72f, 0.22f);
                glPopMatrix();
            }
        }

        glPopMatrix();
    }
}

} // namespace FlowerSim
