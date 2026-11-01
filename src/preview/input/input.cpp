#include "preview/input/input.h"

#include <GLFW/glfw3.h>

#include <algorithm>

namespace Preview
{
    namespace
    {
        PreviewInputState *stateFrom(GLFWwindow *window)
        {
            return static_cast<PreviewInputState *>(
                glfwGetWindowUserPointer(window));
        }

        void mouseButtonCallback(
            GLFWwindow *window,
            int button,
            int action,
            int)
        {
            if (button != GLFW_MOUSE_BUTTON_RIGHT)
                return;

            PreviewInputState *state = stateFrom(window);
            state->looking = action == GLFW_PRESS;
            state->has_last_cursor = false;

            glfwSetInputMode(
                window,
                GLFW_CURSOR,
                state->looking
                    ? GLFW_CURSOR_DISABLED
                    : GLFW_CURSOR_NORMAL);
        }

        void cursorPositionCallback(
            GLFWwindow *window,
            double x,
            double y)
        {
            PreviewInputState *state = stateFrom(window);
            if (!state->looking)
                return;

            if (!state->has_last_cursor)
            {
                state->last_cursor_x = x;
                state->last_cursor_y = y;
                state->has_last_cursor = true;
                return;
            }

            const float delta_x =
                static_cast<float>(x - state->last_cursor_x);
            const float delta_y =
                static_cast<float>(y - state->last_cursor_y);
            state->last_cursor_x = x;
            state->last_cursor_y = y;

            state->camera.processMouseMovement(delta_x, delta_y);
        }

        void scrollCallback(
            GLFWwindow *window,
            double,
            double y_offset)
        {
            stateFrom(window)->camera.processScroll(
                static_cast<float>(y_offset));
        }

        void keyCallback(
            GLFWwindow *window,
            int key,
            int,
            int action,
            int)
        {
            if (action != GLFW_PRESS)
                return;

            if (key == GLFW_KEY_ESCAPE)
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            else if (key == GLFW_KEY_R)
                stateFrom(window)->camera.reset();
        }
    }

    void installInputCallbacks(
        GLFWwindow *window,
        PreviewInputState &state)
    {
        glfwSetWindowUserPointer(window, &state);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPositionCallback);
        glfwSetScrollCallback(window, scrollCallback);
        glfwSetKeyCallback(window, keyCallback);
    }

    // write by codex
    void processInput(
        GLFWwindow *window,
        PreviewInputState &state,
        float delta_time)
    {
        float forward_axis = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            forward_axis += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            forward_axis -= 1.0f;

        float right_axis = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            right_axis += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            right_axis -= 1.0f;

        float up_axis = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            up_axis += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            up_axis -= 1.0f;

        const bool speed_boost =
            glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

        state.camera.processKeyboard(
            forward_axis,
            right_axis,
            up_axis,
            std::min(delta_time, 0.1f),
            speed_boost);
    }
}
