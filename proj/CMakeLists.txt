cmake_minimum_required(VERSION 3.16)
project(RayTracer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ---------------------------------------------------------------
# OpenGL (so usado para mostrar os pixels com glDrawPixels)
# ---------------------------------------------------------------
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

# ---------------------------------------------------------------
# GLFW: usa o instalado no sistema, se existir; senao baixa
# ---------------------------------------------------------------
find_package(glfw3 3.3 QUIET)
if(NOT glfw3_FOUND)
  include(FetchContent)
  set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
  if(UNIX AND NOT APPLE)
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
  endif()
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE)
  FetchContent_MakeAvailable(glfw)
endif()

# ----------------------------------------------------------
# stb: leitura/escrita de imagens (stb_image.h, stb_image_write.h)
# ----------------------------------------------------------
include(FetchContent)
FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(stb)

# ----------------------------------------------------------
# Dear ImGui (item 5.2: interface grafica), backends GLFW + OpenGL2
# ----------------------------------------------------------
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.9
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(imgui)

add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl2.cpp)
target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui_lib PUBLIC glfw OpenGL::GL)

# ---------------------------------------------------------------
# OpenMP: para paralelizar a renderização
# ---------------------------------------------------------------
find_package(OpenMP REQUIRED)

# ---------------------------------------------------------------
# Executavel
# ---------------------------------------------------------------
file(GLOB RT_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
file(GLOB RT_HEADERS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/header/*.h)

add_executable(raytracer ${RT_SOURCES} ${RT_HEADERS})
target_include_directories(raytracer PRIVATE ${CMAKE_SOURCE_DIR}/header ${stb_SOURCE_DIR})
target_link_libraries(raytracer PRIVATE glfw OpenGL::GL Threads::Threads imgui_lib)
target_link_libraries(raytracer PRIVATE OpenMP::OpenMP_CXX)

# Pastas de cenas e screenshots
target_compile_definitions(raytracer PRIVATE
  SCENES_DIR="${CMAKE_SOURCE_DIR}/scenes"
  SCREENSHOTS_DIR="${CMAKE_SOURCE_DIR}/screenshots")

if(MSVC)
  target_compile_options(raytracer PRIVATE /utf-8 /W3)
  target_compile_definitions(raytracer PRIVATE _USE_MATH_DEFINES NOMINMAX)
  set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT raytracer)
else()
  target_compile_options(raytracer PRIVATE -Wall -Wextra)
endif()