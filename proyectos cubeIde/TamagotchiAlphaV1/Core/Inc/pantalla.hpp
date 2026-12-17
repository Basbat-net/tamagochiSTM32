#ifndef PANTALLA_HPP
#define PANTALLA_HPP

#include <stdint.h>
#include "common/estado.hpp"

// (pend) paso 1 de la pantalla: todo este fichero. Logica pura, sin HAL ni FreeRTOS.
// (pend) paso 8 (API final): resumen de como se usa la pantalla desde la app
//
//   main():    pantallaIniciar();                         // una vez, antes de vTaskStartScheduler. La tarea de la pantalla arranca sola
//   la app:    while (true)
//                  {
//                  PrestamoFrame f = pantallaObtener();   // espera a que haya un frame libre (esto marca el ritmo de la app)
//                  if (!f) continue;
//                  grafico::rellenar(f, Color::Blanco);   // se dibuja SIEMPRE la imagen entera, desde cero
//                  grafico::texto(f, "Hola", 4, 4, Color::Negro);
//                  f.presentar();                         // la pantalla compara con lo que ya tiene y solo manda lo que cambia
//                  }
//   ademas:    pantallaFijarRetroiluminacion(50);  pantallaDormir(true);  pantallaEstado();
//   para animar bien (tearing, fps, trucos de diseño): ver las REGLAS PARA ANIMAR mas abajo y animacion.hpp

// ---- Tamano y color ----
constexpr uint16_t PANTALLA_ANCHO = 128;
constexpr uint16_t PANTALLA_ALTO = 160;

// Un pixel son 16 bits en formato RGB565: 5 bits de rojo, 6 de verde y 5 de azul
// Se manda tal cual, sin darle la vuelta a los bytes (el SPI va en tramas de 16 bits, ver plan.md)
using Pixel = uint16_t;

// Pasa un color de 8 bits por canal (0 a 255) a RGB565. Los bits de sobra se pierden
constexpr Pixel crearColor(uint8_t rojo, uint8_t verde, uint8_t azul)
    {
    return static_cast<Pixel>(((rojo & 0xF8) << 8) | ((verde & 0xFC) << 3) | (azul >> 3));
    }

// (pend) paso 8: mezcla dos colores. cantidad = 0 da "desde", 255 da "hasta" y lo de en medio es la mezcla. Sirve para rastros y fundidos
Pixel mezclarColores(Pixel desde, Pixel hasta, uint8_t cantidad);

namespace Color
    {
    constexpr Pixel Negro    = crearColor(0,   0,   0);
    constexpr Pixel Blanco   = crearColor(255, 255, 255);
    constexpr Pixel Rojo     = crearColor(255, 0,   0);
    constexpr Pixel Verde    = crearColor(0,   255, 0);
    constexpr Pixel Azul     = crearColor(0,   0,   255);
    constexpr Pixel Amarillo = crearColor(255, 255, 0);
    }

// (pend) paso 2 de la pantalla: este bloque (Frame)
// Una imagen entera: los pixeles de la pantalla fila a fila, empezando por la fila de arriba (40.960 bytes)
// El pixel (x, y) esta en pixeles[y * PANTALLA_ANCHO + x]. Quien reparte los frames (los dos buffers) se hace en el paso 3
// Alineado a 4 bytes porque mas adelante el DMA lo va a leer directamente
struct alignas(4) Frame
    {
    Pixel pixeles[PANTALLA_ANCHO * PANTALLA_ALTO];
    };

// ---- Ajustes de este modulo de pantalla ----
// Valores sacados de la prueba de cableado (2026-12-15). Cada modulo ST7735 es un poco distinto,
// y solo se ven en la pantalla real. Si se cambia de modulo, se tocan solo estos.
constexpr uint8_t DESPLAZAMIENTO_COLUMNA = 2;      // el chip tiene mas memoria que cristal: la imagen empieza 2 columnas dentro
constexpr uint8_t DESPLAZAMIENTO_FILA = 1;         // y 1 fila dentro
constexpr bool ORDEN_BGR = false;                  // poner a true si en la pantalla salen cambiados el rojo y el azul
constexpr bool INVERTIR_COLORES = false;
constexpr uint8_t ORIENTACION_MADCTL = 0xC0;       // bits MY y MX: pantalla en vertical como esta montada
constexpr uint8_t BIT_ORDEN_BGR_MADCTL = 0x08;

// El valor que se manda al comando de orientacion: la orientacion mas el orden de colores
constexpr uint8_t VALOR_MADCTL = ORIENTACION_MADCTL | (ORDEN_BGR ? BIT_ORDEN_BGR_MADCTL : 0x00);

