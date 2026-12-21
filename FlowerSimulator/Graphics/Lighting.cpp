#include "Lighting.h"
#include "Animation.h"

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

// Celestial objects sit in front of the default camera view.
constexpr float kCelestialDirX = -0.5736f;
constexpr float kCelestialDirZ = -0.8192f;

// Deterministic pseudo-random value in [0, 1).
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

// Camera-facing disc with an optional soft (transparent) edge.
void drawGlowDisc(float cx, float cy, float cz, float radius,
                  float r, float g, float b, float centerAlpha,
                  float edgeAlpha, const CameraBasis& basis,
                  int segments = 32) {
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(r, g, b, centerAlpha);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= segments; ++i) {
        float a = static_cast<float>(i) * 2.0f * kPi / static_cast<float>(segments);
        float ca = std::cos(a) * radius;
        float sa = std::sin(a) * radius;
        glColor4f(r, g, b, edgeAlpha);
        glVertex3f(cx + ca * basis.rx + sa * basis.ux,
                   cy + ca * basis.ry + sa * basis.uy,
                   cz + ca * basis.rz + sa * basis.uz);
    }
    glEnd();
}

} // namespace

Lighting::Lighting() : sunlight_(0.78f), sunAzimuth_(0.28f) {}

void Lighting::setSunlight(float level) {
    sunlight_ = Anim::clamp01(level);
}

void Lighting::setSunAzimuth(float azimuth) {
    sunAzimuth_ = Anim::clamp01(azimuth);
}

void Lighting::adjustSunAzimuth(float delta) {
    setSunAzimuth(sunAzimuth_ + delta);
}

void Lighting::adjustSunlight(float delta) {
    setSunlight(sunlight_ + delta);
}

void Lighting::toggleDayNight() {
    setSunlight(isNight() ? 0.92f : 0.04f);
}

bool Lighting::isNight() const {
    return getDayFactor() < 0.5f;
}

float Lighting::getDayFactor() const {
    // Twilight band between 0.10 and 0.34 sunlight.
    return Anim::smoothstep(0.10f, 0.34f, sunlight_);
}

void Lighting::celestialAngles(float& outElevAngle, float& outDirX, float& outDirZ) const {
    // Sun/moon arcs across the sky from East (+X) through Noon (-Z) to West (-X).
    float azRad = Anim::lerpf(1.32f, -1.32f, sunAzimuth_);
    outDirX = std::sin(azRad);
    outDirZ = -std::cos(azRad);
    float arcLift = 0.12f * std::sin(sunAzimuth_ * kPi);
    outElevAngle = Anim::lerpf(0.06f, 0.30f, sunlight_) + arcLift;
}

void Lighting::getCelestialPosition(float& outX, float& outY, float& outZ) const {
    float angle = 0.0f, dirX = kCelestialDirX, dirZ = kCelestialDirZ;
    celestialAngles(angle, dirX, dirZ);
    float horizontal = 30.0f * std::cos(angle);
    outX = dirX * horizontal;
    outY = 30.0f * std::sin(angle) * 0.65f + 1.6f;
    outZ = dirZ * horizontal;
}

void Lighting::init() const {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    GLfloat matSpec[] = { 0.20f, 0.20f, 0.20f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24.0f);
}

