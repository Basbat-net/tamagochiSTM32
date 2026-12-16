#include "pantalla.hpp"
#include "FreeRTOS.h"
#include "queue.h"
#include <string.h>   // (pend) actualizacion parcial: memcpy

#include "main.h"
#include "task.h"
#include "semphr.h"
#include "rtos/prioridades.h"
#include <stdio.h>

// Al igual que con la configuración del IMU, escribo una secuencia de inicio en una array de bytes para que sea mas facil de leer,
// explico cada paso en cada punto
const PasoInicioPantalla SECUENCIA_INICIO_PANTALLA[NUM_PASOS_INICIO_PANTALLA] =
    {
    {CMD_SALIR_REPOSO,       0, {},                                         150},// lo arrancamos y esperamos 150ms, por pruebas es el tiempo que tarda en arrancar

	// Nota para este valor, hice pruebas para reducir el tearing (lo explico más en detalle en la parte de rendering parcial) reduciendo la velocidad de
	// refresco de la pantalla pero no supuso ninguna ayuda
	{CMD_FRECUENCIA_NORMAL,  3, {0x01, 0x2C, 0x2D},                          0}, // 0x01 tiempo que dedica a cada fila, con formula 40 + 2*x asi que 42
																				 // 0x2c el tiempo antes del render, sacado de datasheet
     	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 // 0x2d tiempo despues del render, tambien sacado de datasheet
	{CMD_FRECUENCIA_REPOSO,  3, {0x01, 0x2C, 0x2D},                          0},
	{CMD_FRECUENCIA_PARCIAL, 6, {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D},        0}, // Se repite para las 2 polaridades

	// Esto está cambiado, los ejemplos utilizan un valor por defecto de 0x07 que hace que las polaridades se cambien en columnas, asi que los movimientos
	// rápidos salian con columnas de ligero diferente color, está en 0x00 asi que ahora en vez de tener columnas de diferente color tienes como un patron de grid
	// que creo que es menos feo
    {CMD_INVERSION_CICLO,    1, {0x00},                                      0}, // Resulta que si la dejas con la misma polaridad todo el rato se rompe (descubierto a la fuerza)
																				 // asi que he visto que en los ejemplos habia un modo para invertir la polaridad de vez en cuando
    {CMD_ALIMENTACION_1,     3, {0xA2, 0x02, 0x84},                          0}, // Estos 5 comandos son para tocar los reguladores internos, se dejan así en todos los
    {CMD_ALIMENTACION_2,     1, {0xC5},                                      0}, // ejemplos que he visto asi que no los voy a tocar
    {CMD_ALIMENTACION_3,     2, {0x0A, 0x00},                                0},
    {CMD_ALIMENTACION_4,     2, {0x8A, 0x2A},                                0},
    {CMD_ALIMENTACION_5,     2, {0x8A, 0xEE},                                0},

	// aqui hice pruebas para ver si podía minimizar el efecto del grid que explico en CMD_INVERSION_CICLO pero no vi excesiva mejoría haciendo un sweep
    {CMD_TENSION_VCOM,       1, {0x0E},                                      0}, // La tension de referencia del cristal, no he encontrado que significa pero si lo cambio se rompe
    {CMD_FORMATO_COLOR,      1, {0x05},                                      0}, // Cuantos bits por pixel (5 = 16 bits, o RGB565)
	{CMD_GAMMA_POSITIVA,    16, {0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D, // Una vez más, los valores de la curva del gamma recomendados por la datasheet
                                 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10}, 0},
    {CMD_GAMMA_NEGATIVA,    16, {0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
                                 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10}, 0},
    {CMD_MODO_NORMAL,        0, {},                                          10},
    {INVERTIR_COLORES ? CMD_INVERSION_ON : CMD_INVERSION_OFF, 0, {},         0},
    {CMD_ORIENTACION,        1, {VALOR_MADCTL},                              0}, // Cambio de la orientación, se cambia el valor y ya
    {CMD_PANTALLA_ON,        0, {},                                          100}// Esperamos 100ms para encender la pantalla al inicio porsiaca
    };

// ---- Ventana de dibujo ----

// Division de numero de 2 bytes en dos con un bit shift, util para dibujo
static void escribirDosBytes(uint8_t destino[2], uint16_t valor)
    {
    destino[0] = static_cast<uint8_t>(valor >> 8);
    destino[1] = static_cast<uint8_t>(valor & 0xFF);
    }

bool calcularVentanaPantalla(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, VentanaPantalla &ventana)
    {
    // Pequeño check para que no escriba fuera de la pantalla (está 7 veces ya lo sé pero no quiero que falle el dia de la presentación)
    if (x0 > x1 || y0 > y1 || x1 >= PANTALLA_ANCHO || y1 >= PANTALLA_ALTO)
        {
        return false;
        }
    // Escritura columnas
    escribirDosBytes(&ventana.columnas[0], x0 + DESPLAZAMIENTO_COLUMNA); // columnas izq
    escribirDosBytes(&ventana.columnas[2], x1 + DESPLAZAMIENTO_COLUMNA); // columnas derecha

    // Escritura filas
    escribirDosBytes(&ventana.filas[0], y0 + DESPLAZAMIENTO_FILA); 		 // filas izq
    escribirDosBytes(&ventana.filas[2], y1 + DESPLAZAMIENTO_FILA); 		 // filas der

    return true;
    }


// ---- Reparto de frames ----
// Esta parte es un poco extraña, pero utiliza una estructura chula que se me ocurrió a altas horas de la noche para aguantar los dos buffers.
// La pantalla es lenta a efectos de código, y escribir con un sistema tradicional hace que el codigo se bloquee hasta que termina, y dado que utilizo
// RTOS y DMA, quiero que las cosas sean eficientes, asi que lo que hago es establecer dos buffers, y dos queues de RTOS para que se trabaje a la vez
// Hay solo dos buffers de 40 KB (80 KB en total), que no se copian nunca:  solo cambian de manos como punteros.
// Cada frame esta siempre en un unico sitio: libre (cola de libres), dibujandose (la app), listo para enviar (cola de envio)
// o enviandose / guardado como referencia  (la tarea de la pantalla).
// Asi la app dibuja en uno mientras el DMA manda el otro y ninguna espera a la otra, salvo que no quede ninguno libre:
// entonces la app espera en pantallaObtener, y eso la mantiene al ritmo de la pantalla.
// En la memoria estará bien explicado pero de todas maneras el ciclo está expuesto en las funciones

// Los dos buffers, fijos en memoria (80 KB en total). No se reservan ni se liberan nunca: solo cambian de manos
// Los buffers se guardan en un array de dos (probé 3 pero no merece la pena y me quedo sin memoria) frames, cada uno de 128*160 pixeles
static Frame buffersFrame[NUM_FRAMES];

