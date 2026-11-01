#ifndef PREVIEW_PREVIEWSTATE_H
#define PREVIEW_PREVIEWSTATE_H

#include <cstdint>

#include "preview/camera/freecamera.h"

namespace Preview
{
    enum class PreviewViewMode
    {
        FreeCamera,
        SceneCamera
    };

    struct PreviewState
    {
        FreeCamera &camera;
        PreviewViewMode view_mode = PreviewViewMode::FreeCamera;
        std::uint32_t selected_camera_idx = 0;

        explicit PreviewState(FreeCamera &free_camera)
            : camera(free_camera)
        {
        }
    };
}

#endif