void Lighting::apply() const {
    const float night = 1.0f - getDayFactor();

    // Day sky runs from warm twilight to clear blue; night sky is deep navy.
    float dayR = Anim::lerpf(0.14f, 0.56f, sunlight_);
    float dayG = Anim::lerpf(0.18f, 0.79f, sunlight_);
    float dayB = Anim::lerpf(0.30f, 0.96f, sunlight_);
    float skyR = Anim::lerpf(dayR, 0.020f, night);
    float skyG = Anim::lerpf(dayG, 0.035f, night);
    float skyB = Anim::lerpf(dayB, 0.095f, night);
    glClearColor(skyR, skyG, skyB, 1.0f);

    // Subtle atmospheric fog matching the sky.
    GLfloat fogColor[] = { skyR, skyG, skyB, 1.0f };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_START, 24.0f);
    glFogf(GL_FOG_END, 70.0f);

    // Sun/moon arc from low horizon to high noon.
    float angle = 0.0f, dirX = kCelestialDirX, dirZ = kCelestialDirZ;
    celestialAngles(angle, dirX, dirZ);
    float lightHorizontal = 14.0f * std::cos(angle);
    float sunX = dirX * lightHorizontal;
    float sunY = 14.0f * std::sin(angle) * 0.65f + 1.2f;
    float sunZ = dirZ * lightHorizontal;
    GLfloat light0Pos[] = { sunX, sunY, sunZ, 0.0f }; // directional

    float amb = Anim::lerpf(Anim::lerpf(0.16f, 0.36f, sunlight_), 0.08f, night);
    float diff = Anim::lerpf(Anim::lerpf(0.30f, 0.95f, sunlight_), 0.22f, night);
    float warmBoost = Anim::lerpf(0.12f, 0.0f, sunlight_) * (1.0f - night);

    GLfloat l0Amb[]  = { amb * 0.95f, amb * 0.95f, Anim::lerpf(amb * 1.02f, amb * 1.35f, night), 1.0f };
    GLfloat l0Diff[] = {
        Anim::lerpf(diff + warmBoost, diff * 0.66f, night),
        Anim::lerpf(diff * 0.97f,     diff * 0.78f, night),
        Anim::lerpf(diff * 0.90f,     diff * 1.15f, night),
        1.0f
    };
    GLfloat spec = Anim::lerpf(0.35f * sunlight_, 0.09f, night);
    GLfloat l0Spec[] = { spec, spec, spec, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, l0Amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, l0Diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, l0Spec);

    // Soft opposite sky fill light so shaded sides of petals remain readable.
    GLfloat light1Pos[] = { -8.0f, 6.0f, -6.0f, 0.0f };
    GLfloat l1Amb[]  = {
        Anim::lerpf(0.04f, 0.03f, night),
        Anim::lerpf(0.05f, 0.04f, night),
        Anim::lerpf(0.08f, 0.09f, night),
        1.0f
    };
    GLfloat l1Diff[] = {
        Anim::lerpf(0.18f + 0.14f * sunlight_, 0.06f, night),
        Anim::lerpf(0.22f + 0.18f * sunlight_, 0.08f, night),
        Anim::lerpf(0.30f + 0.22f * sunlight_, 0.15f, night),
        1.0f
    };
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    glLightfv(GL_LIGHT1, GL_AMBIENT, l1Amb);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, l1Diff);
}

