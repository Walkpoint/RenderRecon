cmake_minimum_required(VERSION 3.16)

project(RenderRecon LANGUAGES CUDA CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
endif()

set(CMAKE_CUDA_ARCHITECTURES native)

find_package(Eigen3 CONFIG REQUIRED)

find_package(OpenMP REQUIRED)

find_package(assimp CONFIG REQUIRED)

add_executable(RenderRecon src/main.cpp
    src/ray.h
    src/camera.h
    src/sphere.h
    src/io/ppm.h
    src/io/gltfloader.h
    src/io/gltfloader.cpp
    src/core/image.h
    src/random.h
    src/parallax/epipolar.h
    src/math/math_utils.h
    src/parallax/triangulation.h
    src/scene_data.h
    src/mesh.h)

target_link_libraries(RenderRecon PRIVATE
    Eigen3::Eigen
    OpenMP::OpenMP_CXX
    assimp::assimp
)

add_executable(EpipolarPipeline
    app/epipolar_pipeline.cpp)

target_link_libraries(EpipolarPipeline PRIVATE
    Eigen3::Eigen)

target_include_directories(EpipolarPipeline PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_include_directories(RenderRecon PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
