#ifndef PREVIEW_INPUT_H
#define PREVIEW_INPUT_H

#include <GLFW/glfw3.h>

#include "preview/previewstate.h"

namespace Preview
{
    struct PreviewInputState
    {
        PreviewState &preview_state;
        // write by codex
        bool gui_wants_mouse = false;
        bool gui_wants_keyboard = false;
        bool looking = false;
        bool has_last_cursor = false;
        double last_cursor_x = 0.0;
        double last_cursor_y = 0.0;

        explicit PreviewInputState(
            PreviewState &preview_state_) : preview_state(preview_state_)
        {
        }
    };

    void installInputCallbacks(
        GLFWwindow *window,
        PreviewInputState &state);

    void processInput(
        GLFWwindow *window,
        PreviewInputState &state,
        float delta_time);
}

#endif
