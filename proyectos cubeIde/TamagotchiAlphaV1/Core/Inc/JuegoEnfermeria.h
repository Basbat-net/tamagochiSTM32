#pragma once
#include <cstdint>

// =====================================================================
//  Minijuego de la ENFERMERÍA: preparar la medicina.
//
//  La mascota está enferma por los venenos. Para fabricar una dosis hay
//  que adivinar la FÓRMULA: qué ingrediente va en cada uno de los 3
//  frascos. Hay 4 ingredientes y la fórmula usa 3 distintos.
//
//  Tras cada mezcla, cada frasco da una pista (como en el Wordle):
//    OK   -> ingrediente correcto en su sitio
//    ~    -> el ingrediente va en la fórmula, pero en otro frasco
//    x    -> el ingrediente no va en la fórmula
//
//  Hay MAX_INTENTOS mezclas. Si se acierta, se consigue una dosis.
//
//  Controles (3 botones):
//    I (izquierdo) / D (derecho)  -> mover el cursor por los frascos y el botón MEZCLAR
//    C (centro)                   -> en un frasco: cambiar de ingrediente
//                                    en MEZCLAR: probar la fórmula
//
//  No depende de Windows ni de la STM32.
// =====================================================================

enum class Pista : uint8_t {
    NADA = 0,      // todavía sin pista
    NO_VA,         // x
    OTRO_SITIO,    // ~
    CORRECTO       // OK
};

enum class FaseEnfermeria {
    PREPARANDO,    // el jugador elige ingredientes y mezcla
    CURADO,        // ha acertado la fórmula: dosis conseguida
    FALLIDO        // se han acabado los intentos
};

struct IntentoFormula {
    uint8_t ingredientes[3];
    Pista pistas[3];
};

class JuegoEnfermeria {
public:
    static constexpr uint8_t NUM_FRASCOS = 3;
    static constexpr uint8_t NUM_INGREDIENTES = 4;
    static constexpr uint8_t MAX_INTENTOS = 5;
    static constexpr uint8_t POSICION_MEZCLAR = NUM_FRASCOS;   // el cursor puede ir de 0 a 3

private:
    uint8_t formula[NUM_FRASCOS];          // solución secreta
    uint8_t propuesta[NUM_FRASCOS];        // lo que el jugador está preparando
    uint8_t cursor;                        // 0..2 = frascos, 3 = botón MEZCLAR
    IntentoFormula historial[MAX_INTENTOS];
    uint8_t numIntentos;
    FaseEnfermeria fase;

    void generarFormula();
    void mezclar();

public:
    JuegoEnfermeria();

    void reiniciar();

    // Llamar en cada fotograma con las PULSACIONES (flancos) de los botones.
    // Devuelve true en el fotograma en que la partida termina (curado o fallido).
    bool actualizar(bool pulsoIzq, bool pulsoCentro, bool pulsoDer);

    // Calcula las pistas de una propuesta frente a una fórmula (público para poder probarlo)
    static void calcularPistas(const uint8_t formula[NUM_FRASCOS],
                               const uint8_t propuesta[NUM_FRASCOS],
                               Pista pistas[NUM_FRASCOS]);

    FaseEnfermeria obtenerFase() const;
    bool esFinJuego() const;
    bool haCurado() const;
    uint8_t obtenerCursor() const;
    const uint8_t* obtenerPropuesta() const;
    const uint8_t* obtenerFormula() const;           // para enseñarla al fallar
    const IntentoFormula* obtenerHistorial() const;
    uint8_t obtenerNumIntentos() const;

    // Recompensa (la dosis en sí la aplica main con mascota.aplicarMedicina())
    int obtenerFelicidadGanada() const;
    int obtenerEnergiaGastada() const;

    static char letraIngrediente(uint8_t ingrediente);          // 'P', 'J', 'H', 'V'
    static const char* nombreIngrediente(uint8_t ingrediente);  // "Pastilla", ...
    static const char* textoPista(Pista p);                     // "OK", "~", "x", " "
};
