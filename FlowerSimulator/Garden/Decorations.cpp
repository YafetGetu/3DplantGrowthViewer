#include "Decorations.h"
#include "Soil.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>

#include <cmath>

namespace FlowerSim {

namespace {

constexpr float kPi = 3.1415926535f;

float hash01(int n) {
    float s = std::sin(static_cast<float>(n) * 12.9898f) * 43758.5453f;
    return s - std::floor(s);
}

struct CameraBasis {
    float rx = 1.0f, ry = 0.0f, rz = 0.0f;
    float ux = 0.0f, uy = 1.0f, uz = 0.0f;
};

CameraBasis getCameraBasis() {
    CameraBasis b;
    float m[16] = {0.0f};
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    b.rx = m[0];  b.ry = m[4];  b.rz = m[8];
    b.ux = m[1];  b.uy = m[5];  b.uz = m[9];
    float rl = std::sqrt(b.rx * b.rx + b.ry * b.ry + b.rz * b.rz);
    float ul = std::sqrt(b.ux * b.ux + b.uy * b.uy + b.uz * b.uz);
    if (rl > 1.0e-5f) { b.rx /= rl; b.ry /= rl; b.rz /= rl; }
    if (ul > 1.0e-5f) { b.ux /= ul; b.uy /= ul; b.uz /= ul; }
    return b;
}

// One translucent, camera-facing puff of a cloud. Several concentric rings
// give a soft edge instead of the hard silhouette of a sphere.
void drawCloudPuff(float cx, float cy, float cz, float radius,
                   float r, float g, float b, float alpha,
                   const CameraBasis& basis, int seed) {
    constexpr int kSegments = 18;
    constexpr int kRings = 5;

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(r, g, b, alpha * 0.55f);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= kSegments; ++i) {
        float a = static_cast<float>(i) * 2.0f * kPi / kSegments;
        float wobble = 1.0f + 0.09f * std::sin(a * 3.0f + hash01(seed) * 6.28f);
        float rr = radius * 0.20f * wobble;
        glColor4f(r, g, b, alpha * 0.10f);
        glVertex3f(cx + (std::cos(a) * rr) * basis.rx + (std::sin(a) * rr) * basis.ux,
                   cy + (std::cos(a) * rr) * basis.ry + (std::sin(a) * rr) * basis.uy,
                   cz + (std::cos(a) * rr) * basis.rz + (std::sin(a) * rr) * basis.uz);
    }
    glEnd();

    for (int ring = 0; ring < kRings; ++ring) {
        float inner = radius * (0.20f + 0.16f * static_cast<float>(ring));
        float outer = radius * (0.36f + 0.16f * static_cast<float>(ring));
        if (ring == kRings - 1) outer = radius;
        float ringAlpha = alpha * (0.10f + 0.11f * static_cast<float>(ring));

        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= kSegments; ++i) {
            float a = static_cast<float>(i) * 2.0f * kPi / kSegments;
            float wobble = 1.0f + 0.09f * std::sin(a * 3.0f + hash01(seed) * 6.28f);
            float ci = std::cos(a) * inner * wobble;
            float si = std::sin(a) * inner * wobble;
            float co = std::cos(a) * outer * wobble;
            float so = std::sin(a) * outer * wobble;
            glColor4f(r, g, b, ringAlpha);
            glVertex3f(cx + ci * basis.rx + si * basis.ux,
                       cy + ci * basis.ry + si * basis.uy,
                       cz + ci * basis.rz + si * basis.uz);
            glVertex3f(cx + co * basis.rx + so * basis.ux,
                       cy + co * basis.ry + so * basis.uy,
                       cz + co * basis.rz + so * basis.uz);
        }
        glEnd();
    }
}

// Tapered branch from a to b (gluCylinder is built along local +Z).
void drawBranch(GLUquadric* quad, float ax, float ay, float az,
                float bx, float by, float bz, float r0, float r1) {
    float dx = bx - ax, dy = by - ay, dz = bz - az;
    float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 0.01f) return;

    glPushMatrix();
    glTranslatef(ax, ay, az);
    float axisX = dz, axisZ = -dx; // cross((0,1,0), d)
    float axisLen = std::sqrt(axisX * axisX + axisZ * axisZ);
    float angle = std::acos(Anim::clampf(dy / len, -1.0f, 1.0f)) * 180.0f / kPi;
    if (axisLen > 1.0e-5f) {
        glRotatef(angle, axisX / axisLen, 0.0f, axisZ / axisLen);
    } else if (dy < 0.0f) {
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    }
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, r0, r1, len, 8, 1);
    glPopMatrix();
}

// A cluster of small overlapping leaf/blossom clumps reads more naturally
// than one large smooth sphere.
void drawFoliageCluster(GLUquadric* quad, float cx, float cy, float cz,
                        float spread, float size, ColorRGB base, int seed) {
    for (int i = 0; i < 7; ++i) {
        float k = seed * 17 + i * 7;
        float ox = (hash01(k + 1) - 0.5f) * spread * 2.0f;
        float oy = (hash01(k + 2) - 0.5f) * spread * 1.5f;
        float oz = (hash01(k + 3) - 0.5f) * spread * 1.6f;
        float r = size * (0.68f + 0.52f * hash01(k + 4));
        float shade = 0.82f + 0.30f * hash01(k + 5);
        glColor3f(Anim::clampf(base.r * shade, 0.0f, 1.0f),
                  Anim::clampf(base.g * shade, 0.0f, 1.0f),
                  Anim::clampf(base.b * shade, 0.0f, 1.0f));
        glPushMatrix();
        glTranslatef(cx + ox, cy + oy, cz + oz);
        glScalef(r, r * 0.86f, r);
        gluSphere(quad, 1.0f, 9, 7);
        glPopMatrix();
    }
}

// ---------------------------------------------------------------------------
// Meadow scenery outside the garden fence
// ---------------------------------------------------------------------------

constexpr float kPondX = 12.5f;
constexpr float kPondZ = -12.0f;
constexpr float kPondRx = 3.4f;
constexpr float kPondRz = 2.4f;

bool isGardenArea(float x, float z) {
    return std::abs(x) < Soil::kHalfWidth + 1.5f &&
           std::abs(z) < Soil::kHalfDepth + 1.5f;
}

bool isInPond(float x, float z) {
    float dx = (x - kPondX) / kPondRx;
    float dz = (z - kPondZ) / kPondRz;
    return dx * dx + dz * dz < 1.35f;
}

bool isOnPath(float x, float z) {
    if (z < 3.8f || z > 19.5f) return false;
    float centerX = 0.35f * std::sin(z * 0.35f);
    return std::abs(x - centerX) < 0.95f;
}

