#ifndef PREVIEW_APPLICATION_H
#define PREVIEW_APPLICATION_H

#include <filesystem>

namespace Preview
{
    int run(const std::filesystem::path &executable_path);
}

#endif
