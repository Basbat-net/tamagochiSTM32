#ifndef IMU_HPP
#define IMU_HPP

#include <stdint.h>
#include "common/estado.hpp"
#include "common/compartido.hpp"

// (pend) paso 1 del IMU: todo este fichero. Logica pura, sin HAL ni FreeRTOS.

// ---- MPU6050: direccion y registros ----
constexpr uint8_t DIRECCION_I2C_IMU = 0x68;      // 7 bits (0x69 si el pin AD0 esta a 1)
constexpr uint8_t QUIEN_SOY_ESPERADO = 0x68;     // lo que devuelve el registro WHO_AM_I en un MPU6050 real

constexpr uint8_t REG_SMPLRT_DIV   = 0x19;
constexpr uint8_t REG_CONFIG       = 0x1A;
constexpr uint8_t REG_GYRO_CONFIG  = 0x1B;
constexpr uint8_t REG_ACCEL_CONFIG = 0x1C;
constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;       // empieza aqui la rafaga de 14 bytes
constexpr uint8_t REG_PWR_MGMT_1   = 0x6B;
constexpr uint8_t REG_WHO_AM_I     = 0x75;

// ---- Secuencia de inicio ----
// Cada fila: escribir "valor" en "registro" y esperar "esperaMs" antes de la siguiente
struct EscrituraInicioImu
    {
    uint8_t registro;
    uint8_t valor;
    uint16_t esperaMs;
    };

constexpr uint8_t NUM_ESCRITURAS_INICIO_IMU = 6;
extern const EscrituraInicioImu SECUENCIA_INICIO_IMU[NUM_ESCRITURAS_INICIO_IMU];

// ---- Rafaga de lectura ----
// 14 bytes desde REG_ACCEL_XOUT_H: acelX, acelY, acelZ, temperatura, giroX, giroY, giroZ (cada uno 2 bytes, el alto primero)
constexpr uint8_t LONGITUD_RAFAGA_IMU = 14;

// Los siete valores tal cual salen del sensor
struct MuestraCrudaImu
    {
    int16_t acelX, acelY, acelZ;
    int16_t temperatura;
    int16_t giroX, giroY, giroZ;
    };

// Los mismos valores en unidades fisicas
struct MuestraFisicaImu
    {
    float acelX, acelY, acelZ;     // g
    float giroX, giroY, giroZ;     // grados por segundo
    float tempC;                   // grados centigrados
    };

// Pasa los 14 bytes de la rafaga a siete enteros con signo
void decodificarRafagaImu(const uint8_t datos[LONGITUD_RAFAGA_IMU], MuestraCrudaImu &cruda);

// Pasa los enteros a unidades fisicas segun los rangos fijados en SECUENCIA_INICIO_IMU
MuestraFisicaImu convertirMuestraImu(const MuestraCrudaImu &cruda);

// ---- Filtro de orientacion (cabeceo y alabeo) ----
// (pend) paso 2 del IMU: todo este bloque. Logica pura.
//
// Convenio de ejes (sensor plano sobre la mesa: acelZ = +1 g):
//   alabeo  = giro alrededor de X, positivo cuando acelY es positivo
//   cabeceo = giro alrededor de Y, positivo cuando acelX es negativo
// No hay guinada (giro alrededor de Z): el MPU6050 no tiene magnetometro.
struct FiltroOrientacion
    {
    float cabeceo;          // grados
    float alabeo;           // grados
    bool inicializado;      // false hasta la primera muestra

    void iniciar();

    // dtSegundos: tiempo real desde la muestra anterior
    void actualizar(const MuestraFisicaImu &muestra, float dtSegundos);
    };

// ---- Detector de pasos ----
// (pend) paso 3 del IMU: todo este bloque. Logica pura.
//
// Hay que alimentarlo con TODAS las muestras (si se salta alguna se pierden pasos).
// Los umbrales de imu.cpp son estimaciones sin datos reales: hay que afinarlos en el laboratorio.
constexpr uint8_t VENTANA_MEDIA_PASOS = 5;     // muestras de la media movil

