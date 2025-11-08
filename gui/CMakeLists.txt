cmake_minimum_required(VERSION 3.10)
project(clickable_nodes_zoom)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- SDL2 ---
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

# --- SDL2_image ---
find_package(SDL2_image)
if (SDL2_IMAGE_FOUND)
    include_directories(${SDL2_IMAGE_INCLUDE_DIRS})
    set(SDL2_IMAGE_LIB ${SDL2_IMAGE_LIBRARIES})
else()
    message(STATUS "SDL2_image not found, linking manually")
    find_library(SDL2_IMAGE_LIB SDL2_image)
endif()

# --- OpenGL ---
find_package(OpenGL REQUIRED)

# --- ImGui ---
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/imgui")
include_directories(${IMGUI_DIR})
include_directories(${IMGUI_DIR}/backends)

# --- Source files ---
set(SOURCES
    nodes_zoom_chat.cpp
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/backends/imgui_impl_sdl2.cpp
    imgui/backends/imgui_impl_opengl3.cpp
)

# --- Executable ---
add_executable(${PROJECT_NAME} ${SOURCES})

# --- Link libraries ---
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${SDL2_LIBRARIES}
    ${SDL2_IMAGE_LIB}   # <- make sure SDL2_image is linked
    ${OPENGL_gl_LIBRARY}
    dl
    pthread
)
