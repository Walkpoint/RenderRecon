#ifndef PREVIEW_IMGUI
#define PREVIEW_IMGUI

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "preview/input/input.h"

namespace Preview
{
    // write by codex
    // Owns the active ImGui context and backend lifetime.
    //
    // Lifecycle requirements:
    // - Construct only after GLFW and the OpenGL context are initialized.
    // - Install application GLFW callbacks before constructing this object.
    //   The ImGui backend installs callbacks that chain to the previous ones.
    // - Destroy this object before glfwDestroyWindow and before the OpenGL
    //   context is destroyed. Backend shutdown still needs both to be alive.
    // - Keep at most one active session. Moving is disabled so ownership can
    //   never be transferred to an object with a different shutdown order.
    class PreviewImguiSession
    {
    public:
        explicit PreviewImguiSession(GLFWwindow *window);

        ~PreviewImguiSession();

        PreviewImguiSession(const PreviewImguiSession &) = delete;
        PreviewImguiSession &operator=(const PreviewImguiSession &) = delete;
        PreviewImguiSession(PreviewImguiSession &&) = delete;
        PreviewImguiSession &operator=(PreviewImguiSession &&) = delete;

        // Starts exactly one ImGui frame and refreshes the UI input-capture
        // flags. Do not call this for a zero-sized framebuffer; a started
        // frame must be completed by endFrame.
        void beginFrame(PreviewInputState &state) const;

        // Restores the full framebuffer viewport, renders queued ImGui draw
        // data, and returns OpenGL depth-test state to enabled.
        void endFrame(
            int framebuffer_width,
            int framebuffer_height) const;

    private:
    };
}

#endif
