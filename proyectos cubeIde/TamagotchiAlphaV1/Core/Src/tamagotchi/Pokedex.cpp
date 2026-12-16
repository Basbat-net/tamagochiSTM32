#include "Pokedex.h"
#include "Pet.h"

extern "C" {
#include "guardado.h"
}

// ---- AJUSTES ---------------------------------------------------------
static constexpr int FELICIDAD_HUEVO = 75;   // como mínimo (estado FELIZ)
static constexpr int COMIDA_HUEVO    = 80;   // como mínimo
// Sube este número si cambias DatosPokedex (la partida vieja no se leerá)
static constexpr uint16_t VERSION_POKEDEX = 4;   // 4: nombres   // 2: especies nuevas (perro, gato, pinguino...)
// [16/12] true = cada vez que se enciende o se reinicia la placa empieza una partida nueva:
// solo el perro desbloqueado y se le pone nombre. La partida no se lee ni se escribe en la flash.
// false = se guarda la Pokedex, el personaje, el huevo y los nombres en el sector 7 (ya reservado en .ld).
static constexpr bool PARTIDA_NUEVA_AL_ARRANCAR = true;
// ---------------------------------------------------------------------

static DatosPokedex d;

void Pokedex::iniciar() {
    if (PARTIDA_NUEVA_AL_ARRANCAR || !Guardado_Cargar(&d, sizeof(d), VERSION_POKEDEX) || d.actual >= NUM_ESPECIES) {
        d = DatosPokedex{};
        d.desbloqueadas = 1u << 0;   // empiezas con la primera especie
        d.actual = 0;
        d.especieHuevo = SIN_ESPECIE;
    }
}

const DatosPokedex& Pokedex::datos() { return d; }

bool Pokedex::estaDesbloqueada(uint8_t e) {
    return e < NUM_ESPECIES && (d.desbloqueadas & (1ul << e));
}

bool Pokedex::elegir(uint8_t e) {
    if (!estaDesbloqueada(e)) return false;
    if (d.actual != e) {
        d.actual = e;
        guardar();
    }
    return true;
}

bool Pokedex::comprobarHuevo(const Mascota& m, uint32_t vivas) {
    if (d.tieneHuevo) return false;
    if (m.obtenerEstado() != EstadoMascota::FELIZ) return false;
    if (m.obtenerFelicidad() < FELICIDAD_HUEVO || m.obtenerComida() < COMIDA_HUEVO) return false;
    return huevoDeRescate(vivas);
}

bool Pokedex::huevoDeRescate(uint32_t vivas) {
    if (d.tieneHuevo) return false;
    uint8_t e = Especies::sortear(vivas);   // [NUEVO] las que tienes vivas no salen
    if (e == SIN_ESPECIE) return false;     // ya tienes todas vivas

    d.tieneHuevo = 1;
    d.especieHuevo = e;
    d.pasosHuevo = 0;
    guardar();
    return true;
}

uint16_t Pokedex::pasosNecesarios() {
    return d.tieneHuevo ? Especies::obtener(d.especieHuevo).pasosHuevo : 0;
}

uint8_t Pokedex::sumarPasos(uint16_t pasos) {
    if (!d.tieneHuevo || pasos == 0) return SIN_ESPECIE;
    uint16_t antes = d.pasosHuevo;
    d.pasosHuevo += pasos;
    if (d.pasosHuevo < pasosNecesarios()) {
        if (antes / 10 != d.pasosHuevo / 10) guardar();   // guarda cada 10 pasos (cuida la flash)
        return SIN_ESPECIE;
    }

    uint8_t nace = d.especieHuevo;
    d.desbloqueadas |= (1ul << nace);
    d.tieneHuevo = 0;
    d.especieHuevo = SIN_ESPECIE;
    d.pasosHuevo = 0;
    d.nacidas++;
    guardar();
    return nace;
}

const char* Pokedex::nombreDe(uint8_t e) {
    if (e >= NUM_ESPECIES) return "";
    return d.nombres[e][0] ? d.nombres[e] : Especies::obtener(e).nombre;
}

bool Pokedex::tieneNombre(uint8_t e) {
    return e < NUM_ESPECIES && d.nombres[e][0] != 0;
}

void Pokedex::ponerNombre(uint8_t e, const char* nombre) {
    if (e >= NUM_ESPECIES) return;
    int i = 0;
    for (; i < MAX_LETRAS_NOMBRE && nombre[i]; ++i) d.nombres[e][i] = nombre[i];
    for (; i <= MAX_LETRAS_NOMBRE; ++i) d.nombres[e][i] = 0;
    guardar();
}

void Pokedex::guardar() {
    if (PARTIDA_NUEVA_AL_ARRANCAR) return;   // no hace falta gastar la flash
    Guardado_Escribir(&d, sizeof(d), VERSION_POKEDEX);
}
