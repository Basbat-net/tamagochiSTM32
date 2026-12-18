#include "imu.hpp"
#include <math.h>



// Sensibilidades segun el rango elegido en la secuencia de inicio (hoja de datos del MPU6050):
//   acelerometro a +-4 g      -> 8192 cuentas por g
//   giroscopio a +-500 grados/s -> 65.5 cuentas por grado/s
//   temperatura               -> grados = cuentas / 340 + 36.53
static constexpr float CUENTAS_POR_G = 8192.0f;
static constexpr float CUENTAS_POR_GRADO_S = 65.5f;

//   Los valores de la secuencia son decisiones mias, hay que revisarlos:
//   reset del chip, despertar con reloj del giroscopio X, filtro paso bajo ~20 Hz,
//   giroscopio +-500 grados/s, acelerometro +-4 g, y SMPLRT_DIV a 0 (el chip muestrea a 1 kHz, nosotros leemos a 50 Hz)
//   Nota: esto está puesto en una lista en vez de código porque hay que llamar a hex y cosas y así lo veo mejor
const EscrituraInicioImu SECUENCIA_INICIO_IMU[NUM_ESCRITURAS_INICIO_IMU] =
    {
    {REG_PWR_MGMT_1,   0x80, 100},    // reset del dispositivo, hay que esperar a que termine
    {REG_PWR_MGMT_1,   0x01, 10},     // sale del sueno y usa el giroscopio X como reloj
    {REG_SMPLRT_DIV,   0x00, 0},
    {REG_CONFIG,       0x04, 0},      // filtro paso bajo digital a ~20 Hz
    {REG_GYRO_CONFIG,  0x08, 0},      // +-500 grados/s
    {REG_ACCEL_CONFIG, 0x08, 0}       // +-4 g
    };

// Junta dos bytes (el alto primero) en un entero con signo
// Se que es una funcion de una sola linea pero queda más bonito así y se usa varias veces
static int16_t juntarBytes(uint8_t alto, uint8_t bajo)
    {
    return static_cast<int16_t>((static_cast<uint16_t>(alto) << 8) | bajo);
    }

// Va en dos bytes, simplemente junta los dos en una sola medida y ya
void decodificarRafagaImu(const uint8_t datos[LONGITUD_RAFAGA_IMU], MuestraCrudaImu &cruda)
    {
    cruda.acelX       = juntarBytes(datos[0],  datos[1]);
    cruda.acelY       = juntarBytes(datos[2],  datos[3]);
    cruda.acelZ       = juntarBytes(datos[4],  datos[5]);
    cruda.temperatura = juntarBytes(datos[6],  datos[7]);
    cruda.giroX       = juntarBytes(datos[8],  datos[9]);
    cruda.giroY       = juntarBytes(datos[10], datos[11]);
    cruda.giroZ       = juntarBytes(datos[12], datos[13]);
    }

// Pasa los datos de bytes a medidas como tal
MuestraFisicaImu convertirMuestraImu(const MuestraCrudaImu &cruda)
    {
    MuestraFisicaImu fisica;
    fisica.acelX = cruda.acelX / CUENTAS_POR_G;
    fisica.acelY = cruda.acelY / CUENTAS_POR_G;
    fisica.acelZ = cruda.acelZ / CUENTAS_POR_G;
    fisica.giroX = cruda.giroX / CUENTAS_POR_GRADO_S;
    fisica.giroY = cruda.giroY / CUENTAS_POR_GRADO_S;
    fisica.giroZ = cruda.giroZ / CUENTAS_POR_GRADO_S;
    fisica.tempC = cruda.temperatura / 340.0f + 36.53f;
    return fisica;
    }


// ---- Filtro de orientacion ----

// El acelerómetro funciona de manera incremental, no te dice directamente donde estás, asi que esta parte
// Te lo saca usando la gravedad de referencia

// Cuanto se fia del giroscopio frente al acelerometro en cada muestra
// He puesto los valores un poco a ojo pero no necesitamos precisión asi que sirven
static constexpr float PESO_GIROSCOPIO = 0.98f;
static constexpr float GRADOS_POR_RADIAN = 57.2957795f;

// Nota: Los nombres me los sé en inglés y he usado las traducciones de aviacion porque quedan cultas,
// pero son cabeceo -> pitch y alabeo -> roll. Son palabras que saberse para un crucigrama eso sí
void FiltroOrientacion::iniciar()
    {
    cabeceo = 0.0f; // pitch
    alabeo = 0.0f; // roll
    inicializado = false;
    }

void FiltroOrientacion::actualizar(const MuestraFisicaImu &muestra, float dtSegundos)
    {

    // Los angulos que da el acelerometro por si solo, mirando hacia donde cae la gravedad
	// Nota: Aqui usa mates que he sacado directamente de internet, asumir que las expresiones tienen sentido y ya
	float alabeoAcel = atan2f(muestra.acelY, muestra.acelZ) * GRADOS_POR_RADIAN;
    float cabeceoAcel = atan2f(-muestra.acelX, sqrtf(muestra.acelY * muestra.acelY + muestra.acelZ * muestra.acelZ))
                        * GRADOS_POR_RADIAN;

    // Para empezar no sabes cual asi quqe pillas las primeras y ya (si lo arrancas moviendose posiblemente se joda)
    if (!inicializado)
        {
        alabeo = alabeoAcel;
        cabeceo = cabeceoAcel;
        inicializado = true;
        return;
        }

    // Esto es una manera de compensar las fortalezas de ambos sensores aplicando un filtro de Kalman calibrado a ojimetro,
    // el giroscopio va bien para giros rápidos pero tiene drift, y el acelerómetro no se desvía pero dado que es un chip tipico
    // no es excesivamente fiable, asi que he usado el giroscopo con mas confianza para cortos y menos para larga y viceversa
    alabeo = PESO_GIROSCOPIO * (alabeo + muestra.giroX * dtSegundos) + (1.0f - PESO_GIROSCOPIO) * alabeoAcel;
    cabeceo = PESO_GIROSCOPIO * (cabeceo + muestra.giroY * dtSegundos) + (1.0f - PESO_GIROSCOPIO) * cabeceoAcel;
    }


// ---- Detector de pasos ----
// Sistema de conteo de pasos para el juego de ejercicio del tamagochi

// Una vez más, valores calibrados a ojimetro para los valores de los pasos, no creo que sea excesivamente importante tenerlos
// perfectos dado la naturaleza de los jueguitos pero estos approx funcionan
static constexpr float UMBRAL_MINIMO_G = 0.12f;          // por debajo de esto no se cuenta nada (reposo ~0.01 g)
static constexpr float FRACCION_DE_ENVOLVENTE = 0.45f;   // el umbral es una fraccion del pico reciente
static constexpr float DECAIMIENTO_ENVOLVENTE = 0.96f;   // decae rapido para detectar pasos suaves tras uno fuerte
static constexpr uint32_t INTERVALO_MINIMO_MS = 280;     // dos pasos no pueden estar mas cerca (~3.5 pasos/s max)
static constexpr uint32_t INTERVALO_MAXIMO_MS = 2500;    // si pasa mas tiempo, empieza nueva racha
static constexpr uint8_t PASOS_SEGUIDOS_PARA_CAMINAR = 1; // cuenta desde el primer paso real (vital para el laberinto)