// Para los frames pueden estar en uno de 4 estados:
// - libres (en la cola de libres sin nada)
// - dibujandose (en ninguna cola pero dibujandose)
// - ready para enviar (en la cola de envio)
// - enviandose (en ninguna cola pero enviandose)
static StaticQueue_t colaLibresEstructura; // cola de frames libres para dibujo
static StaticQueue_t colaEnvioEstructura; // cola de frames libres para envio
// Estas no son mas que las memorias donde se me guardan las cosas de la cola como tal
static uint8_t colaLibresAlmacen[NUM_FRAMES * sizeof(Frame *)];
// (pend) paso 7: un hueco mas que frames. El hueco extra es para el "aviso" (un puntero nulo) con el que pantallaDormir despierta a la
// tarea de la pantalla cuando no hay ningun frame esperando. Asi nunca se queda sin sitio un frame por culpa de un aviso
static constexpr uint8_t NUM_HUECOS_ENVIO = NUM_FRAMES + 1;
static uint8_t colaEnvioAlmacen[NUM_HUECOS_ENVIO * sizeof(Frame *)];
static QueueHandle_t colaLibres = nullptr;    // puntero para la cola de libres (para RTOS)
static QueueHandle_t colaEnvio = nullptr;     // igual para la cola de envios

// pequeño helper para conversiones
static TickType_t milisegundosATicks(uint32_t milisegundos)
    {
    if (milisegundos == PANTALLA_SIN_LIMITE)
        {
        return portMAX_DELAY;
        }
    return pdMS_TO_TICKS(milisegundos);
    }

// La liberacion como tal que toca la Queue colaLibres y libera un frame
static void devolverALibres(Frame *frame)
    {
    if (colaLibres != nullptr && frame != nullptr)
        {
        xQueueSend(colaLibres, &frame, 0);
        }
    }

static status_t crearTareaPantalla();   // esta abajo, en la parte de hardware

// (pend) paso 8: mezclar dos colores canal a canal (rojo 5 bits, verde 6, azul 5). Redondeado: cantidad 0 es exactamente "desde" y 255 "hasta"
Pixel mezclarColores(Pixel desde, Pixel hasta, uint8_t cantidad)
    {
    const uint32_t resto = 255u - cantidad;
    const uint32_t rojo  = (((desde >> 11) & 0x1Fu) * resto + ((hasta >> 11) & 0x1Fu) * cantidad + 127u) / 255u;
    const uint32_t verde = (((desde >> 5) & 0x3Fu) * resto + ((hasta >> 5) & 0x3Fu) * cantidad + 127u) / 255u;
    const uint32_t azul  = ((desde & 0x1Fu) * resto + (hasta & 0x1Fu) * cantidad + 127u) / 255u;
    return static_cast<Pixel>((rojo << 11) | (verde << 5) | azul);
    }

// Inicialización del tema de los frames
status_t pantallaIniciar()
    {
	// check de que no la he corrido 2 veces
    if (colaLibres != nullptr)
        {
        return STATUS_BUSY;
        }
    // Creamos las dos queues para libres y envío (estaticas el heap es una mentira masónica)
    QueueHandle_t libres = xQueueCreateStatic(NUM_FRAMES, sizeof(Frame *), colaLibresAlmacen, &colaLibresEstructura);
    QueueHandle_t envio = xQueueCreateStatic(NUM_HUECOS_ENVIO, sizeof(Frame *), colaEnvioAlmacen, &colaEnvioEstructura);
    if (libres == nullptr || envio == nullptr)
        {
        return STATUS_ERROR; // no confundir con las de arriba estas variables son solo para ver si revienta o no al iniciar
        }

    // Los dos frames libres. Importante que si está listo el frame antes de la pantalla dado que tengo 2 queues puedo dibujar
    // y simplemente espera a que la pantalla esté lista y luego lo manda desde la queue de enviar
    for (uint8_t i = 0; i < NUM_FRAMES; i++)
        {
        Frame *frame = &buffersFrame[i];
        // tiramos los dos frames a la queue libre para empezar
        if (xQueueSend(libres, &frame, 0) != pdPASS)
            {
            return STATUS_ERROR;
            }
        }

    // metemos los punteros a las globales que usa la cola y empezamos
    colaLibres = libres;
    colaEnvio = envio;

    // (pend) paso 6: la tarea de la pantalla. Se crea despues de dejar listas las colas, que es lo primero que usa
    if (crearTareaPantalla() != STATUS_OK)
        {
        colaLibres = nullptr;
        colaEnvio = nullptr;
        return STATUS_ERROR;
        }
    return STATUS_OK;
    }

// ---- PrestamoFrame ----

// Constructor de prestamoFrame (me da un poco de toc que esté vacia pero es que no tiene mas tu tía)

// Este tiene nullpointer porque te hace falta en otros sitios
PrestamoFrame::PrestamoFrame() : frameActual(nullptr)
    {
    }

PrestamoFrame::PrestamoFrame(Frame *frame) : frameActual(frame)
    {
    }

// Si se destruye con un frame todavia en la mano (no se llego a presentar), se devuelve a libres. Es un wrapper, mirar devolverALibres()
PrestamoFrame::~PrestamoFrame()
    {
    devolverALibres(frameActual);
    }

PrestamoFrame::PrestamoFrame(PrestamoFrame &&otro) : frameActual(otro.frameActual)
    {
    otro.frameActual = nullptr;
    }

PrestamoFrame &PrestamoFrame::operator=(PrestamoFrame &&otro)
    {
    if (this != &otro)
        {
        devolverALibres(frameActual);      // el frame que tenia este prestamo no se pierde
        frameActual = otro.frameActual;
        otro.frameActual = nullptr;
        }
    return *this;
    }

PrestamoFrame::operator bool() const
    {
    return frameActual != nullptr;
    }

Frame *PrestamoFrame::frame() const
    {
    return frameActual;
    }

status_t PrestamoFrame::presentar()
    {
    if (frameActual == nullptr)
        {
        return STATUS_INVALID_ARG;
        }
    // Primero se suelta el prestamo y luego se encola: asi, pase lo que pase, este prestamo ya no puede volver a usar el frame
    Frame *frame = frameActual;
    frameActual = nullptr;
    if (xQueueSend(colaEnvio, &frame, 0) != pdPASS)
        {
        devolverALibres(frame);   // no deberia pasar nunca (cabe todo), pero si pasa el frame no se pierde
        return STATUS_ERROR;
        }
    return STATUS_OK;
    }

// Primer paso del sistema, intentamos coger un frame para hacer cosas
PrestamoFrame pantallaObtener(uint32_t timeoutMs)
    {
    Frame *frame = nullptr;
    // pillamos el frame dentro del if ojo. Pillamos el adress más antiguo y se la pasamos a PrestamoFrame, si no tiene
    // como el resto de tareas de RTOS va a quedarse esperando a que encuentre uno libre
    if (colaLibres == nullptr || xQueueReceive(colaLibres, &frame, milisegundosATicks(timeoutMs)) != pdPASS)
        {
        return PrestamoFrame();   // vacio por si pasa mucho o no se inicia bien
        }
    return PrestamoFrame(frame);
    }

// ---- Lado de la tarea de la pantalla ----

// La funcion que va a sacar el frame de la queue de envio como tal y la que
// va a dormir la tarea entre ejecuciones, tiene un timeout y un aviso porsiaca
Frame *pantallaSiguienteParaEnviar(uint32_t timeoutMs)
    {
    Frame *frame = nullptr;
    if (colaEnvio == nullptr || xQueueReceive(colaEnvio, &frame, milisegundosATicks(timeoutMs)) != pdPASS)
        {
        return nullptr;
        }
    return frame;
    }