void drawSceneryBox(float w, float h, float d) {
    float hw = w * 0.5f, hh = h * 0.5f, hd = d * 0.5f;
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-hw, -hh, hd); glVertex3f(hw, -hh, hd); glVertex3f(hw, hh, hd); glVertex3f(-hw, hh, hd);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(hw, -hh, -hd); glVertex3f(-hw, -hh, -hd); glVertex3f(-hw, hh, -hd); glVertex3f(hw, hh, -hd);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-hw, -hh, -hd); glVertex3f(-hw, -hh, hd); glVertex3f(-hw, hh, hd); glVertex3f(-hw, hh, -hd);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(hw, -hh, hd); glVertex3f(hw, -hh, -hd); glVertex3f(hw, hh, -hd); glVertex3f(hw, hh, hd);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-hw, hh, hd); glVertex3f(hw, hh, hd); glVertex3f(hw, hh, -hd); glVertex3f(-hw, hh, -hd);
    glEnd();
}

void drawGrassTuft(float x, float z, int seed) {
    float baseH = 0.15f + 0.14f * hash01(seed + 1);
    int blades = 4 + (hash01(seed + 2) > 0.62f ? 1 : 0);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < blades; ++i) {
        float a = hash01(seed * 7 + i * 3 + 5) * 2.0f * kPi;
        float h = baseH * (0.62f + 0.75f * hash01(seed * 11 + i * 5 + 3));
        float lean = 0.05f + 0.10f * hash01(seed * 13 + i + 9);
        float width = 0.022f + 0.018f * hash01(seed * 17 + i + 2);
        float bx = x + 0.07f * std::cos(a);
        float bz = z + 0.07f * std::sin(a);
        float tx = bx + lean * std::cos(a + 0.6f);
        float tz = bz + lean * std::sin(a + 0.6f);
        float shade = 0.72f + 0.52f * hash01(seed * 19 + i + 4);
        glColor3f(0.19f * shade, 0.51f * shade, 0.15f * shade);
        glVertex3f(bx - width * std::sin(a), -0.03f, bz + width * std::cos(a));
        glVertex3f(bx + width * std::sin(a), -0.03f, bz - width * std::cos(a));
        glVertex3f(tx, h, tz);
    }
    glEnd();
}

void drawWildflower(float x, float z, float height, ColorRGB petal, int seed) {
    glNormal3f(0.0f, 1.0f, 0.0f);
    glColor3f(0.21f, 0.48f, 0.17f);
    glBegin(GL_LINES);
    glVertex3f(x, -0.02f, z);
    glVertex3f(x, height, z);
    glEnd();

    // two tiny leaves
    glColor3f(0.24f, 0.54f, 0.19f);
    glBegin(GL_TRIANGLES);
    for (int side = -1; side <= 1; side += 2) {
        float ly = height * 0.45f;
        glVertex3f(x, ly, z);
        glVertex3f(x + side * 0.09f, ly - 0.04f, z + 0.03f);
        glVertex3f(x + side * 0.05f, ly + 0.03f, z - 0.02f);
    }
    glEnd();

    float radius = 0.048f + 0.022f * hash01(seed + 7);
    float spin = hash01(seed + 11) * 2.0f * kPi;
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 5; ++i) {
        float a = spin + static_cast<float>(i) * 2.0f * kPi / 5.0f;
        float px = x + std::cos(a) * radius;
        float pz = z + std::sin(a) * radius;
        float shade = 0.86f + 0.24f * hash01(seed * 3 + i);
        glColor3f(Anim::clampf(petal.r * shade, 0.0f, 1.0f),
                  Anim::clampf(petal.g * shade, 0.0f, 1.0f),
                  Anim::clampf(petal.b * shade, 0.0f, 1.0f));
        glVertex3f(x, height + 0.02f, z);
        glVertex3f(px, height, pz);
        glVertex3f(x + std::cos(a + 0.9f) * radius * 0.8f, height + 0.01f,
                   z + std::sin(a + 0.9f) * radius * 0.8f);
    }
    glEnd();

    glColor3f(0.96f, 0.82f, 0.22f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(x, height + 0.03f, z);
    for (int i = 0; i <= 7; ++i) {
        float a = static_cast<float>(i) * 2.0f * kPi / 7.0f;
        glVertex3f(x + std::cos(a) * radius * 0.45f, height + 0.03f,
                   z + std::sin(a) * radius * 0.45f);
    }
    glEnd();
}

void drawEllipseDisk(GLUquadric* quad, float cx, float cy, float cz, float rx, float rz) {
    glPushMatrix();
    glTranslatef(cx, cy, cz);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(rx, rz, 1.0f);
    gluDisk(quad, 0.0f, 1.0f, 28, 1);
    glPopMatrix();
}

void drawPond(GLUquadric* quad, float timeSec, float night) {
    // Earthy bank then translucent water that shimmers gently.
    glColor3f(0.34f, 0.32f, 0.23f);
    drawEllipseDisk(quad, kPondX, -0.025f, kPondZ, kPondRx * 1.22f, kPondRz * 1.22f);

    float shimmer = 0.5f + 0.5f * std::sin(timeSec * 1.4f);
    float wr = Anim::lerpf(0.16f, 0.07f, night) + 0.035f * shimmer;
    float wg = Anim::lerpf(0.43f, 0.17f, night) + 0.045f * shimmer;
    float wb = Anim::lerpf(0.63f, 0.33f, night) + 0.055f * shimmer;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(wr, wg, wb, 0.88f);
    drawEllipseDisk(quad, kPondX, 0.006f, kPondZ, kPondRx, kPondRz);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Reeds and cattails around the water's edge.
    for (int i = 0; i < 26; ++i) {
        float a = static_cast<float>(i) * 2.0f * kPi / 26.0f + hash01(i + 31) * 0.16f;
        float rx = kPondX + std::cos(a) * kPondRx * (1.02f + 0.14f * hash01(i + 5));
        float rz = kPondZ + std::sin(a) * kPondRz * (1.02f + 0.14f * hash01(i + 9));
        float h = 0.30f + 0.34f * hash01(i + 13);
        glColor3f(0.26f, 0.52f, 0.19f);
        glPushMatrix();
        glTranslatef(rx, 0.0f, rz);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quad, 0.018f, 0.008f, h, 5, 1);
        glPopMatrix();
        if (i % 3 == 0) {
            glColor3f(0.40f, 0.26f, 0.14f);
            glPushMatrix();
            glTranslatef(rx, h + 0.06f, rz);
            glScalef(0.045f, 0.11f, 0.045f);
            gluSphere(quad, 1.0f, 6, 5);
            glPopMatrix();
        }
    }

    // Lily pads.
    for (int i = 0; i < 5; ++i) {
        float a = hash01(i + 71) * 2.0f * kPi;
        float rr = 0.25f + 0.55f * hash01(i + 79);
        float px = kPondX + std::cos(a) * kPondRx * rr;
        float pz = kPondZ + std::sin(a) * kPondRz * rr;
        glColor3f(0.22f, 0.55f, 0.26f);
        glPushMatrix();
        glTranslatef(px, 0.014f, pz);
        glScalef(0.24f + 0.08f * hash01(i + 83), 1.0f, 0.20f + 0.07f * hash01(i + 89));
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(quad, 0.0f, 1.0f, 12, 1);
        glPopMatrix();
    }

    // A few stones on the bank.
    for (int i = 0; i < 7; ++i) {
        float a = hash01(i + 101) * 2.0f * kPi;
        float sx = kPondX + std::cos(a) * kPondRx * 1.3f;
        float sz = kPondZ + std::sin(a) * kPondRz * 1.3f;
        float r = 0.12f + 0.13f * hash01(i + 107);
        glColor3f(0.45f, 0.46f, 0.47f);
        glPushMatrix();
        glTranslatef(sx, 0.02f, sz);
        glScalef(r, r * 0.55f, r * 0.85f);
        gluSphere(quad, 1.0f, 8, 6);
        glPopMatrix();
    }
}

