#include "Camera.h"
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
constexpr float kDegToRad = 3.1415926535f / 180.0f;
constexpr float kMinPitch = 4.0f;
constexpr float kTopViewPitch = 90.0f;
constexpr float kTopViewThreshold = 89.0f;
constexpr float kFreeLookLimit = 89.5f;
constexpr float kOrbitSpeed = 3.2f;
constexpr float kFlySpeed = 5.5f;
constexpr float kResponse = 9.0f;

struct Basis {
    float fx, fy, fz; // forward
    float rx, ry, rz; // right
    float ux, uy, uz; // up
};

Basis computeBasis(float yawRad, float lookPitchRad) {
    const float sy = std::sin(yawRad);
    const float cy = std::cos(yawRad);
    const float sp = std::sin(lookPitchRad);
    const float cp = std::cos(lookPitchRad);

    Basis b;
    b.fx = -sy * cp;
    b.fy = sp;
    b.fz = -cy * cp;

    b.rx = cy;
    b.ry = 0.0f;
    b.rz = -sy;

    b.ux = sy * sp;
    b.uy = cp;
    b.uz = cy * sp;
    return b;
}
} // namespace

Camera::Camera() {
    reset();
}

void Camera::reset() {
    yaw_ = 35.0f;
    pitch_ = 12.0f;
    distance_ = 9.5f;
    targetX_ = 0.0f;
    targetY_ = 0.45f;
    targetZ_ = 0.0f;

    savedYaw_ = yaw_;
    savedPitch_ = pitch_;
    savedDistance_ = distance_;
    savedTargetX_ = targetX_;
    savedTargetY_ = targetY_;
    savedTargetZ_ = targetZ_;

    freeFly_ = false;
    freePitch_ = -pitch_;
    savedFreePitch_ = -12.0f;
    computeEyePosition(eyeX_, eyeY_, eyeZ_);

    velX_ = velY_ = velZ_ = 0.0f;
    moveForward_ = moveRight_ = moveUp_ = 0.0f;
    moveSpeedScale_ = 1.0f;
}

bool Camera::isTopView() const {
    return freeFly_ ? (freePitch_ <= -kTopViewThreshold)
                    : (pitch_ >= kTopViewThreshold);
}

void Camera::setTopView(bool enabled) {
    if (enabled) {
        if (!isTopView()) {
            if (freeFly_) savedFreePitch_ = freePitch_;
            else savedPitch_ = pitch_;
        }
        if (freeFly_) freePitch_ = -kTopViewPitch;
        else pitch_ = kTopViewPitch;
    } else {
        if (freeFly_) {
            freePitch_ = savedFreePitch_;
        } else {
            pitch_ = (savedPitch_ < kTopViewThreshold) ? savedPitch_ : 35.0f;
        }
    }
}

void Camera::setFreeFly(bool enabled) {
    if (enabled == freeFly_) return;

    if (enabled) {
        savedYaw_ = yaw_;
        savedPitch_ = pitch_;
        savedDistance_ = distance_;
        savedTargetX_ = targetX_;
        savedTargetY_ = targetY_;
        savedTargetZ_ = targetZ_;

        computeEyePosition(eyeX_, eyeY_, eyeZ_);
        freePitch_ = Anim::clampf(-pitch_, -kFreeLookLimit, kFreeLookLimit);
        savedFreePitch_ = (pitch_ >= kTopViewThreshold) ? -12.0f : freePitch_;
        freeFly_ = true;
    } else {
        freeFly_ = false;
        yaw_ = savedYaw_;
        pitch_ = savedPitch_;
        distance_ = savedDistance_;
        targetX_ = savedTargetX_;
        targetY_ = savedTargetY_;
        targetZ_ = savedTargetZ_;
    }

    velX_ = velY_ = velZ_ = 0.0f;
    moveForward_ = moveRight_ = moveUp_ = 0.0f;
}