// El "constructor" de la clase, pone todo a 0 y ya no tiene más
void DetectorPasos::iniciar()
    {
    pasos = 0;
    for (uint8_t i = 0; i < VENTANA_MEDIA_PASOS; i++)
        {
        ventana[i] = 0.0f;
        }
    indiceVentana = 0;
    sumaVentana = 0.0f;
    envolvente = 0.0f;
    senalAnterior = 0.0f;
    tiempoUltimoPasoMs = 0;
    hayUltimoPaso = false;
    pasosSeguidos = 0;
    caminando = false;
    gravedadBase = 1.0f;
    gravedadLista = false;
    }

// explicativo
void DetectorPasos::reiniciarPasos()
    {
    pasos = 0;
    }

// La función que como tal hace la funcionalidad
void DetectorPasos::actualizar(const MuestraFisicaImu &muestra, uint32_t tiempoMs)
    {
    // Magnitud total del acelerometro. Se resta una linea base lenta (gravedadBase) en vez de 1.0f fijo
    // para que un offset de calibracion del MPU6050 (ej. 0.92 g o 1.10 g en reposo) no bloquee los pasos.
    float magnitud = sqrtf(muestra.acelX * muestra.acelX + muestra.acelY * muestra.acelY + muestra.acelZ * muestra.acelZ);
    if (!gravedadLista)
        {
        gravedadBase = magnitud;
        gravedadLista = true;
        }
    else
        {
        gravedadBase = 0.985f * gravedadBase + 0.015f * magnitud;
        }
    float exceso = magnitud - gravedadBase;

    // El calculo de los valores que va a tratar el resto de la funcion, vamos a usar una media movil
    // que funciona a través de un pseudo FIFO
    // Calcula la suma de la ventana quitando el ultimo y metiendo este
    sumaVentana = sumaVentana - ventana[indiceVentana] + exceso;
    // Reemplaza el mas antiguo
    ventana[indiceVentana] = exceso;
    // Mates modulares para guardar el siguiente dato que hay que cambiar
    indiceVentana = (indiceVentana + 1) % VENTANA_MEDIA_PASOS;
    // calculo del valor
    float mediaMovil = sumaVentana / VENTANA_MEDIA_PASOS;

    // Aqui vamos a hacer una envolvente para poder pillar picos, el valor de la envolvente cambia segun el
    // valor del decay que hemos definido antes una vez más a ojo
    envolvente = envolvente * DECAIMIENTO_ENVOLVENTE;
    // Si ha habido un valor fuerte la media está por encima de la envolvente asi que se reescribe como nuevo pico
    if (mediaMovil > envolvente)
        {
        envolvente = mediaMovil;
        }
    // del valor de la envolvente le sacamos una fraccion para determinar un umbral, como si fuese una barra que saltar
    float umbral = FRACCION_DE_ENVOLVENTE * envolvente;
    if (umbral < UMBRAL_MINIMO_G)
        {
        umbral = UMBRAL_MINIMO_G;
        }

    // compara la señal anterior con el umbral, y si el valor anterior estaba por debajo y este por arriba, ha habido un paso
    bool cruce = (senalAnterior < umbral) && (mediaMovil >= umbral);
    senalAnterior = mediaMovil;
    if (!cruce)
        {
    	// Si no hay sale
    	return;
        }

    // pequeña corrección de pruebas para asumir que los pasos no son instantaneos y compensa cruces muy cercanos
    if (hayUltimoPaso && (tiempoMs - tiempoUltimoPasoMs) < INTERVALO_MINIMO_MS)
        {
        return;
        }
    // si no ha saltado el ultimo trigger, se empieza una nueva racha
    if (!hayUltimoPaso || (tiempoMs - tiempoUltimoPasoMs) > INTERVALO_MAXIMO_MS)
        {
        pasosSeguidos = 1;
        caminando = false;
        }
    else
        {
        pasosSeguidos++;
        }
    tiempoUltimoPasoMs = tiempoMs;
    hayUltimoPaso = true;

    // ignoramos el primer valor para omitir pequeñas señales de ruido, solo se cuenta si andas mas de un paso
    if (caminando)
        {
        pasos++;
        }
    else if (pasosSeguidos >= PASOS_SEGUIDOS_PARA_CAMINAR)
        {
        caminando = true;
        pasos += pasosSeguidos;
        }
    }


// ---- Acceso al sensor por I2C ----
// La comunicación como tal desde la stm a la IMU

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"                  // (pend) paso 5
#include "common/compartido.hpp"      // (pend) paso 7: Compartido<T>
#include "rtos/prioridades.h"  // (pend) paso 5
#include <stdio.h>

// Son los ajustes para que funcione el i2c, hay que comprobarlos contra el cableado real y la placa.
// Todo lo que depende de los pines esta en estas lineas.

#define I2C_IMU                 I2C3
#define I2C_IMU_RELOJ_ACTIVAR() __HAL_RCC_I2C3_CLK_ENABLE()

// AJUSTES DE LOS PINES

// configs para sda
static GPIO_TypeDef *const PUERTO_SCL = GPIOA;
static constexpr uint16_t PIN_SCL = GPIO_PIN_8;
// configs para scl
static GPIO_TypeDef *const PUERTO_SDA = GPIOB;   // PC9 estaba forzado a 0 por la placa, se usa PB4
static constexpr uint16_t PIN_SDA = GPIO_PIN_4;
// Para que los pines trabajen con I2C y no con más cosas
// Cada pin tiene su propia funcion alternativa: PA8 (SCL) es AF4, PB4 (SDA) es AF9
static constexpr uint8_t FUNCION_ALTERNATIVA_SCL = GPIO_AF4_I2C3;
static constexpr uint8_t FUNCION_ALTERNATIVA_SDA = GPIO_AF9_I2C3;


// ajustes para lo que es la comunicación como tal
// 100 kHz es mucho mas estable en protoboard/cables largos que 400 kHz (14 bytes tardan solo ~1.5 ms a 50 Hz)
static constexpr uint32_t VELOCIDAD_I2C_HZ = 100000;
static constexpr uint32_t TIMEOUT_I2C_MS = 15;

// (pend) paso 5: ahora son globales con enlace C para que stm32f4xx_it.c (que es C) los pueda usar, como htim10
extern "C"
    {
    I2C_HandleTypeDef hi2cImu; // La estructura de HAL para el bloque de I2C
    DMA_HandleTypeDef hdmaImuRx;   // (pend) El DMA que recibe
    }

// Traducciones de los errores de Hal a errores de I2C
static status_t estadoDeHal(HAL_StatusTypeDef resultado)
    {
    switch (resultado)
        {
        case HAL_OK:
            return STATUS_OK;
        case HAL_BUSY:
            return STATUS_BUSY;
        case HAL_TIMEOUT:
            return STATUS_TIMEOUT;
        default:
            // Un NACK (nadie contesta en esa direccion) llega como HAL_ERROR con el flag AF
            return (hi2cImu.ErrorCode & HAL_I2C_ERROR_AF) ? STATUS_NO_DEVICE : STATUS_ERROR;
        }
    }

