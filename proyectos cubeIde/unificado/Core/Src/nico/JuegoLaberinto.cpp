#include "JuegoLaberinto.h"
#include <cstdlib>
#include <cmath>
#include <cstring>

namespace {
    struct PasoDir {
        uint8_t bit;
        uint8_t opuesto;
        int8_t dx;
        int8_t dy;
    };

    constexpr PasoDir DIRS[4] = {
        { DIR_LAB_NORTE, DIR_LAB_SUR,    0, -1 },
        { DIR_LAB_ESTE,  DIR_LAB_OESTE,  1,  0 },
        { DIR_LAB_SUR,   DIR_LAB_NORTE,  0,  1 },
        { DIR_LAB_OESTE, DIR_LAB_ESTE,  -1,  0 }
    };

    uint8_t opuesta(uint8_t dir) {
        for (int d = 0; d < 4; ++d) {
            if (DIRS[d].bit == dir) return DIRS[d].opuesto;
        }
        return DIR_LAB_NINGUNA;
    }
}

JuegoLaberinto::JuegoLaberinto()
    : ancho(7), alto(7), dificultad(0),
      inicioX(0), inicioY(0), salidaX(6), salidaY(6),
      jugadorX(0), jugadorY(0), distMinima(20), pasosDados(0),
      dirApuntada(DIR_LAB_ESTE), dirUltima(DIR_LAB_NINGUNA),
      ganado(false), perdido(false) {
    std::memset(pasoAbierto, 0, sizeof(pasoAbierto));
    std::memset(visitado, 0, sizeof(visitado));
}

bool JuegoLaberinto::generarConRango(int w, int h, int minObj, int maxObj) {
    std::memset(pasoAbierto, 0, sizeof(pasoAbierto));

    // Buffers reutilizados (DFS y luego BFS) para gastar muy poca pila FreeRTOS (~250 B)
    int8_t dist[MAX_ALTO][MAX_ANCHO];
    std::memset(dist, 0, sizeof(dist));
    uint8_t bufX[MAX_ANCHO * MAX_ALTO];
    uint8_t bufY[MAX_ANCHO * MAX_ALTO];
    int tope = 0;

    // 1. Excava un laberinto perfecto (arbol generador) con DFS iterativo desde una esquina aleatoria
    const int esq = std::rand() % 4;
    const int origX = (esq & 1) ? (w - 1) : 0;
    const int origY = (esq & 2) ? (h - 1) : 0;

    dist[origY][origX] = 1;
    bufX[tope] = static_cast<uint8_t>(origX);
    bufY[tope] = static_cast<uint8_t>(origY);
    tope++;

    while (tope > 0) {
        const int cx = bufX[tope - 1];
        const int cy = bufY[tope - 1];

        uint8_t candidatos[4];
        int numCand = 0;
        for (int d = 0; d < 4; ++d) {
            const int nx = cx + DIRS[d].dx;
            const int ny = cy + DIRS[d].dy;
            if (nx >= 0 && nx < w && ny >= 0 && ny < h && dist[ny][nx] == 0) {
                candidatos[numCand++] = static_cast<uint8_t>(d);
            }
        }

        if (numCand == 0) {
            tope--;
            continue;
        }

        const int elegido = candidatos[std::rand() % numCand];
        const int nx = cx + DIRS[elegido].dx;
        const int ny = cy + DIRS[elegido].dy;

        pasoAbierto[cy][cx] |= DIRS[elegido].bit;
        pasoAbierto[ny][nx] |= DIRS[elegido].opuesto;
        dist[ny][nx] = 1;
        bufX[tope] = static_cast<uint8_t>(nx);
        bufY[tope] = static_cast<uint8_t>(ny);
        tope++;
    }

    // 2. BFS desde una esquina de inicio aleatoria para elegir una salida con distancia exacta en [minObj, maxObj]
    const int esqInicio = std::rand() % 4;
    const int sx = (esqInicio & 1) ? (w - 1) : 0;
    const int sy = (esqInicio & 2) ? (h - 1) : 0;

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            dist[y][x] = -1;

    int iniCola = 0, finCola = 0;
    dist[sy][sx] = 0;
    bufX[finCola] = static_cast<uint8_t>(sx);
    bufY[finCola] = static_cast<uint8_t>(sy);
    finCola++;

    int numMetas = 0;
    int elegX = sx, elegY = sy;

    while (iniCola < finCola) {
        const int cx = bufX[iniCola];
        const int cy = bufY[iniCola];
        iniCola++;
        const int dActual = dist[cy][cx];

        if (dActual >= minObj && dActual <= maxObj) {
            numMetas++;
            if (std::rand() % numMetas == 0) {
                elegX = cx;
                elegY = cy;
            }
        }

        for (int d = 0; d < 4; ++d) {
            if ((pasoAbierto[cy][cx] & DIRS[d].bit) == 0) continue;
            const int nx = cx + DIRS[d].dx;
            const int ny = cy + DIRS[d].dy;
            if (dist[ny][nx] < 0) {
                dist[ny][nx] = static_cast<int8_t>(dActual + 1);
                bufX[finCola] = static_cast<uint8_t>(nx);
                bufY[finCola] = static_cast<uint8_t>(ny);
                finCola++;
            }
        }
    }

    if (numMetas == 0) {
        return false;
    }

    ancho = w;
    alto = h;
    inicioX = sx;
    inicioY = sy;
    salidaX = elegX;
    salidaY = elegY;
    distMinima = dist[salidaY][salidaX];
    return true;
}