// Para cada fila dentro de pantallaCompararFrames() compara las columnas que cambian. En el codigo se vé que las comparaciones son por pares en vez
// de inviduales por un motivo, a stm32 utiliza registros de 32 bits, por lo que si lleno uno solo con 16 bits tengo que evaluar el doble de registros
// y la mitad de las operaciones van a ser redundantes
// Para el comportamiento, hacemos un analisis de a izquierdas y otro de a derechas, y con ello sacamos el bounding del primer y ultimo byte de la fila que ha cambiado,
// no tiene mucho sentido hacer pixel a pixel toda la fila porque se tarda más y al final vamos a mandar un rectangulo de todas maneras
static bool columnasQueCambian(const Pixel *filaAnterior, const Pixel *filaNueva, uint16_t &primera, uint16_t &ultima)
    {
    const uint32_t PARES = PANTALLA_ANCHO / 2; // dividimos en ancho en parejas

    // analisis a izquierdas
    uint32_t par = 0; // posicion del par que se está evaluando
    uint32_t a, b;
    for (; par < PARES; par++)
        {
    	// Nota, para los memcopys se mutiplica por 2 el numero par para sacar el puntero
        memcpy(&a, &filaAnterior[par * 2], 4); // copia del par anterior
        memcpy(&b, &filaNueva[par * 2], 4);	   // copia del par nuevo
        // Si uno de los dos difiere, se sale del bucle y se evalua uno de 3 casos
        if (a != b)
            {
            break;
            }
        }

    // Casos al salir del bucle
    // No ha habido cambio entre las dos filas
    if (par == PARES)
        {
        return false;
        }

    // El cambio detectado a izquierdas se asume que ha ocurrido en el primer byte
    primera = static_cast<uint16_t>(par * 2);
    // Se evalua despues, y si esta condicion salta, el que cambia es el segundo y se actualiza
    if (filaAnterior[primera] == filaNueva[primera])
        {
        primera++;
        }

    // analisis a derechas
    uint32_t parUltimo = PARES - 1;
    for (; parUltimo > par; parUltimo--)
        {
        memcpy(&a, &filaAnterior[parUltimo * 2], 4);
        memcpy(&b, &filaNueva[parUltimo * 2], 4);
        if (a != b)
            {
            break;
            }
        }

    // asumimos que el que cambia es el segundo pixel del par
    ultima = static_cast<uint16_t>(parUltimo * 2 + 1);
    // Si salta esta condición, el que ha cambiado es el primero
    if (filaAnterior[ultima] == filaNueva[ultima])
        {
        ultima--;
        }
    return true;
    }

// Calculo del area de un rectangulo para la parte de update por secciones
static uint32_t areaRegion(const RegionPantalla &r)
    {
    return static_cast<uint32_t>(r.x1 - r.x0 + 1) * (r.y1 - r.y0 + 1);
    }

// Esta funcion compara el frame a mandar con el anterior, y determina que regiones han cambiado, y por ello, cuales tengo que mandar a cambiar
// El comportamiento es así porque ahorras una barabridad de tiempo haciendolo así dado que no tienes que escribir tanto, a coste de un poco de complejidad de
// código que ya funciona
// La pregunta evidente es por que esto y no pixeles, y bajo pruebas la escritura de pixeles es más lenta porque hay que mandar una instrucción que tiene un overhead,
// y con el rectángulo compartes el overhead entre varios pixeles
uint8_t pantallaCompararFrames(const Frame &anterior, const Frame &nuevo, RegionPantalla (&regiones)[PANTALLA_MAX_REGIONES])
    {
    uint8_t cantidad = 0;

    // Analiza fila a fila, y para cada fila, determina cual es la primera columna que cambia y la última para diseñar el rectángulo
    for (uint16_t fila = 0; fila < PANTALLA_ALTO; fila++)
        {
        uint16_t primera = 0;
        uint16_t ultima = 0;
        // Esta fila no tiene cambios (solo es una condicion solo que la funcion requiere muchos inputs)
        if (!columnasQueCambian(&anterior.pixeles[fila * PANTALLA_ANCHO], &nuevo.pixeles[fila * PANTALLA_ANCHO], primera, ultima))
            {
            continue;
            }

        // Ha habido cambios en esta fila
        RegionPantalla deEstaFila = {primera, fila, ultima, fila}; // Creamos un rectangulo de altura 1 para la fila
        // intentamos unirlo con algo
        if (cantidad > 0)
            {
        	// Aqui tenemos que decidir si lo unimos con otro rectángulo o creamos uno nuevo
        	// cogemos la ultima región que o se ha creado o se ha juntado
        	RegionPantalla &ultimaRegion = regiones[cantidad - 1];
            RegionPantalla juntas = ultimaRegion;

            // Miramos si la parte más a la izquierda del juntas está más a la derecha que la de esta fila, y si lo está, usamos la izquierda de esta fila
            if (deEstaFila.x0 < juntas.x0) { juntas.x0 = deEstaFila.x0; }
            // Miramos si la parte más a la derecha del juntas está más a la izquierda que la de esta fila, y si lo está, usamos la derecha de esta fila
            if (deEstaFila.x1 > juntas.x1) { juntas.x1 = deEstaFila.x1; }

            juntas.y1 = fila; // actualizamos la ultima fila
            // Hacemos una comparativa de costes de regiones, evaluamos el coste de juntarlas y de mantenerlas separadas
            uint32_t costeJuntas = areaRegion(juntas);
            // A esta suma se le mete una constante (a ojo) de cuanto cuesta hacer una region nueva (es una global arriba)
            uint32_t costeSeparadas = areaRegion(ultimaRegion) + areaRegion(deEstaFila) + PANTALLA_COSTE_REGION_NUEVA;

            // Si el coste de juntas es menor que el coste de separadas, o si nos hemos quedado sin regiones, las juntamos
            if (costeJuntas <= costeSeparadas || cantidad == PANTALLA_MAX_REGIONES)
                {
                ultimaRegion = juntas;
                continue;
                }
            }

        // En el caso de que no se haya juntado arriba lo metemos como rectangulo nuevo
        regiones[cantidad] = deEstaFila;
        cantidad++;
        }

    // Esto es un check para curarme en salud sobre cómo funciona DMA. El sistema manda un bloque contiguo de memoria, y puede haber rectángulos que no se estén tocando,
    // asi que lo copiamos a un buffer donde empaquetamos como tal los pixeles para que se puedan mandar sin problemas
    for (uint8_t i = 0; i < cantidad; i++)
        {
        if (areaRegion(regiones[i]) > PANTALLA_PIXELES_COPIA)
            {
            regiones[i].x0 = 0;
            regiones[i].x1 = PANTALLA_ANCHO - 1;
            }
        }
    return cantidad;
    }

// Funcion para liberar un frame y devolverselo al bucle
void pantallaFrameEnviado(Frame *frame)
    {
    devolverALibres(frame);
    }


// =====================================================================================================
// PARTE CON HARDWARE: el SPI2, el DMA y la tarea de la pantalla
// (pend) pasos 4, 5 y 6: todo lo de abajo
// =====================================================================================================