void drawSteppingPath(GLUquadric* quad) {
    for (int i = 0; i < 16; ++i) {
        float z = 4.45f + static_cast<float>(i) * 0.93f;
        float x = 0.35f * std::sin(z * 0.35f) + (hash01(i + 211) - 0.5f) * 0.22f;
        float r = 0.36f + 0.10f * hash01(i + 223);
        float shade = 0.86f + 0.20f * hash01(i + 227);
        glColor3f(0.47f * shade, 0.46f * shade, 0.44f * shade);
        glPushMatrix();
        glTranslatef(x, 0.005f, z);
        glScalef(r, 0.045f, r * 0.82f);
        gluSphere(quad, 1.0f, 10, 6);
        glPopMatrix();

        if (i % 2 == 0) {
            glColor3f(0.52f, 0.51f, 0.48f);
            for (int side = -1; side <= 1; side += 2) {
                glPushMatrix();
                glTranslatef(x + side * (0.55f + 0.12f * hash01(i + 233)), 0.01f, z + 0.2f);
                glScalef(0.08f, 0.04f, 0.07f);
                gluSphere(quad, 1.0f, 6, 5);
                glPopMatrix();
            }
        }
    }
}

void drawGardenBench() {
    glPushMatrix();
    glTranslatef(6.8f, 0.0f, 7.2f);
    glRotatef(std::atan2(-6.8f, -7.2f) * 180.0f / kPi, 0.0f, 1.0f, 0.0f);

    glColor3f(0.38f, 0.25f, 0.14f);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.72f, 0.24f, 0.0f);
        drawSceneryBox(0.13f, 0.48f, 0.75f);
        glPopMatrix();
    }

    glColor3f(0.47f, 0.32f, 0.18f);
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, 0.50f, -0.30f + static_cast<float>(i) * 0.30f);
        drawSceneryBox(1.72f, 0.07f, 0.19f);
        glPopMatrix();
    }

    glColor3f(0.43f, 0.29f, 0.16f);
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, 0.72f + static_cast<float>(i) * 0.21f, -0.42f);
        glRotatef(-12.0f, 1.0f, 0.0f, 0.0f);
        drawSceneryBox(1.72f, 0.16f, 0.06f);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawDistantHills(GLUquadric* quad) {
    struct Hill { float x, z, rx, ry, top; };
    static const Hill kHills[] = {
        { -21.0f, -28.0f, 13.0f, 9.0f, 2.3f },
        {   1.0f, -31.0f, 17.0f, 11.0f, 3.0f },
        {  22.0f, -29.0f, 14.0f, 9.0f, 2.5f }
    };
    for (const Hill& h : kHills) {
        glColor3f(0.17f, 0.36f, 0.17f);
        glPushMatrix();
        glTranslatef(h.x, h.top - h.ry, h.z);
        glScalef(h.rx, h.ry, 8.0f);
        gluSphere(quad, 1.0f, 16, 8);
        glPopMatrix();
    }
}

void drawDistantTree(GLUquadric* quad, float x, float z, float scale, TreeType type) {
    ColorRGB foliage{0.18f, 0.44f, 0.18f};
    switch (type) {
        case TreeType::Pine:    foliage = {0.10f, 0.31f, 0.15f}; break;
        case TreeType::Birch:   foliage = {0.38f, 0.62f, 0.25f}; break;
        case TreeType::Blossom: foliage = {0.92f, 0.68f, 0.76f}; break;
        case TreeType::Willow:  foliage = {0.31f, 0.56f, 0.25f}; break;
        case TreeType::Maple:   foliage = {0.76f, 0.36f, 0.15f}; break;
        default: break;
    }

    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(scale, scale, scale);
    glColor3f(0.31f, 0.21f, 0.13f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.17f, 0.10f, 1.55f, 7, 1);
    glPopMatrix();

    const float clumps[][4] = {
        { 0.00f, 1.95f,  0.00f, 0.78f },
        {-0.62f, 1.60f,  0.12f, 0.56f },
        { 0.58f, 1.65f, -0.18f, 0.58f }
    };
    for (int i = 0; i < 3; ++i) {
        float shade = 0.86f + 0.20f * hash01(i + static_cast<int>(x * 13.0f) + 301);
        glColor3f(Anim::clampf(foliage.r * shade, 0.0f, 1.0f),
                  Anim::clampf(foliage.g * shade, 0.0f, 1.0f),
                  Anim::clampf(foliage.b * shade, 0.0f, 1.0f));
        glPushMatrix();
        glTranslatef(clumps[i][0], clumps[i][1], clumps[i][2]);
        glScalef(clumps[i][3], clumps[i][3] * 0.88f, clumps[i][3]);
        gluSphere(quad, 1.0f, 8, 6);
        glPopMatrix();
    }
    glPopMatrix();
}

} // namespace

Decorations::Decorations() : fenceEnabled_(true) {
    resetDefaults();
}

