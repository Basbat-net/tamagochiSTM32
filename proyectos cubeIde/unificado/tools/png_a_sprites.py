#!/usr/bin/env python3
"""Convierte una hoja de poses (PNG) en sprites para grafico::dibujarSprite().

Basado en herramientas/png_a_sprites.py de tft_nico (de ahi sale el quitar el fondo y las motas sueltas).

    python3 tools/png_a_sprites.py <hoja.png> <NOMBRE> [--tamano 32] [--preview vista.png]

Genera Core/Inc/sprites/<nombre>.hpp y Core/Src/sprites/<nombre>.cpp. En el codigo:

    #include "sprites/perro.hpp"
    grafico::dibujarSprite(frame, PERRO[POSE_DORMIDA], x, y);

La hoja es pixel art ampliado: cada "pixel" del dibujo es un bloque de varios pixeles de la imagen. El script mide el tamano del
bloque y saca un pixel por bloque, asi todas las poses quedan a la misma escala. Necesita Pillow (pip install pillow).
"""
import argparse
import cmath
import math
import re
import sys
from collections import Counter, deque
from pathlib import Path

from PIL import Image

POSES_3X3 = ["REPOSO", "DEFAULT", "MOV_IZQ_2", "DORMIDA", "MUY_ENFERMA", "ENFERMA", "ESPALDAS", "FELIZ", "MOV_IZQ_1"]
TRANSPARENTE = 0xF81F      # el mismo que COLOR_TRANSPARENTE en grafico.hpp
DISTANCIA_MISMO_COLOR = 40  # colores mas parecidos que esto se juntan (los degradados y el ruido de la imagen)


def recortar_dibujo(imagen):
    """Quita el fondo de una celda. Devuelve una mascara (True = dibujo) del mismo tamano."""
    ancho, alto = imagen.size
    datos = list(imagen.getdata())
    con_alfa = datos[0][3] < 128 and datos[-1][3] < 128   # si ya trae transparencia, el blanco NO es fondo

    def es_fondo(p):
        return p[3] < 128 or (not con_alfa and min(p[:3]) > 238)

    fondo = bytearray(ancho * alto)
    cola = deque()

    def marcar(x, y):
        i = y * ancho + x
        if not fondo[i] and es_fondo(datos[i]):
            fondo[i] = 1
            cola.append((x, y))

    # El fondo es lo que se alcanza desde el borde (asi el blanco de dentro del dibujo se respeta)
    for x in range(ancho):
        marcar(x, 0)
        marcar(x, alto - 1)
    for y in range(alto):
        marcar(0, y)
        marcar(ancho - 1, y)
    while cola:
        x, y = cola.popleft()
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < ancho and 0 <= ny < alto:
                marcar(nx, ny)

    # Quedarse solo con el dibujo: fuera las motas sueltas de otras celdas
    grupo = [0] * (ancho * alto)
    tamanos = {}
    for inicio in range(ancho * alto):
        if fondo[inicio] or grupo[inicio]:
            continue
        n = len(tamanos) + 1
        grupo[inicio] = n
        pendientes = [inicio]
        cuenta = 0
        while pendientes:
            i = pendientes.pop()
            cuenta += 1
            x, y = i % ancho, i // ancho
            for ny in range(max(0, y - 1), min(alto, y + 2)):
                for nx in range(max(0, x - 1), min(ancho, x + 2)):
                    j = ny * ancho + nx
                    if not fondo[j] and not grupo[j]:
                        grupo[j] = n
                        pendientes.append(j)
        tamanos[n] = cuenta
    if not tamanos:
        return None
    minimo = max(tamanos.values()) * 0.15
    return [not fondo[i] and tamanos[grupo[i]] >= minimo for i in range(ancho * alto)]


