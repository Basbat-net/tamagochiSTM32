#pragma once
#include <cstdint>
#include "Especies.h"

// =====================================================================
//  Pokédex, huevo y personaje elegido. Se guarda en la flash
//  (guardado.c, sector 7) y sobrevive al apagar la placa.
//
//  Cómo se consigue un huevo: cuando la mascota está FELIZ y bien comida
//  (ver AJUSTES en Pokedex.cpp). Solo se puede tener 1 huevo a la vez.
//  El huevo se abre con pasos. Hasta que se conecte el acelerómetro,
//  cada pulsación de CENTRO en la pantalla del huevo cuenta 1 paso.
// =====================================================================

struct DatosPokedex {
    uint32_t desbloqueadas;    // bit e = especie e conseguida (hasta 32 especies)
    uint16_t nacidas;          // total de huevos abiertos
    uint16_t pasosHuevo;       // pasos dados con este huevo
    uint8_t  actual;           // especie elegida ahora
    uint8_t  tieneHuevo;       // 1 = hay un huevo
    uint8_t  especieHuevo;     // qué saldrá (se decide al conseguirlo)
    char     nombres[NUM_ESPECIES][9];   // [NUEVO] nombre puesto por el jugador (8 letras + '\0')
};
static constexpr int MAX_LETRAS_NOMBRE = 8;

class Mascota;

namespace Pokedex {
    void iniciar();                        // carga la partida (o empieza con la especie 0)
    const DatosPokedex& datos();

    bool estaDesbloqueada(uint8_t especie);
    bool elegir(uint8_t especie);          // cambia de personaje (si está desbloqueado)

    // Llamar de vez en cuando: si la mascota cumple las condiciones, da un huevo.
    // Devuelve true en el momento en que lo consigue.
    // [NUEVO] 'vivas' = especies que ya tienes vivas (bit e): esas NO pueden
    // salir del huevo hasta que mueran. Solo un huevo a la vez.
    bool comprobarHuevo(const Mascota& m, uint32_t vivas);
    // [NUEVO] Huevo de regalo cuando todas tus mascotas han muerto (si no, no
    // podrías conseguir más: hace falta una mascota feliz).
    bool huevoDeRescate(uint32_t vivas);

    // Suma pasos al huevo. Devuelve la especie que nace, o SIN_ESPECIE.
    uint8_t sumarPasos(uint16_t pasos);
    uint16_t pasosNecesarios();

    // [NUEVO] Nombres de las mascotas
    const char* nombreDe(uint8_t especie);              // el suyo, o el de la especie si no tiene
    bool tieneNombre(uint8_t especie);
    void ponerNombre(uint8_t especie, const char* nombre);   // guarda en la flash

    void guardar();
}
