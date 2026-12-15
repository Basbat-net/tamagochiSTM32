#include "animacion.hpp"

// (pend) paso 8: todo este fichero

uint16_t animacionSuavizar(uint32_t transcurridoMs, uint32_t duracionMs)
    {
    if (duracionMs == 0 || transcurridoMs >= duracionMs)
        {
        return ANIMACION_ESCALA;
        }
    // u = lo que llevamos del tiempo, de 0 a ANIMACION_ESCALA. Con 64 bits para que no se desborde con duraciones muy largas
    uint64_t u = static_cast<uint64_t>(transcurridoMs) * ANIMACION_ESCALA / duracionMs;
    // "smoothstep": 3u^2 - 2u^3 con u entre 0 y 1, y el resultado tambien de 0 a 1. Con u y el resultado de 0 a ESCALA
    // sale  u^2 * (3 * ESCALA - 2 * u) / ESCALA^2
    uint64_t suave = u * u * (3u * ANIMACION_ESCALA - 2u * u) / (static_cast<uint64_t>(ANIMACION_ESCALA) * ANIMACION_ESCALA);
    return static_cast<uint16_t>(suave);
    }

uint16_t animacionIdaYVuelta(uint32_t milisegundos, uint32_t duracionTramoMs, uint32_t pausaMs)
    {
    const uint32_t media = duracionTramoMs + pausaMs;      // una ida (con su pausa) o una vuelta (con su pausa)
    if (media == 0)
        {
        return 0;
        }
    uint32_t t = milisegundos % (2u * media);
    const bool volviendo = (t >= media);
    if (volviendo)
        {
        t -= media;
        }
    // Durante la pausa t ya es mayor que la duracion del tramo y animacionSuavizar devuelve el extremo
    const uint16_t progreso = animacionSuavizar(t, duracionTramoMs);
    return volviendo ? static_cast<uint16_t>(ANIMACION_ESCALA - progreso) : progreso;
    }

int32_t animacionInterpolar(int32_t desde, int32_t hasta, uint16_t progreso)
    {
    // Con 64 bits para que un recorrido grande por el progreso no se desborde
    return desde + static_cast<int32_t>(static_cast<int64_t>(hasta - desde) * progreso / ANIMACION_ESCALA);
    }
