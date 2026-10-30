#ifndef PREVIEW_ORBIT_CAMERA_H
#define PREVIEW_ORBIT_CAMERA_H

#include <glm/glm.hpp>

namespace Preview
{
    class OrbitCamera
    {
    public:
        OrbitCamera();

        void setTarget(const glm::vec3 &target);
        void setDistance(float distance);
        void processMouseMovement(float delta_x, float delta_y);
        void processScroll(float y_offset);
        void reset();

        glm::vec3 position() const;
        glm::mat4 viewMatrix() const;

    private:
        glm::vec3 target_{0.0f};
        float distance_ = 5.0f;
        float yaw_ = 0.0f;
        float pitch_ = 0.0f;

        float initial_distance_ = 5.0f;
        float initial_yaw_ = 0.0f;
        float initial_pitch_ = 0.0f;
    };
}

#endif
