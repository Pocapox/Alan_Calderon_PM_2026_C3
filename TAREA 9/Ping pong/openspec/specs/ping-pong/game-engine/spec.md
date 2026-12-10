# ping-pong/game-engine Specification

## Purpose

Define la lógica central del juego Ping Pong en lenguaje C, incluyendo física de pelota, movimiento de paletas, colisiones, puntuación, modos de juego e inteligencia artificial del oponente.

## Requirements

### Requirement: Modos de juego configurables
El sistema SHALL permitir seleccionar entre modo 1 Jugador contra oponente controlado por IA y modo 2 Jugadores local antes de iniciar una partida.

#### Scenario: Selección de modo 1 Jugador vs IA
- **WHEN** el usuario selecciona el modo "1 Jugador vs IA" en el menú principal y elige dificultad
- **THEN** el sistema inicia la partida asignando la paleta izquierda al jugador humano y la paleta derecha al controlador de IA

#### Scenario: Selección de modo 2 Jugadores
- **WHEN** el usuario selecciona el modo "2 Jugadores" en el menú principal
- **THEN** el sistema inicia la partida asignando control independiente de teclado a la paleta izquierda y a la paleta derecha

### Requirement: Movimiento y límites de paletas
El sistema SHALL actualizar la posición vertical de cada paleta dentro de los límites internos de la cancha, impidiendo que sobrepasen los bordes superior o inferior.

#### Scenario: Desplazamiento dentro de la cancha
- **WHEN** un jugador presiona la tecla de subir o bajar para su paleta
- **THEN** la paleta se desplaza una unidad en esa dirección sin salir del área jugable

#### Scenario: Bloqueo en borde superior o inferior
- **WHEN** una paleta alcanza el borde superior o inferior de la cancha e intenta seguir avanzando
- **THEN** el sistema mantiene la paleta sujeta al límite interno de la cancha

### Requirement: Física de pelota y colisiones
El sistema SHALL simular la trayectoria continua de la pelota, rebotando en los bordes superior e inferior y cambiando de dirección horizontal y ángulo vertical al impactar una paleta.

#### Scenario: Rebote en pared horizontal
- **WHEN** la pelota alcanza el límite superior o inferior del campo de juego
- **THEN** el sistema invierte la componente vertical de la velocidad de la pelota conservando su avance horizontal

#### Scenario: Rebote en paleta con variación de ángulo
- **WHEN** la pelota colisiona con una paleta
- **THEN** el sistema invierte la componente horizontal de la velocidad, ajusta la pendiente vertical según la zona de impacto en la paleta e incrementa levemente la rapidez hasta un máximo configurado

### Requirement: Puntuación y fin de partida
El sistema SHALL registrar puntos cuando la pelota supera la línea lateral de un jugador, reiniciar el saque tras cada punto y finalizar la partida cuando un jugador alcanza la puntuación objetivo.

#### Scenario: Anotación de punto y reinicio de saque
- **WHEN** la pelota sobrepasa completamente la columna detrás de la paleta de un jugador
- **THEN** el sistema suma 1 punto al jugador contrario y reposiciona la pelota en el centro con un breve retardo de saque

#### Scenario: Victoria al alcanzar puntuación objetivo
- **WHEN** uno de los jugadores alcanza la puntuación máxima de la partida (por defecto 7 puntos)
- **THEN** el sistema detiene la simulación activa y declara al ganador mostrando las opciones de reiniciar o volver al menú

### Requirement: Control de pausa y reinicio
El sistema SHALL permitir pausar, reanudar y reiniciar la partida en curso en cualquier momento de juego activo.

#### Scenario: Pausa y reanudación de partida
- **WHEN** el usuario presiona la tecla de pausa durante una partida en curso
- **THEN** el sistema congela la posición de pelota y paletas hasta que el usuario reanude o salga al menú