def perfiles(celda, mascara):
    """Cuanto cambia la imagen entre cada columna (y cada fila) y la siguiente."""
    ancho, alto = celda.size
    px = [p[:3] if m else (-255, -255, -255) for p, m in zip(celda.getdata(), mascara)]
    columnas, filas = [0.0] * ancho, [0.0] * alto
    for y in range(alto):
        for x in range(ancho):
            p = px[y * ancho + x]
            if x + 1 < ancho:
                d = sum(abs(a - b) for a, b in zip(p, px[y * ancho + x + 1]))
                if d > 90:
                    columnas[x + 1] += d
            if y + 1 < alto:
                d = sum(abs(a - b) for a, b in zip(p, px[(y + 1) * ancho + x]))
                if d > 90:
                    filas[y + 1] += d
    return columnas, filas


def onda(perfil, periodo):
    return sum(v * cmath.exp(2j * math.pi * i / periodo) for i, v in enumerate(perfil) if v)


def medir_bloque(todos_los_perfiles):
    """El lado del bloque: el periodo mas grande con el que los bordes caen casi tan alineados como con el mejor."""
    total = sum(sum(p) for p in todos_los_perfiles)
    nota = {d / 20: sum(abs(onda(p, d / 20)) for p in todos_los_perfiles) / total for d in range(4 * 20, 64 * 20)}
    mejor = max(nota.values())
    candidatos = [d for d in nota if nota[d] >= 0.8 * mejor]
    grande = max(candidatos)
    return max((d for d in candidatos if d > grande * 0.9), key=nota.get), mejor


def origen_rejilla(perfil, periodo):
    """Donde empieza el primer bloque."""
    return (cmath.phase(onda(perfil, periodo)) / (2 * math.pi) * periodo) % periodo