// (pend) NOTAS DE LAS PRUEBAS EN LA PLACA (2026-12-15), para acordarme. Lo mismo esta en la memoria de Claude (pantalla-pruebas-descartadas)
//  - OPTIMIZACION: con -O0 (el Debug por defecto de CubeIDE) dibujar la escena de prueba tardaba 13 ms por frame; con -O2, 2,1 ms (unas 6
//    veces menos). Se pone a nivel de PROYECTO: boton derecho en el proyecto > Properties > C/C++ Build > Settings > Optimization, en el
//    compilador de C++ y en el de C. Si se pone sobre un solo fichero (se me paso con app.cpp) no sirve de nada.
//  - FPS medidos con -O2 y SPI a 12 MHz: una forma pequeña moviendose ~264 fps; cambiar la pantalla ENTERA en cada frame ~36 fps (el limite
//    es el cable SPI: unos 27 ms por frame completo). Cuanto mas pequeño lo que cambia, mas fps.
//  - El tearing: ver las reglas de pantalla.hpp (junto a pantallaObtener). Lo que NO funciono (y por eso ya no esta en el codigo): bajar la
//    frecuencia de la pantalla (0x0F en la tabla de inicio), apagar la pantalla (0x28) mientras se manda cada frame (se pone en BLANCO y
//    parpadea), y no hay forma de leer el pin TE. Lo que SI: mandar solo lo que cambia (pantallaCompararFrames) y mover de 1 pixel en 1 pixel.
//  - La REJILLA/franjas en un gris liso: con la inversion 0xB4 = 0x07 salen franjas verticales y con 0x00 una rejilla mas fina (la que
//    he dejado). Cambiar VCOM (0xC5, probado de 0x04 a 0x1C, el mejor ~0x0B) y la frecuencia no la quitaron. Sin probar: las tablas de gamma,
//    los comandos de alimentacion y el formato de color de 18 bits. Si solo se ve en grises medios, no deberia importar en la mascota.

// ---- Pines ----
// Los de la prueba de cableado (2026-12-15), que funcionaron.
// SCK y MOSI son los del SPI2 (no se pueden cambiar a la ligera). CS, DC y RES pueden ser cualquier GPIO libre.
static GPIO_TypeDef *const PUERTO_SCK  = GPIOB;
static constexpr uint16_t PIN_SCK      = GPIO_PIN_13;     // pantalla: SCL
static GPIO_TypeDef *const PUERTO_MOSI = GPIOB;
static constexpr uint16_t PIN_MOSI     = GPIO_PIN_15;     // pantalla: SDA
static GPIO_TypeDef *const PUERTO_CS   = GPIOB;
static constexpr uint16_t PIN_CS       = GPIO_PIN_12;
static GPIO_TypeDef *const PUERTO_DC   = GPIOB;
static constexpr uint16_t PIN_DC       = GPIO_PIN_14;
static GPIO_TypeDef *const PUERTO_RES  = GPIOB;
static constexpr uint16_t PIN_RES      = GPIO_PIN_1;
static constexpr uint8_t FUNCION_ALTERNATIVA_SPI = GPIO_AF5_SPI2;
// (pend) paso 7: la retroiluminacion (BLK del modulo) va a PB7, que es la salida del canal 2 del TIM4. Si BLK sigue cableado a 3V todo
// funciona igual pero el brillo no se puede cambiar. OJO: antes de cablearlo mirar que PB7 no lo use otra cosa de la placa. Si hay que
// cambiar el pin, tiene que ser uno de TIM4 (PB6 canal 1, PB7 canal 2, PB8 canal 3, PB9 canal 4; PD12 a PD15 son los LEDs) y hay que
// cambiar tambien CANAL_LUZ
static GPIO_TypeDef *const PUERTO_BLK  = GPIOB;
static constexpr uint16_t PIN_BLK      = GPIO_PIN_7;
static constexpr uint32_t CANAL_LUZ    = TIM_CHANNEL_2;
static constexpr uint32_t FRECUENCIA_LUZ_HZ = 1000;   // frecuencia del PWM: por encima de lo que se nota a simple vista

// ---- Ajustes del SPI ----
// El SPI2 cuelga de APB1 a 24 MHz. Dividido entre 8 son 3 MHz, la velocidad de la prueba de cableado (un frame tarda ~110 ms).
// Para ir mas rapido se cambia el divisor: SPI_BAUDRATEPRESCALER_4 son 6 MHz y _2 son 12 MHz (un frame en ~27 ms).
// Subirlo poco a poco mirando la imagen: con cables largos de protoboard a mucha velocidad salen pixeles mal.
static constexpr uint32_t PRESCALER_SPI = SPI_BAUDRATEPRESCALER_2; // Puede estar en 4 o en 8 pero en 2 es más rapido
static constexpr uint32_t TIMEOUT_SPI_MS = 100;           // para los envios cortos (comandos y parametros)
static constexpr uint32_t TIMEOUT_ENVIO_FRAME_MS = 500;   // para un frame entero por DMA. Con margen de sobra a 3 MHz (~110 ms)

// Estos dos son globales con enlace C para que stm32f4xx_it.c (que es C) los pueda usar, como pasa con los de la IMU
extern "C"
    {
    SPI_HandleTypeDef hspiPantalla;
    DMA_HandleTypeDef hdmaPantallaTx;
    }

// El semaforo que la interrupcion "da" cuando el DMA ha acabado de mandar el frame, y la tarea espera a "tomar"
static StaticSemaphore_t semaforoEnvioMemoria;
static SemaphoreHandle_t semaforoEnvio = nullptr;
static volatile status_t resultadoEnvio = STATUS_ERROR;   // lo deja la interrupcion: STATUS_OK si todo fue bien

// Contadores y estado, para pantallaEstado(). Los escribe la tarea de la pantalla (menos el brillo) y se leen desde cualquier tarea;
// leer un numero de 32 bits es atomico en este chip, asi que no hace falta un candado para esto
static volatile uint32_t framesEnviados = 0;
static volatile uint32_t framesSinCambios = 0;
static volatile uint32_t framesDescartados = 0;
static volatile uint32_t erroresEnvio = 0;
static volatile uint32_t erroresSpi = 0;          // envios cortos (comandos) que han fallado
static volatile status_t ultimoError = STATUS_OK;
static volatile bool pantallaDormida = false;
static volatile uint8_t brilloPorcentaje = 100;   // el brillo pedido (si esta dormida, el real es 0 hasta despertar)

// ---------------------------------------------------------------------------------------------------
// PASO 4: SPI y pines, envios cortos bloqueantes, inicio de la pantalla
// ---------------------------------------------------------------------------------------------------

