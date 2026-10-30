#include "preview/camera/orbit_camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Preview
{
    OrbitCamera::OrbitCamera()
    {
        setTarget(glm::vec3{0.0f, 0.0f, 0.0f});
        setDistance(5.0f);
    }

    void OrbitCamera::setTarget(const glm::vec3 &target)
    {
        target_ = target;
    }

    void OrbitCamera::setDistance(float distance)
    {
        if (!std::isfinite(distance) || distance <= 0.0f)
            throw std::invalid_argument(
                "OrbitCamera::setDistance: distance must be positive");

        distance_ = distance;
        initial_distance_ = distance;
    }

    void OrbitCamera::processMouseMovement(
        float delta_x,
        float delta_y)
    {
        constexpr float sensitivity = 0.008f;

        yaw_ += delta_x * sensitivity;
        pitch_ -= delta_y * sensitivity;
        pitch_ = std::clamp(
            pitch_,
            glm::radians(-89.0f),
            glm::radians(89.0f));
    }

    void OrbitCamera::processScroll(float y_offset)
    {
        distance_ *= std::exp(-y_offset * 0.15f);
        distance_ = std::max(distance_, 0.01f);
    }

    void OrbitCamera::reset()
    {
        distance_ = initial_distance_;
        yaw_ = initial_yaw_;
        pitch_ = initial_pitch_;
    }

    glm::vec3 OrbitCamera::position() const
    {
        const float cos_pitch = std::cos(pitch_);
        return target_ + distance_ * glm::vec3{
            cos_pitch * std::cos(yaw_),
            std::sin(pitch_),
            cos_pitch * std::sin(yaw_)};
    }

    glm::mat4 OrbitCamera::viewMatrix() const
    {
        return glm::lookAt(
            position(),
            target_,
            glm::vec3{0.0f, 1.0f, 0.0f});
    }
}
