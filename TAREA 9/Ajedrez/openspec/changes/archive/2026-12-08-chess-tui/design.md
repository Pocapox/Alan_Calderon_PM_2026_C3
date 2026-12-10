# Design

## Context

Este diseño implementa el juego de Ajedrez en lenguaje C descrito en `proposal.md` y en las especificaciones `chess/rules-engine` y `chess/tui-board`. Comparte la misma base TUI (**PDCursesMod** estática) y compilación MSVC (`cl.exe`) que el proyecto Ping Pong, manteniendo separación estricta entre el motor de reglas y la vista TUI.

## Goals / Non-Goals

**Goals:**
- Implementar el reglamento completo del ajedrez FIDE (movimientos de todas las piezas, enroque corto/largo, captura *en passant*, promoción a Q/R/B/N, jaque, jaque mate, tablas por ahogado y material insuficiente) en C estándar (`C11`) sin asignaciones dinámicas innecesarias.
- Permitir deshacer jugadas mediante pila de estados completos (`UndoEntry`) y mostrar historial legible en notación algebraica simplificada (ej. `e2-e4`, `O-O`, `e7-e8=Q`).
- Incluir modo 2 Jugadores local y modo 1 Jugador vs IA (búsqueda Negamax con poda alfa-beta de profundidad acotada y tablas pieza-casilla).
- Renderizar un tablero TUI nítido con casillas de 5x3 celdas (o 4x2 compacto adaptativo), colores alternados, coordenadas, resaltado de selección/movimientos legales/jaque y panel lateral.

**Non-Goals:**
- Motor UCI externo o libros de aperturas masivos en disco.
- Juego en red.

## Decisions

### 1. Representación del tablero y estado de partida
- **Decisión**: Estructura `ChessGame` con matriz `Piece board[8][8]` (tipo y color), turno activo, máscara de derechos de enroque (`KQkq`), casilla objetivo de *en passant*, contador de regla de 50 movimientos, número de jugada e historial con pila para deshacer.
- **Razón**: Con 64 casillas, copiar o deshacer el estado completo toma menos de 256 bytes, haciendo la verificación de legalidad ("¿queda mi rey en jaque tras el movimiento?") y el algoritmo de IA totalmente deterministas y libres de errores de reversión parcial.

### 2. Generación de movimientos legales en dos fases
- **Decisión**: Generar primero movimientos pseudo-legales (incluyendo enroque tras verificar casillas atacadas y *en passant*) y filtrar cada candidato simulándolo sobre una copia ligera del estado y verificando `is_king_in_check()`.
- **Razón**: Garantiza 100% de exactitud frente a clavadas, jaques dobles y casos borde como *en passant* que descubre un jaque horizontal al rey.

### 3. Motor de IA (Modo 1 Jugador)
- **Decisión**: Algoritmo Negamax con poda alfa-beta (profundidad 3 en modo Normal / 2 en Rápido) y evaluación de material + tablas posicionales pieza-casilla + bonificación por jaque/movilidad.
- **Razón**: Responde en decenas de milisegundos en C nativo compilado con `-O2`, manteniendo la TUI ágil y jugando tácticas básicas válidas sin bloquear la consola.

### 4. Librería gráfica TUI y diseño visual del tablero
- **Decisión**: Usar **PDCursesMod** (`wincon`, `WIDE=Y`, `UTF8=Y`) con casillas anchas de 5 columnas x 3 filas (o 5x2 si la terminal es compacta), permitiendo centrar claramente la pieza (`K Q R B N P` o símbolos claros con color de bando) y distinguir casillas claras, oscuras, cursor, casilla seleccionada, destino legal, captura y rey en jaque mediante pares de color dedicados.
- **Alternativas consideradas**: Celdas de 1x1 carácter (ilegible y difícil de distinguir colores de casilla y pieza) o renderizado ASCII plano sin curses (carece de ventanas, bordes y refresco parcial).

### 5. Estructura modular
- `src/chess/chess.h`, `src/chess/chess.c`: Reglas FIDE, generación de movimientos legales, historial, detección de mate/ahogado/tablas.
- `src/chess/ai.h`, `src/chess/ai.c`: Evaluación heurística y búsqueda alfa-beta.
- `src/chess/tui.h`, `src/chess/tui.c`: Ventana de tablero, panel lateral, menú inicial, selector modal de promoción y entrada de teclado/ratón.
- `src/chess/main.c`: Bucle de eventos y coordinación entre motor, IA y TUI.

## Risks / Trade-offs

- **Visualización de glifos Unicode en fuentes de consola antiguas**: Algunas fuentes de `conhost.exe` no renderizan correctamente `♔♕♖♗♘♙` y muestran cuadros vacíos → Se usan letras claras de alto contraste (`K Q R B N P` / símbolos ASCII estilizados `[K]` o opción conmutable con tecla `U` para alternar glifos Unicode vs ASCII clásico, iniciando en ASCII de alto contraste por máxima compatibilidad y ofreciendo Unicode).
- **Tiempo de pensamiento de la IA**: Si la profundidad fuera alta en medio juego podría congelar unos segundos → Se limita a profundidad 3 con ordenamiento simple de capturas (MVV-LVA), completando en < 0.2s.
