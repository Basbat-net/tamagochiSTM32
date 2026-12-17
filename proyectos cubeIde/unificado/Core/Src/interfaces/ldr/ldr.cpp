#include "ldr.hpp"
#include "main.h"

static GPIO_TypeDef *const PUERTO_LDR = GPIOA;
static constexpr uint16_t PIN_LDR = GPIO_PIN_1;          // PA1 -> ADC1_IN1
static constexpr uint32_t CANAL_LDR = ADC_CHANNEL_1;

// Media movil de 4 muestras (~0.4 s de respuesta) para evitar parpadeos por lamparas LED/fluorescentes
static constexpr uint8_t NUM_MUESTRAS = 4;

static ADC_HandleTypeDef hadcLdr = {};
static bool inicializado = false;
static bool estadoNoche = false;
static uint16_t muestras[NUM_MUESTRAS] = {};
static uint32_t sumaMuestras = 0;
static uint8_t indiceMuestra = 0;
static uint16_t mediaCruda = 4095;
static uint32_t ultimaLecturaMs = 0;

static bool leerUnaMuestra(uint16_t &salida)
    {
    if (HAL_ADC_Start(&hadcLdr) != HAL_OK)
        {
        return false;
        }
    if (HAL_ADC_PollForConversion(&hadcLdr, 5) != HAL_OK)
        {
        HAL_ADC_Stop(&hadcLdr);
        return false;
        }
    salida = static_cast<uint16_t>(HAL_ADC_GetValue(&hadcLdr) & 0x0FFFu);
    HAL_ADC_Stop(&hadcLdr);
    return true;
    }

static uint16_t normalizarLuz(uint16_t crudo)
    {
    return LDR_LUZ_ES_ALTO ? crudo : static_cast<uint16_t>(4095u - crudo);
    }

status_t ldrIniciar()
    {
    if (inicializado)
        {
        return STATUS_BUSY;
        }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();

    // PA1 en modo analogico puro (sin pull-up ni pull-down para no distorsionar el divisor)
    GPIO_InitTypeDef pin = {};
    pin.Pin = PIN_LDR;
    pin.Mode = GPIO_MODE_ANALOG;
    pin.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(PUERTO_LDR, &pin);

    // APB2 = 96 MHz -> DIV4 = 24 MHz (dentro del limite de 30/36 MHz del STM32F411)
    hadcLdr.Instance = ADC1;
    hadcLdr.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadcLdr.Init.Resolution = ADC_RESOLUTION_12B;
    hadcLdr.Init.ScanConvMode = DISABLE;
    hadcLdr.Init.ContinuousConvMode = DISABLE;
    hadcLdr.Init.DiscontinuousConvMode = DISABLE;
    hadcLdr.Init.NbrOfDiscConversion = 0;
    hadcLdr.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadcLdr.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadcLdr.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadcLdr.Init.NbrOfConversion = 1;
    hadcLdr.Init.DMAContinuousRequests = DISABLE;
    hadcLdr.Init.EOCSelection = ADC_EOC_SINGLE_CONV;

    if (HAL_ADC_Init(&hadcLdr) != HAL_OK)
        {
        return STATUS_ERROR;
        }

    // 480 ciclos (~20 us a 24 MHz): carga limpia incluso con LDR de alta impedancia en oscuridad
    ADC_ChannelConfTypeDef canal = {};
    canal.Channel = CANAL_LDR;
    canal.Rank = 1;
    canal.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    canal.Offset = 0;

    if (HAL_ADC_ConfigChannel(&hadcLdr, &canal) != HAL_OK)
        {
        return STATUS_ERROR;
        }

    // Lectura inicial (4 muestras rapidas) para arrancar directamente en DIA o NOCHE reales
    uint32_t sumaInicial = 0;
    uint8_t validas = 0;
    for (uint8_t i = 0; i < 4; ++i)
        {
        uint16_t v = 0;
        if (leerUnaMuestra(v))
            {
            sumaInicial += v;
            ++validas;
            }
        }

    mediaCruda = (validas > 0) ? static_cast<uint16_t>(sumaInicial / validas) : 4095u;
    sumaMuestras = 0;
    for (uint8_t i = 0; i < NUM_MUESTRAS; ++i)
        {
        muestras[i] = mediaCruda;
        sumaMuestras += mediaCruda;
        }
    indiceMuestra = 0;

    const uint16_t umbralMedio = static_cast<uint16_t>((LDR_UMBRAL_BAJO + LDR_UMBRAL_ALTO) / 2u);
    estadoNoche = LDR_LUZ_ES_ALTO ? (mediaCruda < umbralMedio) : (mediaCruda > umbralMedio);
    ultimaLecturaMs = HAL_GetTick();
    inicializado = true;
    return STATUS_OK;
    }

void ldrActualizar()
    {
    if (!inicializado)
        {
        return;
        }

    const uint32_t ahora = HAL_GetTick();
    if (ahora - ultimaLecturaMs < LDR_PERIODO_MUESTREO_MS)
        {
        return;
        }
    ultimaLecturaMs = ahora;

    uint16_t valor = 0;
    if (!leerUnaMuestra(valor))
        {
        return;
        }

    sumaMuestras -= muestras[indiceMuestra];
    muestras[indiceMuestra] = valor;
    sumaMuestras += valor;
    indiceMuestra = static_cast<uint8_t>((indiceMuestra + 1u) % NUM_MUESTRAS);

    mediaCruda = static_cast<uint16_t>(sumaMuestras / NUM_MUESTRAS);

    // Histeresis directa sobre el voltaje medido en PA1 (0..4095)
    if (LDR_LUZ_ES_ALTO)
        {
        if (!estadoNoche && mediaCruda < LDR_UMBRAL_BAJO)
            {
            estadoNoche = true;
            }
        else if (estadoNoche && mediaCruda > LDR_UMBRAL_ALTO)
            {
            estadoNoche = false;
            }
        }
    else
        {
        if (!estadoNoche && mediaCruda > LDR_UMBRAL_ALTO)
            {
            estadoNoche = true;
            }
        else if (estadoNoche && mediaCruda < LDR_UMBRAL_BAJO)
            {
            estadoNoche = false;
            }
        }
    }

bool ldrEsNoche()
    {
    return estadoNoche;
    }

uint16_t ldrValorCrudo()
    {
    return mediaCruda;
    }

uint16_t ldrNivelLuz()
    {
    return normalizarLuz(mediaCruda);
    }
