#include "preview/camera/freecamera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace Preview
{
    // write by codex
    FreeCamera::FreeCamera() = default;

    // write by codex
    void FreeCamera::processMouseMovement(
        float delta_x,
        float delta_y)
    {
        constexpr float sensitivity = 0.0025f;
        constexpr float pitch_limit = 1.5533431f;

        yaw_ += delta_x * sensitivity;
        pitch_ -= delta_y * sensitivity;
        pitch_ = std::clamp(pitch_, -pitch_limit, pitch_limit);
    }

    // write by codex
    void FreeCamera::processKeyboard(
        float forward_axis,
        float right_axis,
        float up_axis,
        float delta_time,
        bool speed_boost)
    {
        const float cos_pitch = std::cos(pitch_);
        const glm::vec3 forward{
            cos_pitch * std::sin(yaw_),
            std::sin(pitch_),
            -cos_pitch * std::cos(yaw_)};
        const glm::vec3 right{
            std::cos(yaw_),
            0.0f,
            std::sin(yaw_)};
        const glm::vec3 world_up{0.0f, 1.0f, 0.0f};

        const float speed_multiplier = speed_boost ? 4.0f : 1.0f;
        const float distance =
            movement_speed_ * speed_multiplier * delta_time;

        position_ += forward * (forward_axis * distance);
        position_ += right * (right_axis * distance);
        position_ += world_up * (up_axis * distance);
    }

    // write by codex
    void FreeCamera::processScroll(float y_offset)
    {
        movement_speed_ *= std::exp(y_offset * 0.15f);
        movement_speed_ = std::clamp(
            movement_speed_,
            0.1f,
            100.0f);
    }

    // write by codex
    void FreeCamera::reset()
    {
        position_ = initial_position_;
        yaw_ = initial_yaw_;
        pitch_ = initial_pitch_;
        movement_speed_ = initial_movement_speed_;
    }

    // write by codex
    glm::mat4 FreeCamera::viewMatrix() const
    {
        return glm::lookAt(
            position_,
            position_ + forward(),
            glm::vec3{0.0f, 1.0f, 0.0f});
    }

    // write by codex
    glm::vec3 FreeCamera::position() const
    {
        return position_;
    }

    // write by codex
    glm::vec3 FreeCamera::forward() const
    {
        const float cos_pitch = std::cos(pitch_);
        return {
            cos_pitch * std::sin(yaw_),
            std::sin(pitch_),
            -cos_pitch * std::cos(yaw_)};
    }

    // write by codex
    glm::vec3 FreeCamera::up() const
    {
        const glm::vec3 right{
            std::cos(yaw_),
            0.0f,
            std::sin(yaw_)};
        return glm::normalize(glm::cross(right, forward()));
    }

    // write by codex
    float FreeCamera::yawRadians() const
    {
        return yaw_;
    }

    // write by codex
    float FreeCamera::pitchRadians() const
    {
        return pitch_;
    }

    // write by codex
    float FreeCamera::movementSpeed() const
    {
        return movement_speed_;
    }
}
