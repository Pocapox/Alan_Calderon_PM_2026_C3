# Proposal

## Why

Se requiere desarrollar una implementación completa del clásico juego de Ping Pong en lenguaje C con interfaz gráfica de texto en terminal (TUI), aplicando la metodología de desarrollo guiado por especificaciones (OpenSpec) y conservando toda la documentación generada. Esto permite disponer de una aplicación nativa de consola fluida, multiplataforma en código fuente C y compilable directamente en Windows mediante PDCurses.

## What Changes

- Creación del juego Ping Pong en lenguaje C (`src/ping_pong/`) utilizando la librería gráfica TUI **PDCurses** (`curses.h`).
- Implementación del bucle de juego en tiempo real con física de pelota, detección de colisiones con bordes y paletas, ajuste de ángulo de rebote según zona de impacto y marcador por rondas.
- Soporte para modo **1 Jugador vs IA** (con niveles de dificultad) y modo **2 Jugadores local** en el mismo teclado.
- Renderizado TUI con colores, bordes de cancha, línea central punteada, marcador superior, pantalla de título, pausa y fin de partida.
- Integración de compilación mediante script/Makefile compatible con MSVC (`cl.exe`) en Windows enlazando contra PDCurses compilada localmente en `third_party/pdcurses`.

## Capabilities

### New Capabilities
- `ping-pong/game-engine`: Motor de estado, física de pelota y paletas, colisiones, IA de oponente, puntuación y reglas de victoria para Ping Pong en C.
- `ping-pong/tui-ui`: Interfaz gráfica TUI basada en PDCurses (`curses.h`) para menú inicial, cancha en tiempo real, marcador, controles no bloqueantes y manejo de tamaño de terminal.

### Modified Capabilities
<!-- Sin capacidades previas modificadas; proyecto nuevo. -->

## Impact

- Código fuente nuevo bajo `src/ping_pong/` (`main.c`, `game.c`, `game.h`, `tui.c`, `tui.h`) y binarios compilados en `build/`.
- Dependencia de librería TUI en C: PDCurses (`third_party/pdcurses`), compilada estáticamente con `cl.exe`/`nmake` (sin dependencias externas en tiempo de ejecución).
- Documentación OpenSpec almacenada en `openspec/changes/ping-pong-tui/` y sincronizada posteriormente a `openspec/specs/`.