void Decorations::resetDefaults() {
    fenceEnabled_ = true;
    rocks_.clear();
    trees_.clear();
    clouds_.clear();
    butterflies_.clear();

    // Starter perimeter rocks
    rocks_.push_back({ -4.6f, -2.5f, 1.0f, 15.0f });
    rocks_.push_back({  4.7f,  2.2f, 1.2f, 65.0f });
    rocks_.push_back({ -4.5f,  2.8f, 0.85f, 110.0f });

    // Starter variety of trees around the meadow (Oak, Pine, Birch, Blossom)
    trees_.push_back({ -7.5f, -5.8f, 1.10f, TreeType::Oak });
    trees_.push_back({  7.4f, -6.0f, 1.22f, TreeType::Pine });
    trees_.push_back({ -8.4f,  3.8f, 1.05f, TreeType::Birch });
    trees_.push_back({  8.2f,  3.6f, 1.10f, TreeType::Blossom });

    // Drifting sky clouds (soft, sun-lit billboards) placed in the visible sky band.
    clouds_.push_back({ -17.0f, 6.4f, -22.0f, 1.65f, 0.30f, 0.0f });
    clouds_.push_back({  -6.0f, 7.6f, -27.0f, 2.00f, 0.22f, 1.7f });
    clouds_.push_back({   5.0f, 5.8f, -20.0f, 1.50f, 0.36f, 3.1f });
    clouds_.push_back({  16.0f, 7.0f, -26.0f, 1.85f, 0.26f, 4.6f });
    clouds_.push_back({  -1.0f, 8.2f, -30.0f, 2.10f, 0.20f, 5.9f });

    // Starter butterflies
    butterflies_.push_back({ -0.8f,  0.4f, 1.35f, 1.6f, 0.65f, 0.0f,  {0.98f, 0.65f, 0.20f} });
    butterflies_.push_back({  1.1f, -0.5f, 1.55f, 1.9f, 0.55f, 2.1f,  {0.45f, 0.78f, 0.98f} });
}

void Decorations::clearAll() {
    fenceEnabled_ = false;
    rocks_.clear();
    trees_.clear();
    clouds_.clear();
    butterflies_.clear();
}

void Decorations::addRock() {
    static const float kSpots[][4] = {
        {  4.65f, -2.6f, 0.95f,  40.0f },
        { -3.8f,   3.7f, 1.10f,  85.0f },
        {  3.5f,  -3.7f, 0.80f, 140.0f },
        { -4.8f,   0.3f, 1.15f,  25.0f },
        {  4.8f,  -0.4f, 0.90f,  95.0f },
        {  0.4f,   3.7f, 1.05f,  55.0f }
    };
    size_t idx = rocks_.size() % 6;
    float jitter = static_cast<float>(rocks_.size() / 6) * 0.45f;
    rocks_.push_back({
        kSpots[idx][0] + jitter,
        kSpots[idx][1] - jitter * 0.5f,
        kSpots[idx][2],
        kSpots[idx][3]
    });
}

void Decorations::addTree() {
    static const float kSpots[][3] = {
        {  0.2f, -7.4f, 1.25f },
        { -9.6f, -0.6f, 1.00f },
        {  9.6f, -0.8f, 1.12f },
        { -4.8f, -7.8f, 1.08f },
        {  4.9f, -7.6f, 1.15f },
        { -5.2f,  6.8f, 1.05f }
    };
    size_t count = trees_.size();
    size_t idx = count % 6;
    float jitter = static_cast<float>(count / 6) * 0.85f;
    TreeType type = static_cast<TreeType>(count % 6);
    trees_.push_back({
        kSpots[idx][0] + jitter,
        kSpots[idx][1] - jitter * 0.4f,
        kSpots[idx][2],
        type
    });
}

void Decorations::addButterfly() {
    static const ColorRGB kColors[] = {
        { 0.98f, 0.65f, 0.20f },
        { 0.45f, 0.78f, 0.98f },
        { 0.96f, 0.46f, 0.72f },
        { 0.98f, 0.90f, 0.30f },
        { 0.72f, 0.52f, 0.98f }
    };
    size_t idx = butterflies_.size();
    float cx = -1.6f + static_cast<float>((idx * 13) % 32) * 0.1f;
    float cz = -1.2f + static_cast<float>((idx * 17) % 24) * 0.1f;
    butterflies_.push_back({
        cx, cz,
        1.15f + static_cast<float>(idx % 4) * 0.20f,
        1.3f + static_cast<float>(idx % 3) * 0.45f,
        0.55f + static_cast<float>(idx % 3) * 0.12f,
        static_cast<float>(idx) * 1.4f,
        kColors[idx % 5]
    });
}

void Decorations::setLavenderTargets(const std::vector<Vec3>& targets) {
    lavenderTargets_ = targets;
    bees_.clear();
    if (targets.empty()) return;

    const size_t maxBees = 12;
    for (size_t i = 0; i < targets.size() && bees_.size() < maxBees; ++i) {
        const Vec3& pos = targets[i];
        for (int k = 0; k < 2 && bees_.size() < maxBees; ++k) {
            BeeItem bee;
            bee.centerX = pos.x;
            bee.centerZ = pos.z;
            bee.baseY = std::max(0.55f, pos.y * 0.92f + 0.12f * static_cast<float>(k));
            bee.radius = 0.24f + 0.10f * static_cast<float>(k);
            bee.speed = 2.4f + 0.65f * static_cast<float>((i + k) % 3);
            bee.phase = static_cast<float>(i * 2 + k) * 1.65f;
            bees_.push_back(bee);
        }
    }
}

int Decorations::getActiveBeeCount(float sunlight) const {
    float dayFactor = Anim::smoothstep(0.10f, 0.34f, Anim::clamp01(sunlight));
    if (dayFactor <= 0.15f) return 0;
    return static_cast<int>(bees_.size());
}

int Decorations::getActiveButterflyCount(float sunlight) const {
    float dayFactor = Anim::smoothstep(0.10f, 0.34f, Anim::clamp01(sunlight));
    if (dayFactor <= 0.15f) return 0;
    return static_cast<int>(butterflies_.size());
}

void Decorations::update(float /*dt*/) {
    // Cloud drift, bee, and butterfly paths are parameterized by timeSec in render()
}

void Decorations::render(float timeSec, float sunlight,
                         float lightX, float lightY, float lightZ) const {
    renderMeadowScenery(timeSec, sunlight);

    if (fenceEnabled_) {
        renderFence();
    }
    for (const auto& r : rocks_) {
        renderRock(r);
    }
    for (const auto& t : trees_) {
        renderTree(t);
    }
    for (const auto& c : clouds_) {
        renderCloud(c, timeSec, sunlight, lightX, lightY, lightZ);
    }
    float dayFactor = Anim::smoothstep(0.10f, 0.34f, Anim::clamp01(sunlight));
    for (size_t i = 0; i < butterflies_.size(); ++i) {
        renderButterfly(butterflies_[i], i, timeSec, dayFactor);
    }
    for (const auto& bee : bees_) {
        renderBee(bee, timeSec, dayFactor);
    }
    renderFireflies(timeSec, sunlight);
}

