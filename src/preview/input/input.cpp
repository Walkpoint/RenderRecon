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

        // write by codex
        bool isFreeCameraMode(const PreviewInputState &state)
        {
            return state.preview_state.view_mode ==
                   PreviewViewMode::FreeCamera;
        }

        // write by codex
        void releaseFreeCameraLook(
            GLFWwindow *window,
            PreviewInputState &state)
        {
            state.looking = false;
            state.has_last_cursor = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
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
            if (!isFreeCameraMode(*state) ||
                state->gui_wants_mouse)
            {
                releaseFreeCameraLook(window, *state);
                return;
            }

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
            if (!isFreeCameraMode(*state) ||
                state->gui_wants_mouse)
            {
                releaseFreeCameraLook(window, *state);
                return;
            }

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

            state->preview_state.camera.processMouseMovement(
                delta_x,
                delta_y);
        }

        void scrollCallback(
            GLFWwindow *window,
            double,
            double y_offset)
        {
            PreviewInputState *state = stateFrom(window);
            if (!isFreeCameraMode(*state) ||
                state->gui_wants_mouse)
                return;

            state->preview_state.camera.processScroll(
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
            {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
                return;
            }

            PreviewInputState *state = stateFrom(window);
            if (state->gui_wants_keyboard)
                return;

            if (key == GLFW_KEY_TAB)
            {
                if (isFreeCameraMode(*state))
                {
                    releaseFreeCameraLook(window, *state);
                    state->preview_state.view_mode =
                        PreviewViewMode::SceneCamera;
                }
                else
                {
                    state->preview_state.view_mode =
                        PreviewViewMode::FreeCamera;
                }
                return;
            }

            if (!isFreeCameraMode(*state))
                return;

            if (key == GLFW_KEY_R)
                state->preview_state.camera.reset();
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
        if (state.gui_wants_mouse && state.looking)
            releaseFreeCameraLook(window, state);

        if (!isFreeCameraMode(state) ||
            state.gui_wants_keyboard)
            return;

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

        state.preview_state.camera.processKeyboard(
            forward_axis,
            right_axis,
            up_axis,
            std::min(delta_time, 0.1f),
            speed_boost);
    }
}
