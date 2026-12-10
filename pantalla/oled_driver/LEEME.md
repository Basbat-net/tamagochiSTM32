# Pantalla OLED (SSD1306 128x64, I2C) para el Tamagochi

Archivos preparados para STM32F411E-DISCO + OLED GM009606 en I2C1 (PB6 = SCL, PB9 = SDA, dirección 0x3C).

- `Inc/ssd1306*.h`, `Src/ssd1306*.c`: driver afiskon/stm32-ssd1306 (licencia MIT, ver LICENSE_ssd1306.txt).
- `Inc/ssd1306_conf.h`: configurado para STM32F4, I2C, `hi2c1`, 0x3C.
- `Inc/mascota.h`, `Src/mascota.c`: escaneo del bus I2C, prueba de pantalla, sprite 32x32 de la mascota y animación de parpadeo.

## Ajustes de I2C1 en el .ioc
- Connectivity > I2C1 > Mode: I2C (pines PB6 SCL y PB9 SDA).
- Parameter Settings: I2C Speed Mode = Fast Mode, I2C Clock Speed = 400000, Fast Mode Duty Cycle = Tlow/Thigh = 2.
- GPIO Settings: Alternate Function Open Drain (AF4), No pull-up (el módulo OLED y la placa ya llevan resistencias), Speed Very High.

## Código en main.c (dentro de los bloques USER CODE)
```c
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "mascota.h"
/* USER CODE END Includes */

/* USER CODE BEGIN 2 */
OLED_Prueba(&hi2c1);   // escanea el bus, muestra direcciones y luego la mascota
/* USER CODE END 2 */

/* dentro del while(1), en USER CODE BEGIN 3 */
Mascota_Animar();      // la mascota parpadea
```

Si la imagen sale invertida, descomenta `SSD1306_MIRROR_VERT` y `SSD1306_MIRROR_HORIZ` en `ssd1306_conf.h`.

## Lógica del juego (juego.c / juego.h)
- `Juego_Iniciar()` en USER CODE 2 y `Juego_Actualizar()` en USER CODE 3 (sustituyen a `OLED_Prueba` y `Mascota_Animar`).
- Comida y felicidad (0-100) bajan solas: comida -1 cada 3 s; felicidad -1 cada 4 s (-2 si tiene hambre).
- Botón azul USER (PA0): pulsación corta = comer (+25 comida); mantener 1 s = jugar (+20 felicidad, -5 comida).
- Caras (mascota.c, `Mascota_DibujarCara`): contenta, normal, hambre, triste (T T), comiendo, jugando, muerta (X X).
- Si comida y felicidad llegan a 0, sale "Pulsa para revivir".
- LEDs: verde LD4 mientras pulsas el botón; rojo LD5 cuando tiene hambre; naranja LD3 = Error_Handler.
- Todos los tiempos y cantidades están al principio de `juego.c` (bloque AJUSTES).