static void escribirPin(GPIO_TypeDef *puerto, uint16_t pin, bool nivel)
    {
    HAL_GPIO_WritePin(puerto, pin, nivel ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

// Se llama con false para saber que se está hablando con la pantalla, si cs está en high te ignora
static void seleccionarPantalla(bool seleccionada)
    {
    escribirPin(PUERTO_CS, PIN_CS, !seleccionada);
    }

// Espera que respeta RTOS. Solo se usa desde la tarea de la pantalla
static void esperarMs(uint32_t ms)
    {
    vTaskDelay(pdMS_TO_TICKS(ms));
    }

static void configurarSalida(GPIO_TypeDef *puerto, uint16_t pin)
    {
    GPIO_InitTypeDef g = {};
    g.Pin = pin;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(puerto, &g);
    }

// Pines y SPI2 en modo maestro, solo transmite, 8 bits por trama. true si ha ido bien

// Inicialización del spi para la pantalla.
static bool spiIniciar()
    {
    __HAL_RCC_GPIOB_CLK_ENABLE();    // Esto es porque he cogido pines del B si no lo cambio
    __HAL_RCC_SPI2_CLK_ENABLE(); // Encendemos el periferico de spi

    // Setup de los 5 pines que me salen de la pantalla, se empiezan en alto los 3
    // Inicializado
    configurarSalida(PUERTO_CS, PIN_CS);
    configurarSalida(PUERTO_DC, PIN_DC);
    configurarSalida(PUERTO_RES, PIN_RES);
    // Puesta en alto
    seleccionarPantalla(false); // cs lo tiramos con un helper que se llama mas veces
    escribirPin(PUERTO_DC, PIN_DC, true);
    escribirPin(PUERTO_RES, PIN_RES, true);

    // Config de los dos pines de spi
    GPIO_InitTypeDef g = {};
    g.Mode = GPIO_MODE_AF_PP; // para que curre con el periferico
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    g.Alternate = FUNCION_ALTERNATIVA_SPI; // Lo saco de datasheet es el modo 5
    g.Pin = PIN_SCK;
    HAL_GPIO_Init(PUERTO_SCK, &g);
    g.Pin = PIN_MOSI;
    HAL_GPIO_Init(PUERTO_MOSI, &g);

    // hspiPantalla es la estructura que define como tal a todo el spi y le metemos aqui las cosas
    hspiPantalla.Instance = SPI2; 						  // Direccion de los registros
    hspiPantalla.Init.Mode = SPI_MODE_MASTER;
    hspiPantalla.Init.Direction = SPI_DIRECTION_2LINES;   // Podría ser de un solo modo porque la pantalla no responde pero no molesta
    hspiPantalla.Init.DataSize = SPI_DATASIZE_8BIT;		  // aunque aqui salga a 8 bits los pixeles son 2 bytes asi que hay que unirlos (se ve mas adelante)
    // Temas de como se comporta el reloj
    hspiPantalla.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspiPantalla.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspiPantalla.Init.NSS = SPI_NSS_SOFT;                 // IMPORTANTE: Esto está para que cs lo toquemos a mano y no nos lo quite el periferico
    hspiPantalla.Init.BaudRatePrescaler = PRESCALER_SPI;  // La velocidad (Está en una global mas arriba)
    hspiPantalla.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspiPantalla.Init.TIMode = SPI_TIMODE_DISABLE;		  // cosas de Texas Instrument que hay que quitar no sé exactamente qué es
    // La pantalla no entiende crc asi que la quitamos para que no nos meta mas morralla en los datos
    hspiPantalla.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspiPantalla.Init.CRCPolynomial = 7;
    return HAL_SPI_Init(&hspiPantalla) == HAL_OK;
    }

// Manda unos pocos bytes y no vuelve hasta que han salido. Para comandos y parametros (el frame va por DMA)
static void enviarBytes(const uint8_t *datos, uint16_t cantidad)
    {
    if (HAL_SPI_Transmit(&hspiPantalla, const_cast<uint8_t *>(datos), cantidad, TIMEOUT_SPI_MS) != HAL_OK)
        {
        erroresSpi++;
        ultimoError = STATUS_ERROR;
        }
    }

// Para enviar un comando hay que poner el dc bajo primero, asi que esta funcion lo pone, tira el comando y lo vuelve a cambiar
static void enviarComando(uint8_t comando)
    {
    escribirPin(PUERTO_DC, PIN_DC, false);     // DC bajo: lo que viene es un comando
    seleccionarPantalla(true);
    enviarBytes(&comando, 1);
    seleccionarPantalla(false);
    }

// Para enviar un dato tienes que tener dc alto, asi que lo ponemos en alto datos y luego bajo
static void enviarDatos(const uint8_t *datos, uint16_t cantidad)
    {
    escribirPin(PUERTO_DC, PIN_DC, true);      // DC alto: lo que viene son datos
    seleccionarPantalla(true);
    enviarBytes(datos, cantidad);
    seleccionarPantalla(false);
    }

// La funcion de reinicio de la pantalla con la secuencia de inicio, corre solo una vez al principio
static void iniciarPanel()
    {
    escribirPin(PUERTO_RES, PIN_RES, true);
    esperarMs(10);
    escribirPin(PUERTO_RES, PIN_RES, false);   // El pulso que reinicia como tal
    esperarMs(20);
    escribirPin(PUERTO_RES, PIN_RES, true);
    esperarMs(150);                            // Porsiaca para que arranque bien

    // La parte que corre la estructura de bytes que está arriba y en el .hpp
    for (uint8_t i = 0; i < NUM_PASOS_INICIO_PANTALLA; i++)
        {
        const PasoInicioPantalla &paso = SECUENCIA_INICIO_PANTALLA[i];
        enviarComando(paso.comando);
        if (paso.numParametros > 0)
            {
            enviarDatos(paso.parametros, paso.numParametros);
            }
        esperarMs(paso.esperaMs);
        }
    }

// ---------------------------------------------------------------------------------------------------
// PASO 5: mandar un frame entero por DMA
// ---------------------------------------------------------------------------------------------------

// Stream y canal fijos por el chip: SPI2_TX es DMA1 stream 4, canal 0 (tabla "DMA1 request mapping" del manual)
#define DMA_STREAM_TX_PANTALLA   DMA1_Stream4
#define DMA_IRQ_TX_PANTALLA      DMA1_Stream4_IRQn
#define DMA_CANAL_TX_PANTALLA    DMA_CHANNEL_0

// Prepara el DMA y las interrupciones. true si ha ido bien. Hay que llamarla despues de spiIniciar
// Aqui se inicializa el tema del DMA, igual que en el IMU tocamos directamente la RAM para no bloquear mientras escribimos y que sea todo mas bonico y sin usar la CPU
static bool dmaIniciar()
    {
    __HAL_RCC_DMA1_CLK_ENABLE(); // El relooooj

    // Cuadrado de todos los parametros del DMA (esto está casi todo sacado de ejemplos no tocar a no ser que algo pete)
    // Nota, el stream y canal no son arbitrarios son los que dice el manual que son para spi2
    hdmaPantallaTx.Instance = DMA_STREAM_TX_PANTALLA;			// Stream 4
    hdmaPantallaTx.Init.Channel = DMA_CANAL_TX_PANTALLA;		// Canal 0

    // Cómo se comporta el DMA
    hdmaPantallaTx.Init.Direction = DMA_MEMORY_TO_PERIPH; 		// Flujo memoria -> periferico
    hdmaPantallaTx.Init.PeriphInc = DMA_PINC_DISABLE;			// Para que el destino no cambie
    hdmaPantallaTx.Init.MemInc = DMA_MINC_ENABLE;				// El origen SI cambia (cada pixel)
    // Halfword es 2 bytes, o 16 bits, que es lo que quiere la pantalla
    hdmaPantallaTx.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdmaPantallaTx.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdmaPantallaTx.Init.Mode = DMA_NORMAL; 						// El otro modo es circular pero este va y para que es lo que quiero
    hdmaPantallaTx.Init.Priority = DMA_PRIORITY_LOW;			// Esto da igual porque no se va a pegar con otros (el imu va a aparte)
    hdmaPantallaTx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;		// Se puede meter un fifo pero no vi exactamente qué te daba de beneficio asi que lo quito
    if (HAL_DMA_Init(&hdmaPantallaTx) != HAL_OK)
        {
        return false;
        }

    // Linkeamos el DMA con el spi para que sepa que es por donde tiene que transmitir
    __HAL_LINKDMA(&hspiPantalla, hdmatx, hdmaPantallaTx);

    // Las dos fuentes de aviso de cosas de la pantalla. Nota, el valor de prioridad es el 2o parametro, el 0 es parametro auxiliar y se ignora
    // EL aviso de que ha terminado de escribir
    HAL_NVIC_SetPriority(DMA_IRQ_TX_PANTALLA, IRQ_PRIO_SCREEN, 0);
    HAL_NVIC_EnableIRQ(DMA_IRQ_TX_PANTALLA);
    // El aviso de que algo ha petado en el spi
    HAL_NVIC_SetPriority(SPI2_IRQn, IRQ_PRIO_SCREEN, 0);    // los errores del SPI
    HAL_NVIC_EnableIRQ(SPI2_IRQn);
    return true;
    }


static_assert(SPI_DATASIZE_16BIT == SPI_CR1_DFF, "SPI_DATASIZE_16BIT deberia ser el bit DFF");
// El spi de datos de la pantalla va en 16 bits, pero el de comandos va en 8, esta funcion es para ir cambiando entre uno y otro, solo que hay que apagar
// el spi antes de hacerlo asi que hay que intentar no hacerlo mucho y nunca mid envio
static void fijarTamanoTrama(bool dieciseisBits)
    {
    __HAL_SPI_DISABLE(&hspiPantalla);
    hspiPantalla.Init.DataSize = dieciseisBits ? SPI_DATASIZE_16BIT : SPI_DATASIZE_8BIT;   // que HAL sepa en que modo esta
    MODIFY_REG(hspiPantalla.Instance->CR1, SPI_CR1_DFF, hspiPantalla.Init.DataSize);
    }

// El buffer donde se copian los rectangulos que no ocupan todo el ancho (4 KB). Solo lo usa la tarea de la pantalla
alignas(4) static Pixel copiaEnvio[PANTALLA_PIXELES_COPIA];

// Esta funcion es la que hace el envío de los datos del DMA a la pantalla. Es bloqueante para la tarea, pero como utiliza el periferico no bloquea
// la cpu asi que simplemente la tarea está parada y la cpu puede seguir haciendo cosas). Para el caso de que se envie todo el frame, el cuadrado es toda
// la pantalla y ya
// Aqui se desarrolla lo de los buffers que está explicado al final de pantallaCompararFrames()
static status_t enviarRectanguloDma(const Frame *frame, const RegionPantalla &region)
    {
    // Pequeña comprobación de que no he roto la geometria euclidiana ni los anchos de la pantalla
	if (region.x0 > region.x1 || region.y0 > region.y1 || region.x1 >= PANTALLA_ANCHO || region.y1 >= PANTALLA_ALTO)
        {
        return STATUS_ERROR;
        }
    uint32_t ancho = region.x1 - region.x0 + 1u;
    uint32_t alto = region.y1 - region.y0 + 1u;
    const Pixel *origen;

    // Si el ancho es igual que el ancho de la pantalla, no hay que ponerse a tocar cosas y se copia tal cual
    if (ancho == PANTALLA_ANCHO)
        {
        origen = &frame->pixeles[region.y0 * PANTALLA_ANCHO];
        }
    // En el caso de que no lo sea, hay que hacer cositas feas
    else
        {
    	// El buffer tiene un tamaño definido, y se comprueba que ese rectángulo no es más grande que el buffer (no salta casi nunca pero porsiaca)
        if (ancho * alto > PANTALLA_PIXELES_COPIA)
            {
            return STATUS_ERROR;
            }
        for (uint32_t fila = 0; fila < alto; fila++)
            {
        	// copiamos fila a fila los pixeles dentro de frame al buffer copiaEnvio
            memcpy(&copiaEnvio[fila * ancho], &frame->pixeles[(region.y0 + fila) * PANTALLA_ANCHO + region.x0], ancho * sizeof(Pixel));
            }
        origen = copiaEnvio; //actualizamos el origen con el buffer
        }

    // Preparamos para la pantalla la ventana que vamos a rellenar, para que sepa qué vamos a modificar. Los punteros de color que le mandamos van directos y el chip tiene
    // que saber dónde tiene que ir escribiendo las cosas, asi que computamos las filas y columnas de inicio y final para poner las cosas
    VentanaPantalla ventana;
    if (!calcularVentanaPantalla(region.x0, region.y0, region.x1, region.y1, ventana))
        {
        return STATUS_ERROR;
        }
    // Aqui escribimos las instrucciones que preparan al chip para dibujar
    enviarComando(CMD_FIJAR_COLUMNAS); 		// te voy a mandar un rango de columnas
    enviarDatos(ventana.columnas, 4);		// toma el rango de columnas
    enviarComando(CMD_FIJAR_FILAS);			// te voy a mandar un rango de filas
    enviarDatos(ventana.filas, 4);			// toma el rango de filas
    enviarComando(CMD_ESCRIBIR_MEMORIA);    // de ahora en adelante todo lo que te mande son pixeles

    // Preparacion de los pines y las cosas para empezar a mandar el dma
    escribirPin(PUERTO_DC, PIN_DC, true); 	// Ponemos dc en alto explicitamente para que sepa que le vamos a mandar datos
    seleccionarPantalla(true);
    fijarTamanoTrama(true);					// spi a 16 bits
    xSemaphoreTake(semaforoEnvio, 0);       // por si quedó algun aviso viejo de un envio anterior
    resultadoEnvio = STATUS_ERROR;
    status_t estado = STATUS_OK;

    // Envio como tal por HAL
    // Parametros de la función:
    // - por dónde se manda (&hspiPantalla)
    // - de donde coger las cosas (origen)
    // - Cuantos mandar (ancho * alto)
    if (HAL_SPI_Transmit_DMA(&hspiPantalla, reinterpret_cast<const uint8_t *>(origen),
                             static_cast<uint16_t>(ancho * alto)) != HAL_OK)
        {
        estado = STATUS_ERROR;
        }
    // con este if ponemos la tarea a dormir, el semaforo despierta cuando hay timeout o cuando se completa el envío
    else if (xSemaphoreTake(semaforoEnvio, pdMS_TO_TICKS(TIMEOUT_ENVIO_FRAME_MS)) != pdTRUE)
        {
        HAL_SPI_DMAStop(&hspiPantalla);       // si hay timeout corto el envio
        estado = STATUS_TIMEOUT;
        }
    else if (resultadoEnvio != STATUS_OK)
        {
        estado = STATUS_ERROR;
        }

    // Reset del spi
    seleccionarPantalla(false);
    fijarTamanoTrama(false);
    return estado;
    }

// Las llamadas que vienen de las interrupciones (las dispara interrupts/callbacks_hal.cpp)
void pantallaEnvioCompletoDesdeISR()
    {
    resultadoEnvio = STATUS_OK;
    BaseType_t despertarTareaMasPrioritaria = pdFALSE;
    xSemaphoreGiveFromISR(semaforoEnvio, &despertarTareaMasPrioritaria);
    portYIELD_FROM_ISR(despertarTareaMasPrioritaria);
    }

void pantallaErrorEnvioDesdeISR()
    {
    resultadoEnvio = STATUS_ERROR;
    BaseType_t despertarTareaMasPrioritaria = pdFALSE;
    xSemaphoreGiveFromISR(semaforoEnvio, &despertarTareaMasPrioritaria);
    portYIELD_FROM_ISR(despertarTareaMasPrioritaria);
    }

// ---------------------------------------------------------------------------------------------------
// PASO 7: retroiluminacion (PWM), reposo y estado
// ---------------------------------------------------------------------------------------------------

static TIM_HandleTypeDef htimLuz;
static uint32_t cuentaMaximaLuz = 0;     // el valor al que cuenta el temporizador antes de volver a empezar (sale de la frecuencia)
static volatile bool luzLista = false;   // true cuando el temporizador ya esta en marcha

// Pone el brillo real (0 a 100) en el temporizador: el tiempo que la señal esta alta en cada periodo
static void aplicarBrilloReal(uint8_t porcentaje)
    {
    if (!luzLista)
        {
        return;
        }
    // cuentaMaximaLuz + 1 es un periodo entero: con 100 % la señal esta alta siempre
    uint32_t pulso = (cuentaMaximaLuz + 1u) * porcentaje / 100u;
    __HAL_TIM_SET_COMPARE(&htimLuz, CANAL_LUZ, pulso);
    }

// El brillo que toca ahora: el pedido, o 0 si esta dormida
static void aplicarBrillo()
    {
    aplicarBrilloReal(pantallaDormida ? 0 : brilloPorcentaje);
    }

// Pone en marcha el PWM del TIM4 en el pin BLK. Se llama una vez desde la tarea de la pantalla. true si ha ido bien
static bool luzIniciar()
    {
    __HAL_RCC_GPIOB_CLK_ENABLE();    // PUERTO_BLK es el B (si se cambia, activar el reloj del otro puerto)
    __HAL_RCC_TIM4_CLK_ENABLE();

    GPIO_InitTypeDef g = {};
    g.Pin = PIN_BLK;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF2_TIM4;
    HAL_GPIO_Init(PUERTO_BLK, &g);

    // Los temporizadores de APB1 van al doble de la velocidad del bus cuando el divisor de APB1 no es 1
    uint32_t relojTemporizador = HAL_RCC_GetPCLK1Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
        {
        relojTemporizador *= 2u;
        }
    cuentaMaximaLuz = 1000000u / FRECUENCIA_LUZ_HZ - 1u;     // el contador va a 1 MHz: cada cuenta es 1 us

    htimLuz.Instance = TIM4;
    htimLuz.Init.Prescaler = relojTemporizador / 1000000u - 1u;
    htimLuz.Init.CounterMode = TIM_COUNTERMODE_UP;
    htimLuz.Init.Period = cuentaMaximaLuz;
    htimLuz.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htimLuz.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(&htimLuz) != HAL_OK)
        {
        return false;
        }
    TIM_OC_InitTypeDef canal = {};
    canal.OCMode = TIM_OCMODE_PWM1;
    canal.Pulse = 0;
    canal.OCPolarity = TIM_OCPOLARITY_HIGH;
    canal.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htimLuz, &canal, CANAL_LUZ) != HAL_OK ||
        HAL_TIM_PWM_Start(&htimLuz, CANAL_LUZ) != HAL_OK)
        {
        return false;
        }
    luzLista = true;
    aplicarBrillo();                 // el brillo que se hubiera pedido antes de que arrancase
    return true;
    }

