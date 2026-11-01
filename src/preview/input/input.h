#ifndef PREVIEW_INPUT_H
#define PREVIEW_INPUT_H

#include <GLFW/glfw3.h>

#include "preview/previewstate.h"

namespace Preview
{
    struct PreviewInputState
    {
        FreeCamera &camera;
        PreviewViewMode &view_mode;
        bool looking = false;
        bool has_last_cursor = false;
        double last_cursor_x = 0.0;
        double last_cursor_y = 0.0;

        explicit PreviewInputState(
            FreeCamera &free_camera,
            PreviewViewMode &preview_view_mode)
            : camera(free_camera),
              view_mode(preview_view_mode)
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
