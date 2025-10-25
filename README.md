# Race-Condition Project Template

This repository is a stripped-down starting point for the Software Engineering project. It keeps the build system, networking layer, and client/server structure from the LAMA reference implementation, but replaces the game-specific logic with minimal placeholders.

## Project Layout

- `src/` – Client and server sources plus minimal shared data structures.
- `tests/` – Example GoogleTest suites exercising the placeholder code.
- `assets/` – Empty directory reserved for future GUI assets.
- `help/`, `diagrams/`, `RunnerSetup.md` – Documentation stubs ready for your project notes.
- `CMakeLists.txt`, `.gitlab-ci.yml`, `Doxyfile` – Build, CI, and documentation configuration already wired up.

## Building

Dependencies mirror the original teaching template:

- CMake 3.24+
- A recent C++ compiler (clang++ or g++)
- wxWidgets, sockpp, nlohmann/json, GoogleTest

Example build run:

```sh
cmake -S . -B build
cmake --build build
```

To reformat all C++ sources in `src/` and `tests/`, run the helper script:

```sh
./format.sh
```

## Running the Prototype

The produced `Server` and `Client` binaries start a lobby, allow players to ready-up, and broadcast a "Game started" notification. The actual game logic is intentionally missing so you can implement your own.

```sh
./build/Server 127.0.0.1 12345
./build/Client
```

Start additional clients in separate terminals to mimic multiple participants.

## Documentation & Diagrams

- Architectural notes live in `help/architecture-description.md` and highlight how lobby ownership and message flow work.
- UML `.puml` sources are stored under `diagrams/`; regenerate the PNG exports with `plantuml diagrams/**/*.puml` after making structural changes.
- Class-level documentation is embedded directly in the headers and mirrors the PlantUML diagrams to keep code and docs aligned.