struct DetectorPasos
    {
    uint32_t pasos;                                // pasos contados desde iniciar() o reiniciarPasos()

    float ventana[VENTANA_MEDIA_PASOS];            // ultimas magnitudes (sin la gravedad)
    uint8_t indiceVentana;
    float sumaVentana;
    float envolvente;                              // el pico reciente de la senal, que va bajando con el tiempo
    float senalAnterior;
    uint32_t tiempoUltimoPasoMs;
    bool hayUltimoPaso;                            // ya se ha detectado algun paso valido
    uint8_t pasosSeguidos;                         // pasos validos seguidos hasta ahora
    bool caminando;                                // ya hay suficientes pasos seguidos como para fiarse
    float gravedadBase;                            // linea base de gravedad (absorbe el offset del sensor)
    bool gravedadLista;                            // true tras inicializar gravedadBase con la primera muestra

    void iniciar();
    void reiniciarPasos();

    // tiempoMs: instante de la muestra en milisegundos (solo importan las diferencias)
    void actualizar(const MuestraFisicaImu &muestra, uint32_t tiempoMs);
    };

// ---- Acceso al sensor por I2C (bloqueante) ----
// (pend) paso 4 del IMU: estas dos funciones. Usan HAL y FreeRTOS.

// Inicia el I2C, lee WHO_AM_I y manda la secuencia de inicio al sensor. Bloquea unos 120 ms.
// quienSoy (opcional): recibe lo que contesta WHO_AM_I. Si no es QUIEN_SOY_ESPERADO solo se avisa por printf, no se rechaza.
// Errores: STATUS_NO_DEVICE (el sensor no contesta), STATUS_TIMEOUT, STATUS_ERROR.
status_t imuIniciarSensor(uint8_t *quienSoy = nullptr);

// Lee una muestra suelta (los 14 bytes) y la convierte a unidades fisicas. Bloquea unos 0.5 ms.
// Para comprobar el sensor al arrancar. El muestreo normal usara DMA (paso 5).
status_t imuLeerMuestraBloqueante(MuestraFisicaImu *salida);

// ---- Lectura por DMA y recuperacion del bus ----
// (pend) paso 5 del IMU: estas cuatro funciones y las dos de las interrupciones.

// Arranca la lectura de los 14 bytes y vuelve enseguida: los bytes llegan solos a "destino" (que debe
// seguir existiendo hasta que acabe). Necesita haber llamado antes a imuIniciarSensor.
// Si no se puede arrancar, recupera el bus y devuelve el error (STATUS_BUSY, STATUS_ERROR...).
status_t imuLecturaDmaArrancar(uint8_t *destino);

// Duerme la tarea hasta que acaba la lectura (maximo 5 ms). Si hay error o timeout recupera el bus.
// Devuelve STATUS_OK, STATUS_TIMEOUT, STATUS_NO_DEVICE o STATUS_ERROR. Solo desde una tarea.
status_t imuLecturaDmaEsperar();

// Desbloquea el bus (pulsos de reloj + STOP) y reinicia el I2C. Se llama sola tras un error o un timeout.
// STATUS_ERROR si el sensor sigue agarrando SDA (hace falta quitarle la alimentacion).
status_t imuRecuperarBus();

// Solo para las interrupciones (las llama callbacks_hal.cpp)
void imuLecturaCompletaDesdeISR();
void imuErrorBusDesdeISR();

// ---- Temporizador de muestreo (50 Hz) ----
// (pend) paso 6 del IMU: estas funciones.

// Configura el TIM9 a 50 Hz (sin arrancarlo). Hay que llamarla DESDE LA TAREA IMU: los avisos del timer
// van dirigidos a la tarea que la llama. STATUS_NOT_READY si se llama sin el scheduler en marcha.
status_t imuMuestreoIniciar();

// (pend) paso 7: ahora recibe la frecuencia (entre FRECUENCIA_IMU_MIN_HZ y FRECUENCIA_IMU_MAX_HZ)
void imuMuestreoArrancar(uint16_t frecuenciaHz = 50);
void imuMuestreoParar();

// Duerme la tarea hasta el siguiente aviso (o hasta que pasen timeoutMs; ESPERAR_SIN_LIMITE = sin limite).
// Devuelve cuantos avisos habia acumulados (0 = timeout). Ojo: tambien cuentan los avisos de las ordenes de la tarea
// (arrancar, parar...), asi que para contar muestras perdidas hay que usar imuMuestreoTicks.
constexpr uint32_t ESPERAR_SIN_LIMITE = 0xFFFFFFFFu;   // (pend) paso 7
uint32_t imuMuestreoEsperar(uint32_t timeoutMs);

// (pend) paso 7: cuantas veces ha saltado el timer en total (lo cuenta la interrupcion)
uint32_t imuMuestreoTicks();

// Instante del ultimo aviso del timer, en ciclos del reloj del nucleo (DWT->CYCCNT, a 96 MHz). Solo importan las diferencias.
uint32_t imuMarcaTiempoCiclos();

// Solo para la interrupcion (la llama callbacks_hal.cpp)
void imuMuestreoDesdeISR();

