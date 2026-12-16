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

## Configuración en nuevo ordenador 
Antes de trabajar con uno de los proyectos, la lista de dependencias debe estar actualizada (está en `DEPENDENCIES.md`, dentro de cada proyecto). En la primera configuración usad la que hay, pero a medida que metáis más cosas id actualizando el `.md`, por si alguno de los 3 tiene que moverse de PC y que no se rompa nada.

### Pasos

1. Instalad CMake y Git (si ya clonasteis el repo con git, ya tenéis Git y solo hace falta CMake):

   ```powershell
   winget install Kitware.CMake
   winget install Git.Git
   ```

2. Cerrad el terminal y abrid uno nuevo (el PATH solo se actualiza al abrir una ventana nueva).

3. Id a la carpeta del proyecto que toque dentro de `proyectos cubeIde` (por ejemplo `unificado`) y ejecutad:

   ```powershell
   cd "proyectos cubeIde/unificado"
   cmake -DBUILD=ON -P setup.cmake
   ```

   Proyectos disponibles: `unificado`, `tft_nico` y `oled/TAMAGOCHI`.

4. Al terminar, el comando imprime una línea como esta, con la ruta del workspace de CubeIDE en vuestro ordenador:

   ```
   Done. In STM32CubeIDE use the workspace C:/Users/<usuario>/cubeide_workspace_tamagotchi (File > Switch Workspace); <proyecto> is in it.
   ```

   Abrid CubeIDE con **ese workspace** (`File > Switch Workspace`). El proyecto ya está importado dentro.

### Importante

- No hay copia ni symlink: CubeIDE trabaja directamente sobre la carpeta del repo, así que lo que cambiéis en CubeIDE se refleja en git. `Drivers/`, `Middlewares/` y `Debug/` los descarga o genera el script y están en `.gitignore`, así que no llenan el repo.
- El workspace está fuera del repo (por defecto en `~/cubeide_workspace_tamagotchi`). Podéis cambiarlo con `-DWORKSPACE=<carpeta>` antes de `-P`.
- Si ejecutáis el comando otra vez, no pasa nada: detecta que el proyecto ya está en el workspace.
- Cerrad la ventana de CubeIDE antes de ejecutar el script; si el workspace está abierto, el script falla.
- Si CubeIDE no está en `C:\ST`, añadid `-DCUBEIDE=<ruta a stm32cubeide.exe>` antes de `-P`.