static void drawBox(float w, float h, float d) {
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    float hd = d * 0.5f;
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(-hw, -hh, hd); glVertex3f(hw, -hh, hd); glVertex3f(hw, hh, hd); glVertex3f(-hw, hh, hd);
    glNormal3f(0, 0, -1);
    glVertex3f(hw, -hh, -hd); glVertex3f(-hw, -hh, -hd); glVertex3f(-hw, hh, -hd); glVertex3f(hw, hh, -hd);
    glNormal3f(-1, 0, 0);
    glVertex3f(-hw, -hh, -hd); glVertex3f(-hw, -hh, hd); glVertex3f(-hw, hh, hd); glVertex3f(-hw, hh, -hd);
    glNormal3f(1, 0, 0);
    glVertex3f(hw, -hh, hd); glVertex3f(hw, -hh, -hd); glVertex3f(hw, hh, -hd); glVertex3f(hw, hh, hd);
    glNormal3f(0, 1, 0);
    glVertex3f(-hw, hh, hd); glVertex3f(hw, hh, hd); glVertex3f(hw, hh, -hd); glVertex3f(-hw, hh, -hd);
    glEnd();
}

void Decorations::renderFence() const {
    const float fx = Soil::kHalfWidth + 0.55f;
    const float fz = Soil::kHalfDepth + 0.55f;
    glColor3f(0.68f, 0.50f, 0.32f);

    for (int side = -1; side <= 1; side += 2) {
        float z = static_cast<float>(side) * fz;
        for (float x = -fx; x <= fx + 0.01f; x += 0.95f) {
            if (side == 1 && std::abs(x) < 0.75f) continue;
            glPushMatrix();
            glTranslatef(x, 0.28f, z);
            drawBox(0.11f, 0.60f, 0.11f);
            glPopMatrix();
        }
        if (side == -1) {
            glPushMatrix();
            glTranslatef(0.0f, 0.36f, z);
            drawBox(fx * 2.0f, 0.07f, 0.06f);
            glTranslatef(0.0f, -0.18f, 0.0f);
            drawBox(fx * 2.0f, 0.07f, 0.06f);
            glPopMatrix();
        } else {
            float segW = fx - 0.8f;
            for (int lr = -1; lr <= 1; lr += 2) {
                glPushMatrix();
                glTranslatef(static_cast<float>(lr) * (0.8f + segW * 0.5f), 0.36f, z);
                drawBox(segW, 0.07f, 0.06f);
                glTranslatef(0.0f, -0.18f, 0.0f);
                drawBox(segW, 0.07f, 0.06f);
                glPopMatrix();
            }
        }
    }

    for (int side = -1; side <= 1; side += 2) {
        float x = static_cast<float>(side) * fx;
        for (float z = -fz + 0.8f; z <= fz - 0.79f; z += 0.95f) {
            glPushMatrix();
            glTranslatef(x, 0.28f, z);
            drawBox(0.11f, 0.60f, 0.11f);
            glPopMatrix();
        }
        glPushMatrix();
        glTranslatef(x, 0.36f, 0.0f);
        drawBox(0.06f, 0.07f, fz * 2.0f);
        glTranslatef(0.0f, -0.18f, 0.0f);
        drawBox(0.06f, 0.07f, fz * 2.0f);
        glPopMatrix();
    }
}

