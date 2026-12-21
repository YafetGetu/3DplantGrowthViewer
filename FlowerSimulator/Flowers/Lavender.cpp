#include "Lavender.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>

namespace FlowerSim {

void Lavender::renderSpecies(float stemT, float leafT, float budT,
                             float bloomT, float timeSec) const {
    float swayX = 0.0f, swayZ = 0.0f;
    Anim::computeWindSway(timeSec, windPhase_, stemT * 1.25f, swayX, swayZ);

    float stemH = getMetadata(FlowerSpecies::Lavender).maxHeight * stemT;
    float gr = 0.0f, gg = 0.0f, gb = 0.0f;
    getGreenColor(gr, gg, gb, 0.30f, 0.50f, 0.36f); // silvery-sage green

    // Slightly woody lower base + slender upper stalk
    drawSegmentedStem(stemH * 0.28f, 0.022f, 0.018f, swayX * 0.25f, swayZ * 0.25f,
                      0.34f, 0.32f, 0.22f, 2);
    glPushMatrix();
    glTranslatef(0.0f, stemH * 0.28f, 0.0f);
    drawSegmentedStem(stemH * 0.72f, 0.018f, 0.011f, swayX, swayZ, gr, gg, gb, 5);
    glPopMatrix();

    // Narrow opposite silvery-sage leaves on lower half
    if (leafT > 0.01f) {
        float lScale = Anim::easeOutCubic(leafT);
        for (int tier = 0; tier < 4; ++tier) {
            float hFrac = 0.14f + 0.11f * static_cast<float>(tier);
            for (int side = 0; side < 2; ++side) {
                glPushMatrix();
                glTranslatef(0.0f, stemH * hFrac, 0.0f);
                glRotatef(static_cast<float>(tier * 90 + side * 180), 0.0f, 1.0f, 0.0f);
                glRotatef(Anim::lerpf(-72.0f, -40.0f, lScale), 1.0f, 0.0f, 0.0f);
                drawLeaf(0.22f * lScale, 0.036f * lScale, 12.0f, gr * 1.04f, gg * 1.02f, gb * 1.06f);
                glPopMatrix();
            }
        }
    }

    // Dense terminal spike of whorled calyces & bilabiate florets
    if (budT > 0.01f) {
        ColorRGB col = getHydratedColor();
        const int tiers = 9;
        for (int t = 0; t < tiers; ++t) {
            float tierFrac = static_cast<float>(t) / static_cast<float>(tiers - 1);
            float hFrac = 0.60f + 0.38f * tierFrac;
            if (stemT < hFrac * 0.78f) continue;

            float localBud = Anim::clamp01((budT - tierFrac * 0.25f) / 0.75f);
            float localBloom = Anim::clamp01((bloomT - tierFrac * 0.32f) / 0.68f);
            if (localBud <= 0.01f) continue;

            float floretSize = (0.034f - 0.011f * tierFrac) * Anim::easeOutBack(localBud);
            int countInWhorl = (t == tiers - 1) ? 4 : 6;

            glPushMatrix();
            glTranslatef(0.0f, stemH * hFrac, 0.0f);
            glRotatef(swayX * hFrac, 1.0f, 0.0f, 0.0f);
            glRotatef(swayZ * hFrac, 0.0f, 0.0f, 1.0f);

            for (int f = 0; f < countInWhorl; ++f) {
                float angle = static_cast<float>(f) * (360.0f / static_cast<float>(countInWhorl))
                              + static_cast<float>(t) * 28.0f;
                glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, 0.0f, 0.018f);
                glRotatef(Anim::lerpf(20.0f, 52.0f, localBloom), 1.0f, 0.0f, 0.0f);

                // Small purplish-green calyx tube
                glColor3f(col.r * 0.55f + gr * 0.35f, col.g * 0.50f + gg * 0.35f, col.b * 0.70f);
                drawSphereScaled(floretSize * 0.62f, floretSize * 1.15f, floretSize * 0.62f, 6, 5);

                // Emerging bilabiate flower petals at tip of calyx
                if (localBloom > 0.05f) {
                    float shade = 0.88f + 0.12f * localBloom;
                    glTranslatef(0.0f, floretSize * 1.05f, 0.0f);
                    glColor3f(col.r * shade, col.g * shade, col.b * shade);
                    drawSphereScaled(floretSize * 0.75f * localBloom,
                                     floretSize * 0.90f * localBloom,
                                     floretSize * 0.60f * localBloom, 6, 5);
                }

                glPopMatrix();
            }
            glPopMatrix();
        }
    }
}

} // namespace FlowerSim
