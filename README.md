# Sistemas Informáticos Industriales — sii-57417

Karina Díaz Escalante · ETSIDI-UPM · Curso 2026-2027


## Práctica 1 — Entorno de desarrollo
- Movimiento de las raquetas (`Raqueta::Mueve`) y de la esfera (`Esfera::Mueve`).
- Controles: raqueta izquierda `w`/`s`, raqueta derecha `o`/`l`.
- Fichero `.gitignore` para no subir `workspace/build/`.

## Práctica 2 — Tuberías con nombre (FIFO)
- Orden de ejecución: `./logger` y después `./tenis`.

## Práctica 3 — Fichero proyectado en memoria
- Orden de ejecución (hasta la práctica 3): `./logger`, `./tenis` y después `./bot`.

## Práctica 4 — Cliente/servidor con FIFOs e hilos
- Orden de ejecución (práctica 4): `./logger`, `./servidor`, `./cliente` y después `./bot`.

## Práctica 5 — Comunicación por sockets
- Orden de ejecución: `./logger`, `./servidor`, `./cliente` (uno o dos) y `./bot`.
- Para jugar en dos ordenadores, cambiar `IP_SERVIDOR` en `MundoServidor.cpp` y `MundoCliente.cpp` por la IP del servidor (`ifconfig`).
