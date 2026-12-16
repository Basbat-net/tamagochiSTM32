# Cómo regenerar los sprites

`png_a_sprites.py` convierte una imagen PNG con varias poses en ficheros de C++ que se pueden dibujar con `grafico::dibujarSprite()`.

## 1. Qué hace falta

- Python 3
- La librería Pillow: `pip install pillow`

Para compilar el proyecto **no** hace falta Python: los ficheros generados se guardan en el repositorio.

## 2. La imagen

- Guárdala en `assets/sprites/`.
- Las poses van en una rejilla. Por defecto es de **3x3** (9 poses); si es otra, usa `--rejilla`.
- El fondo tiene que ser transparente o blanco.
- Cada pose tiene que quedar dentro de su celda, sin tocar la de al lado, y ninguna celda puede estar vacía.
- Tiene que ser pixel art **ampliado**: cada píxel del dibujo es un cuadrado de varios píxeles de la imagen, todos del mismo tamaño.

## 3. El comando

Desde la carpeta `unificado` (las comillas en la ruta hacen falta por el espacio de `proyectos cubeIde`):

```bash
python3 tools/png_a_sprites.py assets/sprites/PETdog.png PERRO --preview /tmp/perro.png
```

- El primer parámetro es la imagen.
- El segundo es el nombre que tendrá en el código (letras sin acentos, números y `_`).
- `--preview` guarda una imagen ampliada con el resultado. **Mírala antes de probar en la placa.**

Se generan estos ficheros:

| Fichero | Contenido |
|---|---|
| `Core/Inc/sprites/perro.hpp` | la declaración de `PERRO` |
| `Core/Inc/sprites/poses.hpp` | los nombres de las poses (solo con rejilla 3x3) |
| `Core/Src/sprites/perro.cpp` | los píxeles |

**No los edites a mano:** la siguiente vez que se ejecute el script se sobrescriben. Después, refresca el proyecto en CubeIDE (F5) y súbelos al repositorio.

## 4. Opciones

| Opción | Para qué | Por defecto |
|---|---|---|
| `--tamano 40` | lado de cada sprite, en píxeles | 32 |
| `--rejilla 4x2` | columnas x filas de la imagen | 3x3 |
| `--bloque 21` | píxeles de la imagen por cada píxel del dibujo, si la medida automática falla | se mide solo |
| `--salida ruta` | carpeta donde escribir, en vez de `Core` (para hacer pruebas) | `Core` |
| `--preview ruta.png` | guarda una vista previa | no se guarda |

## 5. Usarlo en el código

```cpp
#include "sprites/perro.hpp"

grafico::dibujarSprite(frame, PERRO[POSE_DORMIDA], x, y);          // (x, y) es la esquina de arriba a la izquierda
grafico::dibujarSprite(frame, PERRO[POSE_MOV_IZQ_1], x, y, true);  // true = en espejo
```

En una hoja de 3x3 las poses se numeran por filas, de izquierda a derecha:

| | Columna 1 | Columna 2 | Columna 3 |
|---|---|---|---|
| Fila 1 | `POSE_REPOSO` | `POSE_DEFAULT` | `POSE_MOV_IZQ_2` |
| Fila 2 | `POSE_DORMIDA` | `POSE_MUY_ENFERMA` | `POSE_ENFERMA` |
| Fila 3 | `POSE_ESPALDAS` | `POSE_FELIZ` | `POSE_MOV_IZQ_1` |

Los nombres salen de la posición en la hoja, así que las imágenes nuevas tienen que respetar este orden.

Cada pose queda centrada en horizontal y apoyada en el borde de abajo del sprite.

## 6. Problemas habituales

| Mensaje o síntoma | Solución |
|---|---|
| `La pose mas grande mide N: usar --tamano N o mas` | añade `--tamano N`. Con los animales actuales, 40 vale para todos |
| `La celda X,Y esta vacia` | revisa `--rejilla` |
| `No module named 'PIL'` | `pip install pillow` |
| El dibujo sale deformado o con píxeles de más o de menos | pasa el tamaño del bloque a mano con `--bloque` |
| Colores cambiados en la pantalla (rojo por azul) | no es el script: mira `ORDEN_BGR` en `Core/Inc/pantalla.hpp` |

## Fondos de pantalla

Una imagen suelta (no una hoja de poses) se convierte en un sprite de 128x160 con `--fondo`:

```bash
python3 tools/png_a_sprites.py assets/sprites/pradera.png PRADERA --fondo
```

Si la imagen no mide 128x160 se escala hasta cubrir la pantalla y se recorta por el centro. Lo transparente queda blanco.

```cpp
#include "sprites/pradera.hpp"

grafico::dibujarFondo(frame, PRADERA);   // lo primero: lo que se dibuje despues queda encima
```

Cada fondo ocupa 40 KB de flash.

## Memoria

Los sprites son `const`, así que se quedan en la flash y no gastan RAM. Cada hoja de 9 poses ocupa unos 18 KB con tamaño 32 y 28 KB con tamaño 40 (de 512 KB). Solo ocupan los que se usan en el código.