void Camera::computeEyePosition(float& eyeX, float& eyeY, float& eyeZ) const {
    const float yawRad = yaw_ * kDegToRad;
    const float pitchRad = pitch_ * kDegToRad;
    const float horiz = distance_ * std::cos(pitchRad);
    eyeX = targetX_ + horiz * std::sin(yawRad);
    eyeY = targetY_ + distance_ * std::sin(pitchRad);
    eyeZ = targetZ_ + horiz * std::cos(yawRad);
}

void Camera::getEye(float& outX, float& outY, float& outZ) const {
    if (freeFly_) {
        outX = eyeX_;
        outY = eyeY_;
        outZ = eyeZ_;
    } else {
        computeEyePosition(outX, outY, outZ);
    }
}

void Camera::apply() const {
    float eyeX = 0.0f, eyeY = 0.0f, eyeZ = 0.0f;
    float lookPitch = 0.0f;

    if (freeFly_) {
        eyeX = eyeX_;
        eyeY = eyeY_;
        eyeZ = eyeZ_;
        lookPitch = freePitch_;
    } else {
        computeEyePosition(eyeX, eyeY, eyeZ);
        lookPitch = -pitch_;
    }

    const Basis b = computeBasis(yaw_ * kDegToRad, lookPitch * kDegToRad);
    gluLookAt(eyeX, eyeY, eyeZ,
              eyeX + b.fx, eyeY + b.fy, eyeZ + b.fz,
              b.ux, b.uy, b.uz);
}

void Camera::orbit(float deltaYawDeg, float deltaPitchDeg) {
    yaw_ += deltaYawDeg;
    if (yaw_ >= 360.0f) yaw_ -= 360.0f;
    if (yaw_ < 0.0f) yaw_ += 360.0f;

    if (freeFly_) {
        freePitch_ = Anim::clampf(freePitch_ + deltaPitchDeg,
                                  -kFreeLookLimit, kFreeLookLimit);
    } else {
        pitch_ = Anim::clampf(pitch_ + deltaPitchDeg, kMinPitch, kTopViewPitch);
        if (pitch_ < kTopViewThreshold) savedPitch_ = pitch_;
    }
}

void Camera::zoom(float deltaDistance) {
    if (freeFly_) {
        const Basis b = computeBasis(yaw_ * kDegToRad, freePitch_ * kDegToRad);
        const float step = -deltaDistance * moveSpeedScale_;
        eyeX_ += b.fx * step;
        eyeY_ += b.fy * step;
        eyeZ_ += b.fz * step;
    } else {
        distance_ = Anim::clampf(distance_ + deltaDistance, 3.5f, 22.0f);
    }
}

void Camera::pan(float forwardDelta, float rightDelta, float upDelta) {
    const float yawRad = yaw_ * kDegToRad;

    if (freeFly_) {
        // Middle-drag vertically flies up/down and horizontally strafes.
        const float rgtX = std::cos(yawRad);
        const float rgtZ = -std::sin(yawRad);
        eyeX_ += rgtX * rightDelta;
        eyeY_ += forwardDelta + upDelta;
        eyeZ_ += rgtZ * rightDelta;
        return;
    }

    // Forward direction on XZ plane from camera toward target
    const float fwdX = -std::sin(yawRad);
    const float fwdZ = -std::cos(yawRad);
    // Right direction on XZ plane
    const float rgtX = std::cos(yawRad);
    const float rgtZ = -std::sin(yawRad);

    targetX_ = Anim::clampf(targetX_ + fwdX * forwardDelta + rgtX * rightDelta, -7.5f, 7.5f);
    targetY_ = Anim::clampf(targetY_ + upDelta, 0.1f, 8.0f);
    targetZ_ = Anim::clampf(targetZ_ + fwdZ * forwardDelta + rgtZ * rightDelta, -7.5f, 7.5f);
}