// ---- Comandos del ST7735 ----
constexpr uint8_t CMD_RESET_SOFTWARE    = 0x01;
constexpr uint8_t CMD_ENTRAR_REPOSO     = 0x10;   // (pend) paso 7: la pantalla duerme (gasta casi nada y conserva la imagen en su memoria)
constexpr uint8_t CMD_SALIR_REPOSO      = 0x11;
constexpr uint8_t CMD_MODO_NORMAL       = 0x13;
constexpr uint8_t CMD_INVERSION_OFF     = 0x20;
constexpr uint8_t CMD_INVERSION_ON      = 0x21;
constexpr uint8_t CMD_PANTALLA_OFF      = 0x28;   // (pend) paso 7: apaga la imagen (la deja en BLANCO), la memoria sigue aceptando datos
constexpr uint8_t CMD_PANTALLA_ON       = 0x29;
constexpr uint8_t CMD_FIJAR_COLUMNAS    = 0x2A;    // despues vienen 4 bytes: columna inicial y final
constexpr uint8_t CMD_FIJAR_FILAS       = 0x2B;    // igual para las filas
constexpr uint8_t CMD_ESCRIBIR_MEMORIA  = 0x2C;    // lo que llegue a partir de aqui son pixeles
constexpr uint8_t CMD_ORIENTACION       = 0x36;    // (MADCTL)
constexpr uint8_t CMD_FORMATO_COLOR     = 0x3A;
constexpr uint8_t CMD_FRECUENCIA_NORMAL = 0xB1;    // los tres de frecuencia de refresco
constexpr uint8_t CMD_FRECUENCIA_REPOSO = 0xB2;
constexpr uint8_t CMD_FRECUENCIA_PARCIAL = 0xB3;
constexpr uint8_t CMD_INVERSION_CICLO   = 0xB4;
constexpr uint8_t CMD_ALIMENTACION_1    = 0xC0;    // los cinco de alimentacion
constexpr uint8_t CMD_ALIMENTACION_2    = 0xC1;
constexpr uint8_t CMD_ALIMENTACION_3    = 0xC2;
constexpr uint8_t CMD_ALIMENTACION_4    = 0xC3;
constexpr uint8_t CMD_ALIMENTACION_5    = 0xC4;
constexpr uint8_t CMD_TENSION_VCOM      = 0xC5;
constexpr uint8_t CMD_GAMMA_POSITIVA    = 0xE0;
constexpr uint8_t CMD_GAMMA_NEGATIVA    = 0xE1;

// ---- Secuencia de inicio ----
// Cada fila: mandar "comando", luego sus "parametros" (si tiene) y esperar "esperaMs" antes de la siguiente
// El reset (por el pin o por CMD_RESET_SOFTWARE) NO esta aqui: lo hace el driver antes de empezar la secuencia
struct PasoInicioPantalla
    {
    uint8_t comando;
    uint8_t numParametros;
    uint8_t parametros[16];
    uint16_t esperaMs;
    };

constexpr uint8_t NUM_PASOS_INICIO_PANTALLA = 18;
extern const PasoInicioPantalla SECUENCIA_INICIO_PANTALLA[NUM_PASOS_INICIO_PANTALLA];

// ---- Ventana de dibujo ----
// Antes de mandar pixeles hay que decirle al chip que rectangulo va a rellenar. Esto prepara los 4+4 bytes
// de los comandos CMD_FIJAR_COLUMNAS y CMD_FIJAR_FILAS (cada coordenada son dos bytes, el alto primero)
struct VentanaPantalla
    {
    uint8_t columnas[4];
    uint8_t filas[4];
    };

// x0, y0, x1, y1: esquinas del rectangulo (ambas incluidas), en coordenadas de pantalla, ya sin el desplazamiento.
// Le suma el desplazamiento del modulo. Devuelve false (y no toca "ventana") si el rectangulo esta del reves o se sale de la pantalla.
bool calcularVentanaPantalla(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, VentanaPantalla &ventana);

// ---- Reparto de frames: quien tiene cada buffer ----
// (pend) paso 3 de la pantalla: todo este bloque. Usa FreeRTOS (dos colas), pero no toca el hardware.
//
// Hay solo DOS frames en memoria y cada uno esta siempre en un unico sitio:
//
//   la app lo pide ──▶ [colaLibres] ──▶ la app dibuja ──presentar──▶ [colaEnvio] ──▶ la tarea de la pantalla lo manda
//        ▲                                                                                      │
//        └──────────────────────────── cuando acaba de mandarlo, vuelve a [colaLibres] ◀────────┘
//
// La app nunca maneja el buffer a pelo: recibe un PrestamoFrame, que es como un recibo de que se lo han prestado.

