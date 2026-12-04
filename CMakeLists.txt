# =============================================================================
#  CMake build script for the survivors-style OpenGL starter.
#
#  Every dependency is bundled in external/, so NOTHING is downloaded:
#    external/glfw  window + input        (GLFW 3.4, built from source)
#    external/glm   vector/matrix maths   (GLM 1.0.1, header-only)
#    external/glad  OpenGL 3.3 loader     (generated)
#    external/stb   PNG loader            (stb_image, header-only)
#  Works with CMake 3.16 up to CMake 4.x (the one inside Visual Studio 2026).
# =============================================================================
cmake_minimum_required(VERSION 3.16...4.3)
project(SurvivorsStarter LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- GLFW: creates the window, the OpenGL context and gives us input events ----
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
# Linux: build only the X11 backend (works on Wayland desktops too, via
# XWayland) so you don't need the extra wayland-scanner/dev packages.
set(GLFW_BUILD_WAYLAND  OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)

# ---- GLM: vectors, matrices, translate/rotate/scale, ortho projection ----
# Header-only, so we just add its folder to the include path.
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE external/glm)

# ---- GLAD: generated loader for OpenGL 3.3 core (see external/glad) ----
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

# ---- The game itself ----
add_executable(survivors
    src/main.cpp
    src/Game.cpp
    src/Shader.cpp
    src/Texture.cpp
    src/SpriteRenderer.cpp
    src/stb_image_impl.cpp)

target_include_directories(survivors PRIVATE src external/stb)
target_link_libraries(survivors PRIVATE glad glfw glm)

# Tell the program where the assets folder is, so it works no matter which
# directory you launch the .exe from (Visual Studio, Xcode, terminal...).
target_compile_definitions(survivors PRIVATE
    ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/")

# macOS needs these frameworks for OpenGL (GLFW links Cocoa/IOKit itself).
if(APPLE)
    target_link_libraries(survivors PRIVATE "-framework OpenGL")
endif()

# Visual Studio: make "survivors" the project that runs when you press F5.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT survivors)
