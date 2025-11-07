# Specify the minimum required version of CMake for this project.
# This ensures compatibility with the specified version and newer.
cmake_minimum_required(VERSION 3.6)

# Define the project name.
project(RaceCondition)

# Use C++20
set(CMAKE_CXX_STANDARD 20)

# ================================
# CPM bootstrap (robust)
# ================================
# Download a known CPM version at configure time and include it.
set(CPM_DOWNLOAD_VERSION 0.39.0)
set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM.cmake")

if(NOT EXISTS "${CPM_DOWNLOAD_LOCATION}")
    message(STATUS "Downloading CPM.cmake v${CPM_DOWNLOAD_VERSION}...")
    file(DOWNLOAD
            https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake
            "${CMAKE_BINARY_DIR}/CPM.cmake"
    )
endif()
# Include CPM to allow adding external dependencies easily.
include("${CMAKE_BINARY_DIR}/CPM.cmake")


# --- Option ---
option(ENABLE_COVERAGE "Build with coverage flags" OFF)

function(enable_coverage_for target_name)
  if (ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target_name} PRIVATE
      -O0 -g --coverage
      # Make embedded paths stable (fixes WSL/path issues for gcovr)
      -ffile-prefix-map=${CMAKE_SOURCE_DIR}=.
      -ffile-prefix-map=${CMAKE_BINARY_DIR}=./build
    )
    target_link_options(${target_name} PRIVATE --coverage)
  endif()
endfunction()

# --- Dependencies ---

# Add nlohmann/json for JSON parsing.
CPMAddPackage(
    NAME nlohmann_json
    GITHUB_REPOSITORY nlohmann/json
    VERSION 3.11.3
)

# sockpp
CPMAddPackage(
    NAME sockpp
    GITHUB_REPOSITORY fpagliughi/sockpp
    VERSION 1.0.0
)



find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)

include(FetchContent)

set(IMGUI_VERSION 1.91.8)
FetchContent_Declare(
    imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v${IMGUI_VERSION}-docking.tar.gz
)
FetchContent_MakeAvailable(imgui)
add_library(imgui STATIC 
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp)
target_include_directories(imgui INTERFACE ${imgui_SOURCE_DIR})

# 2. ImGui Backends (SDL2 and OpenGL3)

add_library(imgui_backends STATIC
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

# Link backends to the core ImGui library and their required system libraries
target_link_libraries(imgui_backends PRIVATE
    imgui
    SDL2::SDL2 # Link to the SDL2 library target
    OpenGL::GL # Link to the OpenGL library target
)

target_include_directories(imgui_backends PUBLIC
    ${imgui_SOURCE_DIR}
)
# GoogleTest
CPMAddPackage(
    NAME googletest
    GITHUB_REPOSITORY google/googletest
    VERSION 1.15.2
)

# --- Clang-Format Integration ---
# Locate the clang-format executable on the system.
find_program(CLANG_FORMAT clang-format)
if(CLANG_FORMAT)
    add_custom_target(
        format
        COMMAND ${CLANG_FORMAT} -i -style=google
                ${CMAKE_SOURCE_DIR}/src/*/*.cpp
                ${CMAKE_SOURCE_DIR}/tests/*/*.cpp
    )
endif()

# ================================
# Executables
# ================================

# Client
add_executable(Client
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    src/client/main.cpp
#   src/client/main_game_panel.cpp
    src/client/client.cpp
    src/shared/game_state.cpp
    src/shared/map_graph.cpp
    src/shared/messages.cpp
    src/shared/travel_log.cpp
    src/shared/ticket_inventory.cpp
#   src/client/gui_helpers.cpp
    src/client/connection_frame.cpp
    src/client/lobby_frame.cpp
)

target_include_directories(Client PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
    ${OPENGL_INCLUDE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${imgui_SOURCE_DIR}/misc/cpp
)

target_link_libraries(Client PRIVATE
    imgui_backends
    nlohmann_json::nlohmann_json
    sockpp
)

# Server
add_executable(Server
    src/server/main.cpp
    src/server/server.cpp
    src/server/lobby_manager.cpp
    src/server/game_session.cpp
    src/server/chat_service.cpp
    src/server/turn_manager.cpp
    src/server/ticket_manager.cpp
    src/server/player_directory.cpp
    src/shared/game_state.cpp
    src/shared/map_graph.cpp
    src/shared/messages.cpp
    src/shared/travel_log.cpp
    src/shared/ticket_inventory.cpp
)

target_include_directories(Server PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(Server PRIVATE
    nlohmann_json::nlohmann_json
    sockpp
)

# Tests
add_executable(test_game
    tests/test_game.cpp
    tests/test_messages.cpp
    src/shared/game_state.cpp
    src/shared/map_graph.cpp
    src/shared/messages.cpp
    src/shared/travel_log.cpp
    src/shared/ticket_inventory.cpp
)

target_include_directories(test_game PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/tests
    ${wxWidgets_INCLUDE_DIRS}   # adds wx headers on macOS
)

target_link_libraries(test_game PRIVATE
    gtest gtest_main
    nlohmann_json::nlohmann_json
)

# ================================

enable_coverage_for(Client)
enable_coverage_for(Server)
enable_coverage_for(test_game)

# ================================
# CTest / GoogleTest discovery
# ================================
include(GoogleTest)
gtest_discover_tests(test_game)

enable_testing()

add_test(NAME test_game COMMAND test_game)