// Espera: si el scheduler ya esta en marcha deja correr a las demas tareas, y si no, espera con el tick de HAL
// Esto es una manera de esperar que respeta RTOS,
static void esperarMs(uint32_t ms)
    {
    if (ms == 0)
        {
        return;
        }
    // Pregunta a RTOS si el scheduler está corriendo
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
        {
        vTaskDelay(pdMS_TO_TICKS(ms));
        }
    // si no lo está delay clasico y ya
    else
        {
        HAL_Delay(ms);
        }
    }

// (pend) paso 5: el DMA que recibe los bytes del I2C sin que la CPU tenga que esperarlos
// Estas dos lineas dependen de que el I2C sea el I2C3 (si se cambia, cambian tambien)
#define IRQ_I2C_EVENTO  I2C3_EV_IRQn
#define IRQ_I2C_ERROR   I2C3_ER_IRQn
// Stream y canal fijos por el chip: I2C3_RX es DMA1 stream 2, canal 3 (tabla "DMA1 request mapping" del manual)
#define DMA_STREAM_RX_IMU   DMA1_Stream2
#define DMA_IRQ_RX_IMU      DMA1_Stream2_IRQn
#define DMA_CANAL_RX_IMU    DMA_CHANNEL_3

// (pend) El semaforo que la interrupcion "da" cuando la lectura DMA termina, y la tarea espera a "tomar"
static StaticSemaphore_t semaforoDmaMemoria;
static SemaphoreHandle_t semaforoDma = nullptr;

// (pend) Prepara el DMA, las interrupciones del I2C y el semaforo. Se puede llamar mas de una vez.
static status_t dmaIniciar()
    {
    __HAL_RCC_DMA1_CLK_ENABLE();

    hdmaImuRx.Instance = DMA_STREAM_RX_IMU;
    hdmaImuRx.Init.Channel = DMA_CANAL_RX_IMU;
    hdmaImuRx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdmaImuRx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdmaImuRx.Init.MemInc = DMA_MINC_ENABLE;
    hdmaImuRx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdmaImuRx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdmaImuRx.Init.Mode = DMA_NORMAL;
    hdmaImuRx.Init.Priority = DMA_PRIORITY_LOW;
    hdmaImuRx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdmaImuRx) != HAL_OK)
        {
        return STATUS_ERROR;
        }
    // Le dice al handle del I2C que este DMA es el suyo para recibir
    __HAL_LINKDMA(&hi2cImu, hdmarx, hdmaImuRx);

    // Las tres interrupciones con prioridad >= 5 porque llaman a funciones de RTOS
    HAL_NVIC_SetPriority(DMA_IRQ_RX_IMU, IRQ_PRIO_IMU, 0);
    HAL_NVIC_EnableIRQ(DMA_IRQ_RX_IMU);
    HAL_NVIC_SetPriority(IRQ_I2C_EVENTO, IRQ_PRIO_IMU, 0);
    HAL_NVIC_EnableIRQ(IRQ_I2C_EVENTO);
    HAL_NVIC_SetPriority(IRQ_I2C_ERROR, IRQ_PRIO_IMU, 0);
    HAL_NVIC_EnableIRQ(IRQ_I2C_ERROR);

    if (semaforoDma == nullptr)
        {
        semaforoDma = xSemaphoreCreateBinaryStatic(&semaforoDmaMemoria);
        }
    return STATUS_OK;
    }

// Función para arrancar todas las partes del I2C
static status_t i2cIniciar()
    {

	// Inicializa los relojes para los puertos de I2C
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitTypeDef pin = {};
    pin.Mode = GPIO_MODE_AF_OD; // Lo pongo a open drain para que no puedan pullear a cosas que no sea 0
    pin.Pull = GPIO_PULLUP;
    pin.Speed = GPIO_SPEED_FREQ_VERY_HIGH; // que vaya rapido fium

    // La inicialización de los pines como tal
    pin.Pin = PIN_SCL;
    pin.Alternate = FUNCION_ALTERNATIVA_SCL; // Para linkear con I2C
    HAL_GPIO_Init(PUERTO_SCL, &pin);
    pin.Pin = PIN_SDA;
    pin.Alternate = FUNCION_ALTERNATIVA_SDA;
    HAL_GPIO_Init(PUERTO_SDA, &pin);

    // Inicialización de i2c con sus parámetros
    I2C_IMU_RELOJ_ACTIVAR(); // El reloj
    hi2cImu.Instance = I2C_IMU;
    hi2cImu.Init.ClockSpeed = VELOCIDAD_I2C_HZ;
    hi2cImu.Init.DutyCycle = I2C_DUTYCYCLE_2; // Es el modo que se usa siempre

    // Settings para que esta placa solo actue como maestro y nunca de esclavo
    hi2cImu.Init.OwnAddress1 = 0;
    hi2cImu.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT; // Esto para el tamaño del adress
    hi2cImu.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2cImu.Init.OwnAddress2 = 0;
    hi2cImu.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2cImu.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE; // Para que el sensor te pueda pedir mas tiempo si lo necesita (está solo asi que da igual)
    if (HAL_I2C_Init(&hi2cImu) != HAL_OK)
        {
        return STATUS_ERROR;
        }
    return dmaIniciar();   // (pend) paso 5
    }


// HAL espera la direccion de 7 bits desplazada un bit a la izquierda.
// Se auto-detecta 0x68 (AD0 a GND) o 0x69 (AD0 a VCC) al iniciar el sensor.
static uint16_t direccionHalActiva = static_cast<uint16_t>(DIRECCION_I2C_IMU << 1);

// Estas dos funciones son para el inicio y son bloqueantes y pueden ser interrupciones por RTOS, pero son para el principio asi que debería dar igual
static status_t escribirRegistroImu(uint8_t registro, uint8_t valor)
    {
    return estadoDeHal(HAL_I2C_Mem_Write(&hi2cImu, direccionHalActiva, registro, I2C_MEMADD_SIZE_8BIT,
                                         &valor, 1, TIMEOUT_I2C_MS));
    }
static status_t leerRegistrosImu(uint8_t registro, uint8_t *destino, uint16_t cantidad)
    {
    return estadoDeHal(HAL_I2C_Mem_Read(&hi2cImu, direccionHalActiva, registro, I2C_MEMADD_SIZE_8BIT,
                                        destino, cantidad, TIMEOUT_I2C_MS));
    }

