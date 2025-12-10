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
- sockpp, nlohmann/json, GoogleTest, ImGUI, SDL2

Note: ImGUI requires SDL2 to run. CMake will install it via the CPM-Package Manager, after checking if it is installed system wide. We recommend installing it system wide, if it is not already, as other programms might use it in the future.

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

## Ruleset and Instructions
The game itself adheres to the rules of the original "Scotland Yard". The detectives try to catch Mr.X, who's location is hidden and only revealed every few turns. The Tickets of each type are limited and the map shows what location is accessible for each ticket type. The rules are all enforced via the game server, it is therefore impossible to make an illegal move.  A general move works as follows:

- Select a ticket type by clicking it. The accessible nodes accessible from your location are highlighted.
- Select the node you want to go to by clicking it.
- The move is submitted and it is the next players turn.
- If the node you clicked is not accessible, an error message will be displayed in the chat
- You can type in the chat to communicate with your teammates, which is essential if you want to catch Mr. X!
- Mr. X can double move. To do so, simply double click the "Halbtax" ticket. You will then be able to submit your move twice.



## Documentation & Diagrams

- Architectural notes live in `help/architecture-description.md` and highlight how lobby ownership and message flow work.
- UML `.puml` sources are stored under `diagrams/`; regenerate the PNG exports with `plantuml diagrams/**/*.puml` after making structural changes.
- Class-level documentation is embedded directly in the headers and mirrors the PlantUML diagrams to keep code and docs aligned.
