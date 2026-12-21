#include "Soil.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <cmath>

namespace FlowerSim {

bool Soil::isWithinSoilBounds(float x, float z) {
    return (x >= -kHalfWidth + 0.25f && x <= kHalfWidth - 0.25f &&
            z >= -kHalfDepth + 0.25f && z <= kHalfDepth - 0.25f);
}

void Soil::render(bool showPlantingGrid, float hoverX, float hoverZ, bool hoverValid) const {
    // 1. Surrounding grass meadow
    glColor3f(0.24f, 0.49f, 0.20f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-22.0f, -0.04f, -22.0f);
    glVertex3f(-22.0f, -0.04f,  22.0f);
    glVertex3f( 22.0f, -0.04f,  22.0f);
    glVertex3f( 22.0f, -0.04f, -22.0f);
    glEnd();

    // Subtle grass patches for visual depth
    glColor3f(0.21f, 0.44f, 0.17f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-7.5f, -0.035f, -6.0f);
    glVertex3f(-7.5f, -0.035f,  6.0f);
    glVertex3f( 7.5f, -0.035f,  6.0f);
    glVertex3f( 7.5f, -0.035f, -6.0f);
    glEnd();

    // 2. Wooden garden bed border
    const float bw = kHalfWidth + 0.18f;
    const float bd = kHalfDepth + 0.18f;
    glColor3f(0.42f, 0.26f, 0.14f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-bw, -0.01f, -bd);
    glVertex3f(-bw, -0.01f,  bd);
    glVertex3f( bw, -0.01f,  bd);
    glVertex3f( bw, -0.01f, -bd);
    glEnd();

    // 3. Rich tilled soil bed
    const int cols = 8;
    const int rows = 6;
    float dx = (kHalfWidth * 2.0f) / static_cast<float>(cols);
    float dz = (kHalfDepth * 2.0f) / static_cast<float>(rows);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            float x0 = -kHalfWidth + static_cast<float>(c) * dx;
            float z0 = -kHalfDepth + static_cast<float>(r) * dz;
            float shade = ((r + c) % 2 == 0) ? 1.0f : 0.94f;
            glColor3f(0.30f * shade, 0.20f * shade, 0.12f * shade);
            glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(x0, 0.0f, z0);
            glVertex3f(x0, 0.0f, z0 + dz);
            glVertex3f(x0 + dx, 0.0f, z0 + dz);
            glVertex3f(x0 + dx, 0.0f, z0);
            glEnd();
        }
    }

    // 4. Optional planting grid & hover cursor
    if (showPlantingGrid) {
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glColor4f(0.85f, 0.95f, 0.72f, 0.28f);
        glBegin(GL_LINES);
        for (int c = 0; c <= cols; ++c) {
            float x = -kHalfWidth + static_cast<float>(c) * dx;
            glVertex3f(x, 0.008f, -kHalfDepth);
            glVertex3f(x, 0.008f,  kHalfDepth);
        }
        for (int r = 0; r <= rows; ++r) {
            float z = -kHalfDepth + static_cast<float>(r) * dz;
            glVertex3f(-kHalfWidth, 0.008f, z);
            glVertex3f( kHalfWidth, 0.008f, z);
        }
        glEnd();

        if (hoverValid) {
            glColor4f(0.35f, 0.95f, 0.45f, 0.85f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 24; ++i) {
                float a = static_cast<float>(i) * 6.2831853f / 24.0f;
                glVertex3f(hoverX + std::cos(a) * 0.24f, 0.014f, hoverZ + std::sin(a) * 0.24f);
            }
            glEnd();
            glLineWidth(1.0f);
        }

        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

} // namespace FlowerSim