status_t pantallaFijarRetroiluminacion(uint8_t porcentaje)
    {
    if (porcentaje > 100)
        {
        return STATUS_INVALID_ARG;
        }
    brilloPorcentaje = porcentaje;
    aplicarBrillo();                 // si el temporizador aun no esta listo no hace nada: se aplicara al arrancar
    return STATUS_OK;
    }

// Las peticiones de reposo: la app las deja aqui y la tarea de la pantalla las atiende, porque solo ella toca el SPI.
// 0 = ninguna, 1 = dormir, 2 = despertar. Si llegan dos seguidas gana la ultima
static volatile uint8_t peticionReposo = 0;
// true mientras hay un aviso (puntero nulo) esperando en la cola de envio: asi nunca hay mas de uno y nunca ocupa el sitio de un frame
static volatile bool avisoPendiente = false;

status_t pantallaDormir(bool activar)
    {
    if (colaEnvio == nullptr)
        {
        return STATUS_NOT_READY;
        }
    peticionReposo = activar ? 1 : 2;
    // Despertar a la tarea si esta esperando un frame. Primero la peticion y luego el aviso, y la tarea lo hace al reves (quita el aviso
    // y luego mira la peticion): asi no se pierde ninguna
    if (!avisoPendiente)
        {
        avisoPendiente = true;
        Frame *aviso = nullptr;
        if (xQueueSend(colaEnvio, &aviso, 0) != pdPASS)
            {
            avisoPendiente = false;   // no deberia pasar (hay un hueco reservado), pero la tarea la vera con el siguiente frame
            }
        }
    return STATUS_OK;
    }