void JuegoLaberinto::generarRespaldo() {
    // Serpiente determinista de 8x8 con salida garantizada a exactamente 30 pasos
    ancho = 8;
    alto = 8;
    std::memset(pasoAbierto, 0, sizeof(pasoAbierto));
    for (int y = 0; y < alto; ++y) {
        for (int x = 0; x + 1 < ancho; ++x) {
            pasoAbierto[y][x] |= DIR_LAB_ESTE;
            pasoAbierto[y][x + 1] |= DIR_LAB_OESTE;
        }
        if (y + 1 < alto) {
            const int bx = (y % 2 == 0) ? (ancho - 1) : 0;
            pasoAbierto[y][bx] |= DIR_LAB_SUR;
            pasoAbierto[y + 1][bx] |= DIR_LAB_NORTE;
        }
    }
    inicioX = 0;
    inicioY = 0;
    salidaX = 1;
    salidaY = 3;
    distMinima = 30;
}

void JuegoLaberinto::reiniciar() {
    // Dificultad aleatoria en cada partida (celdas amplias para ver bien la mascota):
    //   0 = FACIL   (7x7, camino minimo 20..30 pasos)
    //   1 = MEDIA   (8x8, camino minimo 31..44 pasos)
    //   2 = DIFICIL (9x9, camino minimo 45..62 pasos)
    // Garantiza matematicamente: MIN_PASOS_SALIDA (20) <= distMinima <= MAX_PASOS_SALIDA (70)
    dificultad = static_cast<uint8_t>(std::rand() % 3);

    int w = 7, h = 7, minObj = 20, maxObj = 30;
    if (dificultad == 1) {
        w = 8; h = 8; minObj = 31; maxObj = 44;
    }
    else if (dificultad == 2) {
        w = 9; h = 9; minObj = 45; maxObj = 62;
    }

    bool ok = false;
    for (int intento = 0; intento < 30 && !ok; ++intento) {
        ok = generarConRango(w, h, minObj, maxObj);
    }
    for (int intento = 0; intento < 15 && !ok; ++intento) {
        ok = generarConRango(9, 9, MIN_PASOS_SALIDA, MAX_PASOS_SALIDA - 4);
    }
    if (!ok) {
        generarRespaldo();
    }

    jugadorX = inicioX;
    jugadorY = inicioY;
    pasosDados = 0;
    ganado = false;
    perdido = false;
    dirUltima = DIR_LAB_NINGUNA;

    std::memset(visitado, 0, sizeof(visitado));
    visitado[jugadorY][jugadorX] = 1;

    dirApuntada = DIR_LAB_ESTE;
    for (int d = 0; d < 4; ++d) {
        if (pasoAbierto[jugadorY][jugadorX] & DIRS[d].bit) {
            dirApuntada = DIRS[d].bit;
            break;
        }
    }
}

uint8_t JuegoLaberinto::elegirDireccionAuto() const {
    const uint8_t abiertos = pasoAbierto[jugadorY][jugadorX];
    const uint8_t atras = opuesta(dirUltima);

    // Cuenta cuantas salidas hay sin volver atras
    uint8_t unicaAdelante = DIR_LAB_NINGUNA;
    int numAdelante = 0;
    for (int d = 0; d < 4; ++d) {
        if ((abiertos & DIRS[d].bit) && DIRS[d].bit != atras) {
            unicaAdelante = DIRS[d].bit;
            numAdelante++;
        }
    }

    // Pasillo recto o curva de 90 grados: sigue el unico camino hacia delante
    if (numAdelante == 1) {
        return unicaAdelante;
    }
    // Callejón sin salida: da media vuelta automaticamente al seguir caminando
    if (numAdelante == 0 && atras != DIR_LAB_NINGUNA && (abiertos & atras)) {
        return atras;
    }
    // Cruce con varias opciones: si el frente sigue abierto, mantiene direccion; si es una T frontal, espera inclinacion
    if (dirApuntada != DIR_LAB_NINGUNA && (abiertos & dirApuntada)) {
        return dirApuntada;
    }
    return DIR_LAB_NINGUNA;
}

