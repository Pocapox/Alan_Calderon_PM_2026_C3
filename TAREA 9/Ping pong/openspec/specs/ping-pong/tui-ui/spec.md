# ping-pong/tui-ui Specification

## Purpose

Define la interfaz gráfica de texto en terminal (TUI) para Ping Pong implementada con PDCurses, incluyendo renderizado en tiempo real, entrada no bloqueante y adaptación a la ventana.

## Requirements

### Requirement: Inicialización y limpieza segura de TUI
El sistema SHALL inicializar la sesión de terminal mediante la librería gráfica TUI PDCurses sin eco ni cursor visible y restaurar el estado normal de la terminal al salir.

#### Scenario: Inicio y salida limpia de la aplicación
- **WHEN** la aplicación inicia y posteriormente el usuario selecciona salir o presiona la tecla de salida
- **THEN** la TUI configura entrada sin bloqueo con colores activos y al terminar restaura la terminal dejando el cursor y modo de consola originales

### Requirement: Renderizado de cancha, entidades y marcador
El sistema SHALL dibujar en cada cuadro la cancha enmarcada, la línea central punteada, el marcador superior con los nombres/modos de jugadores y las paletas y pelota con diferenciación de color.

#### Scenario: Dibujo de estado en tiempo real
- **WHEN** la partida está activa en la TUI
- **THEN** el sistema renderiza sin parpadeo visible el marco de la cancha, la red central, las puntuaciones actualizadas, ambas paletas y la pelota en sus coordenadas actuales

### Requirement: Menú principal y pantalla de fin de partida
El sistema SHALL presentar un menú TUI navegable por teclado para seleccionar modo de juego, dificultad de IA o salir, así como un diálogo al finalizar la partida.

#### Scenario: Navegación en menú principal
- **WHEN** el usuario utiliza las teclas de dirección y Enter en la pantalla inicial
- **THEN** el sistema resalta la opción seleccionada y ejecuta la transición correspondiente al juego o cierra el programa

### Requirement: Validación de tamaño mínimo de terminal
El sistema SHALL detectar las dimensiones actuales de la terminal y mostrar una advertencia clara si la ventana es menor al tamaño mínimo requerido para jugar.

#### Scenario: Terminal demasiado pequeña
- **WHEN** la terminal tiene menos columnas o filas que el mínimo soportado (por ejemplo, menor a 60x20)
- **THEN** el sistema pausa el juego activo y muestra un mensaje centrando las dimensiones actuales y mínimas requeridas hasta que la ventana sea redimensionada
