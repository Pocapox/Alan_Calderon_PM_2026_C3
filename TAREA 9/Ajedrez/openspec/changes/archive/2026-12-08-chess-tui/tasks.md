# Tasks

## 1. Motor de reglas de ajedrez (`chess/rules-engine`)

- [x] 1.1 Implementar representación del tablero 8x8, posición inicial FIDE, generación de movimientos pseudo-legales y filtro estricto contra jaque propio en `src/chess/chess.h` y `src/chess/chess.c`. Verificación: compila con `cl /W4` sin errores.
- [x] 1.2 Implementar reglas especiales (enroque corto/largo, captura al paso y promoción), detección de jaque, jaque mate, ahogado, material insuficiente, historial y pila de deshacer en `src/chess/chess.c`. Verificación: pruebas unitarias en `tests/test_chess.c` verifican mate del pastor, enroque, en passant, promoción, ahogado y deshacer.
- [x] 1.3 Implementar oponente IA (Negamax con poda alfa-beta y tablas pieza-casilla) en `src/chess/ai.h` y `src/chess/ai.c` junto con pruebas de respuesta legal. Verificación: ejecutar `build\test_chess.exe` con todos los casos aprobados.

## 2. Interfaz gráfica TUI (`chess/tui-board`)

- [x] 2.1 Implementar la capa TUI con PDCurses en `src/chess/tui.h` y `src/chess/tui.c`: menú inicial (2P o vs IA), tablero bicolor 8x8 con coordenadas, cursor navegable, resaltado de casilla seleccionada/movimientos legales/última jugada/jaque, panel lateral (turno, capturas, historial, ayuda) y aviso de terminal pequeña. Verificación: compilación limpia de `build\chess.exe`.
- [x] 2.2 Implementar diálogo modal TUI de promoción de peón, soporte de deshacer (`Z`/`U`), reinicio y bucle principal en `src/chess/main.c`, actualizando `README.md` y `build.bat`. Verificación: `build\chess.exe` compila y supera validación básica de ejecución.

## Workflow follow-up

- Validar la especificación con `openspec validate chess-tui --strict`.
- Sincronizar especificaciones y archivar el cambio al completar la verificación.
