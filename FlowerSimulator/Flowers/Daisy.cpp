#include "Daisy.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <cmath>

namespace FlowerSim {

float Daisy::getTargetOpenFactor(float sunlight) const {
    return Anim::smoothstep(0.15f, 0.45f, sunlight);
}

void Daisy::renderSpecies(float stemT, float leafT, float budT,
                          float bloomT, float timeSec) const {
    float swayX = 0.0f, swayZ = 0.0f;
    Anim::computeWindSway(timeSec, windPhase_, stemT * 1.15f, swayX, swayZ);

    float stemH = getMetadata(FlowerSpecies::Daisy).maxHeight * stemT;
    float gr = 0.0f, gg = 0.0f, gb = 0.0f;
    getGreenColor(gr, gg, gb, 0.20f, 0.58f, 0.20f);

    drawSegmentedStem(stemH, 0.022f, 0.014f, swayX, swayZ, gr, gg, gb, 5);

    // Basal rosette of spoon-shaped leaves
    if (leafT > 0.01f) {
        float lScale = Anim::easeOutCubic(leafT);
        for (int i = 0; i < 5; ++i) {
            glPushMatrix();
            glTranslatef(0.0f, stemH * (0.07f + 0.04f * static_cast<float>(i)), 0.0f);
            glRotatef(static_cast<float>(i * 72 + 20), 0.0f, 1.0f, 0.0f);
            glRotatef(Anim::lerpf(62.0f, 18.0f, lScale), 1.0f, 0.0f, 0.0f);
            drawLeaf(0.24f * lScale, 0.085f * lScale, 12.0f, gr, gg, gb);
            glPopMatrix();
        }
    }

    // Daisy flower head
    if (budT > 0.01f) {
        glPushMatrix();
        glTranslatef(0.0f, stemH, 0.0f);
        glRotatef(swayX * 0.7f, 1.0f, 0.0f, 0.0f);
        glRotatef(swayZ * 0.7f, 0.0f, 0.0f, 1.0f);
        glRotatef(18.0f, 1.0f, 0.0f, 0.0f);

        float headScale = Anim::easeOutBack(budT);
        ColorRGB col = getHydratedColor();

        // Green involucre calyx & tiny bracts
        glColor3f(gr, gg * 0.9f, gb);
        drawSphereScaled(0.058f * headScale, 0.028f * headScale, 0.058f * headScale, 12, 6);

        // Textured golden-yellow domed center disk
        glPushMatrix();
        glTranslatef(0.0f, 0.020f * headScale, 0.0f);
        glColor3f(0.96f, 0.76f, 0.10f);
        drawSphereScaled(0.072f * headScale, 0.040f * headScale, 0.072f * headScale, 14, 8);

        // Tiny floret bumps on the disk
        const int bumps = 18;
        const float goldenAngle = 2.39996323f;
        for (int i = 1; i <= bumps; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(bumps);
            float rad = 0.060f * std::sqrt(frac) * headScale;
            float theta = static_cast<float>(i) * goldenAngle;
            glColor3f(0.98f, 0.84f - 0.12f * frac, 0.14f);
            glPushMatrix();
            glTranslatef(std::cos(theta) * rad, 0.036f * (1.0f - 0.4f * frac) * headScale,
                         std::sin(theta) * rad);
            drawSphereScaled(0.011f * headScale, 0.009f * headScale, 0.011f * headScale, 5, 4);
            glPopMatrix();
        }
        glPopMatrix();

        // 20 slender individual ray petals (fold inward at night)
        const int petalCount = 20;
        float effectiveBloom = bloomT * openFactor_;
        float openAngle = Anim::lerpf(-14.0f, 88.0f, effectiveBloom);
        float tipCurl = Anim::lerpf(-20.0f, 8.0f, effectiveBloom);
        for (int p = 0; p < petalCount; ++p) {
            float angle = static_cast<float>(p) * (360.0f / static_cast<float>(petalCount));
            float shade = (p % 2 == 0) ? 1.0f : 0.96f;
            glPushMatrix();
            glRotatef(angle, 0.0f, 1.0f, 0.0f);
            glTranslatef(0.0f, 0.015f * headScale, 0.060f * headScale);
            glRotatef(openAngle, 1.0f, 0.0f, 0.0f);
            drawCurvedPetal(0.19f * headScale, 0.042f * headScale, -4.0f, tipCurl,
                            col.r * shade, col.g * shade, col.b * shade, 0.90f, 0.06f);
            glPopMatrix();
        }

        glPopMatrix();
    }
}

} // namespace FlowerSim
