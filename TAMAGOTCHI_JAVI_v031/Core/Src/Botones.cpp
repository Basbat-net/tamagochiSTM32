#include "Botones.h"
#include "main.h"

namespace {
    struct PinBoton {
        GPIO_TypeDef* puerto;
        uint16_t pin;
        bool activoAlto;     // PA0 de la placa da 1 al pulsar; los externos, 0 (pull-up)
    };

    const PinBoton PINES[3] = {
        { GPIOC, GPIO_PIN_6, false },   // IZQUIERDO
        { GPIOC, GPIO_PIN_9, false },   // CENTRO -> tiene que ser false, NO true
        { GPIOC, GPIO_PIN_8, false },   // DERECHO
    };

    constexpr uint32_t ANTIRREBOTE_MS = 25;

    bool estable[3], crudoAnterior[3], flanco[3];
    uint32_t cambioMs[3];

    uint32_t inicioCentroMs = 0;
    bool largoDisparado = false;
    bool eventoCorto = false, eventoLargo = false;

    bool leerCrudo(int i) {
        bool v = HAL_GPIO_ReadPin(PINES[i].puerto, PINES[i].pin) == GPIO_PIN_SET;
        return PINES[i].activoAlto ? v : !v;
    }
}

void Botones::iniciar() {
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef g = {};
    g.Mode = GPIO_MODE_INPUT;
    g.Speed = GPIO_SPEED_FREQ_LOW;

    // Los tres pines con pull-up interno (no olvides GPIO_PIN_9)
    g.Pin = GPIO_PIN_6 | GPIO_PIN_8 | GPIO_PIN_9;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &g);

    HAL_Delay(5);
    for (int i = 0; i < 3; ++i) {
        estable[i] = crudoAnterior[i] = leerCrudo(i);
        flanco[i] = false;
        cambioMs[i] = HAL_GetTick();
    }
    largoDisparado = estable[1];
}
void Botones::actualizar() {
    uint32_t ahora = HAL_GetTick();
    eventoCorto = eventoLargo = false;

    // [PRUEBA] LEDs de la placa: verde (LD4) = IZQUIERDO pulsado, rojo (LD5) = DERECHO pulsado, LD6 azul  = CENTRO
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, leerCrudo(0) ? GPIO_PIN_SET : GPIO_PIN_RESET); // LD4 verde = IZQ
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, leerCrudo(1) ? GPIO_PIN_SET : GPIO_PIN_RESET); // LD6 azul  = CENTRO
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, leerCrudo(2) ? GPIO_PIN_SET : GPIO_PIN_RESET); // LD5 rojo  = DER
    for (int i = 0; i < 3; ++i) {
        flanco[i] = false;
        bool crudo = leerCrudo(i);
        if (crudo != crudoAnterior[i]) {
            crudoAnterior[i] = crudo;
            cambioMs[i] = ahora;
        }
        if (crudo != estable[i] && (ahora - cambioMs[i]) >= ANTIRREBOTE_MS) {
            estable[i] = crudo;
            if (crudo) flanco[i] = true;

            if (i == 1) {   // CENTRO: corto al soltar, largo al llegar a 1 s
                if (crudo) {
                    inicioCentroMs = ahora;
                    largoDisparado = false;
                }
                else if (!largoDisparado) {
                    eventoCorto = true;
                }
            }
        }
    }

    if (estable[1] && !largoDisparado && (ahora - inicioCentroMs) >= TIEMPO_LARGO_MS) {
        largoDisparado = true;
        eventoLargo = true;
    }
}

bool Botones::mantenido(BotonFisico b) { return estable[static_cast<int>(b)]; }
bool Botones::pulsado(BotonFisico b)   { return flanco[static_cast<int>(b)]; }
bool Botones::centroCorto()            { return eventoCorto; }
bool Botones::centroLargo()            { return eventoLargo; }

void Botones::olvidar() {
    for (int i = 0; i < 3; ++i) flanco[i] = false;
    eventoCorto = eventoLargo = false;
    if (estable[1]) largoDisparado = true;   // el CENTRO que sigue pulsado ya no cuenta
}