// ---- API de la IMU ----
// Lo que tiene que usar el resto del programa es lo que esta en "API publica". Lo de "solo para tests" existe para los ficheros de tests/.
// Las variables que se pasan por referencia las escribe la tarea del IMU, por eso son Compartido<>. Tienen que seguir existiendo mientras el
// modo este encendido (globales o static, no locales de una funcion que termina).

constexpr uint16_t FRECUENCIA_IMU_MIN_HZ = 16;       // limite del timer de 16 bits a 1 MHz
constexpr uint16_t FRECUENCIA_IMU_MAX_HZ = 200;
constexpr uint16_t FRECUENCIA_IMU_DEFECTO_HZ = 50;   // el detector de pasos esta pensado para 50 Hz

// ==================== API publica ====================

// Crea la tarea de la IMU. NO bloquea ni toca el sensor: la tarea lo inicia en cuanto el scheduler arranque
// (son unos 120 ms de esperas). Se llama una vez desde main, antes de vTaskStartScheduler.
status_t imuIniciar();

// Despierta el sensor y empieza a muestrear. No bloquea. "imuOk" pasa a true cuando llegan muestras y a false si el sensor no responde
// (al arrancar o despues, por ejemplo si se suelta un cable). Si no responde se reintenta solo cada segundo.
status_t imuArrancar(Compartido<bool> &imuOk, uint16_t frecuenciaHz = FRECUENCIA_IMU_DEFECTO_HZ);

// Apaga los dos modos, deja de muestrear y duerme el sensor. "imuOk" queda en false
status_t imuParar();

// Modo orientacion. Al empezar hace el 0: promedia el primer segundo de muestras (dejar la placa quieta) y mientras tanto x e y valen 0.
// Despues, x e y son los grados inclinados respecto a ese 0: x positivo a la derecha, y positivo hacia arriba. sqrt(x*x + y*y) es la
// inclinacion total (0 a 180). Girar la placa plana sobre la mesa no cambia nada (no hay magnetometro). Llamarlo otra vez repite el 0.
// No funciona si al hacer el 0 la placa esta apoyada de lado, con el eje Y del sensor vertical.
status_t imuOrientacionIniciar(Compartido<float> &x, Compartido<float> &y);
status_t imuOrientacionParar();              // x e y se quedan con el ultimo valor

// Modo pasos: mientras esta encendido cuenta pasos y los escribe en "pasos". Parar no borra la cuenta: al volver a empezar sigue
status_t imuPasosIniciar(Compartido<uint32_t> &pasos);
status_t imuPasosParar();
void imuPasosReiniciar();                    // cuenta a 0 (la tarea lo hace en cuanto pueda)

// ================== Solo para tests ==================
// Arrancar sin "imuOk": cuenta pasos siempre y no reintenta si falla
status_t imuArrancar(uint16_t frecuenciaHz = FRECUENCIA_IMU_DEFECTO_HZ);

// La muestra publica: unidades fisicas y ya filtrada
struct MuestraImu
    {
    float acelX, acelY, acelZ;     // g
    float giroX, giroY, giroZ;     // grados/s
    float tempC;
    float cabeceo, alabeo;         // grados, filtrados
    uint32_t pasos;                // desde iniciar o desde el ultimo imuPasosReiniciar
    uint32_t tickMs;               // tick de FreeRTOS (1 ms) en que se proceso la muestra
    uint32_t secuencia;            // numero de muestra desde que arranco el modulo (0 = todavia ninguna)
    };

struct EstadoImu
    {
    bool enMarcha;                 // esta muestreando ahora mismo
    bool sensorListo;              // el sensor contesto y quedo configurado
    status_t ultimoError;          // el ultimo error que se vio (no se borra solo)
    uint8_t quienSoy;              // lo que contesto WHO_AM_I (0x68 en un MPU6050 de verdad)
    uint32_t numErrores;
    uint32_t numMuestras;          // muestras procesadas bien
    uint32_t muestrasPerdidas;     // ticks del timer que la tarea no llego a atender
    };

// La ultima muestra procesada. STATUS_NOT_READY si todavia no hay ninguna o tiene mas de 250 ms (no se esta muestreando).
status_t imuObtenerUltima(MuestraImu *salida);

// Lo mismo, pero solo los dos angulos del filtro (no son los del modo orientacion, y fallan cerca de 90 grados)
status_t imuObtenerOrientacion(float *cabeceo, float *alabeo);

// Pasos contados. Siempre responde (no mira si la muestra es reciente)
uint32_t imuPasos();

EstadoImu imuEstado();

#endif /* IMU_HPP */
