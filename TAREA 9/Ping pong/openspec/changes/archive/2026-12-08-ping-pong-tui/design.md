# Design

## Context

Este diseño implementa el juego de Ping Pong en lenguaje C descrito en `proposal.md` y en las especificaciones `ping-pong/game-engine` y `ping-pong/tui-ui`. El entorno objetivo es Windows con el compilador MSVC (`cl.exe`), usando una librería gráfica TUI estándar en C compatible con `curses.h` y sin dependencias externas en tiempo de ejecución.

## Goals / Non-Goals

**Goals:**
- Separar limpiamente la lógica del juego (`game.c` / `game.h`) de la capa de renderizado TUI (`tui.c` / `tui.h`) para facilitar pruebas unitarias del motor sin terminal interactiva.
- Lograr una animación fluida (~60 cuadros por segundo con paso de tiempo fijo) usando entrada no bloqueante y doble búfer implícito de `curses` (`erase()` + `wnoutrefresh()` + `doupdate()`).
- Compilar estáticamente contra **PDCursesMod** (`wincon`, `WIDE=Y`, `UTF8=Y`) para que el ejecutable `ping_pong.exe` funcione directamente en Windows Terminal, PowerShell y CMD.

**Non-Goals:**
- Modo multijugador en red o sockets.
- Audio PCM/WAV externo (solo campana de terminal opcional o indicadores visuales).

## Decisions

### 1. Librería gráfica TUI: PDCursesMod (`wincon`) frente a secuencias ANSI crudas o Win32 Console API directa
- **Decisión**: Usar **PDCursesMod** (`curses.h`) compilada como librería estática `pdcurses.lib` (`WIDE=Y UTF8=Y`).
- **Razón**: Proporciona una API TUI clásica estándar en C (`initscr`, `newwin`, `box`, `start_color`, `init_pair`, `nodelay`, `keypad`, `getch`), gestiona automáticamente el doble búfer diferencial para evitar parpadeos, abstrae entrada de teclado extendida y manejo de `KEY_RESIZE`.
- **Alternativas consideradas**: Secuencias ANSI VT directas (frágil para entrada no bloqueante multi-tecla en Windows) o Win32 `WriteConsoleOutput` (no portable fuera de Windows).

### 2. Física con punto flotante y paso de tiempo fijo (`dt`)
- **Decisión**: Almacenar la posición y velocidad de la pelota en `double` (`x, y, vx, vy`) y actualizar la simulación a intervalo constante (~16 ms por tick usando `Sleep` / reloj de alta precisión), proyectando a coordenadas enteras de celda al dibujar.
- **Razón**: Permite ángulos de rebote suaves según el punto de impacto relativo en la paleta (`offset` normalizado en `[-1.0, 1.0]`) y progresión gradual de velocidad sin saltos bruscos.

### 3. Controlador de IA con predicción amortiguada
- **Decisión**: La IA sigue la coordenada `y` de la pelota cuando se dirige hacia su lado, con velocidad máxima y pequeño margen de error dependiente de la dificultad (Fácil, Media, Difícil).
- **Razón**: Evita una IA invencible y ofrece partidas entretenidas en modo 1 Jugador.

### 4. Estructura modular
- `src/ping_pong/game.h`, `src/ping_pong/game.c`: Estado del juego, menú, física, colisiones, IA y pruebas unitarias.
- `src/ping_pong/tui.h`, `src/ping_pong/tui.c`: Inicialización de PDCurses, paleta de colores, menú TUI, dibujo de cancha y manejo de `KEY_RESIZE`.
- `src/ping_pong/main.c`: Bucle principal de tiempo real y despacho de entrada.

## Risks / Trade-offs

- **Entrada simultánea de dos jugadores en terminal**: Las terminales no reportan eventos *key-up* continuos como una API de ventana gráfica → Se mitiga aplicando un paso discreto inmediato por cada pulsación/repetición recibida y permitiendo teclas cómodas (`W/S` para Jugador 1 y `Flecha Arriba/Abajo` o `I/K` para Jugador 2).
- **Terminal redimensionada por debajo del mínimo (60x20)**: Podría cortar bordes → Se detectan dimensiones en cada ciclo y se pausa el juego mostrando un aviso centrado hasta restaurar el tamaño mínimo.
