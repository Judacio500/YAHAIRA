# Juegos de YAH Platform

Los cuatro juegos se compilan por separado desde `src/games`. Cada sala ejecuta un binario C01 que controla la partida. El lanzador abre un binario gráfico C02 por jugador y le entrega los snapshots. El cliente emite los controles del juego mediante el SDK existente.

| Juego | Jugadores | Objetivo | Controles |
| --- | --- | --- | --- |
| Escape the Maw | 1 | Resuelve los acertijos, recoge el diamante y derrota al villano en la arena | WASD, flechas, E, 1–3, Espacio. F1 y F2 eligen nivel, C cambia la cámara, M alterna el mapa, P pausa, R reinicia y L vuelve al selector o salta una cinemática. |
| Pong · Rebote | 2 | Primero en marcar siete puntos. Si termina el tiempo, gana quien tenga más puntos. El golpe cambia según la zona de la paleta y su movimiento. | W/S o flechas verticales |
| Snake · Huellas | 2–4 | Gana la última serpiente en pie. La fruta suma puntos y aumenta la longitud. Al agotarse el tiempo o si todas chocan en el mismo paso, decide el marcador. | WASD o flechas. Un giro perpendicular por paso. |
| Laberinto · Tres llaves | 2–4 | Recoge las tres llaves y llega a la salida. Cada jugador mantiene su propio inventario. Al agotarse el tiempo, decide cuántas llaves recogió cada uno. | WASD o flechas |

Esc cierra la vista y el lanzador sale de la sala. Las rondas multijugador empiezan cinco segundos después de que haya dos personas en la sala. Los puestos restantes se pueden ocupar durante esa cuenta. Si alguien sale durante la partida, el último conectado gana por abandono. Para repetir una partida terminada, crea otra sala. La vista muestra el desenlace antes de que C01 emita `game_over` y la plataforma cierre la sala.

## Compilación y paquetes

Desde la raíz de YAHAIRA, con GCC, Make, pkg-config, cJSON y FreeGLUT disponibles, ejecuta:

```sh
make -C src/games package
```

En MSYS2 MINGW64 puedes usar `mingw32-make -C src/games package PYTHON=python`. Usa el Python nativo de Windows y ejecuta con las DLL de cJSON, FreeGLUT y el runtime de MinGW que correspondan a la compilación disponibles. En Linux se requieren las bibliotecas de desarrollo de cJSON, FreeGLUT, GL y GLU. El script de armado requiere Python 3.11 o posterior.

`make -C src/games pong` compila sólo Pong. Sustituye `pong` por `snake`, `maze` o `escape` para los demás. `python3 src/games/stage.py --packages packages pong` arma sólo el paquete de Pong. Puedes indicar otra raíz de destino con `PACKAGES=/ruta/packages` en el comando de Make. Si ya hay un paquete distinto bajo el mismo UUID y versión, el script conserva el existente y devuelve un error.

| Archivo dentro de `packages/<game_id>/<game_version>/` | Uso |
| --- | --- |
| `manifest.json` | Manifest C06 con UUID, versión, capacidad, entradas y SHA-256 del cliente recién compilado |
| `scene.json` | Escena convencional que recibe C01 y se registra en MongoDB |
| `server/game_server[.exe]` | Proceso autoritativo que el servidor inicia con la raíz del paquete como directorio de trabajo |
| `client/game_client[.exe]` | Proceso gráfico que el lanzador inicia con la misma raíz como directorio de trabajo |
| `client/assets/` | Recursos de la vista. Escape incluye las dos mallas originales. |
| `server/assets/Configuracion/` | Mundos físicos de Escape para los niveles 0 y 1 y la arena |

Para publicar, pasa el `manifest.json` y el `scene.json` del paquete al `scripts/publish_game.py` existente. Distribuye al cliente el ejecutable cuyo hash figura en el manifest publicado. Los binarios y su hash dependen del sistema operativo y de la compilación.

## Pruebas

`make -C src/games check` compila los servidores y ejecuta partidas de prueba mediante IPC. Comprueba la capacidad de las salas, movimientos simultáneos, caducidad de controles, resultados y la apertura y resolución de un acertijo de Escape. `make -C src/games check-view` usa un entorno con pantalla para verificar los ejecutables gráficos, el hash y los recursos, `init_view`, snapshots y `shutdown`.

## Escape the Maw

Adaptado del proyecto de Yahaira García Martínez en el commit `a94e5e686a968c36ac88616b2b7e84cc4a81e2d4`. La vista conserva las mallas, niveles, iluminación, cámaras, HUD y cinemáticas del original. Los acertijos, el movimiento, la persecución y el combate se resuelven en el servidor. La vista recibe el texto de cada acertijo mediante `puzzle_opened` y envía la respuesta junto con su identificador. La arena aparece en la misma ventana al avanzar desde el laberinto. [Repositorio original](https://github.com/Yahi-0001/GC_ProyectoFinal/tree/a94e5e686a968c36ac88616b2b7e84cc4a81e2d4)