static volatile bool forzarCompleto = false;    // lo pone la app, lo lee la tarea de la pantalla

void pantallaForzarCompleto(bool activar)
    {
    forzarCompleto = activar;
    }

EstadoPantalla pantallaEstado()
    {
    EstadoPantalla estado;
    estado.framesEnviados = framesEnviados;
    estado.framesSinCambios = framesSinCambios;
    estado.framesDescartados = framesDescartados;
    estado.erroresEnvio = erroresEnvio;
    estado.erroresComandos = erroresSpi;
    estado.ultimoError = ultimoError;
    estado.dormida = pantallaDormida;
    estado.retroiluminacion = brilloPorcentaje;
    return estado;
    }

// Duerme la pantalla: primero la luz (para que no se vea el blanco al apagar la imagen), luego la imagen y luego el chip.
// Despues de entrar en reposo el chip necesita 120 ms antes de poder volver a salir, y se esperan aqui para que un despertar seguido sea seguro
static void dormirPanel()
    {
    pantallaDormida = true;
    aplicarBrillo();                   // 0 mientras esta dormida
    enviarComando(CMD_PANTALLA_OFF);
    esperarMs(20);
    enviarComando(CMD_ENTRAR_REPOSO);
    esperarMs(120);
    }

// Despierta la pantalla: sale de reposo (120 ms), enciende la imagen y, por ultimo, la luz. La memoria del chip conserva la ultima imagen,
// asi que no se ve nada raro hasta que llega el siguiente frame
static void despertarPanel()
    {
    enviarComando(CMD_SALIR_REPOSO);
    esperarMs(120);
    enviarComando(CMD_PANTALLA_ON);
    esperarMs(20);
    pantallaDormida = false;
    aplicarBrillo();
    }

