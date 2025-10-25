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

# ---------- wxWidgets (platform-specific) ----------
# On macOS, use system/Homebrew wxWidgets to avoid building vendored deps.
# Elsewhere, keep CPM to fetch/build wx.
if(APPLE)
    # Try to detect Homebrew prefix for wxWidgets
    find_program(BREW_EXEC brew)
    if(BREW_EXEC)
        execute_process(
            COMMAND ${BREW_EXEC} --prefix wxwidgets
            OUTPUT_VARIABLE WXBREW_PREFIX
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
        if(WXBREW_PREFIX)
            set(wxWidgets_CONFIG_EXECUTABLE
                "${WXBREW_PREFIX}/bin/wx-config"
                CACHE FILEPATH "Path to wx-config from Homebrew")
            list(APPEND CMAKE_PREFIX_PATH "${WXBREW_PREFIX}")
        endif()
    endif()

    # Find the installed wxWidgets (Cocoa)
    find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base)
    message(STATUS "Using system wxWidgets (macOS): ${wxWidgets_LIBRARIES}")

    # Only include the use-file if CMake provided a valid path
    if(wxWidgets_USE_FILE AND EXISTS "${wxWidgets_USE_FILE}")
        include("${wxWidgets_USE_FILE}")
    endif()

else()
    # Non-macOS: keep CPM to fetch/build wxWidgets as before
    CPMAddPackage(
        NAME wxWidgets
        GITHUB_REPOSITORY wxWidgets/wxWidgets
        VERSION 3.3.1
    )

    # Configure wxWidgets build (non-macOS only)
    set(wxBUILD_SHARED ON  CACHE BOOL "Build wxWidgets as a shared library" FORCE)
    set(wxBUILD_TESTS  OFF CACHE BOOL "Don't build tests" FORCE)

    find_package(wxWidgets REQUIRED COMPONENTS core base)

    # Only include the use-file if CMake provided a valid path
    if(wxWidgets_USE_FILE AND EXISTS "${wxWidgets_USE_FILE}")
        include("${wxWidgets_USE_FILE}")
    endif()
endif()

# Unify wx linking across platforms:
# - On macOS, FindwxWidgets exposes variables (no wx::core target)
# - Elsewhere (CPM build), imported targets wx::core / wx::base exist
if(APPLE)
    set(TEMPLATE_WX_LIBS ${wxWidgets_LIBRARIES})
else()
    set(TEMPLATE_WX_LIBS wx::core wx::base)
endif()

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
    src/client/main_game_panel.cpp
    src/client/client.cpp
    src/shared/game_state.cpp
    src/shared/map_graph.cpp
    src/shared/messages.cpp
    src/shared/travel_log.cpp
    src/shared/ticket_inventory.cpp
    src/client/gui_helpers.cpp
    src/client/connection_frame.cpp
    src/client/lobby_frame.cpp
)

target_include_directories(Client PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${wxWidgets_INCLUDE_DIRS}   # adds wx headers on macOS
)

target_link_libraries(Client PRIVATE
    ${TEMPLATE_WX_LIBS}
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
