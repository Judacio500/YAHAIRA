# YAH Platform

A self-hosted multiplayer gaming platform. The JavaFX launcher lets players browse the catalog, create rooms, and join matches. The Java server manages sessions, while the YAHAIRA engine, written in C, runs the authoritative simulation and sends game state to clients.

## Download

**[Local release v0.1.0 (pre-release)](https://github.com/Judacio500/YAHAIRA/releases/tag/v0.1.0)**

Download `YAH-Server-Docker.zip`, `YAH-Client-Windows-x64.zip`, and `YAH-Catalog.zip` from the release assets. The local setup requires Docker Desktop and Windows for the packaged client; it is not a hosted public service.

The release includes a server bundle for Docker Desktop, a Windows client, and a separately installed game catalog.

## Quick start

1. Extract the server bundle and start it with Docker Desktop. Follow the [local release guide](release/README.md).
2. Extract the Windows client and copy the server's public truststore into the client folder as described in the guide.
3. Install and publish the game catalog. Open `YAH-Client.exe` to create or join a room.

## Game catalog

| Game | Players per room |
| --- | ---: |
| Escape the Maw | 1 |
| Pong | 2 |
| Snake | 2–4 |
| Competitive Maze | 2–4 |

## Repository structure

- [`src/client`](src/client) — JavaFX launcher.
- [`src/server`](src/server) — Game catalog, rooms, and session management.
- [`src/engine`](src/engine) and [`src/sdk`](src/sdk) — YAHAIRA engine and Java–C integration.
- [`src/games`](src/games) — Games and catalog packaging.
- [`src/admin`](src/admin) — Streamlit administration and monitoring dashboard.

The server uses PostgreSQL for the game catalog and match records, and MongoDB for game worlds and state snapshots.
