#include "botones.hpp"
#include "haptica.hpp"
#include "main.h"   // (pend) paso 4: para HAL (GPIO, TIM, NVIC)
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "rtos/prioridades.h"


// El debouncer utiliza un truco que he visto en proyectos pasados en los que haces un bitshift
// un numero de veces, y solo computas el estado si los ultimos n shifts han sido iguales

// Se declara todo a 1 y le ponemos un ternario para que el compilador no se ralle
static constexpr uint32_t MASCARA_MUESTRAS =
    (MUESTRAS_ANTIREBOTE == 32) ? 0xFFFFFFFFu : ((1u << MUESTRAS_ANTIREBOTE) - 1u);

// El punto de inicio para el pin, lo pongo todo a 0 asi que si al arrancar está
// en 1 le da igual
void AntirreboteBoton::iniciar()
    {
    historial = 0;
    ticksMantenido = 0;
    pulsado = false;
    largaDisparada = false;
    }

// (pend) paso 4
// Suelto y con las ultimas MUESTRAS_ANTIREBOTE muestras a 0: no hay nada que vigilar
bool AntirreboteBoton::estaEnReposo() const
    {
    return !pulsado && (historial & MASCARA_MUESTRAS) == 0;
    }

// Lo que se llama cada milisegundo para saber el evento de ese tick
EventoBoton AntirreboteBoton::actualizar(bool muestra)
    {

    historial = (historial << 1) | (muestra ? 1u : 0u); // El bit shift que hace cosas

    // Le aplica la mascara y se queda con los ultimos solo para los pulsados cortos
    uint32_t recientes = historial & MASCARA_MUESTRAS;


    // Evento de que no está pulsado
    // Para diferenciar de la larga, se evalua la condicion para el primer tick de 0
    if (!pulsado)
        {
    	// Si es igual a la mascara ha estado 20 ticks pulsado y marca un pulsado
        if (recientes == MASCARA_MUESTRAS)
            {
            pulsado = true;
            ticksMantenido = 0;
            largaDisparada = false;
            return EventoBoton::Pulsacion;
            }
        return EventoBoton::Ninguno;
        }

    // Esto es solo si todos son 0 asi que el boton se ha soltado
    if (recientes == 0)
        {
        pulsado = false;
        return EventoBoton::Liberacion;
        }

    // Deteccion de pulsada larga
    // Aqui solo llegas si no han saltado los otros return
    if (!largaDisparada)
        {
        ticksMantenido++;
        if (ticksMantenido >= TICKS_PULSACION_LARGA)
            {
            largaDisparada = true;
            return EventoBoton::PulsacionLarga;
            }
        }

    return EventoBoton::Ninguno;
    }


// ---- Listas de ejecuciones, cola y tarea despachadora ----

// Estructura básica para la ejecucion en lista de las funcion
struct ListaEjecucionFunciones
    {
    uint8_t cantidad;
    ejecucionFunciones ejecuciones[MAX_EJECUCIONES_POR_LISTA];
    };

// Estructura para cada funcion que se quiera meter
struct EventoEnCola
    {
    Boton boton;
    EventoBoton evento;
    };

// Variables de config arbitrarias
constexpr uint8_t NUM_EVENTOS_CON_LISTA = 4;      // Pulsacion, Liberacion, PulsacionLarga, PulsacionCorta
constexpr uint8_t PROFUNDIDAD_COLA = 16;
constexpr uint16_t PILA_DESPACHADOR_PALABRAS = 384;

// Esto como tal es el array de structs que va a llamar el handler, las declaraciones son para los máximos
static ListaEjecucionFunciones listas[NUM_BOTONES][NUM_EVENTOS_CON_LISTA];
static volatile uint32_t eventosPerdidos = 0; // porsiaca

// FreeRTOS puede crear colas dinamicas o estáticas, en este caso la hago estática porque es mas facil,
// estos son todos los parametros para que funcione la cola y para cada tarea

static StaticQueue_t estructuraCola;
static uint8_t almacenCola[PROFUNDIDAD_COLA * sizeof(EventoEnCola)];
static QueueHandle_t cola = nullptr;
static StaticTask_t estructuraTarea;
static StackType_t pilaTarea[PILA_DESPACHADOR_PALABRAS];

// Traduce el evento a un valor a partir del enum en el .hpp (empieza en 1 porque 0 es que no hay nada)
static bool indiceDeEvento(EventoBoton evento, uint8_t &indice)
	{
	uint8_t valor = static_cast<uint8_t>(evento);
	if (valor < 1 || valor > NUM_EVENTOS_CON_LISTA)
		{
		return false;
		}
	indice = valor - 1;
	return true;
	}