bool JuegoLaberinto::intentarPaso(uint8_t dir) {
    if (dir == DIR_LAB_NINGUNA || esFinJuego()) return false;
    if ((pasoAbierto[jugadorY][jugadorX] & dir) == 0) return false;

    for (int d = 0; d < 4; ++d) {
        if (DIRS[d].bit == dir) {
            jugadorX += DIRS[d].dx;
            jugadorY += DIRS[d].dy;
            break;
        }
    }

    pasosDados++;
    visitado[jugadorY][jugadorX] = 1;
    dirUltima = dir;
    dirApuntada = dir;

    // Pre-orienta la flecha si hemos entrado en una curva de 90 grados o callejon
    const uint8_t siguienteAuto = elegirDireccionAuto();
    if (siguienteAuto != DIR_LAB_NINGUNA) {
        dirApuntada = siguienteAuto;
    }

    if (jugadorX == salidaX && jugadorY == salidaY) {
        ganado = true;
    }
    else if (pasosDados >= MAX_PASOS_SALIDA) {
        perdido = true;
    }
    return true;
}

bool JuegoLaberinto::actualizar(bool hayImu, uint16_t pasosNuevos, float dx, float dy) {
    if (!hayImu || esFinJuego()) return false;

    // 1. Determina si el jugador esta inclinando la placa para elegir direccion en un cruce
    const float ix = dx * SIGNO_X;
    const float iy = dy * SIGNO_Y;
    const float ax = std::fabs(ix);
    const float ay = std::fabs(iy);

    uint8_t dirPri = DIR_LAB_NINGUNA;
    uint8_t dirSec = DIR_LAB_NINGUNA;
    if (ax >= UMBRAL_INCLINACION || ay >= UMBRAL_INCLINACION) {
        if (ax >= ay) {
            dirPri = (ix > 0.0f) ? DIR_LAB_ESTE : DIR_LAB_OESTE;
            if (ay >= UMBRAL_GIRO_ESQUINA) {
                dirSec = (iy > 0.0f) ? DIR_LAB_NORTE : DIR_LAB_SUR;
            }
        }
        else {
            dirPri = (iy > 0.0f) ? DIR_LAB_NORTE : DIR_LAB_SUR;
            if (ax >= UMBRAL_GIRO_ESQUINA) {
                dirSec = (ix > 0.0f) ? DIR_LAB_ESTE : DIR_LAB_OESTE;
            }
        }
    }

    // Actualiza la flecha visual en tiempo real (sin mover la mascota hasta que se camine!)
    const uint8_t abiertos = pasoAbierto[jugadorY][jugadorX];
    if (dirPri != DIR_LAB_NINGUNA) {
        if (abiertos & dirPri) dirApuntada = dirPri;
        else if (dirSec != DIR_LAB_NINGUNA && (abiertos & dirSec)) dirApuntada = dirSec;
        else dirApuntada = dirPri;
    }

    // 2. SOLO avanza cuando el acelerometro detecta pasos reales al caminar
    if (pasosNuevos == 0) {
        return false;
    }

    bool avanzoAlguno = false;
    for (uint16_t i = 0; i < pasosNuevos && !esFinJuego(); ++i) {
        bool movido = false;
        if (dirPri != DIR_LAB_NINGUNA) {
            movido = intentarPaso(dirPri);
            if (!movido && dirSec != DIR_LAB_NINGUNA) {
                movido = intentarPaso(dirSec);
            }
            // Si estaba inclinado contra una pared en un pasillo recto, deja seguir por el pasillo
            if (!movido) {
                movido = intentarPaso(elegirDireccionAuto());
            }
        }
        else {
            movido = intentarPaso(elegirDireccionAuto());
        }
        if (movido) {
            avanzoAlguno = true;
        }
    }
    return avanzoAlguno;
}

const char* JuegoLaberinto::nombreDificultad() const {
    switch (dificultad) {
    case 0:  return "FACIL";
    case 1:  return "MEDIA";
    default: return "DIFICIL";
    }
}

uint8_t JuegoLaberinto::obtenerPasillos(int x, int y) const {
    if (x < 0 || x >= ancho || y < 0 || y >= alto) return 0;
    return pasoAbierto[y][x];
}

bool JuegoLaberinto::estaVisitado(int x, int y) const {
    if (x < 0 || x >= ancho || y < 0 || y >= alto) return false;
    return visitado[y][x] != 0;
}
