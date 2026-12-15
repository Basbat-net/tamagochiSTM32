# Tamagotchi STM32 (STM32F411E-DISCO) (readme provisional)

Tamagochi controlado por una STM32F411 con diversos juegos y funcionalidades
## Layout

| Carpeta               | What it is                                                                                 |
|-----------------------|--------------------------------------------------------------------------------------------|
| `firmware/unificado/` | Parte de baselga: De donde se tienen que unificar los códigos para controlar el hardware   |
| `firmware/tft_nico/`  | Parte de Nico: Pokedex, minijuegos y demás funcionalidaes                                  |
| `firmware/oled/`      | Prototipo antiguo de oled                                                                  |
| `pc/Tamagotchi_V0/`   | Parte de Javi: Los juegos como tal en el pc (en vs, no están pasados a cubeide todavía)    |
| `cmake/`, `CMakeLists.txt`, `CMakePresets.json` | El build para no tener que subir todas las dependencias          |

## Configuración en nuevo ordenador (WIP)