// Esta funcion es la que hay que llamar para que la interaccion con los botones ocurra, se combina con crearEjecucionFunciones(),
// se explica en el .hpp Core/Inc/common/compartido.hpp
status_t escribirBoton(EventoBoton evento, Boton boton, std::initializer_list<ejecucionFunciones> ejecuciones)
    {

	// checks para ver que se ha llamado bien la función en conjunto
    uint8_t e;

    // Son válidos el boton y el evento?
    if (!indiceDeEvento(evento, e) || static_cast<uint8_t>(boton) >= NUM_BOTONES)
        {
        return STATUS_INVALID_ARG;
        }

    // Ha empezado el modulo?
    if (cola == nullptr)
        {
        return STATUS_NOT_READY;
        }

    // Has metido demasiadas ejecuciones?
    if (ejecuciones.size() > MAX_EJECUCIONES_POR_LISTA)
        {
        return STATUS_FULL;
        }


    // checks para cada una de las entradas individuales

    ListaEjecucionFunciones nueva = {};
    for (const ejecucionFunciones &ejecucion : ejecuciones)
        {
    	// La entrada tiene una funcion asignada correctamente?
        if (ejecucion.funcion == nullptr || ejecucion.ejecutar_ == nullptr)
            {
            return STATUS_INVALID_ARG;
            }
        nueva.ejecuciones[nueva.cantidad++] = ejecucion;
        }

    // Movemos la lista y la metemos en una celda de la tabla
    // lo plantamos entre dos criticals para que no se ralle
    taskENTER_CRITICAL();
    listas[static_cast<uint8_t>(boton)][e] = nueva;
    taskEXIT_CRITICAL();

    return STATUS_OK;
    }

// El interrupt como tal una vez que se pulsa
void botonesEventoDesdeISR(Boton boton, EventoBoton evento)
    {

	// Si no has llamado botonIniciar no hace nada
    if (cola == nullptr)
        {
        return;
        }

    // Metemos el boton y el evento a la cola
    EventoEnCola mensajeBoton = {boton, evento};

    BaseType_t despertarTareaMasPrioritaria = pdFALSE; // El scheduler estaba durmiendo, y
    												   // una vez que está despierto rtos no tiene que despertar na

    // Manda el evento a la cola y vemos si ha salido o no
    // IMPORTANTE: Dentro de, if, xQueueSendFromISR manda la queue a RTOS, y con ello
    // despiertas a tareaDespachador() una vez que termina el interrupt, que si no está dormido
    if (xQueueSendFromISR(cola, &mensajeBoton, &despertarTareaMasPrioritaria) != pdPASS)
        {
        eventosPerdidos = eventosPerdidos + 1;
        }
    portYIELD_FROM_ISR(despertarTareaMasPrioritaria);
    }


// para el recovery
uint32_t botonesEventosPerdidos()
    {
    return eventosPerdidos;
    }

static void tareaDespachador(void *)
    {
    while (true) // RTOS nunca usa return asiq loop forever
        {
        EventoEnCola mensajeBoton; // Aqui se va a copiar el evento de boton con el que trabajamos, la funcion xQueueReceive lo borra de la lista cuando se llama

        xQueueReceive(cola, &mensajeBoton, portMAX_DELAY); // Esta funcion viene directamente desde RTOS, le intentas mandar una queue, va a intentar
        										   	   	   // y ponerte en el forefront, y al ver que la cola está vacia devuelve esta funcion a dormir
        										   	   	   // hasta que el interrupt xTaskRemoveFromEventList la devuelve


        // Hay cosas que hacer
        // Para cada iteración del while, ejecuta un evento de boton, el resto se quedan a la queue para despues
        uint8_t e;
        if (!indiceDeEvento(mensajeBoton.evento, e) || static_cast<uint8_t>(mensajeBoton.boton) >= NUM_BOTONES)
            {
        	// Se comprueba si es valido, si no lo es se va al siguiente y no hay que borrar porque ya lo hace xQueueReceive
            continue;
            }

        // Toque de vibracion en cuanto el antirrebotes da por buena la pulsacion
        if (mensajeBoton.evento == EventoBoton::Pulsacion)
            {
            vibrar();
            }

        ListaEjecucionFunciones copia;
        taskENTER_CRITICAL();
        // copiamos la celda para este boton y evento para no tocar la general
        copia = listas[static_cast<uint8_t>(mensajeBoton.boton)][e];
        taskEXIT_CRITICAL();

        // Ejecutamos cada una de las cosas que hay programadas
        for (uint8_t i = 0; i < copia.cantidad; i++)
            {
            copia.ejecuciones[i].ejecutar();
            }
        }
    }

