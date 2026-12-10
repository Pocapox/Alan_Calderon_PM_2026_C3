# Ping Pong TUI en C con OpenSpec

Implementación de **Ping Pong** en lenguaje C (`C11`) con interfaz gráfica en terminal (**TUI**) usando **PDCursesMod** (`curses.h`), siguiendo la metodología **OpenSpec** (`openspec/`).

## Requisitos y compilación (Windows / MSVC)

- Visual Studio 2022 / 2026 con herramientas de C/C++ (`cl.exe`, `nmake`)
- **PDCursesMod** incluido localmente en `third_party/pdcurses` (compilación estática automática con `WIDE=Y UTF8=Y`)

Para compilar el juego y las pruebas unitarias:

```bat
build.bat
```

Los binarios se generan en `build\`:
- `build\ping_pong.exe` — Juego Ping Pong TUI
- `build\test_ping_pong.exe` — Pruebas unitarias del motor Ping Pong

## Controles y modos (`build\ping_pong.exe`)

- **Modos**: 1 Jugador vs IA (Fácil, Normal, Difícil) y 2 Jugadores local.
- **Menú**: `Flechas` o `W`/`S` para navegar, `Enter` para seleccionar, `Q` para salir.
- **Jugador 1 (izquierda)**: `W` / `S` (o `Flechas` en modo 1P).
- **Jugador 2 (derecha)**: `Flecha Arriba` / `Flecha Abajo` o `I` / `K`.
- **Partida**: `P` / `Espacio` (Pausa), `R` (Reiniciar), `M` (Menú), `Q` (Salir).
- **Tamaño mínimo de terminal**: `60x20`.

## Documentación OpenSpec y guion

- `openspec/config.yaml` — Configuración del flujo `spec-driven` en español.
- `openspec/specs/ping-pong/` — Especificaciones consolidadas (`game-engine/spec.md` y `tui-ui/spec.md`).
- `openspec/changes/archive/2026-12-08-ping-pong-tui/` — Propuesta (`proposal.md`), diseño técnico (`design.md`), especificaciones delta (`specs/`) y tareas (`tasks.md`).
- `docs/guion_video_ping_pong.md` — Guion de presentación del proyecto.
