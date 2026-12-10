# Ajedrez TUI en C con OpenSpec

Implementación de **Ajedrez** en lenguaje C (`C11`) con interfaz gráfica en terminal (**TUI**) usando **PDCursesMod** (`curses.h`), siguiendo la metodología **OpenSpec** (`openspec/`).

## Requisitos y compilación (Windows / MSVC)

- Visual Studio 2022 / 2026 con herramientas de C/C++ (`cl.exe`, `nmake`)
- **PDCursesMod** incluido localmente en `third_party/pdcurses` (compilación estática automática con `WIDE=Y UTF8=Y`)

Para compilar el juego y las pruebas unitarias:

```bat
build.bat
```

Los binarios se generan en `build\`:
- `build\chess.exe` — Juego Ajedrez TUI
- `build\test_chess.exe` — Pruebas unitarias del motor de Ajedrez e IA

## Controles y reglas (`build\chess.exe`)

- **Modos**: 1 Jugador vs IA (Negamax alfa-beta, profundidad 2 o 3) y 2 Jugadores local.
- **Reglas soportadas**: movimientos legales estrictos, jaque, jaque mate, tablas (ahogado, regla de 50 movimientos y material insuficiente), enroque corto/largo, captura al paso y promoción de peón (Dama, Torre, Alfil o Caballo).
- **Menú**: `Flechas` o `W`/`S` para navegar, `Enter` para iniciar, `Q` para salir.
- **Tablero**: `Flechas` o `W`/`A`/`S`/`D` para mover el cursor (también soporta clic izquierdo si la terminal lo habilita).
- **Seleccionar/Mover**: `Enter` o `Espacio`; `Esc` cancela la selección.
- **Opciones en partida**: `Z` / `U` (Deshacer jugada), `G` (Alternar piezas ASCII / Unicode), `R` (Reiniciar), `M` (Menú), `Q` (Salir).
- **Tamaño mínimo de terminal**: `74x22`.

## Documentación OpenSpec

- `openspec/config.yaml` — Configuración del flujo `spec-driven` en español.
- `openspec/specs/chess/` — Especificaciones consolidadas (`rules-engine/spec.md` y `tui-board/spec.md`).
- `openspec/changes/archive/2026-12-08-chess-tui/` — Propuesta (`proposal.md`), diseño técnico (`design.md`), especificaciones delta (`specs/`) y tareas (`tasks.md`).