def muestrear(celda, mascara, bloque, origen_x, origen_y):
    """Un color por bloque (o None), mirando solo el centro del bloque: asi no entra el borde difuminado."""
    ancho, alto = celda.size
    px = celda.load()
    puntos = {}
    for by in range(-1, int(alto / bloque) + 1):
        for bx in range(-1, int(ancho / bloque) + 1):
            dentro, fuera = [], 0
            for j in range(5):
                for i in range(5):
                    x = int(origen_x + (bx + 0.25 + i * 0.125) * bloque)
                    y = int(origen_y + (by + 0.25 + j * 0.125) * bloque)
                    if 0 <= x < ancho and 0 <= y < alto and mascara[y * ancho + x]:
                        dentro.append(px[x, y][:3])
                    else:
                        fuera += 1
            if len(dentro) > fuera:
                puntos[(bx, by)] = tuple(sorted(c[k] for c in dentro)[len(dentro) // 2] for k in range(3))
    if not puntos:
        return {}
    x0 = min(x for x, _ in puntos)
    y0 = min(y for _, y in puntos)
    return {(x - x0, y - y0): c for (x, y), c in puntos.items()}


def juntar_colores(poses):
    """Sustituye los colores casi iguales por el mas repetido."""
    cuenta = Counter(c for pose in poses for c in pose.values())
    principales, cambio = [], {}
    for color, _ in cuenta.most_common():
        cercano = next((p for p in principales if math.dist(color, p) < DISTANCIA_MISMO_COLOR), None)
        if cercano is None:
            principales.append(color)
        cambio[color] = cercano or color
    return [{xy: cambio[c] for xy, c in pose.items()} for pose in poses]


def a_rgb565(color):
    r, g, b = color
    valor = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    return valor - 1 if valor == TRANSPARENTE else valor   # que un magenta del dibujo no desaparezca


def generar_fondo(args, nombre):
    """--fondo: la imagen entera como un solo sprite del tamano de la pantalla (sin buscar bloques ni quitar el fondo)."""
    ancho, alto = 128, 160
    imagen = Image.open(args.hoja).convert("RGBA")
    base = Image.new("RGBA", imagen.size, (255, 255, 255, 255))   # lo transparente queda blanco
    imagen = Image.alpha_composite(base, imagen).convert("RGB")
    # Si no mide 128x160: se escala hasta cubrir la pantalla y se recorta lo que sobra por el centro
    escala = max(ancho / imagen.width, alto / imagen.height)
    imagen = imagen.resize((max(ancho, round(imagen.width * escala)), max(alto, round(imagen.height * escala))), Image.NEAREST)
    x, y = (imagen.width - ancho) // 2, (imagen.height - alto) // 2
    imagen = imagen.crop((x, y, x + ancho, y + alto))
    datos = [a_rgb565(c) for c in imagen.getdata()]

    fichero = nombre.lower()
    cabecera = args.salida / "Inc" / "sprites"
    fuente = args.salida / "Src" / "sprites"
    cabecera.mkdir(parents=True, exist_ok=True)
    fuente.mkdir(parents=True, exist_ok=True)
    aviso = "// GENERADO por tools/png_a_sprites.py a partir de %s. No editar a mano\n" % args.hoja.name
    (cabecera / (fichero + ".hpp")).write_text(
        aviso + "#ifndef SPRITES_%s_HPP\n#define SPRITES_%s_HPP\n\n#include \"grafico.hpp\"\n\nextern const Sprite %s;\n\n#endif\n"
        % (nombre, nombre, nombre))
    filas = "".join("    " + ",".join("0x%04X" % v for v in datos[f * ancho:(f + 1) * ancho]) + ",\n" for f in range(alto))
    (fuente / (fichero + ".cpp")).write_text(
        aviso + '#include "sprites/%s.hpp"\n\nstatic const Pixel %s_DATOS[%d * %d] =\n    {\n%s    };\n\nconst Sprite %s = {%d, %d, %s_DATOS};\n'
        % (fichero, nombre, ancho, alto, filas, nombre, ancho, alto, nombre))
    print("Escrito %s y %s (%d bytes de flash)" % (cabecera / (fichero + ".hpp"), fuente / (fichero + ".cpp"), ancho * alto * 2))
    if args.preview:
        imagen.resize((ancho * 4, alto * 4), Image.NEAREST).save(args.preview)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("hoja", type=Path)
    ap.add_argument("nombre", help="nombre en el codigo, por ejemplo PERRO")
    ap.add_argument("--tamano", type=int, default=32, help="lado de cada sprite (por defecto 32)")
    ap.add_argument("--rejilla", default="3x3", help="columnas x filas de la hoja (por defecto 3x3)")
    ap.add_argument("--bloque", type=float, help="pixeles de la imagen por pixel del dibujo (si la medida automatica falla)")
    ap.add_argument("--salida", type=Path, default=Path(__file__).resolve().parent.parent / "Core", help="carpeta Core")
    ap.add_argument("--preview", type=Path, help="guarda un PNG ampliado con el resultado")
    ap.add_argument("--fondo", action="store_true", help="la imagen es un fondo de pantalla (128x160), no una hoja de poses")
    args = ap.parse_args()

    nombre = args.nombre.upper()
    if not re.fullmatch(r"[A-Z_][A-Z0-9_]*", nombre):
        sys.exit("El nombre solo puede tener letras sin acentos, numeros y _")
    if args.fondo:
        generar_fondo(args, nombre)
        return
    columnas, filas = (int(v) for v in args.rejilla.lower().split("x"))

    imagen = Image.open(args.hoja).convert("RGBA")
    celdas = []
    for f in range(filas):
        for c in range(columnas):
            celda = imagen.crop((c * imagen.width // columnas, f * imagen.height // filas,
                                 (c + 1) * imagen.width // columnas, (f + 1) * imagen.height // filas))
            mascara = recortar_dibujo(celda)
            if mascara is None:
                sys.exit("La celda %d,%d esta vacia: revisar --rejilla" % (c + 1, f + 1))
            celdas.append((celda, mascara, perfiles(celda, mascara)))

    bloque = args.bloque
    if not bloque:
        bloque, calidad = medir_bloque([p for _, _, par in celdas for p in par])
        print("Bloque medido: %.2f pixeles (alineacion %.0f %%)" % (bloque, calidad * 100))

    poses = juntar_colores([muestrear(celda, mascara, bloque, origen_rejilla(px, bloque), origen_rejilla(py, bloque))
                            for celda, mascara, (px, py) in celdas])
    medidas = [(max(x for x, _ in p) + 1, max(y for _, y in p) + 1) for p in poses]
    mayor = max(max(m) for m in medidas)
    print("Poses (ancho x alto): " + ", ".join("%dx%d" % m for m in medidas))
    if mayor > args.tamano:
        sys.exit("La pose mas grande mide %d: usar --tamano %d o mas" % (mayor, mayor))

    # Cada pose centrada en horizontal y apoyada abajo
    n = args.tamano
    sprites = []
    for pose, (ancho, alto) in zip(poses, medidas):
        dx, dy = (n - ancho) // 2, n - alto
        datos = [TRANSPARENTE] * (n * n)
        for (x, y), color in pose.items():
            datos[(y + dy) * n + x + dx] = a_rgb565(color)
        sprites.append(datos)

    es_mascota = (columnas, filas) == (3, 3)
    total = len(sprites)
    fichero = nombre.lower()
    cabecera = args.salida / "Inc" / "sprites"
    fuente = args.salida / "Src" / "sprites"
    cabecera.mkdir(parents=True, exist_ok=True)
    fuente.mkdir(parents=True, exist_ok=True)
    aviso = "// GENERADO por tools/png_a_sprites.py a partir de %s. No editar a mano\n" % args.hoja.name

    h = [aviso, "#ifndef SPRITES_%s_HPP\n#define SPRITES_%s_HPP\n\n" % (nombre, nombre), '#include "grafico.hpp"\n']
    if es_mascota:
        (cabecera / "poses.hpp").write_text(
            "// GENERADO por tools/png_a_sprites.py: el orden de las poses en una hoja de 3x3\n"
            "#ifndef SPRITES_POSES_HPP\n#define SPRITES_POSES_HPP\n\nenum PoseMascota\n    {\n"
            + "".join("    POSE_%s,\n" % p for p in POSES_3X3) + "    };\n\n#endif\n")
        h.append('#include "sprites/poses.hpp"\n')
    h.append("\nextern const Sprite %s[%d];\n\n#endif\n" % (nombre, total))
    (cabecera / (fichero + ".hpp")).write_text("".join(h))

    s = [aviso, '#include "sprites/%s.hpp"\n\n// Todo es const: se queda en la flash y no gasta RAM\n' % fichero]
    for i, datos in enumerate(sprites):
        titulo = " (POSE_%s)" % POSES_3X3[i] if es_mascota else ""
        s.append("static const Pixel %s_%d[%d * %d] =%s\n    {\n" % (nombre, i, n, n, "   //" + titulo if titulo else ""))
        for y in range(n):
            s.append("    " + ",".join("0x%04X" % v for v in datos[y * n:(y + 1) * n]) + ",\n")
        s.append("    };\n\n")
    s.append("const Sprite %s[%d] =\n    {\n" % (nombre, total))
    s.extend("    {%d, %d, %s_%d},\n" % (n, n, nombre, i) for i in range(total))
    s.append("    };\n")
    (fuente / (fichero + ".cpp")).write_text("".join(s))
    print("Escrito %s y %s (%d bytes de flash)" % (cabecera / (fichero + ".hpp"), fuente / (fichero + ".cpp"), total * n * n * 2))

    if args.preview:
        zoom = 4
        vista = Image.new("RGB", (total * (n + 2) * zoom, n * zoom), (90, 130, 100))
        for k, datos in enumerate(sprites):
            for i, v in enumerate(datos):
                if v != TRANSPARENTE:
                    color = ((v >> 11) * 255 // 31, ((v >> 5) & 0x3F) * 255 // 63, (v & 0x1F) * 255 // 31)
                    x, y = k * (n + 2) + i % n, i // n
                    vista.paste(color, (x * zoom, y * zoom, (x + 1) * zoom, (y + 1) * zoom))
        vista.save(args.preview)


if __name__ == "__main__":
    main()
