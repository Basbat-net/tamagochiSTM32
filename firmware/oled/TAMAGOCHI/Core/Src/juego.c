#include "juego.h"
#include "main.h"
#include "mascota.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"

/* ===================== AJUSTES (cámbialos a tu gusto) ===================== */
#define VALOR_MAX            100   /* comida y felicidad van de 0 a 100      */
#define VALOR_INICIAL         70

#define MS_BAJA_COMIDA      3000   /* cada 3 s la comida baja 1 punto        */
#define MS_BAJA_FELICIDAD   4000   /* cada 4 s la felicidad baja 1 punto...  */
#define BAJA_FELIC_HAMBRE      2   /* ...o 2 puntos si tiene hambre          */

#define SUBE_COMIDA_AL_COMER  25
#define SUBE_FELIC_AL_COMER    3
#define LIMITE_LLENO          90   /* con más comida que esto, ya no quiere  */
#define BAJA_FELIC_SI_LLENO    5   /* si le obligas a comer lleno, se enfada */

#define SUBE_FELIC_AL_JUGAR   20
#define BAJA_COMIDA_AL_JUGAR   5

#define UMBRAL_HAMBRE         25   /* comida por debajo -> tiene hambre      */
#define UMBRAL_TRISTE         30   /* felicidad por debajo -> está triste    */
#define UMBRAL_CONTENTO       60   /* felicidad por encima -> está contento  */

#define MS_PULSACION_LARGA  1000   /* mantener el botón 1 s = jugar          */
#define MS_ANTIRREBOTE        30
#define MS_ANIMACION        1500   /* cuánto dura comer / jugar en pantalla  */
#define MS_REDIBUJAR         100   /* refresco de la pantalla (10 por seg.)  */
/* ========================================================================== */

/* Posición de la mascota en la pantalla */
#define MASCOTA_X   48
#define MASCOTA_Y   20

/* Lo que está haciendo ahora mismo (dura MS_ANIMACION) */
typedef enum { ACCION_NINGUNA, ACCION_COMER, ACCION_JUGAR, ACCION_LLENO } Accion_t;

/* Botón: qué ha pasado desde la última vez que se miró */
typedef enum { BOTON_NADA, BOTON_CORTO, BOTON_LARGO } EventoBoton_t;

static int16_t  comida;
static int16_t  felicidad;
static Accion_t accion;
static uint32_t t_accion;
static uint32_t t_comida, t_felicidad, t_dibujo;

static int16_t limitar(int16_t v)
{
    if (v < 0) return 0;
    if (v > VALOR_MAX) return VALOR_MAX;
    return v;
}

static uint8_t esta_muerto(void)
{
    return (comida == 0 && felicidad == 0);
}

/* ----------------------------------------------------------------------- */
/* Botón azul USER (PA0). En la placa, pulsado = nivel alto (3V).          */
/* Antirrebote: el valor tiene que mantenerse MS_ANTIRREBOTE para contar.  */
/* ----------------------------------------------------------------------- */
static EventoBoton_t leer_boton(void)
{
    static uint8_t  estable = 0;       /* estado ya filtrado (1 = pulsado)   */
    static uint8_t  ultimo_crudo = 0;
    static uint32_t t_cambio = 0;
    static uint32_t t_pulsado = 0;
    static uint8_t  largo_enviado = 0;

    uint32_t ahora = HAL_GetTick();
    uint8_t crudo = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);

    if (crudo != ultimo_crudo) {       /* ha cambiado: reinicia el contador  */
        ultimo_crudo = crudo;
        t_cambio = ahora;
    }

    if (ahora - t_cambio >= MS_ANTIRREBOTE && crudo != estable) {
        estable = crudo;
        if (estable) {                 /* se acaba de pulsar                 */
            t_pulsado = ahora;
            largo_enviado = 0;
        } else if (!largo_enviado) {   /* se suelta antes de 1 s: corta      */
            return BOTON_CORTO;
        }
    }

    if (estable && !largo_enviado && ahora - t_pulsado >= MS_PULSACION_LARGA) {
        largo_enviado = 1;             /* sigue pulsado 1 s: larga           */
        return BOTON_LARGO;
    }
    return BOTON_NADA;
}

/* ----------------------------------------------------------------------- */
static void empezar_accion(Accion_t a)
{
    accion = a;
    t_accion = HAL_GetTick();
}

static void dar_de_comer(void)
{
    if (comida >= LIMITE_LLENO) {
        felicidad = limitar(felicidad - BAJA_FELIC_SI_LLENO);
        empezar_accion(ACCION_LLENO);
    } else {
        comida    = limitar(comida + SUBE_COMIDA_AL_COMER);
        felicidad = limitar(felicidad + SUBE_FELIC_AL_COMER);
        empezar_accion(ACCION_COMER);
    }
}

static void jugar(void)
{
    felicidad = limitar(felicidad + SUBE_FELIC_AL_JUGAR);
    comida    = limitar(comida - BAJA_COMIDA_AL_JUGAR);
    empezar_accion(ACCION_JUGAR);
}

