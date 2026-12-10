# chess/rules-engine Specification

## Purpose

Define el motor de reglas de ajedrez en lenguaje C, abarcando representación del tablero, movimientos legales, reglas especiales, detección de jaque/mate/ahogado, historial y oponente IA.

## Requirements

### Requirement: Tablero estándar y turno alternado
El sistema SHALL inicializar un tablero de ajedrez de 8x8 en la posición estándar FIDE y alternar los turnos comenzando por las piezas blancas.

#### Scenario: Inicio de partida estándar
- **WHEN** comienza una nueva partida de ajedrez
- **THEN** el tablero ubica las 32 piezas en sus casillas iniciales estándar, asigna el turno inicial a las blancas y habilita los cuatro derechos de enroque

### Requirement: Validación estricta de movimientos legales
El sistema SHALL generar y validar únicamente los movimientos permitidos por las reglas de cada pieza (peón, torre, caballo, alfil, dama y rey) que no dejen al propio rey en jaque.

#### Scenario: Rechazo de jugada que deja al rey en jaque
- **WHEN** un jugador intenta mover una pieza clavada o desplazar su rey hacia una casilla atacada por una pieza enemiga
- **THEN** el motor rechaza el movimiento como ilegal y conserva el estado previo del tablero y el turno

#### Scenario: Generación de movimientos legales de una casilla
- **WHEN** el jugador selecciona una pieza propia
- **THEN** el motor calcula exclusivamente las casillas destino legales considerando bloqueos, capturas y protección del rey

### Requirement: Reglas especiales de ajedrez
El sistema SHALL soportar enroque corto y largo, captura al paso (en passant) y promoción de peón al alcanzar la última fila.

#### Scenario: Ejecución de enroque válido
- **WHEN** ni el rey ni la torre correspondiente se han movido, las casillas intermedias están vacías y el rey no está en jaque ni atraviesa casillas atacadas
- **THEN** el motor permite mover el rey dos casillas hacia la torre y reposiciona la torre al lado opuesto del rey

#### Scenario: Captura al paso válida
- **WHEN** un peón enemigo avanza dos casillas desde su fila inicial quedando adyacente a un peón propio y en el turno inmediatamente siguiente el jugador captura diagonalmente detrás del peón enemigo
- **THEN** el motor mueve el peón propio a la casilla de paso y retira el peón enemigo capturado

#### Scenario: Promoción de peón
- **WHEN** un peón alcanza la octava fila (blancas) o primera fila (negras)
- **THEN** el motor exige y aplica la conversión del peón en dama, torre, alfil o caballo según la elección del jugador

### Requirement: Detección de jaque, jaque mate y tablas
El sistema SHALL detectar automáticamente el estado de jaque al rey en turno y determinar el fin de partida por jaque mate o tablas por ahogado o material insuficiente.

#### Scenario: Detección de jaque mate
- **WHEN** el rey del jugador en turno está atacado y no existe ningún movimiento legal para ningún bando propio que resuelva el ataque
- **THEN** el motor marca la partida como finalizada por jaque mate y declara ganador al bando atacante

#### Scenario: Detección de ahogado
- **WHEN** el rey del jugador en turno no está en jaque pero no existe ningún movimiento legal disponible
- **THEN** el motor marca la partida como finalizada en tablas por ahogado

### Requirement: Historial, deshacer jugada y modo IA
El sistema SHALL registrar el historial de jugadas realizadas, permitir deshacer jugadas y ofrecer un modo de partida contra una IA básica además del modo 2 Jugadores.

#### Scenario: Respuesta de la IA en modo 1 Jugador
- **WHEN** el usuario juega en modo 1 Jugador vs IA y completa un movimiento legal con blancas
- **THEN** el motor ejecuta automáticamente la respuesta legal calculada por la IA para las piezas negras y actualiza el historial
