#ifndef GLTF_LOADER_H
#define GLTF_LOADER_H

#include <string>

#include "scene_data.h"

namespace io
{
    SceneData readGLTF(const std::string &file_path);
}

#endif