constexpr uint8_t NUM_FRAMES = 2;
constexpr uint32_t PANTALLA_SIN_LIMITE = 0xFFFFFFFFu;   // timeout "esperar lo que haga falta"

// El prestamo de un frame. No se puede copiar (solo mover), asi que el frame no puede estar en dos manos a la vez.
// - Despues de presentar() el prestamo queda invalido y ya no se puede dibujar en ese frame (se esta mandando a la pantalla)
// - Si el prestamo se destruye sin haber presentado (por ejemplo la app sale de una funcion a medias),
//   el frame vuelve solo a la cola de libres: olvidarse de presentar no puede dejar a la pantalla sin buffers
// Solo para tareas (no para interrupciones)
class PrestamoFrame
    {
    public:
        PrestamoFrame();                                   // un prestamo vacio (invalido)
        ~PrestamoFrame();
        PrestamoFrame(PrestamoFrame &&otro);               // mover: el otro queda invalido
        PrestamoFrame &operator=(PrestamoFrame &&otro);    // mover: si este ya tenia un frame, lo devuelve antes
        PrestamoFrame(const PrestamoFrame &) = delete;
        PrestamoFrame &operator=(const PrestamoFrame &) = delete;

        // true si tiene un frame prestado: if (!prestamo) { ... }
        explicit operator bool() const;

        // El frame para dibujar, o nullptr si el prestamo es invalido. (grafico:: ya hace esta comprobacion por ti)
        Frame *frame() const;

        // Manda el frame a la pantalla y el prestamo queda invalido. No espera a que se dibuje.
        // STATUS_INVALID_ARG si el prestamo ya era invalido (ya presentado, o vacio)
        status_t presentar();

    private:
        explicit PrestamoFrame(Frame *frame);
        friend PrestamoFrame pantallaObtener(uint32_t timeoutMs);

        Frame *frameActual;
    };

// Crea las dos colas, deja los dos frames disponibles y crea la tarea de la pantalla (que arranca el SPI, el DMA y la pantalla sola).
// STATUS_OK, o STATUS_ERROR si no se pudo crear alguna cola o la tarea. Llamar una sola vez, desde main antes de vTaskStartScheduler
status_t pantallaIniciar();

// Pide un frame para dibujar. Si no hay ninguno libre, espera hasta timeoutMs (PANTALLA_SIN_LIMITE = sin limite).
// Si se acaba el tiempo (o no se ha llamado a pantallaIniciar) devuelve un prestamo invalido: comprobar con if (!prestamo)
// Como solo hay dos frames, la app espera aqui a que la pantalla acabe de mandar uno: eso la mantiene al ritmo de la pantalla
PrestamoFrame pantallaObtener(uint32_t timeoutMs = PANTALLA_SIN_LIMITE);

// ---- Retroiluminacion, reposo y estado ----
// (pend) paso 7 de la pantalla: todo este bloque

// Brillo de la retroiluminacion, de 0 (apagada) a 100 (maxima), con una señal PWM por el pin BLK (TIM4 canal 2, pin PB7: hay que cablear
// BLK del modulo ahi en vez de a 3V). Se puede llamar desde cualquier tarea, incluso antes de que la pantalla este lista (se guarda y se
// aplica al arrancar). Si la pantalla esta dormida se guarda y se aplica al despertar.
// STATUS_INVALID_ARG si porcentaje > 100
status_t pantallaFijarRetroiluminacion(uint8_t porcentaje);

// true = la pantalla se duerme: apaga la retroiluminacion y manda a la pantalla a reposo. Mientras duerme, los frames que presente la app
// se descartan (la app no se bloquea). false = despierta y vuelve a dibujar el siguiente frame entero.
// No espera: la tarea de la pantalla lo hace en cuanto pueda (en unos 150 ms). STATUS_NOT_READY si no se ha llamado a pantallaIniciar
status_t pantallaDormir(bool activar);

// Como va la pantalla. Los contadores solo suben. Se puede llamar desde cualquier tarea
struct EstadoPantalla
    {
    uint32_t framesEnviados;      // frames que se han mandado a la pantalla (enteros o solo lo que cambiaba)
    uint32_t framesSinCambios;    // frames que eran iguales al anterior: no se mandaron porque no hacia falta
    uint32_t framesDescartados;   // frames que se tiraron sin mandar (pantalla dormida o sin arrancar)
    uint32_t erroresEnvio;        // frames que fallaron al mandarse (el siguiente va entero)
    uint32_t erroresComandos;     // comandos cortos (ventanas, inicio...) que fallaron
    status_t ultimoError;         // STATUS_OK si no ha habido ninguno
    bool     dormida;
    uint8_t  retroiluminacion;    // el brillo pedido, de 0 a 100
    };
EstadoPantalla pantallaEstado();

