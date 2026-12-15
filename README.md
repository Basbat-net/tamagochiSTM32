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
Para cuando vayais a trabajar con uno de los proyectos, primero de todo la lista de dependencias debe estar actualizada (es la lista de dependencies.md). En primera configuración usad la que está pero a medida que tengais que meter más cosas id actualizando el .md por si yo o alguno de los 3 tenemos que movernos de pc para que no se rompa nada.

Para configurar el proyecto, corred estos 3 comandos:

winget install Kitware.CMake
winget install Git.Git

Cerrad el terminal (el path se actualiza al iniciar una ventana).

Os vais a la carpeta dentro de /proyectos cubeide que toque (por ejemplo /proyectos cubeide/unificados) y corréis esta línea:

cmake -DBUILD=ON -P setup.cmake

El comando os va a decir una línea de "CubeIDE workspace created at:" y os va a apuntar a una ubicación en el ordenador. Para trabajar con el proyecto abrid esa ubicación y no la del github (importante). Hay una referencia, así que lo que cambieis en esa carpeta se va a reflejar en el github sin que se llene de dependencias y demás.
