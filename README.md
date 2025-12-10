# Race-Condition Project Template

This repository is a stripped-down starting point for the Software Engineering project. It keeps the build system, networking layer, and client/server structure from the LAMA reference implementation, but replaces the game-specific logic with minimal placeholders.

# Scotland Yard - Switzerland Edition
This project is a C++ implementation of the boad game *Scotland Yard* by Ravensburger. It is open-source and is based on ta template provided by the ETH course *Software Engineering*.
## Project Layout

- [`src/`](src): Source Code of the Scotland Yard game 
- [`tests/`](tests): Unit test for the core game logic. 
- [`assets/`](assets):  Contains image files for the graphical user interface, the documentation website and the Graphs for the game. (A tool to create own graphs is also included)
- [`CMakeLists.txt`](CMakeLists.txt), [`.gitlab-ci.yml`](.gitlab-ci.yml), [`Doxyfile`](Doxyfile) – Build, CI, and documentation configuration already wired up.

## Game Rules

For a complete ruleset, please refer to the official rules: [Ruleset (TODO NU KEI VALIDÄ LiNK)](scotland yard).

The game is played on a map of Switzerland (or London) and the goal of the detectives is to catch the infamous Mr. X, whilst he is trying to avoid them. The location of Mr.X is hidden and only revealed every few rounds. The detectives have to colaborate and work together to try and catch him. On each turn, the players can submit a move with one of the three available methods of transport. Additionally, Mr. X has the ability to double move and also to do a hidden move, as for a normal turn, his means of transport is recorded on a Travel Log. The game Ends when either Mr.X is caught or cornered by the detectives or if Mr. X is not caught in the 24 turns of play.
 

## Building

Dependencies mirror the original teaching template:

- CMake 3.24+
- A recent C++ compiler (clang++ or g++)
- sockpp, nlohmann/json, GoogleTest, ImGUI, SDL2

Note: ImGUI requires SDL2 to run. CMake will install it via the CPM-Package Manager, after checking if it is installed system wide. We recommend installing it system wide, if it is not already, as other programms might use it in the future.

Clone the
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

## Setting up the game

## Playing the Game

## End of Game Recap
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
 

## Playing the Game
