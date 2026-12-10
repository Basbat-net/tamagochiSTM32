# TAMAGOTCHI_NICO_v03: Tamagotchi V0.1 de Javier en la STM32F411E-DISCO

Es el código C++ de la rama `JavierLerin` (carpeta `Tamagotchi_V0.1`) pasado a la placa.
La clase `Mascota` (Pet.cpp) y los minijuegos (correr, cocina, toques, memoria,
enfermería, pelota) están **copiados tal cual**. Solo cambia lo que dependía de Windows:

| En el PC (Windows)                 | En la placa                                    |
|------------------------------------|------------------------------------------------|
| `VentanaPC` (ventana 512x640)      | `PantallaTFT` → TFT ST7735S 1,8" por SPI4      |
| Teclado (`GetAsyncKeyState`)       | `Botones` → PC6, PA0 (botón azul), PC8         |
| `CargadorPNG` lee `PET.png`        | `CargadorSprites` → sprites ya en flash (`SpritesPET.cpp`) |
| `sleep_for`, `chrono`, `time()`    | `HAL_GetTick`, `HAL_Delay`                     |
| `main()`                           | `App_Ejecutar()` en `app.cpp`, llamado desde `main.c` |

Las líneas cambiadas en `app.cpp` llevan la marca `[STM32]`.

## Añadido el 09/12: Pokédex, huevo y ayudas

- **Menú principal** (pantalla de inicio): con IZQ/DER eliges ESTADISTICAS, POKEDEX, PERSONAJE o HUEVO, y con CENTRO entras.
- **Controles antes de cada juego:** al elegir un juego sale una pantalla que explica sus botones. CENTRO empieza y mantener CENTRO vuelve.
- **Pokédex (6 especies):** BLOBI, MICHI, CONEJO, PULPO, FANTI y ROBI, del 30 % al 3 %. Las que no tienes salen como "???". Se cambian en `Core/Src/Especies.cpp`; para añadir más, sube `NUM_ESPECIES` en `Especies.h`.
  *Provisional:* hasta que lleguen los PNG de cada animal, todas son el perro de PET.png pintado de otro color.
- **PERSONAJE:** cambia al animal que juega, si ya lo tienes. Cada uno guarda sus propias estadísticas mientras la placa está encendida.
- **Huevo:** sale cuando la mascota está FELIZ (felicidad 75 o más) y tiene la comida a 80 o más. Solo puedes tener uno a la vez.
  Se abre con pasos: 20 para los comunes, 40 para los raros y 60 para el legendario. Las manchas del huevo tienen el color de lo que va a salir.
  *Provisional:* sin acelerómetro, cada pulsación de CENTRO en la pantalla del huevo cuenta 1 paso.
  Para conectar el sensor, en `app.cpp` la función `pasosDelSensor()` tiene que devolver `Actividad_PasosNuevos()`.
- **Guardado en flash:** la Pokédex, el personaje elegido y el huevo se guardan en el sector 7 (`guardado.c`).
  Por eso en `STM32F411VETX_FLASH.ld` la FLASH pasa de 512K a **384K**. Un "Full chip erase" borra la partida; el Run normal no.
  Las estadísticas de la mascota no se guardan; en la versión de Javier tampoco se guardaban.

## Cableado

TFT (8 pines):

| TFT | Placa |
|-----|-------|
| GND | GND |
| VCC | 3V |
| SCL | PE12 |
| SDA | PE14 |
| RES | PE8 |
| DC  | PE10 |
| CS  | PE11 |
| BL  | PE9 (o directamente a 3V) |

Botones:

- **IZQUIERDO**: pulsador entre **PC6** y **GND**
- **CENTRO**: el botón azul **USER (PA0)** de la placa
- **DERECHO**: pulsador entre **PC8** y **GND**

(Las resistencias de pull-up van por dentro del micro; no hace falta poner ninguna.)

## Controles

| Teclado en el PC                 | Placa                                  |
|----------------------------------|----------------------------------------|
| INTRO, ESPACIO (saltar), flecha abajo | CENTRO                            |
| ESC (volver / salir del juego)   | **mantener CENTRO 1 segundo**          |
| Flecha izquierda / derecha       | IZQUIERDO / DERECHO                    |
| Teclas C, D, T, M, P, E del menú | mover el cursor con IZQ/DER y CENTRO para entrar |

## Crear el proyecto en STM32CubeIDE (C++)

1. Cierra en CubeIDE las pestañas de archivos abiertos (sin guardar).
2. `File > New > STM32 Project from an Existing STM32CubeMX Configuration File (.ioc)`.
3. Elige `STM32_CLAUDE\TAMAGOTCHI_NICO_v03\TAMAGOTCHI_NICO_v03.ioc`.
4. En **Targeted Language** marca **C++** y pulsa **Finish**. Si pregunta por generar código, di que **Sí**.
   Se crea el proyecto en esa misma carpeta, con el reloj HSI a 96 MHz igual que TAMAGOCHI,
   y respeta el `main.c` que ya está (llama a `App_Ejecutar()`).
5. Martillo (Build). Luego `Run` (flecha verde) con la placa conectada.

Si al generar se perdiera la llamada, en `Core/Src/main.c` tiene que quedar:

```c
/* USER CODE BEGIN Includes */
#include "app.h"
/* USER CODE END Includes */
...
  /* USER CODE BEGIN 2 */
  App_Ejecutar();
  /* USER CODE END 2 */
```

## Si la pantalla sale rara

Todo se cambia arriba en `Core/Inc/PantallaTFT.h`:

- Boca abajo: `TFT_MADCTL` de `0xC8` a `0x08`.
- Rojo y azul cambiados: `0xC8` → `0xC0`.
- Una franja de basura en un borde: `TFT_OFFSET_X 2`, `TFT_OFFSET_Y 1`.
- Colores en negativo: `TFT_INVERTIR 1`.
- Ruido o nada: `TFT_SPI_PRESCALER` a `SPI_BAUDRATEPRESCALER_8` y revisa SCL/SDA.
- LED naranja encendido = `Error_Handler` (fallo al arrancar).

## Comprobado

- Compila y enlaza con `arm-none-eabi-g++` (flags de CubeIDE, Cortex-M4, newlib-nano):
  unos 51 KB de flash y 28 KB de RAM (la F411 tiene 512 KB y 128 KB).
- Las pantallas se probaron en un simulador en el PC con el mismo `app.cpp` y `Botones.cpp`
  (ver `../preview/`). Todavía no se ha probado en la placa real.