status_t imuIniciarSensor(uint8_t *quienSoy)
    {

	// Inicia i2c con la funcion de arriba
    status_t estado = i2cIniciar();
    if (estado != STATUS_OK)
        {
        return estado;
        }

    // Prueba primero 0x68 (AD0=GND) y, si no contesta, 0x69 (AD0=VCC)
    uint8_t identidad = 0;
    direccionHalActiva = static_cast<uint16_t>(0x68u << 1);
    estado = leerRegistrosImu(REG_WHO_AM_I, &identidad, 1);
    if (estado != STATUS_OK)
        {
        direccionHalActiva = static_cast<uint16_t>(0x69u << 1);
        estado = leerRegistrosImu(REG_WHO_AM_I, &identidad, 1);
        if (estado != STATUS_OK)
            {
            direccionHalActiva = static_cast<uint16_t>(DIRECCION_I2C_IMU << 1);
            return estado;
            }
        }
    if (quienSoy != nullptr)
        {
    	// Esto es por si el imu intenta preguntar quien es el maestro (puede que no haga falta pero para el curso de PCBs puede servir)
        *quienSoy = identidad;
        }
    if (identidad != QUIEN_SOY_ESPERADO)
        {
    	// Check en terminal por si el whoami devuelve raro o no el esperado
    	printf("IMU: WHO_AM_I = 0x%02X, se esperaba 0x%02X. Sigo igualmente.\n", identidad, QUIEN_SOY_ESPERADO);
        }

    // Aqui se manda la configuración que está declarada arriba
    for (uint8_t i = 0; i < NUM_ESCRITURAS_INICIO_IMU; i++)
        {
        estado = escribirRegistroImu(SECUENCIA_INICIO_IMU[i].registro, SECUENCIA_INICIO_IMU[i].valor);
        if (estado != STATUS_OK)
            {
            return estado;
            }
        esperarMs(SECUENCIA_INICIO_IMU[i].esperaMs);
        }
    return STATUS_OK;
    }

// Esto es un check de valores que se hace solo al principio para comprobar que todo está bien nada mas arrancar
status_t imuLeerMuestraBloqueante(MuestraFisicaImu *salida)
    {
    if (salida == nullptr)
        {
        return STATUS_INVALID_ARG;
        }
    uint8_t rafaga[LONGITUD_RAFAGA_IMU];
    status_t estado = leerRegistrosImu(REG_ACCEL_XOUT_H, rafaga, LONGITUD_RAFAGA_IMU);
    if (estado != STATUS_OK)
        {
        return estado;
        }
    MuestraCrudaImu cruda;
    decodificarRafagaImu(rafaga, cruda);
    *salida = convertirMuestraImu(cruda);
    return STATUS_OK;
    }


// ---- Lectura por DMA y recuperacion del bus ----
// En esta sección, se verá que las funciones de lectura están duplicadas respecto a la inicialización, y esto tiene un motivo. La lectura directa cómo se hace arriba
// bloquea la cpu porque tiene que mover los bytes a mano y con cosas asíncronas como las tenemos aquí eso puede ocasionar problemas. Por ello, para las mediciones como
// tal se va a usar DMA o acceso directo a la memoria, leyendo directamente de la RAM que aloca el chip de DMA que lleva el sensor para facilitarnos la vida y que
// funcione más rápido y se adapte al sistema mejor

// Parametros para esta parte el especifico
static constexpr uint32_t TIMEOUT_DMA_MS = 10;   // a 100 kHz la rafaga de 14 bytes tarda ~1.5 ms
static constexpr uint8_t PULSOS_RECUPERACION = 9;  // un byte (8 bits) mas el ack

// Lo que dijo la interrupcion al terminar
static volatile status_t resultadoDma = STATUS_ERROR; // esto debería estar a STATUS_OK si todo va bien

// Medio periodo de un reloj de 100 kHz: la velocidad lenta y segura para soltar el bus
static constexpr uint32_t PAUSA_BUS_US = 5;

// (pend) paso 6: estas dos lineas ahora estan en una funcion porque tambien las usa el temporizador de muestreo
static void contadorCiclosEncender()
    {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   // enciende el bloque DWT (no hace nada si ya estaba)
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;              // enciende el contador
    }

// Pausa de unos ciclos de reloj por si hay que recuperar el bus por lo que sea
static void pausaBus()
    {
    contadorCiclosEncender();

    uint32_t inicio = DWT->CYCCNT;
    uint32_t ciclos = (SystemCoreClock / 1000000) * PAUSA_BUS_US;
    while ((DWT->CYCCNT - inicio) < ciclos)   // la resta sin signo funciona aunque el contador de la vuelta
        {
        }
    }

// Desbloquea el bus si el sensor se ha quedado agarrando SDA a media transferencia, y reinicia el I2C
status_t imuRecuperarBus()
    {

	// Mata todo
    HAL_DMA_Abort(&hdmaImuRx);
    HAL_I2C_DeInit(&hi2cImu);

    // Los dos pines pasan a ser GPIO normales para mover el reloj a mano
    // Volvemos a poner los pines como gpios normales para ponerlos a high y liberar SDA desde el maestro
    // si SDA sigue en low, significa que el sensor lo está tirando y hay que reinciar
    GPIO_InitTypeDef pin = {};
    pin.Mode = GPIO_MODE_OUTPUT_OD;
    pin.Pull = GPIO_PULLUP;
    pin.Speed = GPIO_SPEED_FREQ_LOW;
    pin.Pin = PIN_SCL;
    HAL_GPIO_Init(PUERTO_SCL, &pin);
    pin.Pin = PIN_SDA;
    HAL_GPIO_Init(PUERTO_SDA, &pin);
    HAL_GPIO_WritePin(PUERTO_SDA, PIN_SDA, GPIO_PIN_SET);
    HAL_GPIO_WritePin(PUERTO_SCL, PIN_SCL, GPIO_PIN_SET);
    pausaBus();

    // Pulsamos hasta 9 ciclos para no dejar bytes a medias y luego soltamos SDA como he puesto arriba
    for (uint8_t i = 0; i < PULSOS_RECUPERACION && HAL_GPIO_ReadPin(PUERTO_SDA, PIN_SDA) == GPIO_PIN_RESET; i++)
        {
        HAL_GPIO_WritePin(PUERTO_SCL, PIN_SCL, GPIO_PIN_RESET);
        pausaBus();
        HAL_GPIO_WritePin(PUERTO_SCL, PIN_SCL, GPIO_PIN_SET);
        pausaBus();
        }

    // Hacemos un check para intentar ver si el sensor me ha liberado SDA, si lo ha hecho le dejamos en reposo y ya
    // Subiendo SDA con SCL en alto
    bool liberado = (HAL_GPIO_ReadPin(PUERTO_SDA, PIN_SDA) == GPIO_PIN_SET);
    if (liberado)
        {
        HAL_GPIO_WritePin(PUERTO_SDA, PIN_SDA, GPIO_PIN_RESET);
        pausaBus();
        HAL_GPIO_WritePin(PUERTO_SDA, PIN_SDA, GPIO_PIN_SET);
        pausaBus();
        }

    // Reiniciamos el i2c de cero
    status_t estado = i2cIniciar();
    if (estado != STATUS_OK)
        {
        return estado;
        }

    // Si está pillado todavía, hay que quitar la alimentacion asi que el programa se queja
    return liberado ? STATUS_OK : STATUS_ERROR;
    }