void Camera::setMoveInput(float forward, float right, float up) {
    moveForward_ = forward;
    moveRight_ = right;
    moveUp_ = up;

    const float len = std::sqrt(moveForward_ * moveForward_ +
                                moveRight_ * moveRight_ +
                                moveUp_ * moveUp_);
    if (len > 1.0f) {
        moveForward_ /= len;
        moveRight_ /= len;
        moveUp_ /= len;
    }
}

void Camera::setMoveBoost(bool enabled) {
    moveSpeedScale_ = enabled ? 2.5f : 1.0f;
}

void Camera::update(float dt) {
    dt = Anim::clampf(dt, 0.0f, 0.1f);
    if (dt <= 0.0f) return;

    const float blend = 1.0f - std::exp(-kResponse * dt);

    if (freeFly_) {
        const Basis b = computeBasis(yaw_ * kDegToRad, freePitch_ * kDegToRad);
        const float speed = kFlySpeed * moveSpeedScale_;

        const float desiredX = (b.fx * moveForward_ + b.rx * moveRight_) * speed;
        const float desiredY = (b.fy * moveForward_ + moveUp_) * speed;
        const float desiredZ = (b.fz * moveForward_ + b.rz * moveRight_) * speed;

        velX_ += (desiredX - velX_) * blend;
        velY_ += (desiredY - velY_) * blend;
        velZ_ += (desiredZ - velZ_) * blend;

        eyeX_ += velX_ * dt;
        eyeY_ += velY_ * dt;
        eyeZ_ += velZ_ * dt;
    } else {
        const float yawRad = yaw_ * kDegToRad;
        const float fwdX = -std::sin(yawRad);
        const float fwdZ = -std::cos(yawRad);
        const float rgtX = std::cos(yawRad);
        const float rgtZ = -std::sin(yawRad);
        const float speed = kOrbitSpeed * moveSpeedScale_;

        const float desiredX = (fwdX * moveForward_ + rgtX * moveRight_) * speed;
        const float desiredY = moveUp_ * speed;
        const float desiredZ = (fwdZ * moveForward_ + rgtZ * moveRight_) * speed;

        velX_ += (desiredX - velX_) * blend;
        velY_ += (desiredY - velY_) * blend;
        velZ_ += (desiredZ - velZ_) * blend;

        targetX_ = Anim::clampf(targetX_ + velX_ * dt, -7.5f, 7.5f);
        targetY_ = Anim::clampf(targetY_ + velY_ * dt, 0.1f, 8.0f);
        targetZ_ = Anim::clampf(targetZ_ + velZ_ * dt, -7.5f, 7.5f);
    }
}

bool Camera::screenToGround(int mouseX, int mouseY, float planeY,
                            float& outX, float& outZ) const {
    GLdouble modelview[16];
    GLdouble projection[16];
    GLint viewport[4];

    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    GLdouble winX = static_cast<GLdouble>(mouseX);
    GLdouble winY = static_cast<GLdouble>(viewport[3] - mouseY);

    GLdouble nearX = 0.0, nearY = 0.0, nearZ = 0.0;
    GLdouble farX = 0.0, farY = 0.0, farZ = 0.0;

    if (gluUnProject(winX, winY, 0.0, modelview, projection, viewport, &nearX, &nearY, &nearZ) == GL_FALSE) {
        return false;
    }
    if (gluUnProject(winX, winY, 1.0, modelview, projection, viewport, &farX, &farY, &farZ) == GL_FALSE) {
        return false;
    }

    double dy = farY - nearY;
    if (std::abs(dy) < 1e-6) {
        return false;
    }
    double t = (static_cast<double>(planeY) - nearY) / dy;
    if (t < 0.0) {
        return false;
    }

    outX = static_cast<float>(nearX + t * (farX - nearX));
    outZ = static_cast<float>(nearZ + t * (farZ - nearZ));
    return true;
}

} // namespace FlowerSim