// ---------------------------------------------------------------------------------------------------
// PASO 6: la tarea de la pantalla
// ---------------------------------------------------------------------------------------------------

static constexpr uint32_t PILA_TAREA_PANTALLA_PALABRAS = 512;   // 2 KB: sobra, pero usa printf
static StackType_t pilaTareaPantalla[PILA_TAREA_PANTALLA_PALABRAS];
static StaticTask_t memoriaTareaPantalla;
static TaskHandle_t tareaPantallaHandle = nullptr;

// Esta funcion es la tarea como tal que corre en RTOS, y es donde se van a llamar el resto de cosas
static void tareaPantalla(void *)
    {
	// Antes de nada, arrancamos el SPI y el DMA y arrancamos la pantalla (dentro del if cuidao)
	bool pantallaViva = spiIniciar() && dmaIniciar();
    if (pantallaViva)
        {
    	iniciarPanel();
        printf("PANTALLA: iniciada (errores SPI al iniciar: %lu)\n", (unsigned long)erroresSpi);
        }
    else // algo ha fallado en el spi o el dma
        {
        ultimoError = STATUS_ERROR;
        printf("PANTALLA: ERROR al iniciar el SPI o el DMA, los frames se descartan\n");
        }
    if (!luzIniciar()) // Para el control del brillo. Ahora mismo va a petar siempre en la perforada porque tengo el pin en corto con 3.3v
        {
        ultimoError = STATUS_ERROR;
        printf("PANTALLA: ERROR al iniciar el PWM de la retroiluminacion (TIM4)\n");
        }

    bool pantallaDesactualizada = true;   // no sabemos que hay en la pantalla: el primer frame va entero,
    									  // si esto está en false se hace lo de refresh parcial (explicado en su seccion)

    // El ultimo frame que se mando. Es exactamente lo que hay en la pantalla, y se guarda para compararlo con el siguiente.
    // Mientras se guarda aqui la app no puede cogerlo: dibuja en el otro
    Frame *frameAnterior = nullptr;

    // Lo que va a pasar más allá de la inicialización
    for (;;)
        {
        // La tarea duerme aqui hasta que o llega un frame o salta un timeout
        Frame *frame = pantallaSiguienteParaEnviar(PANTALLA_SIN_LIMITE);
        if (frame == nullptr)
            {
            avisoPendiente = false;       // se quita el aviso ANTES de mirar la peticion (ver pantallaDormir)
            }

        // Peticiones de dormir o despertar.
        uint8_t peticion = peticionReposo;
        if (peticion != 0)
            {
            peticionReposo = 0;
            if (pantallaViva && peticion == 1 && !pantallaDormida)
                {
                if (frameAnterior != nullptr)
                    {
                    pantallaFrameEnviado(frameAnterior);   // dormida no se guarda ningun frame: la app no se puede quedar sin ellos
                    frameAnterior = nullptr;
                    }
                dormirPanel();
                }
            else if (pantallaViva && peticion == 2 && pantallaDormida)
                {
                despertarPanel();
                pantallaDesactualizada = true;             // el primer frame al despertar va entero
                }
            }

        if (frame == nullptr)
            {
            continue;
            }

        // Un paso por si algun frame ha llegado raro o se ha comido algo el código
        if (!pantallaViva || pantallaDormida)
            {
            framesDescartados++;
            pantallaFrameEnviado(frame);     // sin pantalla (o dormida) no se manda nada, pero la app no se queda sin frames
            continue;
            }

        // Selección de lo que hay que mandar, puede ser todo (si es primero o la pantalla está desactualizada) o
        // solo una parte en caso de acciones incrementales (está explicado en pantallaCompararFrames() como funciona)
        RegionPantalla regiones[PANTALLA_MAX_REGIONES];
        uint8_t numRegiones = 0; // Nos importa porque puede mandar refrescar varios rectangulos
        // Refresh de la pantalla entera
        if (forzarCompleto || pantallaDesactualizada || frameAnterior == nullptr)
            {
            regiones[0] = {0, 0, PANTALLA_ANCHO - 1, PANTALLA_ALTO - 1};
            numRegiones = 1;
            }
        // Refresh de secciones concretas
        else
            {
            numRegiones = pantallaCompararFrames(*frameAnterior, *frame, regiones);
            }

        // Hacemos el cambio del frame de referencia de frameAnterior y liberado a la queue colaLibres
        if (frameAnterior != nullptr)
            {
            pantallaFrameEnviado(frameAnterior);
            }
        frameAnterior = frame; // primer frame ever

        // ENVIO COMO TAL A LA PANTALLA
        // No ha cambiado nada
        if (numRegiones == 0)
            {
            framesSinCambios++;
            continue;
            }

        // Variables para luego conteos y demás
        uint32_t inicio = HAL_GetTick();
        status_t estado = STATUS_OK;
        uint32_t pixelesMandados = 0;
        // El bucle que va a mandar region a región
        for (uint8_t i = 0; i < numRegiones && estado == STATUS_OK; i++)
            {
            estado = enviarRectanguloDma(frame, regiones[i]); // el envío por dma, bloquea la tarea pero no la cpu
            pixelesMandados += areaRegion(regiones[i]);
            }
        if (estado == STATUS_OK)
            {
            pantallaDesactualizada = false;
            framesEnviados++;
            // check para los 5 primeros, esto se puede quitar pero me sirve para hacer pruebas
            if (framesEnviados <= 5)
                {
                printf("PANTALLA: frame %lu: %u rectangulos, %lu pixeles en %lu ms\n", (unsigned long)framesEnviados,
                       (unsigned)numRegiones, (unsigned long)pixelesMandados, (unsigned long)(HAL_GetTick() - inicio));
                }
            }
        // algo ha fallado al enviarlo a la pantalla, se obliga a hacer refresco entero y se queja el programa
        else
            {
            pantallaDesactualizada = true;
            erroresEnvio++;
            ultimoError = estado;
            if (erroresEnvio <= 3)
                {
                printf("PANTALLA: fallo al enviar un frame (estado %d)\n", (int)estado);
                }
            }
        }
    }


// Creacion de la tarea con el semaforo, se llama desde pantallaIniciar()
static status_t crearTareaPantalla()
    {
    semaforoEnvio = xSemaphoreCreateBinaryStatic(&semaforoEnvioMemoria);
    if (semaforoEnvio == nullptr)
        {
        return STATUS_ERROR;
        }
    tareaPantallaHandle = xTaskCreateStatic(tareaPantalla, "pantalla", PILA_TAREA_PANTALLA_PALABRAS, nullptr,
                                            TASK_PRIO_SCREEN, pilaTareaPantalla, &memoriaTareaPantalla);
    return (tareaPantallaHandle != nullptr) ? STATUS_OK : STATUS_ERROR;
    }