// Arranca la lectura del Dma. Como he puesto antes, arranca la lectura y se va, los valores vuelven solos
status_t imuLecturaDmaArrancar(uint8_t *destino)
    {
    if (destino == nullptr)
        {
        return STATUS_INVALID_ARG;
        }
    if (semaforoDma == nullptr)
        {
        return STATUS_NOT_READY;   // todavia no se ha llamado a imuIniciarSensor
        }

    // Liberamos el semaforo de Dma
    xSemaphoreTake(semaforoDma, 0);
    resultadoDma = STATUS_ERROR;

    // Esta es la llamada como tal que empieza la lectura sin bloquear
    HAL_StatusTypeDef resultado = HAL_I2C_Mem_Read_DMA(&hi2cImu, direccionHalActiva, REG_ACCEL_XOUT_H,
                                                       I2C_MEMADD_SIZE_8BIT, destino, LONGITUD_RAFAGA_IMU);
    if (resultado != HAL_OK)
        {
    	// Si no es ok es que algo va mal y intentamos recuperar el bus
    	status_t estado = estadoDeHal(resultado);
        imuRecuperarBus();
        return estado;
        }
    return STATUS_OK;
    }

// Una vez que se ha empezado la lectura, agarras el semáforo y duermes la tarea hasta que se libera y lo sueltas
status_t imuLecturaDmaEsperar()
    {

	// Check de si está inicializado el semaforo
    if (semaforoDma == nullptr)
        {
        return STATUS_NOT_READY;
        }

    // La tarea se duerme aqui hasta que la interrupcion de fin de DMA da el semaforo (o pasa el timeout)
    if (xSemaphoreTake(semaforoDma, pdMS_TO_TICKS(TIMEOUT_DMA_MS)) != pdTRUE)
        {
        imuRecuperarBus();
        return STATUS_TIMEOUT;
        }
    if (resultadoDma != STATUS_OK)
        {
        status_t estado = resultadoDma;
        imuRecuperarBus();
        return estado;
        }
    return STATUS_OK;
    }

// Las llamadas que vienen de las interrupciones (las dispara callbacks_hal.cpp)
void imuLecturaCompletaDesdeISR()
    {
    resultadoDma = STATUS_OK;
    BaseType_t despertarTareaMasPrioritaria = pdFALSE;
    xSemaphoreGiveFromISR(semaforoDma, &despertarTareaMasPrioritaria);
    portYIELD_FROM_ISR(despertarTareaMasPrioritaria);
    }

void imuErrorBusDesdeISR()
    {
    resultadoDma = estadoDeHal(HAL_ERROR);   // distingue "no contesta nadie" de un error general
    BaseType_t despertarTareaMasPrioritaria = pdFALSE;
    xSemaphoreGiveFromISR(semaforoDma, &despertarTareaMasPrioritaria);
    portYIELD_FROM_ISR(despertarTareaMasPrioritaria);
    }


// ---- Temporizador de muestreo (50 Hz) ----
// Para este timer vamos a usar el TIM9

// Dato arbitrario para frecuencia de muestreo (No cambiar sin probar primero hay cosas con timings que se pueden romper)
static constexpr uint32_t FRECUENCIA_MUESTREO_HZ = 50;

// El handle del timer que marca cuando toca una muestra (extern "C" para que lo vea stm32f4xx_it.c, como htim10)
extern "C"
    {
    TIM_HandleTypeDef htim9;
    }

// La definicion de la tarea de muestreo del IMU
static TaskHandle_t tareaImu = nullptr;
static volatile uint32_t marcaTiempoCiclos = 0; // ultimo aviso
static volatile uint32_t contadorTicks = 0;   // (pend) paso 7: cuantas veces ha saltado el timer en total


// Esta funcion principalmente prepara el reloj de 50hz del muestreo de dma
status_t imuMuestreoIniciar()
    {

	// La tarea de muestreo va ligado a un id de tarea de RTOS que depende de la ejecución, asi que antes de nada
	// Se comprueba si está iniciado y si lo está se guarda
    tareaImu = xTaskGetCurrentTaskHandle();
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    contadorCiclosEncender(); // Empezamos el conteo de ciclos

    // Configs para el reloj (una vez más, todo esto está para el tim11 comentado no lo voy a hacer 7 veces)
    RCC_ClkInitTypeDef reloj;
    uint32_t latencia;
    HAL_RCC_GetClockConfig(&reloj, &latencia);
    uint32_t relojTimer = (reloj.APB2CLKDivider == RCC_HCLK_DIV1) ? HAL_RCC_GetPCLK2Freq()
                                                                  : 2U * HAL_RCC_GetPCLK2Freq();

    // Parametros del timer
    __HAL_RCC_TIM9_CLK_ENABLE();
    htim9.Instance = TIM9;
    htim9.Init.Prescaler = (relojTimer / 1000000U) - 1U;                    // contador a 1 MHz
    htim9.Init.Period = (1000000U / FRECUENCIA_MUESTREO_HZ) - 1U;           // 20000 cuentas = 20 ms
    htim9.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim9.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim9.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim9) != HAL_OK)
        {
        return STATUS_ERROR;
        }

    // Igual que en los botones: se limpia el flag que deja el Init para que no salte nada mas activarlo
    __HAL_TIM_CLEAR_FLAG(&htim9, TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE_IT(&htim9, TIM_IT_UPDATE);
    HAL_NVIC_SetPriority(TIM1_BRK_TIM9_IRQn, IRQ_PRIO_IMU, 0);
    HAL_NVIC_EnableIRQ(TIM1_BRK_TIM9_IRQn);
    return STATUS_OK;
    }

