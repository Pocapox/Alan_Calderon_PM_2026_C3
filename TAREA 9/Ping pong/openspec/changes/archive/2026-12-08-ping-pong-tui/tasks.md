# Tasks

## 1. Configuración de librería TUI y estructura

- [x] 1.1 Verificar la compilación estática de PDCursesMod (`third_party/pdcurses/wincon/pdcurses.lib` con `WIDE=Y UTF8=Y`) y crear el script de compilación `build.bat` para generar los ejecutables en `build\`. Verificación: `build\pdcurses` o `third_party\pdcurses\wincon\pdcurses.lib` existe y enlaza sin errores.

## 2. Motor de Ping Pong (`ping-pong/game-engine`)

- [x] 2.1 Implementar estructuras de estado, física de pelota, límites de paletas, colisiones con variación de ángulo, puntuación, saque y control de pausa en `src/ping_pong/game.h` y `src/ping_pong/game.c`. Verificación: compilación limpia con `cl /W4` sin errores.
- [x] 2.2 Implementar controlador de IA con tres niveles de dificultad (Fácil, Normal, Difícil) y pruebas unitarias en `tests/test_ping_pong.c` cubriendo rebotes, límites de paletas, anotación y victoria. Verificación: ejecutar `build\test_ping_pong.exe` y confirmar todos los casos en verde.

## 3. Interfaz gráfica TUI (`ping-pong/tui-ui`)

- [x] 3.1 Implementar la capa TUI con PDCurses en `src/ping_pong/tui.h` y `src/ping_pong/tui.c` (inicialización/limpieza segura, paleta de colores, menú principal, cancha con línea central, marcador superior, pausa, pantalla de ganador y advertencia de terminal pequeña). Verificación: compilación de `src/ping_pong/main.c` enlazado con `pdcurses.lib` generando `build\ping_pong.exe`.
- [x] 3.2 Integrar el bucle principal en tiempo real (~60 FPS, entrada no bloqueante) en `src/ping_pong/main.c` y documentar controles y compilación en `README.md`. Verificación: `build\ping_pong.exe` inicia, responde a `--help`/`--self-check` o ejecución interactiva y se cierra limpiamente.

## Workflow follow-up

- Validar la especificación con `openspec validate ping-pong-tui --strict`.
- Sincronizar especificaciones y archivar el cambio al completar la verificación.
