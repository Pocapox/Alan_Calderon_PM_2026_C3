# Proposal

## Why

Se requiere implementar un juego completo de Ajedrez en lenguaje C con interfaz gráfica de texto en terminal (TUI), siguiendo el flujo de OpenSpec para especificar, diseñar, construir y documentar todo el sistema. Contar con un motor de ajedrez con reglas completas y una TUI interactiva permite jugar partidas locales o contra una IA básica directamente desde la consola.

## What Changes

- Creación del juego de Ajedrez en lenguaje C (`src/chess/`) utilizando la librería gráfica TUI **PDCurses** (`curses.h`).
- Implementación del motor de reglas de ajedrez en C: representación del tablero 8x8, generación y validación de movimientos legales para todas las piezas, detección de jaque, jaque mate y ahogado.
- Soporte para reglas especiales: enroque corto y largo, captura al paso (*en passant*) y promoción de peón mediante selector TUI.
- Soporte para modo **2 Jugadores local** y modo **1 Jugador vs IA** (evaluación heurística con búsqueda Minimax/alfa-beta acotada).
- Interfaz TUI con tablero 8x8 de casillas alternadas en color, coordenadas algebraicas (`a-h`, `1-8`), cursor navegable por teclado (y clic de ratón si la terminal lo soporta), resaltado de casilla seleccionada y jugadas legales, panel lateral con turno, estado de jaque, piezas capturadas e historial en notación algebraica simplificada.

## Capabilities

### New Capabilities
- `chess/rules-engine`: Motor de ajedrez en C con tablero, generación/validación de jugadas legales, reglas especiales (enroque, captura al paso, promoción), detección de fin de partida y oponente IA.
- `chess/tui-board`: Interfaz gráfica TUI con PDCurses (`curses.h`) para renderizar el tablero 8x8, cursor, resaltado de movimientos válidos, panel de información y menú interactivo.

### Modified Capabilities
<!-- Sin capacidades previas modificadas; proyecto nuevo. -->

## Impact

- Código fuente nuevo bajo `src/chess/` (`main.c`, `chess.c`, `chess.h`, `ai.c`, `ai.h`, `tui.c`, `tui.h`) y ejecutable en `build/`.
- Reutilización de la librería gráfica TUI PDCurses en `third_party/pdcurses`.
- Documentación OpenSpec almacenada en `openspec/changes/chess-tui/` y sincronizada posteriormente a `openspec/specs/`.