static void revivir(void)
{
    comida = VALOR_INICIAL;
    felicidad = VALOR_INICIAL;
    accion = ACCION_NINGUNA;
    t_comida = t_felicidad = HAL_GetTick();
}

/* ----------------------------------------------------------------------- */
/* El paso del tiempo: comida y felicidad bajan solas                      */
/* ----------------------------------------------------------------------- */
static void pasar_tiempo(void)
{
    uint32_t ahora = HAL_GetTick();

    if (esta_muerto()) return;

    if (ahora - t_comida >= MS_BAJA_COMIDA) {
        t_comida += MS_BAJA_COMIDA;
        comida = limitar(comida - 1);
    }
    if (ahora - t_felicidad >= MS_BAJA_FELICIDAD) {
        t_felicidad += MS_BAJA_FELICIDAD;
        felicidad = limitar(felicidad - (comida < UMBRAL_HAMBRE ? BAJA_FELIC_HAMBRE : 1));
    }
    if (accion != ACCION_NINGUNA && ahora - t_accion >= MS_ANIMACION) {
        accion = ACCION_NINGUNA;
    }
}

/* ----------------------------------------------------------------------- */
/* Dibujo                                                                   */
/* ----------------------------------------------------------------------- */
static void dibujar_barra(uint8_t y, char *nombre, int16_t valor)
{
    const uint8_t x0 = 42, x1 = 127;           /* marco de la barra         */
    uint8_t ancho = (uint8_t)((valor * (x1 - x0 - 2)) / VALOR_MAX);

    ssd1306_SetCursor(0, y);
    ssd1306_WriteString(nombre, Font_6x8, White);
    ssd1306_DrawRectangle(x0, y, x1, y + 6, White);
    if (ancho > 0) {
        ssd1306_FillRectangle(x0 + 1, y + 1, x0 + ancho, y + 5, White);
    }
}

static void escribir_centrado(uint8_t y, char *texto)
{
    uint8_t n = 0;
    while (texto[n]) n++;
    ssd1306_SetCursor((uint8_t)((128 - n * 6) / 2), y);
    ssd1306_WriteString(texto, Font_6x8, White);
}

static void dibujar(void)
{
    uint32_t ahora = HAL_GetTick();
    uint8_t parpadeo = (ahora % 3000u) < 150u;   /* cierra los ojos 150 ms cada 3 s */
    uint8_t fase = (ahora / 250u) % 2u;          /* alterna cada 250 ms             */
    uint8_t y = MASCOTA_Y;
    Cara_t cara;
    char *mensaje;

    if (esta_muerto()) {
        cara = CARA_MUERTA;     mensaje = "Pulsa para revivir";
    } else if (accion == ACCION_COMER) {
        cara = CARA_COMIENDO;   mensaje = "Nam nam!";
    } else if (accion == ACCION_JUGAR) {
        cara = CARA_JUGANDO;    mensaje = "Yupi!";
        if (fase) y -= 3;                        /* da saltitos */
    } else if (accion == ACCION_LLENO) {
        cara = CARA_NORMAL;     mensaje = "Estoy lleno!";
    } else if (comida < UMBRAL_HAMBRE) {
        cara = CARA_HAMBRE;     mensaje = "Tengo hambre!";
    } else if (felicidad < UMBRAL_TRISTE) {
        cara = CARA_TRISTE;     mensaje = "Juega conmigo...";
    } else if (felicidad >= UMBRAL_CONTENTO) {
        cara = CARA_CONTENTA;   mensaje = "Soy feliz!";
    } else {
        cara = CARA_NORMAL;     mensaje = "Hola!";
    }

    ssd1306_Fill(Black);
    dibujar_barra(0,  "Comida", comida);
    dibujar_barra(10, "Feliz",  felicidad);
    Mascota_DibujarCara(MASCOTA_X, y, cara, parpadeo, fase);
    escribir_centrado(55, mensaje);
    ssd1306_UpdateScreen();

    /* LED rojo (LD5) encendido mientras tenga hambre */
    HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin,
                      (comida < UMBRAL_HAMBRE) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* ----------------------------------------------------------------------- */
void Juego_Iniciar(void)
{
    ssd1306_Init();
    revivir();
    t_dibujo = HAL_GetTick();
    dibujar();
}

void Juego_Actualizar(void)
{
    EventoBoton_t boton = leer_boton();

    /* LED verde (LD4) encendido mientras pulsas: así sabes que el botón va */
    HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin,
                      (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    if (boton != BOTON_NADA) {
        if (esta_muerto())             revivir();
        else if (boton == BOTON_CORTO) dar_de_comer();
        else                           jugar();
        dibujar();                     /* respuesta inmediata en pantalla */
        t_dibujo = HAL_GetTick();
    }

    pasar_tiempo();

    if (HAL_GetTick() - t_dibujo >= MS_REDIBUJAR) {
        t_dibujo = HAL_GetTick();
        dibujar();
    }
}
