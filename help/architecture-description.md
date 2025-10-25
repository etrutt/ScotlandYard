# Architecture Overview

The prototype keeps the original client/server split from the LAMA template but reduces the in-game logic to a thin lobby-driven workflow. The diagrams in `diagrams/` are generated with PlantUML and reflect the components described below.

## Client

The wxWidgets client consists of three primary windows:

- `ConnectionFrame` collects the target host, port, and player name before instantiating the networking `Client`.
- `LobbyFrame` mirrors lobby state updates, exposes ready/role actions, and queues the `MainGameFrame` once the match starts.
- `MainGameFrame` is a placeholder that shows the current game announcement while continuing to listen for follow-up messages.

All windows talk to the shared networking `Client` instance, which owns the TCP connector, background listener thread, and the cached lobby `PlayerInfo` list. Incoming JSON payloads are deserialized via the shared message classes before being forwarded to the GUI thread.

See `diagrams/client.puml` for the client package relationship and `diagrams/classes/*.puml` for the detailed class structure.

## Server

The server is responsible for accepting TCP sockets, maintaining authoritative lobby data, and bootstrapping a `GameSession`.

- `Server` owns a `sockpp::tcp_acceptor`, accepts connections in `waitForPlayers`, and spins up a detached worker `processPlayerActions` per client.
- `PlayerDirectory` is a thread-safe map containing canonical `PlayerInfo` objects and provides snapshot/update helpers.
- `LobbyManager` tracks active sockets, mirrors convenience state on top of the directory, and exposes broadcasts for `Server`.
- `GameSession` initializes a skeleton `GameState`, ticket inventory, and placeholder turn order when the lobby promotes to in-game state.
- `TicketManager`, `TurnManager`, and `ChatService` remain stubs that are ready for richer game logic.

`diagrams/server.puml` and `diagrams/classes/GameOverview.puml` show the relationships between these classes.

## Shared Model & Messages

Shared headers expose the immutable state exchanged between client and server:

- `GameState` aggregates the lobby/game snapshot, holding the `MapGraph`, `TravelLog`, `TicketInventory`, and the vector of `PlayerInfo` entries.
- Message types derive from the abstract `Message` class and rely on `nlohmann::json` for serialization. `Message::fromJson` constructs the concrete type based on the encoded `MessageType` tag.
- `TicketInventory` maintains ticket counts per `TicketType`, while `TravelLog` is a placeholder for Mr. X's history.

The diagrams `diagrams/shared.puml`, `diagrams/shared_game.puml`, and `diagrams/classes/MessageHierarchy.puml` summarise how these building blocks connect.

## Diagrams & Regeneration

To refresh the PNG diagrams after adjusting the `.puml` sources, run PlantUML locally, e.g.:

```sh
plantuml diagrams/**/*.puml
```

Keeping the `.puml` sources in sync with code changes ensures the documentation set stays trustworthy as the project evolves.
