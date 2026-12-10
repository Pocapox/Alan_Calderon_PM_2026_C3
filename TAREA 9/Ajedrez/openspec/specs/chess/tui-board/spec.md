# chess/tui-board Specification

## Purpose

Define la interfaz gráfica en terminal (TUI) para el juego de Ajedrez construida con PDCurses, permitiendo visualizar el tablero 8x8, navegar con cursor, resaltar jugadas válidas y consultar el panel de partida.

## Requirements

### Requirement: Renderizado bicolor del tablero 8x8 con coordenadas
El sistema SHALL renderizar mediante PDCurses un tablero de 8x8 con casillas claras y oscuras diferenciadas por color, etiquetas de columnas (a-h) y filas (1-8) y representación clara de cada pieza según bando.

#### Scenario: Visualización del tablero en terminal
- **WHEN** la partida de ajedrez está abierta en la TUI
- **THEN** el usuario observa las 64 casillas alternadas en color, las piezas blancas y negras claramente distinguibles y las coordenadas algebraicas alrededor del tablero

### Requirement: Cursor interactivo y resaltado de movimientos legales
El sistema SHALL permitir mover un cursor sobre las casillas con teclado (flechas o WASD), seleccionar una pieza con Enter/Espacio y resaltar visualmente tanto la casilla seleccionada como todas las casillas destino legales.

#### Scenario: Selección de pieza y visualización de destinos válidos
- **WHEN** el jugador posiciona el cursor sobre una pieza propia y presiona seleccionar
- **THEN** la TUI resalta la casilla origen y marca todas las casillas legales de movimiento y captura antes de confirmar el destino

#### Scenario: Resaltado de rey en jaque y última jugada
- **WHEN** un rey se encuentra en jaque o se ha realizado una jugada previa
- **THEN** la TUI destaca la casilla del rey amenazado con color de alerta y muestra visualmente la última jugada ejecutada

### Requirement: Panel lateral de estado, capturas e historial
El sistema SHALL mostrar junto al tablero un panel informativo con el turno actual, estado de jaque/resultado, piezas capturadas por bando, lista de últimos movimientos y guía rápida de teclas.

#### Scenario: Actualización del panel tras cada jugada
- **WHEN** se realiza una jugada válida o captura una pieza
- **THEN** el panel lateral actualiza inmediatamente el indicador de turno, la lista de piezas capturadas y el registro de movimientos

### Requirement: Diálogo TUI de promoción y menú de partida
El sistema SHALL mostrar un selector modal en TUI cuando un peón promueve para elegir la pieza destino, así como un menú inicial de modo de juego y opciones de reinicio/deshacer.

#### Scenario: Selección de pieza en promoción
- **WHEN** el jugador mueve un peón hasta la fila de promoción
- **THEN** la TUI presenta un diálogo interactivo para elegir entre Dama, Torre, Alfil o Caballo y aplica la selección al tablero

### Requirement: Verificación de dimensiones mínimas de terminal
El sistema SHALL validar el tamaño actual de la terminal e informar al usuario si no alcanza las dimensiones mínimas necesarias para dibujar el tablero y panel lateral sin solapamientos.

#### Scenario: Terminal insuficiente para tablero y panel
- **WHEN** el tamaño de la terminal es menor al mínimo requerido (por ejemplo, menor a 72x24)
- **THEN** la TUI muestra un aviso centrado con el tamaño actual y el mínimo necesario hasta que se amplíe la ventana
