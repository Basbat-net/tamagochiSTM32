#include "JuegoEnfermeria.h"
#include <cstdlib>

JuegoEnfermeria::JuegoEnfermeria() {
    reiniciar();
}

void JuegoEnfermeria::generarFormula() {
    // 3 ingredientes DISTINTOS elegidos al azar entre los 4
    uint8_t disponibles[NUM_INGREDIENTES] = { 0, 1, 2, 3 };
    uint8_t quedan = NUM_INGREDIENTES;
    for (uint8_t i = 0; i < NUM_FRASCOS; ++i) {
        uint8_t k = static_cast<uint8_t>(std::rand() % quedan);
        formula[i] = disponibles[k];
        disponibles[k] = disponibles[quedan - 1];   // quitar el elegido
        quedan--;
    }
}

void JuegoEnfermeria::reiniciar() {
    generarFormula();
    for (uint8_t i = 0; i < NUM_FRASCOS; ++i) propuesta[i] = i;   // empieza con P, J, H
    cursor = 0;
    numIntentos = 0;
    fase = FaseEnfermeria::PREPARANDO;
}

void JuegoEnfermeria::calcularPistas(const uint8_t formulaRef[NUM_FRASCOS],
                                     const uint8_t prop[NUM_FRASCOS],
                                     Pista pistas[NUM_FRASCOS]) {
    // Cuántas veces aparece cada ingrediente en la fórmula sin "gastar"
    uint8_t restantes[NUM_INGREDIENTES] = { 0, 0, 0, 0 };

    // 1ª pasada: los que están en su sitio
    for (uint8_t i = 0; i < NUM_FRASCOS; ++i) {
        if (prop[i] == formulaRef[i]) {
            pistas[i] = Pista::CORRECTO;
        }
        else {
            pistas[i] = Pista::NO_VA;
            restantes[formulaRef[i]]++;
        }
    }
    // 2ª pasada: los que están en la fórmula pero en otro frasco
    // (si se repite un ingrediente, solo cuenta tantas veces como esté en la fórmula)
    for (uint8_t i = 0; i < NUM_FRASCOS; ++i) {
        if (pistas[i] == Pista::CORRECTO) continue;
        if (restantes[prop[i]] > 0) {
            pistas[i] = Pista::OTRO_SITIO;
            restantes[prop[i]]--;
        }
    }
}

void JuegoEnfermeria::mezclar() {
    IntentoFormula& intento = historial[numIntentos];
    for (uint8_t i = 0; i < NUM_FRASCOS; ++i) intento.ingredientes[i] = propuesta[i];
    calcularPistas(formula, propuesta, intento.pistas);
    numIntentos++;

    bool todoCorrecto = true;
    for (uint8_t i = 0; i < NUM_FRASCOS; ++i) {
        if (intento.pistas[i] != Pista::CORRECTO) todoCorrecto = false;
    }

    if (todoCorrecto) {
        fase = FaseEnfermeria::CURADO;
    }
    else if (numIntentos >= MAX_INTENTOS) {
        fase = FaseEnfermeria::FALLIDO;
    }
}

bool JuegoEnfermeria::actualizar(bool pulsoIzq, bool pulsoCentro, bool pulsoDer) {
    if (fase != FaseEnfermeria::PREPARANDO) return false;

    // Mover el cursor (da la vuelta: de MEZCLAR a la derecha vuelve al frasco 1)
    if (pulsoIzq && !pulsoDer) {
        cursor = (cursor == 0) ? POSICION_MEZCLAR : static_cast<uint8_t>(cursor - 1);
    }
    else if (pulsoDer && !pulsoIzq) {
        cursor = (cursor == POSICION_MEZCLAR) ? 0 : static_cast<uint8_t>(cursor + 1);
    }

    if (pulsoCentro) {
        if (cursor < NUM_FRASCOS) {
            // Cambiar el ingrediente del frasco: P -> J -> H -> V -> P ...
            propuesta[cursor] = static_cast<uint8_t>((propuesta[cursor] + 1) % NUM_INGREDIENTES);
        }
        else {
            mezclar();
            return fase != FaseEnfermeria::PREPARANDO;
        }
    }
    return false;
}

FaseEnfermeria JuegoEnfermeria::obtenerFase() const { return fase; }
bool JuegoEnfermeria::esFinJuego() const { return fase != FaseEnfermeria::PREPARANDO; }
bool JuegoEnfermeria::haCurado() const { return fase == FaseEnfermeria::CURADO; }
uint8_t JuegoEnfermeria::obtenerCursor() const { return cursor; }
const uint8_t* JuegoEnfermeria::obtenerPropuesta() const { return propuesta; }
const uint8_t* JuegoEnfermeria::obtenerFormula() const { return formula; }
const IntentoFormula* JuegoEnfermeria::obtenerHistorial() const { return historial; }
uint8_t JuegoEnfermeria::obtenerNumIntentos() const { return numIntentos; }

int JuegoEnfermeria::obtenerFelicidadGanada() const {
    if (fase != FaseEnfermeria::CURADO) return 0;
    // Cuantos menos intentos, más contenta: 1 intento -> +15, 5 intentos -> +3
    return 18 - 3 * numIntentos;
}

int JuegoEnfermeria::obtenerEnergiaGastada() const {
    // Si la medicina sale mal, la mascota se debilita un poco
    return (fase == FaseEnfermeria::FALLIDO) ? 5 : 0;
}

char JuegoEnfermeria::letraIngrediente(uint8_t ingrediente) {
    static const char letras[NUM_INGREDIENTES] = { 'P', 'J', 'H', 'V' };
    return (ingrediente < NUM_INGREDIENTES) ? letras[ingrediente] : '?';
}

const char* JuegoEnfermeria::nombreIngrediente(uint8_t ingrediente) {
    static const char* nombres[NUM_INGREDIENTES] = { "Pastilla", "Jarabe", "Hierba", "Vacuna" };
    return (ingrediente < NUM_INGREDIENTES) ? nombres[ingrediente] : "?";
}

const char* JuegoEnfermeria::textoPista(Pista p) {
    switch (p) {
    case Pista::CORRECTO:   return "OK";
    case Pista::OTRO_SITIO: return "~";
    case Pista::NO_VA:      return "x";
    default:                return " ";
    }
}
