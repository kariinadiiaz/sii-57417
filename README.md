# Sistemas Informáticos Industriales — sii-57417

Karina Díaz Escalante · ETSIDI-UPM · Curso 2026-2027

Juego del tenis en C++ (OpenGL/GLUT) que se va ampliando en cada práctica.

## Compilar y ejecutar

```bash
cd workspace
mkdir -p build && cd build
cmake ..
make
```

## Práctica 1 — Entorno de desarrollo
- Movimiento de las raquetas (`Raqueta::Mueve`) y de la esfera (`Esfera::Mueve`).
- Controles: raqueta izquierda `w`/`s`, raqueta derecha `o`/`l`.
- Fichero `.gitignore` para no subir `workspace/build/`.

## Práctica 2 — Tuberías con nombre (FIFO)
- Nuevo programa `logger`: crea la FIFO `/tmp/FIFO_logger`, la lee e imprime cada punto.
- El tenis abre la FIFO en `Init()`, escribe en `OnTimer()` al marcar un punto y la cierra en el destructor.
- La partida termina cuando un jugador llega a 3 puntos (tenis y logger acaban).
- Orden de ejecución: `./logger` y después `./tenis`.

## Práctica 3 — Fichero proyectado en memoria
- Nuevo programa `bot` que mueve la raqueta 1 automáticamente.
- Comparten la clase `DatosMemCompartida` (esfera, raqueta1 y acción) mediante el fichero `/tmp/datos_bot` proyectado con `mmap`.
- Orden de ejecución (hasta la práctica 3): `./logger`, `./tenis` y después `./bot`.

## Práctica 4 — Cliente/servidor con FIFOs e hilos
- El juego se separa en dos programas: `servidor` (calcula el juego) y `cliente` (dibuja y lee el teclado).
  `Mundo.cpp`/`tenis.cpp` se sustituyen por `MundoServidor.cpp`, `MundoCliente.cpp`, `servidor.cpp` y `cliente.cpp`.
- FIFO `/tmp/FIFO_coordenadas` (servidor → cliente): en cada `OnTimer` el servidor envía con `sprintf` la posición de la pelota, de las raquetas y los puntos; el cliente la lee con `sscanf`.
- FIFO `/tmp/FIFO_teclas` (cliente → servidor): el cliente envía cada tecla en `OnKeyboardDown`; en el servidor la recibe un hilo (`pthread_create` + `RecibeComandosJugador`) para no bloquear el juego.
- El `logger` sigue conectado al servidor y el `bot` al cliente.
- Orden de ejecución (práctica 4): `./logger`, `./servidor`, `./cliente` y después `./bot`.

## Práctica 5 — Comunicación por sockets
- Se quitan las dos FIFOs entre cliente y servidor; ahora todo va por un socket TCP usando la clase `Socket` (`Socket.cpp`/`Socket.h` de `external`).
- **Servidor**: socket de conexión enlazado a `127.0.0.1:12000` (`InitServer`). Un hilo (`GestionaConexiones`) hace `Accept()` en bucle; por cada cliente recibe su nombre, lo imprime, guarda el socket y el nombre en dos `vector` y crea un hilo `RecibeComandosJugador(indice)` para sus teclas. En cada `OnTimer` manda las coordenadas a todos los clientes.
- **Cliente**: pide el nombre por teclado, se conecta al servidor, le manda el nombre, recibe las coordenadas en `OnTimer` y envía las teclas en `OnKeyboardDown`.
- **Varios clientes**: el primero que se conecta lleva la raqueta 1 y el segundo la raqueta 2 (cada uno puede usar `w`/`s` u `o`/`l`). Máximo 2.
- `logger` y `bot` siguen igual (el bot va con el cliente de la raqueta 1).
- Orden de ejecución: `./logger`, `./servidor`, `./cliente` (uno o dos) y `./bot`.
- Para jugar en dos ordenadores, cambiar `IP_SERVIDOR` en `MundoServidor.cpp` y `MundoCliente.cpp` por la IP del servidor (`ifconfig`).