// Para pruebas: true = cada frame se manda entero, sin comparar con el anterior. false (por defecto) = solo lo que cambia
void pantallaForzarCompleto(bool activar);

// (pend) REGLAS PARA ANIMAR, sacadas de las pruebas en la placa (2026-12-15). Detalles en pantalla-pruebas-descartadas (memoria) y en
// test_pantalla_ciclo.cpp
//  - El "tearing" (la imagen cortada a medias) pasa cuando escribimos mientras la pantalla se redibuja a si misma. No se puede evitar (el
//    modulo no tiene el pin TE), pero SE NOTA segun lo distintas que sean la imagen vieja y la nueva en las filas cortadas.
//  - Mover 1 pixel por frame: casi no se nota. 2 o 3: se empieza a notar. Mas: se ve claramente. Asi que hay que mantener los fps ALTOS
//    mientras algo se mueve, para que cada paso sea de 1 pixel. Velocidad maxima sin tearing = (2 pixeles) x (frames por segundo).
//  - El movimiento tiene que depender del TIEMPO (no del numero de frame): asi al subir los fps el paso por frame baja solo.
//  - Un movimiento VERTICAL casi no tiene tearing (el corte va a lo largo de las filas). Para algo rapido, mejor vertical.
//  - Menos contraste entre la forma y el fondo = menos se nota el tearing (gris sobre blanco mejor que blanco sobre negro).
//  - Para algo rapido: un rastro DETRAS de la forma con longitud proporcional a la velocidad. Queda bien y suaviza el borde.
//  - Los fps de la app, mejor igual o algo mas que los de la propia pantalla (unos 80 Hz con la frecuencia 0x01 de la tabla de inicio, que es
//    la que se queda): mas rapido mantiene los pasos de 1 pixel, pero no hace el movimiento mas suave que la pantalla.
//  - Mientras no haya nada moviendose, bajar el ritmo (por ejemplo a 10 fps o dormir la tarea): un frame igual al anterior no se manda, pero
//    dibujarlo y compararlo cuesta CPU.
//  - Hay que compilar con -O2 (ver abajo): sin optimizar, el dibujo tarda unas 6 veces mas y los fps se quedan cortos.

// ---- Solo para la tarea de la pantalla (paso 6) ----
// El siguiente frame que la app ha presentado, por orden. nullptr si no llega ninguno en timeoutMs
Frame *pantallaSiguienteParaEnviar(uint32_t timeoutMs);

// La tarea de la pantalla avisa de que ya no necesita este frame: vuelve a estar libre para la app.
// (pend) con la comparacion no se devuelve el que acaba de mandar sino el ANTERIOR: el ultimo mandado se guarda para compararlo con el siguiente
void pantallaFrameEnviado(Frame *frame);

// (pend) actualizacion parcial: comparar el frame nuevo con el que ya esta en la pantalla y quedarse solo con lo que cambia.
// Un rectangulo de la pantalla (todos los valores incluidos)
struct RegionPantalla
    {
    uint16_t x0, y0, x1, y1;
    };
// Como mucho cuantos rectangulos se mandan por frame. Si hacen falta mas, se juntan
constexpr uint8_t PANTALLA_MAX_REGIONES = 4;
// Los rectangulos que no ocupan todo el ancho se copian primero a un buffer pequeño para mandarlos de un tiron (4 KB). Si un rectangulo
// tiene mas pixeles que eso, se ensancha a todo el ancho (las filas enteras ya estan seguidas en memoria y no hace falta copiar)
constexpr uint32_t PANTALLA_PIXELES_COPIA = 2048;
// Lo que cuesta empezar un rectangulo nuevo (3 comandos con sus cambios de DC y CS), contado en "pixeles mandados". Mandar un pixel
// que no ha cambiado es barato (1,3 us a 12 MHz), asi que dos cambios cercanos van en el mismo rectangulo y los lejanos en dos
constexpr uint32_t PANTALLA_COSTE_REGION_NUEVA = 64;
// Compara dos frames y rellena "regiones" con los rectangulos que hay que mandar para pasar de "anterior" a "nuevo".
// Devuelve cuantos son (0 si son iguales). Los rectangulos no comparten filas
uint8_t pantallaCompararFrames(const Frame &anterior, const Frame &nuevo, RegionPantalla (&regiones)[PANTALLA_MAX_REGIONES]);

// ---- Solo para las interrupciones (las llama interrupts/callbacks_hal.cpp) ----
// (pend) paso 5: estas dos. El DMA ha acabado de mandar el frame (bien o con error)
void pantallaEnvioCompletoDesdeISR();
void pantallaErrorEnvioDesdeISR();

#endif /* PANTALLA_HPP */
