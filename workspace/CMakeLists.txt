CMAKE_MINIMUM_REQUIRED(VERSION 3.10)
PROJECT (TENIS)

INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/include)

SET(COMMON_SRCS
    src/Esfera.cpp
    src/Plano.cpp
    src/Raqueta.cpp
    src/Vector2D.cpp
)

# Servidor (P4/P5): física del juego, logger, sockets e hilos
ADD_EXECUTABLE(servidor src/servidor.cpp src/MundoServidor.cpp src/Socket.cpp ${COMMON_SRCS})
TARGET_LINK_LIBRARIES(servidor glut GL GLU pthread)

# Cliente (P4/P5): dibuja, manda teclas por socket y habla con el bot
ADD_EXECUTABLE(cliente src/cliente.cpp src/MundoCliente.cpp src/Socket.cpp ${COMMON_SRCS})
TARGET_LINK_LIBRARIES(cliente glut GL GLU)

# Logger (Práctica 2)
ADD_EXECUTABLE(logger src/logger.cpp)

# Bot (Práctica 3)
ADD_EXECUTABLE(bot src/bot.cpp ${COMMON_SRCS})
TARGET_LINK_LIBRARIES(bot glut GL GLU)