void Lighting::renderStars() const {
    const float night = 1.0f - getDayFactor();
    if (night <= 0.01f) return;

    bool wasFog = glIsEnabled(GL_FOG) != GL_FALSE;
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (int i = 0; i < 220; ++i) {
        float az = hash01(i * 3 + 1) * 2.0f * kPi;
        float el = 0.02f + hash01(i * 3 + 2) * 0.42f;
        float r = 48.0f;
        float bright = hash01(i * 3 + 3);
        float twinkle = 0.82f + 0.18f * std::sin(static_cast<float>(i) * 1.7f + sunlight_ * 21.0f);
        float a = night * (0.30f + 0.70f * bright) * twinkle;

        glPointSize(bright > 0.93f ? 2.6f : 1.4f);
        glColor4f(0.92f, 0.95f, 1.0f, a);
        glBegin(GL_POINTS);
        glVertex3f(r * std::cos(el) * std::cos(az),
                   r * std::sin(el),
                   r * std::cos(el) * std::sin(az));
        glEnd();
    }

    glPointSize(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    if (wasFog) glEnable(GL_FOG);
}

void Lighting::renderSun() const {
    const float day = getDayFactor();
    const float night = 1.0f - day;
    if (day <= 0.005f && night <= 0.005f) return;

    float cx = 0.0f, cy = 0.0f, cz = 0.0f;
    getCelestialPosition(cx, cy, cz);

    bool wasFog = glIsEnabled(GL_FOG) != GL_FALSE;
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // additive glow layers
    glDepthMask(GL_FALSE);

    const CameraBasis basis = getCameraBasis();

    // --- Sun: layered corona, rays and a bright core ---
    if (day > 0.005f) {
        float warm = Anim::lerpf(0.42f, 0.02f, day);
        for (int i = 4; i >= 0; --i) {
            float radius = 1.10f + static_cast<float>(i) * 0.62f;
            float a = day * (0.16f - static_cast<float>(i) * 0.026f);
            drawGlowDisc(cx, cy, cz, radius,
                         1.0f, Anim::lerpf(0.66f, 0.92f, day), Anim::lerpf(0.32f, 0.62f, day),
                         a * 0.35f, 0.0f, basis, 32);
        }

        // Soft rays that stretch further when the sun is low.
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < 16; ++i) {
            float a = static_cast<float>(i) * 2.0f * kPi / 16.0f + warm;
            float len = 2.0f + (i % 3) * 0.45f + (1.0f - day) * 1.4f;
            float spread = 0.055f;
            float ca = std::cos(a), sa = std::sin(a);
            glColor4f(1.0f, 0.90f, 0.58f, 0.0f);
            glVertex3f(cx + (ca * len - sa * spread) * basis.rx + (sa * len + ca * spread) * basis.ux,
                       cy + (ca * len - sa * spread) * basis.ry + (sa * len + ca * spread) * basis.uy,
                       cz + (ca * len - sa * spread) * basis.rz + (sa * len + ca * spread) * basis.uz);
            glColor4f(1.0f, 0.90f, 0.58f, 0.0f);
            glVertex3f(cx + (ca * len + sa * spread) * basis.rx + (sa * len - ca * spread) * basis.ux,
                       cy + (ca * len + sa * spread) * basis.ry + (sa * len - ca * spread) * basis.uy,
                       cz + (ca * len + sa * spread) * basis.rz + (sa * len - ca * spread) * basis.uz);
            glColor4f(1.0f, 0.95f, 0.72f, day * 0.16f);
            glVertex3f(cx + ca * 0.80f * basis.rx + sa * 0.80f * basis.ux,
                       cy + ca * 0.80f * basis.ry + sa * 0.80f * basis.uy,
                       cz + ca * 0.80f * basis.rz + sa * 0.80f * basis.uz);
        }
        glEnd();

        drawGlowDisc(cx, cy, cz, 0.98f, 1.0f, 0.94f, 0.72f, day, day * 0.92f, basis, 40);
        drawGlowDisc(cx, cy, cz, 0.62f, 1.0f, 0.99f, 0.90f, day, day, basis, 40);
    }

    // --- Moon: silver halo, pale disc and soft craters ---
    if (night > 0.005f) {
        drawGlowDisc(cx, cy, cz, 1.85f, 0.62f, 0.74f, 1.0f, night * 0.08f, 0.0f, basis, 40);
        drawGlowDisc(cx, cy, cz, 1.05f, 0.80f, 0.87f, 1.0f, night * 0.18f, 0.0f, basis, 40);
        drawGlowDisc(cx, cy, cz, 0.72f, 0.94f, 0.96f, 1.0f, night, night * 0.96f, basis, 40);

        // Craters sit slightly toward the camera so they read on the disc.
        const float craters[][3] = {
            {-0.24f,  0.20f, 0.20f},
            { 0.26f,  0.10f, 0.16f},
            {-0.06f, -0.28f, 0.13f},
            { 0.18f, -0.16f, 0.10f},
            {-0.34f, -0.10f, 0.09f}
        };
        for (const auto& c : craters) {
            drawGlowDisc(cx + c[0] * basis.rx + c[1] * basis.ux + 0.02f,
                         cy + c[0] * basis.ry + c[1] * basis.uy + 0.02f,
                         cz + c[0] * basis.rz + c[1] * basis.uz + 0.02f,
                         c[2], 0.72f, 0.78f, 0.90f,
                         night * 0.30f, night * 0.14f, basis, 20);
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    if (wasFog) glEnable(GL_FOG);
}

} // namespace FlowerSim
