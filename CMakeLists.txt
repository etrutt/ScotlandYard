# ========================================
# Project setup
# ========================================
cmake_minimum_required(VERSION 3.6)
project(RaceCondition)
set(CMAKE_CXX_STANDARD 20)

# ========================================
# CPM bootstrap (for dependencies)
# ========================================
set(CPM_DOWNLOAD_VERSION 0.39.0)
set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM.cmake")
if(NOT EXISTS "${CPM_DOWNLOAD_LOCATION}")
    message(STATUS "Downloading CPM.cmake v${CPM_DOWNLOAD_VERSION}...")
    file(DOWNLOAD
        https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake
        "${CPM_DOWNLOAD_LOCATION}"
    )
endif()
include("${CPM_DOWNLOAD_LOCATION}")

# ========================================
# Coverage Option
# ========================================
option(ENABLE_COVERAGE "Build with coverage flags" OFF)

function(enable_coverage_for target_name)
    if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target_name} PRIVATE
            -O0 -g --coverage
            -ffile-prefix-map=${CMAKE_SOURCE_DIR}=.
            -ffile-prefix-map=${CMAKE_BINARY_DIR}=./build
        )
        target_link_options(${target_name} PRIVATE --coverage)
    endif()
endfunction()

# ========================================
# Dependencies via CPM
# ========================================
CPMAddPackage(
    NAME nlohmann_json
    GITHUB_REPOSITORY nlohmann/json
    VERSION 3.11.3
)

CPMAddPackage(
    NAME sockpp
    GITHUB_REPOSITORY fpagliughi/sockpp
    VERSION 1.0.0
)

CPMAddPackage(
    NAME imgui
    GITHUB_REPOSITORY ocornut/imgui
    VERSION 1.92.3
    DOWNLOAD_ONLY TRUE
)

CPMAddPackage(
    NAME googletest
    GITHUB_REPOSITORY google/googletest
    VERSION 1.15.2
)

# ========================================
# SDL2 and SDL2_image (system)
# ========================================
# Try modern CONFIG mode first
find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2_image REQUIRED CONFIG)

if(TARGET SDL2::SDL2 AND TARGET SDL2_image::SDL2_image)
    message(STATUS "Using SDL2 CONFIG targets")
else()
    message(STATUS "Falling back to legacy SDL2 find modules")
    find_package(SDL2 REQUIRED)
    find_package(SDL2_image REQUIRED)

    if(NOT SDL2_LIBRARIES OR NOT SDL2_IMAGE_LIBRARIES)
        message(FATAL_ERROR "Failed to find SDL2 and SDL2_image libraries.")
    endif()
endif()

# ========================================
# OpenGL
# ========================================
find_package(OpenGL REQUIRED)

# ========================================
# Clang-Format Target
# ========================================
find_program(CLANG_FORMAT clang-format)
if(CLANG_FORMAT)
    add_custom_target(format
        COMMAND ${CLANG_FORMAT} -i -style=google
            ${CMAKE_SOURCE_DIR}/src/*/*.cpp
            ${CMAKE_SOURCE_DIR}/tests/*/*.cpp
    )
endif()

# ========================================
# Client Executable
# ========================================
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
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
)

target_include_directories(Client PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${imgui_SOURCE_DIR}/misc/cpp
)

# Link libraries safely depending on which SDL2 mode was found
if(TARGET SDL2::SDL2 AND TARGET SDL2_image::SDL2_image)
    target_link_libraries(Client PRIVATE
        SDL2::SDL2
        SDL2_image::SDL2_image
        OpenGL::GL
        nlohmann_json::nlohmann_json
        sockpp
    )
else()
    target_include_directories(Client PRIVATE
        ${SDL2_INCLUDE_DIRS}
        ${SDL2_IMAGE_INCLUDE_DIRS}
    )
    target_link_libraries(Client PRIVATE
        ${SDL2_LIBRARIES}
        ${SDL2_IMAGE_LIBRARIES}
        OpenGL::GL
        nlohmann_json::nlohmann_json
        sockpp
    )
endif()

# ========================================
# Server Executable
# ========================================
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

target_include_directories(Server PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(Server PRIVATE nlohmann_json::nlohmann_json sockpp)

# ========================================
# Tests
# ========================================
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

# ========================================
# Enable coverage
# ========================================
enable_coverage_for(Client)
enable_coverage_for(Server)
enable_coverage_for(test_game)

# ========================================
# CTest / GoogleTest integration
# ========================================
include(GoogleTest)
gtest_discover_tests(test_game)
enable_testing()
add_test(NAME test_game COMMAND test_game)
