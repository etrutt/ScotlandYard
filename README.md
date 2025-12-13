# Scotland Yard - Switzerland Edition 🇨🇭

![Scotland Yard Logo](./assets/connection_example.png)

[![Tests](https://gitlab.inf.ethz.ch/course-secse-2025/race-condition/-/raw/site/testing-badge.svg)](https://gitlab.inf.ethz.ch/course-secse-2025/race-condition/-/pipelines)
[![Coverage](https://gitlab.inf.ethz.ch/course-secse-2025/race-condition/-/raw/site/coverage-badge.svg)](https://gitlab.inf.ethz.ch/course-secse-2025/race-condition/-/pipelines)




This project is a C++ implementation of the board game *Scotland Yard* by Ravensburger. It is open-source and is based on a template provided by the ETH course *Software Engineering*.

## 🗺️ Project Overview

In this asymmetric cooperative game, a team of detectives attempts to track down the criminal "Mister X" across the map of Switzerland using public transportation.

- **Detectives:** Must collaborate to corner or catch Mister X.
- **Mister X:** Must evade capture for 24 turns. His location is hidden and only revealed on specific turns.

## 📂 Project Layout


- [`src/`](src): Source code of the Scotland Yard game.
- [`tests/`](tests): Unit tests for the core game logic.
- [`assets/`](assets): Contains image files for the graphical user interface, the documentation website, and the graphs for the game (a tool to create your own graphs is also included).
- [`CMakeLists.txt`](CMakeLists.txt), [`.gitlab-ci.yml`](.gitlab-ci.yml), [`Doxyfile`](Doxyfile) – Build, CI, and documentation configuration already wired up.

## ⚙️ Prerequisites

The project relies on the following dependencies:

- **CMake** 3.24+
- A recent C++ compiler (**clang** or **g++**)
- **SDL** & **OpenGL 3** (Required for the GUI)
- **ImGui** (User Interface)
- **sockpp** (Networking)
- **nlohmann/json** (Serialization)
- **GoogleTest**

> **Note:** ImGui requires SDL to run. CMake is configured to install it via the CPM Package Manager if not found. However, we recommend installing SDL2 system-wide.

### Installing Dependencies (Ubuntu/Debian)

``` sh
sudo apt update
sudo apt install -y build-essential cmake git libsdl2-dev libsdl2-image-dev libgl1-mesa-dev
```

### Building

**1. Clone the repository:**

``` sh
cd <your/local/folder>
git clone https://gitlab.inf.ethz.ch/course-secse-2025/race-condition.git
cd race-condition
```

**2.0  First-Time Compilation:**

We use CPM (CMake Package Manager), which downloads and build dependencies automatically. This may take a bit longer.

``` sh
cmake -S . -B build
cmake --build build
```

**2.1 Recompiling the Code**
To recompile after changes, run:

``` sh
cmake --build build
```
# 🎮 Playing the Game

## Starting the Program

Once the game is compiled, the following executables will appear in the `build/` directory:

* Server: `./Server <address> <port>`
* Client: `./Client`
* Tests: `./test_game`

> Use `./Server 127.0.0.1 12345` as a default value. Other values may also work depending on your system/network.

Alternatively, we have provided several scripts, named `start_NUM.sh`, where `NUM` is either 2, 3, or 4. These scripts start a server and NUM clients.

### 1. Connection Frame

When the client is started, a connection frame pops up, where you have to enter the adress and the port you want to connect to. By default, this is the value mentioned above.
You can also add a name here, that will be displayed in game. Please refrain from using slurs as names.

### 2. Lobby Frame

Once connected to the server, you will see a lobby with all the other players and their readiness status listed. You can do two things here:
1. Change your preferred role (**Detective** / **Mister X**).
2. Change your readiness state.

Additionally, if you are the first client to join (the host), you get the right to start the game and change the version.

#### Versions:

We implemented two versions of the game:

* **🇨🇭 Swiss-Edition:** For people who want to enjoy a fun game with friends. It is fitted to Switzerland and has fewer connections and nodes. Additionally, the ticket types are named after Switzerland's public transports.
* **🇬🇧 Original (London):** For purists who want to have a well-balanced graph, just like in the original version.

> **Disclaimer:** Even though the Swiss-Edition's Map Graph might not be balanced, it is still more fun to play than the original one.

### 3. Main Game

Once the game has started, each player makes their move in succession, until the game is over. The players can communicate through the in-game chat.

If it is your turn, your name and ticket inventory will be highlighted on the right hand side bar. To submit a move, do the following steps in order:

1. **Select a ticket type** by clicking on it in the bottom right corner. The nodes reachable from your location are highlighted.
2. **Select the node** you want to go to by clicking it.
    * If the destination is not reachable from your current location with the selected ticket, an error message will be displayed in the chat.
    * If you selected the wrong ticket type, you can change it by clicking the other one or deselect it by clicking it again.
    * If you selected the wrong destination, click on a valid one.
3. The move is submitted and it is the next player's turn.

**Mister X. Special Moves & Events**
- **Normal Move:** To submit a "normal" move, follow the steps above.
- **Double Move:** To submit a double move, click the "Halbtax" symbol twice. One Halbtax will be removed from your counter. Then, submit two "normal" moves. Only after two valid moves is the turn handed to the next player.
- **Reveal Round:** If it is a "reveal round", a message will be displayed in the in-game chat, notifying all players to look for Mr. X on the map. This is also indicated in the travel log.
- **Center Map:** If you ever feel lost and don't know where you are located on the map, press the "Center Frame" button on the top right.
- **Travel Log:** You will notice that next to Mister X in the player directory there is a button. Press it to show / hide his travel log. 

### 4. End of Game Recap

When the game is over, a summary of the game will be displayed, and the winners declared. You can click through a summary of all of Mister X.'s moves and think about where you were during that turn. If you are finished revising the finished game, you can close the summary and end up back in the lobby frame.
  
## 📖 Game Rules

For a complete ruleset, please refer to the official rules: [Official Ravensburger Rules (PDF)](https://product-files.ravensburger.cloud/manuals/664682.pdf)

The server will enforce the valid rules. It is thus not possible to "cheat" without hacking into the messaging between the client and server.
If you are confused as why your move is not possible, refer to the rules.

## Documentation & Diagrams

- **UML** `.puml` sources are stored under `diagrams/`; regenerate the PNG exports with `plantuml diagrams/**/*.puml` after making structural changes.
- **Code Documentation** The documentation for the source code can be found [here](https://gitlab.inf.ethz.ch/course-secse-2025/race-condition/-/tree/site/docs). You can download it, unzip it and then open the file `index.html` with your preferred browser.
 
## ❓ Help and Troubleshooting

1. **"Connection Refused" Error**
   * Ensure the **Server** is running before you start the Client.
   
