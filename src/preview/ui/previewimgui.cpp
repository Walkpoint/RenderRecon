#include <stdexcept>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "previewimgui.h"
#include "preview/input/input.h"

namespace Preview
{
    // write by codex
    // The application installs its GLFW callbacks first. ImGui saves those
    // callbacks during backend initialization and chains through them.
    PreviewImguiSession::PreviewImguiSession(GLFWwindow *window)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &imgui_io = ImGui::GetIO();
        imgui_io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        imgui_io.IniFilename = nullptr;
        ImGui::StyleColorsDark();

        if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
        {
            ImGui::DestroyContext();
            throw std::runtime_error(
                "Preview::run: ImGui GLFW backend initialization failed");
        }
        if (!ImGui_ImplOpenGL3_Init("#version 330"))
        {
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
            throw std::runtime_error(
                "Preview::run: ImGui OpenGL3 backend initialization failed");
        }
    }

    // write by codex
    // Shutdown order matters: renderer backend first, platform backend second,
    // then the ImGui context. The caller must keep the GLFW window and OpenGL
    // context alive until this destructor has completed.
    PreviewImguiSession::~PreviewImguiSession()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void PreviewImguiSession::beginFrame(
        PreviewInputState &state) const
    {
        // Both backends and ImGui must start the frame exactly once and in this
        // order. Callers must pair this with endFrame before beginning another
        // frame or skipping a rendered frame.
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        const ImGuiIO &imgui_io = ImGui::GetIO();
        state.gui_wants_mouse = imgui_io.WantCaptureMouse;
        state.gui_wants_keyboard = imgui_io.WantCaptureKeyboard;
    }

    void PreviewImguiSession::endFrame(
        int framebuffer_width,
        int framebuffer_height) const
    {
        // SceneCamera may leave a letterboxed viewport active, so restore the
        // full framebuffer before ImGui submits its draw data.
        glViewport(
            0,
            0,
            framebuffer_width,
            framebuffer_height);

        glDisable(GL_DEPTH_TEST);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(
            ImGui::GetDrawData());
        glEnable(GL_DEPTH_TEST);
    }
}
