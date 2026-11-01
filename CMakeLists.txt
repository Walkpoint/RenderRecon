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
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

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
    src/preview/camera/previewcameraview.h
    src/preview/camera/previewcameraview.cpp
    src/preview/input/input.h
    src/preview/input/input.cpp
    src/preview/loadshader/loadshader.h
    src/preview/loadshader/loadshader.cpp
    src/preview/mesh/meshbuffer.h
    src/preview/mesh/meshbuffer.cpp
    src/preview/previewstate.h
    src/preview/rendertarget/previewrendertarget.h
    src/preview/rendertarget/previewrendertarget.cpp
)

target_link_libraries(GLTFPreview PRIVATE
    glad
    glfw
    glm::glm
    imgui::imgui
    OpenGL::GL
    Eigen3::Eigen
    assimp::assimp
)

target_include_directories(GLTFPreview PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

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