// Como tal el inicializado de los botones
// (pend) paso 4: toda esta seccion de hardware, hasta botonesMuestrearDesdeISR incluida
// ---- Hardware: pines, EXTI y TIM10 (muestreo a 1 kHz) ----

// Un boton fisico. puerto == nullptr significa "este boton no esta cableado todavia"

// La plantilla de la estructura configuración de cada botón
struct ConfiguracionBoton
    {
    GPIO_TypeDef *puerto;
    uint16_t pin;
    bool activoAlto;     // Lo dejo explicito por si quiero poner negativos en otro punto
    };

// La tabla para todos los botones, cada fila es un botón
// Se inicializan en vacío y se llenan luego
static const ConfiguracionBoton configuracion[NUM_BOTONES] =
    {
    {GPIOC,   GPIO_PIN_6, false},    // A (IZQ):    PC6, pulsador externo a GND (pull-up interno)
    {GPIOC,   GPIO_PIN_9, false},    // B (CENTRO): PC9, pulsador externo a GND (pull-up interno)
    {GPIOC,   GPIO_PIN_8, false}     // C (DER):    PC8, pulsador externo a GND (pull-up interno)
    };

static AntirreboteBoton antirrebotes[NUM_BOTONES];


// El handle del timer que se usa para samplear el botón
extern "C"
    {
    TIM_HandleTypeDef htim10;
    }


// Función para encender el reloj para un puerto dado
static void relojDelPuerto(GPIO_TypeDef *puerto)
    {
    if (puerto == GPIOA)      { __HAL_RCC_GPIOA_CLK_ENABLE(); }
    else if (puerto == GPIOB) { __HAL_RCC_GPIOB_CLK_ENABLE(); }
    else if (puerto == GPIOC) { __HAL_RCC_GPIOC_CLK_ENABLE(); }
    else if (puerto == GPIOD) { __HAL_RCC_GPIOD_CLK_ENABLE(); }
    else if (puerto == GPIOE) { __HAL_RCC_GPIOE_CLK_ENABLE(); }
    else if (puerto == GPIOH) { __HAL_RCC_GPIOH_CLK_ENABLE(); }
    }

// Funcion para sacar el interrupt que corresponde para cada pin (se podría mirar uno a uno pero es mas limpio así)
static IRQn_Type irqDelPin(uint16_t pin)
    {
    uint32_t numero = __builtin_ctz(pin);
    // 0 a 4 tienen cada uno la suya
    if (numero <= 4)
        {
        static const IRQn_Type irqs[5] = {EXTI0_IRQn, EXTI1_IRQn, EXTI2_IRQn, EXTI3_IRQn, EXTI4_IRQn};
        return irqs[numero];
        }
    // 5 a 9 y 10 a 15 comparten asi que un ternario para los dos y ya
    return (numero <= 9) ? EXTI9_5_IRQn : EXTI15_10_IRQn;
    }

// Empezar el timer de sampleo una vez inicializado
static void temporizadorArrancar()
    {
    TIM10->CNT = 0;
    __HAL_TIM_ENABLE(&htim10);
    }


// Parar el timer de sampleo
static void temporizadorParar()
    {
    __HAL_TIM_DISABLE(&htim10);
    }

// Configuración del timer 10 a los valores que queremos (si algo no se entiende el tim11 está comentado entero)
static status_t temporizadorIniciar()
    {
    RCC_ClkInitTypeDef reloj;
    uint32_t latencia;
    HAL_RCC_GetClockConfig(&reloj, &latencia);
    uint32_t relojTimer = (reloj.APB2CLKDivider == RCC_HCLK_DIV1) ? HAL_RCC_GetPCLK2Freq()
                                                                  : 2U * HAL_RCC_GetPCLK2Freq();

    __HAL_RCC_TIM10_CLK_ENABLE();
    htim10.Instance = TIM10;
    htim10.Init.Prescaler = (relojTimer / 1000000U) - 1U;   // contador a 1 MHz
    htim10.Init.Period = 999;                               // desborda cada 1000 cuentas = 1 ms
    htim10.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim10.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim10.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim10) != HAL_OK)
        {
        return STATUS_ERROR;
        }

    // HAL_TIM_Base_Init deja el flag de overflow puesto, se limpia para que no salte nada mas activarlo
    __HAL_TIM_CLEAR_FLAG(&htim10, TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE_IT(&htim10, TIM_IT_UPDATE);
    HAL_NVIC_SetPriority(TIM1_UP_TIM10_IRQn, IRQ_PRIO_BUTTONS, 0);
    HAL_NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);
    return STATUS_OK;
    }

