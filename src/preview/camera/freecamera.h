#ifndef PREVIEW_FREECAMERA_H
#define PREVIEW_FREECAMERA_H

#include <glm/glm.hpp>

namespace Preview
{
    // write by codex
    class FreeCamera
    {
    public:
        FreeCamera();

        void processMouseMovement(float delta_x, float delta_y);
        void processKeyboard(
            float forward_axis,
            float right_axis,
            float up_axis,
            float delta_time,
            bool speed_boost);
        void processScroll(float y_offset);
        void reset();

        glm::mat4 viewMatrix() const;

        // write by codex
        glm::vec3 position() const;
        glm::vec3 forward() const;
        glm::vec3 up() const;
        float yawRadians() const;
        float pitchRadians() const;
        float movementSpeed() const;

    private:
        glm::vec3 position_{0.0f, 0.0f, 5.0f};
        float yaw_ = 0.0f;
        float pitch_ = 0.0f;
        float movement_speed_ = 5.0f;

        glm::vec3 initial_position_{0.0f, 0.0f, 5.0f};
        float initial_yaw_ = 0.0f;
        float initial_pitch_ = 0.0f;
        float initial_movement_speed_ = 5.0f;
    };

}

#endif
