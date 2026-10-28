cmake_minimum_required(VERSION 3.16)

project(RenderRecon LANGUAGES CUDA CXX C)

set(CMAKE_CUDA_ARCHITECTURES native)

find_package(Eigen3 CONFIG REQUIRED)

add_executable(RenderRecon src/main.cpp
    src/ray.h
    src/camera.h
    src/sphere.h
    src/io/ppm.h
    src/core/image.h
    src/random.h
    src/parallex/epipolar.h
    src/math/math_utils.h
    src/parallax/trianglulation.h)

target_link_libraries(RenderRecon PRIVATE
    Eigen3::Eigen)

target_include_directories(RenderRecon PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")