// La función que inicializa todas las cosas para nuestro handler de los botones
static status_t hardwareIniciar()
    {
	// No funciona si no se inicia el timer bien
	// En este if se inicializa tambien el timer como tal
    if (temporizadorIniciar() != STATUS_OK)
        {
        return STATUS_ERROR;
        }

    // Inicializaciones para cada boton
    for (uint8_t i = 0; i < NUM_BOTONES; i++)
        {
    	// Inicialización del antirrebotes
    	antirrebotes[i].iniciar();

    	// Mira la config y si el boton no está puesto se lo salta
        const ConfiguracionBoton &config = configuracion[i];
        if (config.puerto == nullptr)
            {
            continue;
            }

        // Encendemos su reloj
        relojDelPuerto(config.puerto);

        // Parametros para el objeto pin
        GPIO_InitTypeDef pin = {};
        pin.Pin = config.pin;
        pin.Mode = GPIO_MODE_IT_RISING_FALLING;
        pin.Pull = config.activoAlto ? GPIO_PULLDOWN : GPIO_PULLUP;
        HAL_GPIO_Init(config.puerto, &pin);

        // Arrancamos el interrupt para el pin
        IRQn_Type irq = irqDelPin(config.pin);
        HAL_NVIC_SetPriority(irq, IRQ_PRIO_BUTTONS, 0);
        HAL_NVIC_EnableIRQ(irq);
        }

    // Se arranca como tal el temporizador
    temporizadorArrancar();
    return STATUS_OK;
    }

// Esto se llama en hall_callbacks, lo declaro aqui para no exponer todo el archivo solo este cachito
void botonesBordeDesdeISR()
    {
    if ((TIM10->CR1 & TIM_CR1_CEN) == 0)
        {
        temporizadorArrancar();
        }
    }

// Esta también se llama en hall_callbacks
void botonesMuestrearDesdeISR()
    {
    bool todosEnReposo = true; // esto cambia si algo abajo trabaja

    for (uint8_t i = 0; i < NUM_BOTONES; i++)
        {
    	// Checks de q el boton está bien
        const ConfiguracionBoton &config = configuracion[i];
        if (config.puerto == nullptr)
            {
            continue;
            }

        // Valores para el resto de la funcion
        bool nivelAlto = (HAL_GPIO_ReadPin(config.puerto, config.pin) == GPIO_PIN_SET);
        bool pulsado = (nivelAlto == config.activoAlto);

        EventoBoton evento = antirrebotes[i].actualizar(pulsado); //llama el antirrebotes y devuelve lo que pasa

        // Al soltar sin haber llegado a la larga ha sido una pulsacion corta: se avisa antes que de la liberacion
        if (evento == EventoBoton::Liberacion && !antirrebotes[i].largaDisparada)
            {
            botonesEventoDesdeISR(static_cast<Boton>(i), EventoBoton::PulsacionCorta);
            }

        // Comprueba que el evento es algo (pueden ser varias) y llama al interrupt
        if (evento != EventoBoton::Ninguno)
            {
            botonesEventoDesdeISR(static_cast<Boton>(i), evento);
            }

        // Si algo está haciendo algo cambia la variable
        if (!antirrebotes[i].estaEnReposo())
            {
            todosEnReposo = false;
            }
        }

    // Si están todos sin pulsar, paramos el timer
    if (todosEnReposo)
        {
        temporizadorParar();
        }
    }

status_t botonesIniciar()
    {
    if (cola != nullptr)
        {
        return STATUS_BUSY;
        }

    // Generamos la cola estática como he puesto antes
    cola = xQueueCreateStatic(PROFUNDIDAD_COLA, sizeof(EventoEnCola), almacenCola, &estructuraCola);

    // Aqui creamos la tarea asociada a tareaDespachador
    TaskHandle_t tarea = xTaskCreateStatic(tareaDespachador, "botones", PILA_DESPACHADOR_PALABRAS,
                                           nullptr, TASK_PRIO_BUTTONS, pilaTarea, &estructuraTarea);

    if (cola == nullptr || tarea == nullptr)
        {
        return STATUS_ERROR;
        }

    // Una vez que tenemos la cola creada empezamos todo el hardware
    return hardwareIniciar();
    }