// Funciones auto explicativas
void imuMuestreoArrancar(uint16_t frecuenciaHz)
    {
    // (pend) paso 7: la frecuencia se cambia con el periodo del timer (el contador sigue a 1 MHz)
    if (frecuenciaHz == 0)
        {
        frecuenciaHz = FRECUENCIA_MUESTREO_HZ;
        }
    __HAL_TIM_DISABLE(&htim9);
    __HAL_TIM_SET_AUTORELOAD(&htim9, (1000000U / frecuenciaHz) - 1U);
    TIM9->CNT = 0;
    __HAL_TIM_CLEAR_FLAG(&htim9, TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE(&htim9);
    }

void imuMuestreoParar()
    {
    __HAL_TIM_DISABLE(&htim9);
    }

uint32_t imuMuestreoEsperar(uint32_t timeoutMs)
    {
    // Duerme hasta que el timer avise. Devuelve cuantos avisos habia acumulados y los pone a cero.
    TickType_t espera = (timeoutMs == ESPERAR_SIN_LIMITE) ? portMAX_DELAY : pdMS_TO_TICKS(timeoutMs);   // (pend) paso 7
    return ulTaskNotifyTake(pdTRUE, espera);
    }

// (pend) paso 7
uint32_t imuMuestreoTicks()
    {
    return contadorTicks;
    }

uint32_t imuMarcaTiempoCiclos()
    {
    return marcaTiempoCiclos;
    }

// Cada 20 ms, desde la interrupcion del timer (la llama callbacks_hal.cpp)
void imuMuestreoDesdeISR()
    {
    marcaTiempoCiclos = DWT->CYCCNT;   // lo primero: el instante real del tick, aunque la tarea tarde en despertar
    contadorTicks = contadorTicks + 1;   // (pend) paso 7

    BaseType_t despertarTareaMasPrioritaria = pdFALSE;
    vTaskNotifyGiveFromISR(tareaImu, &despertarTareaMasPrioritaria);
    portYIELD_FROM_ISR(despertarTareaMasPrioritaria);
    }


// ---- La tarea de la IMU ----
// (pend) paso 7 del IMU: todo lo que viene a partir de aqui, hasta "API publica".

// Variables para la memoria estática de la task del imu (prefiero que no use el heap me quito de problemas)
static constexpr uint32_t PILA_TAREA_IMU_PALABRAS = 512;   // 2 KB: sobra para los floats, pero imuIniciarSensor usa printf
static StackType_t pilaTareaImu[PILA_TAREA_IMU_PALABRAS];
static StaticTask_t memoriaTareaImu;

// Parametros generales del muestreo
static constexpr uint32_t TIMEOUT_TICK_MS = 100;           // si en marcha no llega ningun tick en este tiempo, la tarea mira las ordenes igualmente
static constexpr uint32_t EDAD_MAXIMA_MUESTRA_MS = 250;    // mas viejo que esto, la muestra ya no vale (no se esta muestreando)
static constexpr uint8_t PWR_MGMT_1_DESPERTAR = 0x01;      // sin sleep, reloj del giroscopio X
static constexpr uint8_t PWR_MGMT_1_DORMIR = 0x41;         // bit de sleep puesto, mismo reloj
static constexpr uint32_t ESPERA_DESPERTAR_MS = 10;

// Variables relacionadas con otras partes del codigo
static volatile bool muestreoPedido = false; // Si han pedido un muestreo
static volatile uint16_t frecuenciaPedida = FRECUENCIA_IMU_DEFECTO_HZ;
static volatile bool reinicioPasosPedido = false; // por si hay que reiniciar los pasos


// Todo esto son cosas relacionadas con imuEstado(), para entenderlas se ven mejor en la funcion
static volatile bool enMarcha = false;
static volatile bool sensorListo = false;
static volatile status_t ultimoError = STATUS_OK;
static volatile uint8_t quienSoyLeido = 0;
static volatile uint32_t numErrores = 0;
static volatile uint32_t numMuestras = 0;
static volatile uint32_t muestrasPerdidas = 0;

// ---- Modos: donde escribir los resultados ----
// Los punteros los ponen las funciones publicas y los usa la tarea, siempre dentro de una seccion critica: asi, cuando una funcion de
// parar vuelve, la tarea ya no puede escribir en la variable
static Compartido<bool> *destinoOk = nullptr;          // nullptr con imuArrancar() de tests
static Compartido<float> *destinoX = nullptr;          // nullptr = modo orientacion apagado
static Compartido<float> *destinoY = nullptr;
static Compartido<uint32_t> *destinoPasos = nullptr;   // nullptr = modo pasos apagado
static volatile bool calibracionPedida = false;
static volatile bool reanudarPasosPedido = false;

// El 0 de la orientacion: media de la gravedad de las primeras muestras (50 son 1 segundo a 50 Hz)
static constexpr uint32_t MUESTRAS_CALIBRACION = 50;
static uint32_t muestrasCalibracion = 0;
static float origen[3] = {0.0f, 0.0f, 1.0f};

// El sentido de x e y (si van al reves, ponerlo a -1)
static constexpr float SIGNO_X = 1.0f;
static constexpr float SIGNO_Y = 1.0f;

// Con cuantos fallos seguidos se da el sensor por perdido, y cada cuanto se reintenta
static constexpr uint32_t FALLOS_PARA_PERDIDO = 5;
static constexpr uint32_t REINTENTO_MS = 1000;
static uint32_t fallosSeguidos = 0;

static void publicarOk(bool ok)
    {
    taskENTER_CRITICAL();
    if (destinoOk != nullptr)
        {
        destinoOk->escribir(ok);
        }
    taskEXIT_CRITICAL();
    }

static void publicarPasos(uint32_t pasos)
    {
    taskENTER_CRITICAL();
    if (destinoPasos != nullptr)
        {
        destinoPasos->escribir(pasos);
        }
    taskEXIT_CRITICAL();
    }

// La inclinacion respecto al 0, a partir de la gravedad que mide el acelerometro (no del filtro, que falla cerca de 90 grados).
// "ahora" es la gravedad de este momento con longitud 1. Derecha = +Y del sensor, arriba = +X del sensor.
// false si el 0 se hizo con el eje Y vertical
static bool calcularInclinacion(const float ahora[3], float &gradosX, float &gradosY)
    {
    // derecha: el eje Y del sensor, quitandole la parte que va en la direccion del 0
    float derecha[3] = {-origen[1] * origen[0], 1.0f - origen[1] * origen[1], -origen[1] * origen[2]};
    float largo = sqrtf(derecha[0] * derecha[0] + derecha[1] * derecha[1] + derecha[2] * derecha[2]);
    if (largo < 0.1f)
        {
        return false;
        }
    for (int i = 0; i < 3; i++)
        {
        derecha[i] /= largo;
        }
    // abajo: perpendicular al 0 y a la derecha
    const float abajo[3] = {origen[1] * derecha[2] - origen[2] * derecha[1],
                            origen[2] * derecha[0] - origen[0] * derecha[2],
                            origen[0] * derecha[1] - origen[1] * derecha[0]};
    float coseno = 0.0f, u = 0.0f, v = 0.0f;
    for (int i = 0; i < 3; i++)
        {
        coseno += origen[i] * ahora[i];
        u += derecha[i] * ahora[i];
        v += abajo[i] * ahora[i];
        }
    const float seno = sqrtf(u * u + v * v);
    const float total = atan2f(seno, coseno) * 180.0f / 3.14159265f;
    gradosX = (seno > 0.001f) ? SIGNO_X * total * u / seno : 0.0f;
    gradosY = (seno > 0.001f) ? -SIGNO_Y * total * v / seno : 0.0f;
    return true;
    }

// Una muestra mas para el modo orientacion: primero hace el 0 y despues publica x e y
static void actualizarOrientacion(const MuestraFisicaImu &fisica)
    {
    if (calibracionPedida)
        {
        calibracionPedida = false;
        muestrasCalibracion = 0;
        origen[0] = origen[1] = origen[2] = 0.0f;
        }
    float g[3] = {fisica.acelX, fisica.acelY, fisica.acelZ};
    const float modulo = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
    if (destinoX == nullptr || modulo < 0.1f)
        {
        return;
        }
    for (int i = 0; i < 3; i++)
        {
        g[i] /= modulo;
        }

    if (muestrasCalibracion < MUESTRAS_CALIBRACION)
        {
        for (int i = 0; i < 3; i++)
            {
            origen[i] += g[i];
            }
        muestrasCalibracion++;
        if (muestrasCalibracion == MUESTRAS_CALIBRACION)
            {
            const float largo = sqrtf(origen[0] * origen[0] + origen[1] * origen[1] + origen[2] * origen[2]);
            for (int i = 0; i < 3; i++)
                {
                origen[i] /= largo;
                }
            }
        return;
        }

    float x = 0.0f;
    float y = 0.0f;
    if (!calcularInclinacion(g, x, y))
        {
        return;
        }
    taskENTER_CRITICAL();
    if (destinoX != nullptr && !calibracionPedida)
        {
        destinoX->escribir(x);
        destinoY->escribir(y);
        }
    taskEXIT_CRITICAL();
    }

// La ultima muestra, con la que se queda cualquier tarea que la pida
static Compartido<MuestraImu> ultimaMuestra;
static uint32_t secuencia = 0;

// Lo que usa solo la tarea
static uint8_t rafagaDma[LONGITUD_RAFAGA_IMU];   // aqui deja el DMA los 14 bytes
static FiltroOrientacion filtro;
static DetectorPasos detector;
static uint16_t frecuenciaActiva = 0;
static uint32_t ticksVistos = 0;
static bool primeraMuestra = true;
static uint32_t marcaAnterior = 0;
static uint32_t tiempoMs = 0;                    // reloj propio en ms, que no se desborda cada 44 s como el contador de ciclos
static uint32_t restoCiclos = 0;

// Simplemente para conteo
static void registrarError(status_t estado)
    {
    ultimoError = estado;
    numErrores = numErrores + 1;
    }

// Inicia el sensor y el timer. Devuelve si ha salido bien.
static bool prepararSensor()
    {
    uint8_t identidad = 0;
    status_t estado = imuIniciarSensor(&identidad);
    if (estado == STATUS_OK)
        {
        quienSoyLeido = identidad;
        estado = imuMuestreoIniciar();
        }
    if (estado != STATUS_OK)
        {
        registrarError(estado);
        sensorListo = false;
        return false;
        }
    sensorListo = true;
    return true;
    }

// Una escritura suelta al sensor; si falla se anota y se desbloquea el bus
static bool escribirOrden(uint8_t registro, uint8_t valor)
    {
    status_t estado = escribirRegistroImu(registro, valor);
    if (estado != STATUS_OK)
        {
        registrarError(estado);
        imuRecuperarBus();
        return false;
        }
    return true;
    }

static bool arrancarMuestreo()
    {

	// Se prepara el sensor dentro del if cuidao
	if (!sensorListo && !prepararSensor())
        {
        return false;
        }

	// tambien se hace la comprobación de escribir orden dentro del if
    if (!escribirOrden(REG_PWR_MGMT_1, PWR_MGMT_1_DESPERTAR))
        {
        return false;
        }
    esperarMs(ESPERA_DESPERTAR_MS);   // Si no lo pongo el sensor a veces no se inicializa antes de empezar

    // Reiniciamos todo salvo el contador de pasos que solo se reinicia cuando se hace manualmente
    uint32_t pasosGuardados = detector.pasos; // extraemos el valor antes de reiniciar
    detector.iniciar();
    detector.pasos = pasosGuardados;
    filtro.iniciar();
    primeraMuestra = true;
    restoCiclos = 0;
    fallosSeguidos = 0;

    // reseteo a 0 de todo y ya
    imuMuestreoEsperar(0);
    frecuenciaActiva = frecuenciaPedida;
    imuMuestreoArrancar(frecuenciaActiva);
    ticksVistos = imuMuestreoTicks();
    enMarcha = true;
    return true;
    }

// funcion explicativa
static void pararMuestreo()
    {
    imuMuestreoParar();
    enMarcha = false;
    escribirOrden(REG_PWR_MGMT_1, PWR_MGMT_1_DORMIR);
    }

// La chicha de esta parte especifica, la funcion que se ejecuta para cada tick del timer
static void procesarTick()
    {

	// Se despierta tambien por las ordenes, asi que se mira si el timer ha saltado de verdad
    uint32_t ticks = imuMuestreoTicks();
    if (ticks == ticksVistos)
        {
        return;
        }
    muestrasPerdidas = muestrasPerdidas + (ticks - ticksVistos) - 1;   // los ticks que no se atendieron
    ticksVistos = ticks;
    uint32_t marca = imuMarcaTiempoCiclos();

    // Leer los 14 bytes: arranca el DMA y la tarea se duerme hasta que acaba (o falla, y ya se ha recuperado el bus)
    status_t estado = imuLecturaDmaArrancar(rafagaDma);
    if (estado == STATUS_OK)
        {
        estado = imuLecturaDmaEsperar();
        }
    if (estado != STATUS_OK)
        {
        registrarError(estado);
        fallosSeguidos++;
        if (fallosSeguidos >= FALLOS_PARA_PERDIDO)
            {
            publicarOk(false);
            if (destinoOk != nullptr)
                {
                // Se para sin hablar con el sensor y la tarea lo volvera a preparar desde cero
                imuMuestreoParar();
                enMarcha = false;
                sensorListo = false;
                }
            }
        return;
        }
    fallosSeguidos = 0;
    publicarOk(true);

    MuestraCrudaImu cruda;
    decodificarRafagaImu(rafagaDma, cruda);
    MuestraFisicaImu fisica = convertirMuestraImu(cruda);

    // El tiempo entre esta muestra y la anterior, medido con el contador de ciclos
    uint32_t deltaCiclos = primeraMuestra ? 0 : (marca - marcaAnterior);
    marcaAnterior = marca;
    primeraMuestra = false;
    restoCiclos += deltaCiclos;
    uint32_t ciclosPorMs = SystemCoreClock / 1000;
    tiempoMs += restoCiclos / ciclosPorMs;
    restoCiclos %= ciclosPorMs;
    float dtSegundos = static_cast<float>(deltaCiclos) / static_cast<float>(SystemCoreClock);

    filtro.actualizar(fisica, dtSegundos);
    if (reanudarPasosPedido)
        {
        // Se olvida el ritmo de antes de parar, pero no la cuenta
        reanudarPasosPedido = false;
        const uint32_t pasosGuardados = detector.pasos;
        detector.iniciar();
        detector.pasos = pasosGuardados;
        }
    if (destinoPasos != nullptr || destinoOk == nullptr)
        {
        detector.actualizar(fisica, tiempoMs);
        publicarPasos(detector.pasos);
        }
    actualizarOrientacion(fisica);

    // Se publica el resultado para el resto del programa
    secuencia++;
    MuestraImu publica;
    publica.acelX = fisica.acelX;
    publica.acelY = fisica.acelY;
    publica.acelZ = fisica.acelZ;
    publica.giroX = fisica.giroX;
    publica.giroY = fisica.giroY;
    publica.giroZ = fisica.giroZ;
    publica.tempC = fisica.tempC;
    publica.cabeceo = filtro.cabeceo;
    publica.alabeo = filtro.alabeo;
    publica.pasos = detector.pasos;
    publica.tickMs = xTaskGetTickCount();
    publica.secuencia = secuencia;
    ultimaMuestra.escribir(publica);
    numMuestras = numMuestras + 1;
    }

static void tareaMuestreoImu(void *parametro)
    {
    (void)parametro;
    detector.iniciar();
    filtro.iniciar();

    // Al arrancar se deja el sensor listo y dormido (no gasta) hasta que alguien pida imuArrancar
    if (prepararSensor())
        {
        escribirOrden(REG_PWR_MGMT_1, PWR_MGMT_1_DORMIR);
        }

    for (;;)
        {
        // 1. Las ordenes que haya
        if (reinicioPasosPedido)
            {
            reinicioPasosPedido = false;
            detector.reiniciarPasos();
            MuestraImu publica = ultimaMuestra.leer();
            publica.pasos = 0;
            ultimaMuestra.escribir(publica);
            publicarPasos(0);
            }
        if (!muestreoPedido && enMarcha)
            {
            pararMuestreo();
            }
        if (muestreoPedido && !enMarcha)
            {
            if (!arrancarMuestreo())
                {
                publicarOk(false);
                if (destinoOk == nullptr)
                    {
                    muestreoPedido = false;   // tests: la orden se descarta y el motivo queda en imuEstado().ultimoError
                    }
                }
            }
        else if (muestreoPedido && enMarcha && frecuenciaPedida != frecuenciaActiva)
            {
            frecuenciaActiva = frecuenciaPedida;
            imuMuestreoArrancar(frecuenciaActiva);   // cambio de frecuencia sobre la marcha
            }

        // 2. Dormir hasta el siguiente aviso. Parado, hasta que llegue una orden; en marcha, hasta el siguiente tick.
        // Si se ha pedido muestrear y no se ha podido, se despierta cada segundo para reintentar
        imuMuestreoEsperar(enMarcha ? TIMEOUT_TICK_MS : (muestreoPedido ? REINTENTO_MS : ESPERAR_SIN_LIMITE));

        if (enMarcha)
            {
            procesarTick();
            }
        }
    }


// ---- API publica ----
// Esto es realmente lo que vasa ver desde fuera, las funciones que hay que probar que funcionen y coaligan todo lo de debajo


// Inicialización de todo
status_t imuIniciar()
    {
    if (tareaImu != nullptr)
        {
        return STATUS_BUSY;   // ya estaba iniciada
        }
    tareaImu = xTaskCreateStatic(tareaMuestreoImu, "imu", PILA_TAREA_IMU_PALABRAS, nullptr, TASK_PRIO_IMU,
                                 pilaTareaImu, &memoriaTareaImu);
    return (tareaImu != nullptr) ? STATUS_OK : STATUS_ERROR;
    }

// Una vez inicializado empezado
status_t imuArrancar(uint16_t frecuenciaHz)
    {
    if (frecuenciaHz < FRECUENCIA_IMU_MIN_HZ || frecuenciaHz > FRECUENCIA_IMU_MAX_HZ)
        {
        return STATUS_INVALID_ARG;
        }
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    taskENTER_CRITICAL();
    destinoOk = nullptr;
    taskEXIT_CRITICAL();
    frecuenciaPedida = frecuenciaHz;
    muestreoPedido = true;
    xTaskNotifyGive(tareaImu);   // despierta la tarea para que mire la orden
    return STATUS_OK;
    }

status_t imuArrancar(Compartido<bool> &imuOk, uint16_t frecuenciaHz)
    {
    if (frecuenciaHz < FRECUENCIA_IMU_MIN_HZ || frecuenciaHz > FRECUENCIA_IMU_MAX_HZ)
        {
        return STATUS_INVALID_ARG;
        }
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    taskENTER_CRITICAL();
    destinoOk = &imuOk;
    imuOk.escribir(false);       // true en cuanto llegue la primera muestra
    taskEXIT_CRITICAL();
    frecuenciaPedida = frecuenciaHz;
    muestreoPedido = true;
    xTaskNotifyGive(tareaImu);
    return STATUS_OK;
    }

status_t imuOrientacionIniciar(Compartido<float> &x, Compartido<float> &y)
    {
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    taskENTER_CRITICAL();
    x.escribir(0.0f);
    y.escribir(0.0f);
    destinoX = &x;
    destinoY = &y;
    calibracionPedida = true;
    taskEXIT_CRITICAL();
    return STATUS_OK;
    }

status_t imuOrientacionParar()
    {
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    taskENTER_CRITICAL();
    destinoX = nullptr;
    destinoY = nullptr;
    taskEXIT_CRITICAL();
    return STATUS_OK;
    }

status_t imuPasosIniciar(Compartido<uint32_t> &pasos)
    {
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    taskENTER_CRITICAL();
    destinoPasos = &pasos;
    pasos.escribir(ultimaMuestra.leer().pasos);
    reanudarPasosPedido = true;
    taskEXIT_CRITICAL();
    return STATUS_OK;
    }

status_t imuPasosParar()
    {
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    taskENTER_CRITICAL();
    destinoPasos = nullptr;
    taskEXIT_CRITICAL();
    return STATUS_OK;
    }

// Una vez inicializado parar
status_t imuParar()
    {
    if (tareaImu == nullptr)
        {
        return STATUS_NOT_READY;
        }
    imuOrientacionParar();
    imuPasosParar();
    publicarOk(false);
    taskENTER_CRITICAL();
    destinoOk = nullptr;
    taskEXIT_CRITICAL();
    muestreoPedido = false;
    xTaskNotifyGive(tareaImu);
    return STATUS_OK;
    }

// Coger un dato especifico
status_t imuObtenerUltima(MuestraImu *salida)
    {
    if (salida == nullptr)
        {
        return STATUS_INVALID_ARG;
        }
    MuestraImu copia = ultimaMuestra.leer();
    if (copia.secuencia == 0 || (xTaskGetTickCount() - copia.tickMs) > EDAD_MAXIMA_MUESTRA_MS)
        {
        return STATUS_NOT_READY;
        }
    *salida = copia;
    return STATUS_OK;
    }

// Coger una orientacion especifica para un momento
status_t imuObtenerOrientacion(float *cabeceo, float *alabeo)
    {
    if (cabeceo == nullptr || alabeo == nullptr)
        {
        return STATUS_INVALID_ARG;
        }
    MuestraImu muestra;
    status_t estado = imuObtenerUltima(&muestra);
    if (estado != STATUS_OK)
        {
        return estado;
        }
    *cabeceo = muestra.cabeceo;
    *alabeo = muestra.alabeo;
    return STATUS_OK;
    }

// Sacar el numero de pasos
uint32_t imuPasos()
    {
    return ultimaMuestra.leer().pasos;
    }

// Poner a 0 los pasos
void imuPasosReiniciar()
    {
    reinicioPasosPedido = true;
    if (tareaImu != nullptr)
        {
        xTaskNotifyGive(tareaImu);
        }
    }

// Cosas de debug para ver el estado del IMU
EstadoImu imuEstado()
    {
    EstadoImu estado;
    estado.enMarcha = enMarcha;
    estado.sensorListo = sensorListo;
    estado.ultimoError = ultimoError;
    estado.quienSoy = quienSoyLeido;
    estado.numErrores = numErrores;
    estado.numMuestras = numMuestras;
    estado.muestrasPerdidas = muestrasPerdidas;
    return estado;
    }
