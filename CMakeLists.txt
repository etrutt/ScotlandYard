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

# ================================
# Dependencies
# ================================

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

# SDL2
#CPMAddPackage(
#    NAME SDL2
#    GITHUB_REPOSITORY libsdl-org/SDL
#    VERSION 2.26.5
#)

# SDL2_image (optional)
#CPMAddPackage(
#    NAME SDL2_image
#    GITHUB_REPOSITORY libsdl-org/SDL_image
#    VERSION 2.6.3
#)

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)

# Use system includes & libraries
set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIRS})
set(SDL2_LIBRARIES ${SDL2_LIBRARIES})
set(SDL2_IMAGE_INCLUDE_DIRS ${SDL2_IMAGE_INCLUDE_DIRS})
set(SDL2_IMAGE_LIBRARIES ${SDL2_IMAGE_LIBRARIES})


# OpenGL (find system library)
find_package(OpenGL REQUIRED)

# ImGui
CPMAddPackage(
    NAME imgui
    GITHUB_REPOSITORY ocornut/imgui
    VERSION 1.92.3
    DOWNLOAD_ONLY TRUE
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
    src/client/main.cpp
    src/client/main_game_frame.cpp
    src/client/client.cpp
    src/shared/game_state.cpp
    src/shared/map_graph.cpp
    src/shared/messages.cpp
    src/shared/travel_log.cpp
    src/shared/ticket_inventory.cpp
    src/client/connection_frame.cpp
    src/client/lobby_frame.cpp
    # ImGui backend files
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp  ###<-- For style upgrades
)

target_include_directories(Client PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_IMAGE_INCLUDE_DIRS}
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${imgui_SOURCE_DIR}/misc/cpp
)

target_link_libraries(Client PRIVATE
    ${SDL2_LIBRARIES}
    ${SDL2_IMAGE_LIBRARIES}
    OpenGL::GL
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
