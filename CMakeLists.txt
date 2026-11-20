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
find_package(fastgltf CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(CUDAToolkit REQUIRED)

set(OPTIX_SDK_ROOT
    "C:/ProgramData/NVIDIA Corporation/OptiX SDK 9.1.0"
    CACHE PATH
    "Path to the OptiX SDK root")

find_path(OPTIX_INCLUDE_DIR
    NAMES optix.h
    PATHS "${OPTIX_SDK_ROOT}/include")

if(NOT OPTIX_INCLUDE_DIR)
    message(FATAL_ERROR
        "OptiX headers were not found. Set OPTIX_SDK_ROOT to the OptiX SDK root.")
endif()

message(STATUS "OptiX include directory: ${OPTIX_INCLUDE_DIR}")

add_library(glad STATIC
    third_party/glad/src/glad.c)

target_include_directories(glad PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include")

add_executable(RenderRecon src/main.cpp
    src/ray.h
    src/camera/camerageometry.h
    src/camera/cameraintrinsics.h
    src/camera/cameratypes.h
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
    fastgltf::fastgltf
)

add_executable(EpipolarPipeline
    app/epipolar_pipeline.cpp)

target_link_libraries(EpipolarPipeline PRIVATE
    Eigen3::Eigen)

add_executable(GLTFDebug
    app/gltf_debug.cpp
    src/io/gltfloader.cpp
)

target_link_libraries(GLTFDebug PRIVATE
    Eigen3::Eigen
    assimp::assimp
    fastgltf::fastgltf
)

target_include_directories(EpipolarPipeline PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_include_directories(RenderRecon PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_include_directories(GLTFDebug PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_executable(GLTFPreview
    src/preview/main.cpp
    src/preview/application.h
    src/preview/application.cpp
    src/io/gltfloader.cpp
    src/camera/cameratypes.h
    src/preview/camera/freecamera.h
    src/preview/camera/freecamera.cpp
    src/preview/camera/renderview.h
    src/preview/camera/renderview.cpp
    src/preview/input/input.h
    src/preview/input/input.cpp
    src/preview/loadshader/loadshader.h
    src/preview/loadshader/loadshader.cpp
    src/preview/mesh/meshbuffer.h
    src/preview/mesh/meshbuffer.cpp
    src/preview/previewstate.h
    src/preview/ui/previewimgui.h
    src/preview/ui/previewimgui.cpp
    src/preview/ui/previewui.h
)

target_link_libraries(GLTFPreview PRIVATE
    glad
    glfw
    glm::glm
    imgui::imgui
    OpenGL::GL
    Eigen3::Eigen
    assimp::assimp
    fastgltf::fastgltf
)

target_include_directories(GLTFPreview PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

add_executable(OptixRayTracer
    src/optixrender/main.cu
    src/optixrender/optixapplication.cuh
    src/cudacheck.cuh
    src/io/gltfloader.h
    src/io/gltfloader.cpp
    src/optixrender/vectormath.cuh
    src/optixrender/host.cuh
    src/optixrender/device.cuh
    src/optixrender/hitgroupdata.h
    src/optixrender/geometrydata.h
    src/optixrender/materialdata.h
)

target_include_directories(OptixRayTracer PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${OPTIX_INCLUDE_DIR}"
)

target_link_libraries(OptixRayTracer PRIVATE
    Eigen3::Eigen
    assimp::assimp
    fastgltf::fastgltf
    CUDA::cudart
    CUDA::cuda_driver
)

set_target_properties(OptixRayTracer PROPERTIES
    CUDA_STANDARD 17
    CUDA_STANDARD_REQUIRED ON
)

if(MSVC)
    target_compile_options(OptixRayTracer PRIVATE
        "$<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/Zc:preprocessor>")
endif()

add_custom_command(TARGET GLTFPreview POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/src/preview/loadshader"
    "$<TARGET_FILE_DIR:GLTFPreview>/preview/loadshader"
    COMMAND ${CMAKE_COMMAND} -E make_directory
    "$<TARGET_FILE_DIR:GLTFPreview>/preview/mesh"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/src/preview/mesh/mesh.vert"
    "$<TARGET_FILE_DIR:GLTFPreview>/preview/mesh/mesh.vert"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/src/preview/mesh/mesh.frag"
    "$<TARGET_FILE_DIR:GLTFPreview>/preview/mesh/mesh.frag"
    COMMENT "Copying shaders to the GLTFPreview runtime directory")

set_target_properties(GLTFPreview PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