void Decorations::renderRock(const RockItem& r) const {
    GLUquadric* quad = gluNewQuadric();
    glPushMatrix();
    glTranslatef(r.x, 0.06f * r.scale, r.z);
    glRotatef(r.rotY, 0.0f, 1.0f, 0.0f);

    glColor3f(0.48f, 0.49f, 0.51f);
    glPushMatrix();
    glScalef(0.28f * r.scale, 0.17f * r.scale, 0.22f * r.scale);
    gluSphere(quad, 1.0, 9, 7);
    glPopMatrix();

    glColor3f(0.42f, 0.43f, 0.45f);
    glPushMatrix();
    glTranslatef(0.16f * r.scale, -0.02f * r.scale, 0.08f * r.scale);
    glScalef(0.16f * r.scale, 0.11f * r.scale, 0.14f * r.scale);
    gluSphere(quad, 1.0, 8, 6);
    glPopMatrix();

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void Decorations::renderTree(const TreeItem& t) const {
    GLUquadric* quad = gluNewQuadric();
    glPushMatrix();
    glTranslatef(t.x, -0.04f, t.z);
    glScalef(t.scale, t.scale, t.scale);

    switch (t.type) {
        case TreeType::Oak: {
            glColor3f(0.34f, 0.22f, 0.13f);
            drawBranch(quad, 0.0f, 0.0f, 0.0f, 0.04f, 1.80f, 0.0f, 0.31f, 0.17f);
            glColor3f(0.30f, 0.19f, 0.11f);
            drawBranch(quad, 0.03f, 1.05f, 0.0f, -0.78f, 1.95f, 0.24f, 0.13f, 0.07f);
            drawBranch(quad, 0.03f, 1.15f, 0.0f,  0.82f, 1.92f, -0.20f, 0.14f, 0.07f);
            drawBranch(quad, 0.03f, 1.35f, 0.0f,  0.18f, 2.10f,  0.72f, 0.11f, 0.06f);

            drawFoliageCluster(quad,  0.00f, 2.35f,  0.00f, 0.62f, 0.40f, {0.17f, 0.43f, 0.16f}, 1);
            drawFoliageCluster(quad, -0.86f, 2.00f,  0.20f, 0.52f, 0.34f, {0.21f, 0.50f, 0.18f}, 9);
            drawFoliageCluster(quad,  0.88f, 2.02f, -0.18f, 0.52f, 0.34f, {0.15f, 0.47f, 0.15f}, 17);
            drawFoliageCluster(quad,  0.18f, 2.08f,  0.78f, 0.48f, 0.32f, {0.24f, 0.54f, 0.20f}, 25);
            break;
        }
        case TreeType::Pine: {
            glColor3f(0.30f, 0.19f, 0.12f);
            drawBranch(quad, 0.0f, 0.0f, 0.0f, 0.0f, 2.30f, 0.0f, 0.20f, 0.06f);

            for (int tier = 0; tier < 5; ++tier) {
                float f = static_cast<float>(tier);
                float y = 0.68f + f * 0.42f;
                float spread = 0.90f - f * 0.16f;
                float shade = 0.88f + 0.045f * f;
                drawFoliageCluster(quad, 0.0f, y, 0.0f, spread, 0.40f - f * 0.035f,
                                   {0.09f * shade, 0.31f * shade, 0.14f * shade}, 31 + tier * 11);
            }
            drawFoliageCluster(quad, 0.0f, 2.42f, 0.0f, 0.20f, 0.26f, {0.13f, 0.40f, 0.18f}, 91);
            break;
        }
        case TreeType::Birch: {
            glColor3f(0.88f, 0.87f, 0.84f);
            drawBranch(quad, 0.0f, 0.0f, 0.0f, 0.03f, 2.25f, 0.0f, 0.15f, 0.08f);

            glColor3f(0.24f, 0.22f, 0.20f);
            for (int r = 0; r < 5; ++r) {
                float y = 0.34f + static_cast<float>(r) * 0.40f;
                glPushMatrix();
                glTranslatef(0.0f, y, 0.0f);
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                gluCylinder(quad, 0.142f - 0.011f * r, 0.138f - 0.011f * r, 0.05f, 8, 1);
                glPopMatrix();
            }

            glColor3f(0.70f, 0.70f, 0.66f);
            drawBranch(quad, 0.02f, 1.35f, 0.0f, -0.62f, 1.95f, 0.18f, 0.07f, 0.035f);
            drawBranch(quad, 0.02f, 1.55f, 0.0f,  0.56f, 2.05f, -0.16f, 0.06f, 0.03f);

            // Airy yellow-green foliage, several small translucent-looking clumps.
            drawFoliageCluster(quad, 0.00f, 2.45f,  0.00f, 0.46f, 0.29f, {0.38f, 0.65f, 0.25f}, 101);
            drawFoliageCluster(quad, -0.60f, 2.00f,  0.16f, 0.38f, 0.25f, {0.44f, 0.71f, 0.29f}, 113);
            drawFoliageCluster(quad,  0.58f, 2.08f, -0.14f, 0.38f, 0.25f, {0.33f, 0.62f, 0.22f}, 125);
            break;
        }
        case TreeType::Blossom: {
            glColor3f(0.30f, 0.19f, 0.15f);
            drawBranch(quad, 0.0f, 0.0f, 0.0f, 0.0f, 1.65f, 0.0f, 0.22f, 0.11f);
            drawBranch(quad, 0.0f, 0.95f, 0.0f, -0.62f, 1.75f, 0.18f, 0.10f, 0.05f);
            drawBranch(quad, 0.0f, 1.05f, 0.0f,  0.66f, 1.72f, -0.16f, 0.10f, 0.05f);

            drawFoliageCluster(quad,  0.00f, 1.95f,  0.00f, 0.52f, 0.32f, {0.96f, 0.68f, 0.78f}, 141);
            drawFoliageCluster(quad, -0.70f, 1.72f,  0.18f, 0.40f, 0.26f, {0.98f, 0.78f, 0.85f}, 153);
            drawFoliageCluster(quad,  0.72f, 1.70f, -0.18f, 0.40f, 0.26f, {0.93f, 0.62f, 0.74f}, 165);
            break;
        }
        case TreeType::Willow: {
            glColor3f(0.36f, 0.26f, 0.16f);
            drawBranch(quad, 0.0f, 0.0f, 0.0f, 0.02f, 2.10f, 0.0f, 0.23f, 0.10f);

            for (int i = 0; i < 8; ++i) {
                float a = static_cast<float>(i) * 2.0f * kPi / 8.0f;
                float sx = 0.18f * std::cos(a);
                float sz = 0.18f * std::sin(a);
                float tx = 1.15f * std::cos(a);
                float tz = 1.15f * std::sin(a);
                glColor3f(0.42f, 0.31f, 0.18f);
                drawBranch(quad, 0.02f, 1.95f, 0.0f, tx * 0.75f, 2.30f, tz * 0.75f, 0.07f, 0.035f);
                glColor3f(0.46f, 0.34f, 0.19f);
                drawBranch(quad, tx * 0.75f, 2.30f, tz * 0.75f, tx, 0.95f, tz, 0.035f, 0.012f);
                drawFoliageCluster(quad, tx, 1.10f, tz, 0.16f, 0.22f,
                                   {0.36f, 0.60f, 0.28f}, 181 + i * 9);
            }
            drawFoliageCluster(quad, 0.0f, 2.30f, 0.0f, 0.42f, 0.28f, {0.30f, 0.58f, 0.24f}, 260);
            break;
        }
        case TreeType::Maple: {
            glColor3f(0.33f, 0.21f, 0.14f);
            drawBranch(quad, 0.0f, 0.0f, 0.0f, 0.0f, 1.85f, 0.0f, 0.26f, 0.13f);
            glColor3f(0.30f, 0.19f, 0.12f);
            drawBranch(quad, 0.0f, 1.00f, 0.0f, -0.85f, 1.90f, 0.10f, 0.12f, 0.06f);
            drawBranch(quad, 0.0f, 1.10f, 0.0f,  0.80f, 1.88f, -0.20f, 0.12f, 0.06f);
            drawBranch(quad, 0.0f, 1.30f, 0.0f,  0.10f, 2.00f,  0.78f, 0.10f, 0.05f);

            drawFoliageCluster(quad,  0.00f, 2.30f,  0.00f, 0.60f, 0.38f, {0.78f, 0.32f, 0.14f}, 271);
            drawFoliageCluster(quad, -0.88f, 2.00f,  0.14f, 0.46f, 0.31f, {0.88f, 0.45f, 0.16f}, 283);
            drawFoliageCluster(quad,  0.84f, 1.98f, -0.18f, 0.46f, 0.31f, {0.72f, 0.36f, 0.12f}, 295);
            drawFoliageCluster(quad,  0.10f, 2.02f,  0.80f, 0.44f, 0.29f, {0.92f, 0.56f, 0.20f}, 307);
            break;
        }
    }

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void Decorations::renderMeadowScenery(float timeSec, float sunlight) const {
    float night = 1.0f - Anim::smoothstep(0.10f, 0.34f, sunlight);
    GLUquadric* quad = gluNewQuadric();

    drawDistantHills(quad);

    // A tree line well beyond the fence gives the meadow depth.
    static const TreeItem kDistantTrees[] = {
        {-14.0f, -14.0f, 1.30f, TreeType::Oak},
        {-10.0f, -18.0f, 1.10f, TreeType::Pine},
        {  2.0f, -19.0f, 1.20f, TreeType::Birch},
        { 12.0f, -17.0f, 1.15f, TreeType::Maple},
        { 18.0f,  -8.0f, 1.05f, TreeType::Pine},
        { 17.0f,   4.0f, 1.10f, TreeType::Blossom},
        { 12.0f,  13.0f, 1.20f, TreeType::Oak},
        { -2.0f,  17.0f, 1.00f, TreeType::Willow},
        {-13.0f,  14.0f, 1.15f, TreeType::Birch},
        {-18.0f,   3.0f, 1.25f, TreeType::Pine},
        {-17.0f,  -6.0f, 1.10f, TreeType::Maple},
        {  6.0f, -16.0f, 0.95f, TreeType::Blossom}
    };
    for (const TreeItem& t : kDistantTrees) {
        drawDistantTree(quad, t.x, t.z, t.scale, t.type);
    }

    static const ColorRGB kFlowerColors[] = {
        {0.98f, 0.86f, 0.24f}, {0.96f, 0.96f, 0.98f},
        {0.72f, 0.52f, 0.92f}, {0.96f, 0.56f, 0.72f},
        {0.48f, 0.72f, 0.96f}, {0.98f, 0.62f, 0.30f}
    };

    int seed = 1;
    for (int gz = -20; gz <= 20; gz += 2) {
        for (int gx = -20; gx <= 20; gx += 2) {
            float x = static_cast<float>(gx) + (hash01(seed * 3 + 1) - 0.5f) * 1.7f;
            float z = static_cast<float>(gz) + (hash01(seed * 3 + 2) - 0.5f) * 1.7f;
            if (isGardenArea(x, z) || isInPond(x, z) || isOnPath(x, z)) {
                ++seed;
                continue;
            }
            drawGrassTuft(x, z, seed);
            if (hash01(seed * 5 + 3) > 0.84f) {
                float h = 0.20f + 0.17f * hash01(seed * 7 + 9);
                drawWildflower(x + 0.22f, z - 0.16f, h,
                               kFlowerColors[seed % 6], seed);
            }
            ++seed;
        }
    }

    // Shrubs / berry bushes scattered through the grass.
    static const float kShrubs[][4] = {
        { -9.5f, -2.5f, 1.00f, 401.0f },
        {-10.5f,  6.5f, 1.20f, 407.0f },
        { -3.0f, -9.0f, 0.90f, 411.0f },
        {  5.5f, -9.5f, 1.10f, 419.0f },
        { 10.5f,  2.0f, 1.00f, 421.0f },
        {  9.0f,  9.5f, 1.15f, 431.0f },
        { -6.5f, 10.5f, 1.00f, 433.0f },
        {  2.0f, 12.5f, 0.90f, 439.0f },
        { 14.5f,  6.0f, 1.10f, 443.0f },
        {-14.0f, -9.0f, 1.00f, 449.0f }
    };
    for (const auto& s : kShrubs) {
        ColorRGB base = (static_cast<int>(s[3]) % 3 == 0)
                            ? ColorRGB{0.24f, 0.52f, 0.20f}
                            : ColorRGB{0.19f, 0.44f, 0.17f};
        drawFoliageCluster(quad, s[0], 0.38f * s[2], s[1],
                           0.46f * s[2], 0.30f * s[2], base, static_cast<int>(s[3]));
        if (static_cast<int>(s[3]) % 3 == 0) {
            for (int b = 0; b < 4; ++b) {
                float a = hash01(static_cast<int>(s[3]) + b * 7) * 2.0f * kPi;
                glColor3f(0.82f, 0.18f, 0.20f);
                glPushMatrix();
                glTranslatef(s[0] + std::cos(a) * 0.40f * s[2],
                             0.40f * s[2] + 0.10f * hash01(static_cast<int>(s[3]) + b),
                             s[1] + std::sin(a) * 0.36f * s[2]);
                glScalef(0.045f, 0.045f, 0.045f);
                gluSphere(quad, 1.0f, 6, 5);
                glPopMatrix();
            }
        }
    }

    // Small scattered pebbles.
    for (int i = 0; i < 54; ++i) {
        float x = -20.0f + hash01(i * 3 + 601) * 40.0f;
        float z = -20.0f + hash01(i * 3 + 607) * 40.0f;
        if (isGardenArea(x, z) || isInPond(x, z) || isOnPath(x, z)) continue;
        float r = 0.05f + 0.09f * hash01(i + 613);
        float shade = 0.80f + 0.30f * hash01(i + 617);
        glColor3f(0.46f * shade, 0.47f * shade, 0.48f * shade);
        glPushMatrix();
        glTranslatef(x, 0.01f, z);
        glScalef(r, r * 0.50f, r * 0.80f);
        gluSphere(quad, 1.0f, 7, 5);
        glPopMatrix();
    }

    drawSteppingPath(quad);
    drawPond(quad, timeSec, night);
    drawGardenBench();

    gluDeleteQuadric(quad);
}

void Decorations::renderFireflies(float timeSec, float sunlight) const {
    float night = 1.0f - Anim::smoothstep(0.10f, 0.34f, sunlight);
    if (night <= 0.02f) return;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    for (int i = 0; i < 36; ++i) {
        float a = hash01(i + 701) * 2.0f * kPi;
        float rr = 5.5f + 10.0f * hash01(i + 709);
        float px = std::cos(a) * rr;
        float pz = std::sin(a) * rr;
        float py = 0.42f + 0.42f * (0.5f + 0.5f * std::sin(timeSec * 1.3f + i * 0.7f));
        float pulse = 0.5f + 0.5f * std::sin(timeSec * 3.0f + i * 1.9f);
        glPointSize(2.5f + 3.0f * pulse);
        glColor4f(0.72f, 1.0f, 0.38f, night * (0.20f + 0.75f * pulse));
        glBegin(GL_POINTS);
        glVertex3f(px, py, pz);
        glEnd();
    }

    glPointSize(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void Decorations::renderCloud(const CloudItem& c, float timeSec, float sunlight,
                              float lightX, float lightY, float lightZ) const {
    struct Puff {
        float ox, oy, oz, radius, shade;
    };
    // Ordered roughly back-to-front so translucent layers composite cleanly.
    static const Puff kPuffs[] = {
        {-0.75f, -0.28f, -0.22f, 0.80f, -0.9f},
        { 0.28f, -0.26f, -0.18f, 0.84f, -0.8f},
        {-0.44f,  0.32f, -0.16f, 0.82f,  0.7f},
        { 0.52f,  0.26f, -0.12f, 0.86f,  0.6f},
        {-1.45f, -0.06f,  0.00f, 0.78f, -0.3f},
        { 1.48f,  0.02f,  0.04f, 0.80f, -0.2f},
        {-1.02f,  0.18f,  0.10f, 0.90f,  0.2f},
        { 1.06f,  0.10f,  0.12f, 0.92f,  0.3f},
        {-0.10f,  0.16f,  0.00f, 1.08f,  0.5f},
        { 0.00f,  0.36f,  0.08f, 0.86f,  1.0f}
    };

    const float span = 48.0f;
    float rawX = c.startX + timeSec * c.speed + 24.0f;
    float x = std::fmod(rawX, span) - 24.0f;
    float baseY = c.y + 0.13f * std::sin(timeSec * 0.32f + c.phase);

    // Day clouds are bright white with warm sun-lit tops and cool blue bases;
    // at night the same volumes become silver-edged dark blue-grey.
    float night = 1.0f - Anim::smoothstep(0.10f, 0.34f, sunlight);
    float day = 1.0f - night;
    ColorRGB top {
        Anim::lerpf(0.17f, 0.98f, day),
        Anim::lerpf(0.22f, 0.98f, day),
        Anim::lerpf(0.36f, 1.00f, day)
    };
    ColorRGB bottom {
        Anim::lerpf(0.10f, 0.62f, day),
        Anim::lerpf(0.14f, 0.69f, day),
        Anim::lerpf(0.26f, 0.80f, day)
    };
    ColorRGB rim {
        Anim::lerpf(0.76f, 1.00f, day),
        Anim::lerpf(0.84f, 0.88f, day),
        Anim::lerpf(1.00f, 0.62f, day)
    };

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    const CameraBasis basis = getCameraBasis();
    for (size_t i = 0; i < sizeof(kPuffs) / sizeof(kPuffs[0]); ++i) {
        const Puff& p = kPuffs[i];
        float px = x + p.ox * c.scale;
        float py = baseY + p.oy * c.scale * 0.62f;
        float pz = c.z + p.oz * c.scale * 0.80f;
        float radius = p.radius * c.scale;

        // How strongly this puff faces the sun/moon.
        float lx = lightX - px, ly = lightY - py, lz = lightZ - pz;
        float ll = std::sqrt(lx * lx + ly * ly + lz * lz);
        float facing = 0.5f;
        if (ll > 1.0e-4f) {
            lx /= ll; ly /= ll; lz /= ll;
            float rightDot = lx * basis.rx + ly * basis.ry + lz * basis.rz;
            facing = Anim::clamp01(0.5f + 0.5f * (0.68f * ly + 0.32f * rightDot));
        }

        float t = 0.5f + 0.5f * p.shade;
        float rimAmt = 0.46f * facing * facing;
        float r = Anim::lerpf(Anim::lerpf(bottom.r, top.r, t), rim.r, rimAmt);
        float g = Anim::lerpf(Anim::lerpf(bottom.g, top.g, t), rim.g, rimAmt);
        float b = Anim::lerpf(Anim::lerpf(bottom.b, top.b, t), rim.b, rimAmt);
        float alpha = (0.42f + 0.12f * hash01(static_cast<int>(i) + static_cast<int>(c.phase * 7.0f)));

        drawCloudPuff(px, py, pz, radius,
                      Anim::clampf(r, 0.0f, 1.0f),
                      Anim::clampf(g, 0.0f, 1.0f),
                      Anim::clampf(b, 0.0f, 1.0f),
                      alpha, basis, static_cast<int>(i) + static_cast<int>(c.phase * 11.0f));
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void Decorations::renderButterfly(const ButterflyItem& b, size_t index,
                                  float timeSec, float dayFactor) const {
    if (dayFactor <= 0.15f) return;

    float centerX = b.centerX;
    float centerZ = b.centerZ;
    float baseY = b.baseY;
    float radius = b.radius;
    if (!lavenderTargets_.empty()) {
        const Vec3& target = lavenderTargets_[index % lavenderTargets_.size()];
        centerX = Anim::lerpf(b.centerX, target.x, 0.72f);
        centerZ = Anim::lerpf(b.centerZ, target.z, 0.72f);
        baseY = std::max(0.75f, target.y + 0.25f);
        radius = std::min(b.radius, 0.85f);
    }

    float t = timeSec * b.speed + b.phase;
    float px = centerX + radius * std::sin(t);
    float pz = centerZ + radius * 0.65f * std::sin(t * 2.0f);
    float py = baseY + 0.18f * std::sin(t * 3.1f);

    float vx = radius * std::cos(t);
    float vz = radius * 0.65f * 2.0f * std::cos(t * 2.0f);
    float headingDeg = std::atan2(vx, vz) * (180.0f / 3.14159265f);
    float flapDeg = 42.0f * std::sin(timeSec * 14.0f + b.phase);
    float scaleVis = Anim::smoothstep(0.15f, 0.35f, dayFactor);

    glPushMatrix();
    glTranslatef(px, py, pz);
    glRotatef(headingDeg, 0.0f, 1.0f, 0.0f);
    glScalef(scaleVis, scaleVis, scaleVis);

    glColor3f(0.15f, 0.12f, 0.10f);
    glPushMatrix();
    glScalef(0.02f, 0.02f, 0.09f);
    GLUquadric* quad = gluNewQuadric();
    gluSphere(quad, 1.0, 6, 6);
    gluDeleteQuadric(quad);
    glPopMatrix();

    glColor3f(b.color.r, b.color.g, b.color.b);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glRotatef(static_cast<float>(side) * flapDeg, 0.0f, 0.0f, 1.0f);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, 0.0f, 0.04f);
        glVertex3f(static_cast<float>(side) * 0.14f, 0.02f, 0.09f);
        glVertex3f(static_cast<float>(side) * 0.11f, 0.0f, -0.07f);
        glEnd();
        glPopMatrix();
    }

    glPopMatrix();
}

void Decorations::renderBee(const BeeItem& bee, float timeSec, float dayFactor) const {
    if (dayFactor <= 0.15f) return;

    float t = timeSec * bee.speed + bee.phase;
    float px = bee.centerX + bee.radius * std::sin(t);
    float pz = bee.centerZ + bee.radius * 0.78f * std::cos(t * 1.5f);
    float py = bee.baseY + 0.08f * std::sin(t * 2.7f);

    float vx = bee.radius * std::cos(t);
    float vz = -bee.radius * 0.78f * 1.5f * std::sin(t * 1.5f);
    float headingDeg = std::atan2(vx, vz) * (180.0f / 3.14159265f);
    float wingFlap = 36.0f * std::sin(timeSec * 42.0f + bee.phase);
    float scaleVis = Anim::smoothstep(0.15f, 0.35f, dayFactor);

    glPushMatrix();
    glTranslatef(px, py, pz);
    glRotatef(headingDeg, 0.0f, 1.0f, 0.0f);
    glScalef(scaleVis, scaleVis, scaleVis);

    GLUquadric* quad = gluNewQuadric();

    // Golden-yellow thorax/abdomen
    glColor3f(0.96f, 0.76f, 0.12f);
    glPushMatrix();
    glScalef(0.024f, 0.022f, 0.044f);
    gluSphere(quad, 1.0, 8, 6);
    glPopMatrix();

    // Dark stripe band & head
    glColor3f(0.12f, 0.10f, 0.08f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.012f);
    glScalef(0.025f, 0.023f, 0.014f);
    gluSphere(quad, 1.0, 8, 6);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.0f, 0.002f, 0.036f);
    glScalef(0.016f, 0.016f, 0.016f);
    gluSphere(quad, 1.0, 6, 6);
    glPopMatrix();

    gluDeleteQuadric(quad);

    // Translucent buzzing wings
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.88f, 0.94f, 1.0f, 0.72f);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(static_cast<float>(side) * 0.014f, 0.016f, 0.005f);
        glRotatef(static_cast<float>(side) * wingFlap, 0.0f, 0.0f, 1.0f);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, 0.0f, 0.015f);
        glVertex3f(static_cast<float>(side) * 0.055f, 0.008f, 0.010f);
        glVertex3f(static_cast<float>(side) * 0.040f, 0.0f, -0.022f);
        glEnd();
        glPopMatrix();
    }
    glDisable(GL_BLEND);

    glPopMatrix();
}

} // namespace FlowerSim
