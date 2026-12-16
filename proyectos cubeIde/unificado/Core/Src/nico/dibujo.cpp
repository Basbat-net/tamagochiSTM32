// [UNIFICADO] Ayudas de dibujo del juego, todas hechas con la pantalla y grafico:: de Guillermo (ver dibujo.h)
#include "dibujo.h"
#include <string.h>
#include "Especies.h"

// ---------------------------------------------------------------------
//  El frame en el que se dibuja
// ---------------------------------------------------------------------
static PrestamoFrame prestamo;                 // el frame que tenemos prestado para dibujar
static const Frame *ultimoMandado = nullptr;   // la ultima imagen que se mando a la pantalla
static bool congelado = false;
static PrestamoFrame vacio;                    // prestamo sin frame: grafico:: no dibuja en el

void Dibujo::congelar(bool si)
    {
    congelado = si;
    }

PrestamoFrame &Dibujo::frame()
    {
    if (congelado)
        {
        return vacio;
        }
    if (!prestamo)
        {
        prestamo = pantallaObtener();          // espera a que la pantalla suelte uno
        Frame *nuevo = prestamo.frame();
        if (nuevo != nullptr)
            {
            if (ultimoMandado == nullptr)
                {
                grafico::rellenar(prestamo, Paleta::NEGRO);                       // el primero, en negro
                }
            else if (ultimoMandado != nuevo)
                {
                memcpy(nuevo->pixeles, ultimoMandado->pixeles, sizeof(nuevo->pixeles));   // seguimos donde lo dejamos
                }
            }
        }
    return prestamo;
    }

void Dibujo::mostrar()
    {
    if (congelado)
        {
        return;
        }
    frame();                                   // por si no se habia dibujado nada
    ultimoMandado = prestamo.frame();
    prestamo.presentar();
    }

// ---------------------------------------------------------------------
//  Texto
// ---------------------------------------------------------------------
void Dibujo::textoCentrado(PrestamoFrame &f, int y, const char *texto, Pixel color, int escala)
    {
    int n = static_cast<int>(strlen(texto));
    int ancho = n * AVANCE_LETRA * escala - escala;
    grafico::texto(f, texto, static_cast<int16_t>((PANTALLA_ANCHO - ancho) / 2), static_cast<int16_t>(y), color,
                   static_cast<uint8_t>(escala));
    }

void Dibujo::caracter(PrestamoFrame &f, int x, int y, char c, Pixel color, int escala)
    {
    char t[2] = { c, '\0' };
    grafico::texto(f, t, static_cast<int16_t>(x), static_cast<int16_t>(y), color, static_cast<uint8_t>(escala));
    }

// ---------------------------------------------------------------------
//  Barras
// ---------------------------------------------------------------------
void Dibujo::barra(PrestamoFrame &f, int x, int y, int ancho, int alto, int valor, int maxValor,
                   Pixel colorRelleno, Pixel colorBorde)
    {
    if (valor < 0) valor = 0;
    if (valor > maxValor) valor = maxValor;
    grafico::rectanguloRelleno(f, x, y, ancho, alto, Paleta::NEGRO);
    grafico::rectangulo(f, x, y, ancho, alto, colorBorde);
    int relleno = (maxValor > 0) ? (valor * (ancho - 2)) / maxValor : 0;
    if (relleno > 0)
        {
        grafico::rectanguloRelleno(f, x + 1, y + 1, relleno, alto - 2, colorRelleno);
        }
    }

void Dibujo::barraRetro(PrestamoFrame &f, int x, int y, int ancho, int alto, int valor, int maxValor,
                        Pixel color, Pixel colorFondo)
    {
    if (valor < 0) valor = 0;
    if (valor > maxValor) valor = maxValor;
    if (ancho < 6 || alto < 5) return;
    grafico::rectanguloRelleno(f, x + 1, y + 1, ancho - 2, alto - 2, colorFondo);
    // Borde de 1 px con las esquinas recortadas
    grafico::rectanguloRelleno(f, x + 1, y, ancho - 2, 1, color);
    grafico::rectanguloRelleno(f, x + 1, y + alto - 1, ancho - 2, 1, color);
    grafico::rectanguloRelleno(f, x, y + 1, 1, alto - 2, color);
    grafico::rectanguloRelleno(f, x + ancho - 1, y + 1, 1, alto - 2, color);
    int relleno = (maxValor > 0) ? (valor * (ancho - 4)) / maxValor : 0;
    if (relleno > 0)
        {
        grafico::rectanguloRelleno(f, x + 2, y + 2, relleno, alto - 4, color);
        }
    }

// ---------------------------------------------------------------------
//  Formas y sprites
// ---------------------------------------------------------------------
void Dibujo::elipseRellena(PrestamoFrame &f, int cx, int cy, int rx, int ry, Pixel color)
    {
    // Fila a fila: en cada una se pinta un tramo horizontal
    for (int y = -ry; y <= ry; ++y)
        {
        int medio = -1;
        for (int x = 0; x <= rx; ++x)
            {
            if (x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry) medio = x;
            }
        if (medio >= 0)
            {
            grafico::rectanguloRelleno(f, cx - medio, cy + y, 2 * medio + 1, 1, color);
            }
        }
    }

void Dibujo::spriteEscalado(PrestamoFrame &f, const Sprite &s, int x, int y, int ancho, int alto,
                            bool espejo, Pixel silueta)
    {
    if (ancho <= 0 || alto <= 0) return;
    for (int py = 0; py < alto; ++py)
        {
        int sy = py * s.alto / alto;
        for (int px = 0; px < ancho; ++px)
            {
            int sx = px * s.ancho / ancho;
            if (espejo) sx = s.ancho - 1 - sx;
            Pixel c = s.datos[sy * s.ancho + sx];
            if (c == COLOR_TRANSPARENTE) continue;
            grafico::pixel(f, x + px, y + py, (silueta != Paleta::TRANSPARENTE) ? silueta : c);
            }
        }
    }

void Dibujo::mascota(PrestamoFrame &f, uint8_t especie, PoseMascota pose, int x, int y, int caja,
                     bool espejo, bool silueta)
    {
    const Sprite &s = Especies::obtener(especie).poses[pose];
    Pixel gris = silueta ? Paleta::GRIS_OSC : Paleta::TRANSPARENTE;
    if (s.ancho <= caja && s.alto <= caja)
        {
        // Cabe: a su tamano, centrado en horizontal y apoyado abajo (asi lo deja el script de Guillermo)
        int sx = x + (caja - s.ancho) / 2;
        int sy = y + caja - s.alto;
        if (silueta) spriteEscalado(f, s, sx, sy, s.ancho, s.alto, espejo, gris);
        else         grafico::dibujarSprite(f, s, sx, sy, espejo);
        }
    else
        {
        spriteEscalado(f, s, x, y, caja, caja, espejo, gris);   // no cabe: se reduce a la caja
        }
    }

void Dibujo::corazon(PrestamoFrame &f, int x, int y, Pixel color)
    {
    static const uint8_t CORAZON[5 * 5] = {
        0,1,0,1,0,
        1,1,1,1,1,
        1,1,1,1,1,
        0,1,1,1,0,
        0,0,1,0,0 };
    for (int dy = 0; dy < 5; ++dy)
        for (int dx = 0; dx < 5; ++dx)
            if (CORAZON[dy * 5 + dx]) grafico::pixel(f, x + dx, y + dy, color);
    }

// Fondo de todos los menus: cartel arriba con el titulo y marco de 6 niveles (interfaz de Javier)
void Dibujo::fondoMenu(PrestamoFrame &f, const char *titulo)
    {
    grafico::rellenar(f, Paleta::FONDO_OSC);

    // =============================================================
    // 1. CARTEL SUPERIOR REDONDEADO (x = 8..119, y = 4..23)
    // =============================================================
    // Contorno exterior indigo con esquinas redondeadas
    grafico::rectanguloRelleno(f, 9, 4, 110, 1, Paleta::MARCO_BORDE);
    grafico::rectanguloRelleno(f, 9, 23, 110, 1, Paleta::MARCO_BORDE);
    grafico::rectanguloRelleno(f, 8, 5, 1, 18, Paleta::MARCO_BORDE);
    grafico::rectanguloRelleno(f, 119, 5, 1, 18, Paleta::MARCO_BORDE);
    grafico::pixel(f, 9, 5, Paleta::MARCO_BORDE);
    grafico::pixel(f, 118, 5, Paleta::MARCO_BORDE);
    grafico::pixel(f, 9, 22, Paleta::MARCO_BORDE);
    grafico::pixel(f, 118, 22, Paleta::MARCO_BORDE);

    // Borde interior blanco redondeado
    grafico::rectanguloRelleno(f, 10, 5, 108, 18, Paleta::BLANCO);
    grafico::rectanguloRelleno(f, 9, 6, 110, 16, Paleta::BLANCO);

    // Relleno lavanda + sombra sutil inferior/derecha
    grafico::rectanguloRelleno(f, 11, 7, 106, 14, Paleta::TITULO_BG);
    grafico::rectanguloRelleno(f, 11, 19, 106, 2, Paleta::TITULO_SOMBRA);
    grafico::rectanguloRelleno(f, 115, 7, 2, 14, Paleta::TITULO_SOMBRA);

    // Titulo centrado en fuente 5x7 negrita
    textoCentrado(f, 10, titulo, Paleta::TITULO_TXT);

    // =============================================================
    // 2. MARCO PRINCIPAL DE 6 NIVELES (x = 2..125, y = 27..157)
    // =============================================================
    // Nivel 1: Contorno exterior indigo continuo
    grafico::rectangulo(f, 2, 27, 124, 131, Paleta::MARCO_BORDE);

    // Nivel 2: Bisel exterior (arriba/izq luz, abajo/der sombra)
    grafico::rectanguloRelleno(f, 3, 28, 122, 1, Paleta::MARCO_LUZ);
    grafico::rectanguloRelleno(f, 3, 28, 1, 129, Paleta::MARCO_LUZ);
    grafico::rectanguloRelleno(f, 3, 156, 122, 1, Paleta::MARCO_OSC);
    grafico::rectanguloRelleno(f, 124, 29, 1, 128, Paleta::MARCO_OSC);

    // Nivel 3: Cuerpo medio en azul pizarra (2 px de grosor)
    grafico::rectangulo(f, 4, 29, 120, 127, Paleta::MARCO_MEDIO);
    grafico::rectangulo(f, 5, 30, 118, 125, Paleta::MARCO_MEDIO);

    // Nivel 4: Ranura profunda
    grafico::rectangulo(f, 6, 31, 116, 123, Paleta::MARCO_OSC);

    // Nivel 5: Bisel interior rehundido (arriba/izq sombra, abajo/der luz)
    grafico::rectanguloRelleno(f, 7, 32, 114, 1, Paleta::MARCO_INT_OSC);
    grafico::rectanguloRelleno(f, 7, 32, 1, 121, Paleta::MARCO_INT_OSC);
    grafico::rectanguloRelleno(f, 7, 152, 114, 1, Paleta::MARCO_INT_LUZ);
    grafico::rectanguloRelleno(f, 120, 33, 1, 120, Paleta::MARCO_INT_LUZ);

    // Nivel 6: Linea interior de contacto con el panel crema
    grafico::rectangulo(f, 8, 33, 112, 119, Paleta::MARCO_BORDE);

    // =============================================================
    // 3. TRAMO CENTRAL LATERAL EN 6 NIVELES CREMA (y = 48..136)
    //    Mantiene el relieve 3D sin romper el borde en el centro
    // =============================================================
    const int yCen = 48;
    const int hCen = 89;

    // Cierre limpio de los capuchones azul pizarra arriba y abajo
    grafico::rectanguloRelleno(f, 3, yCen - 1, 6, 1, Paleta::MARCO_OSC);
    grafico::rectanguloRelleno(f, 119, yCen - 1, 6, 1, Paleta::MARCO_OSC);
    grafico::rectanguloRelleno(f, 3, yCen + hCen, 6, 1, Paleta::MARCO_LUZ);
    grafico::rectanguloRelleno(f, 119, yCen + hCen, 6, 1, Paleta::MARCO_LUZ);

    // Borde izquierdo (x = 2 sigue en MARCO_BORDE, x = 3..8 en tonos crema)
    grafico::rectanguloRelleno(f, 3, yCen, 1, hCen, Paleta::CREMA_LUZ);   // Nivel 2: luz
    grafico::rectanguloRelleno(f, 4, yCen, 2, hCen, Paleta::CREMA);       // Nivel 3: cuerpo
    grafico::rectanguloRelleno(f, 6, yCen, 1, hCen, Paleta::CREMA_SOM1);  // Nivel 4: ranura
    grafico::rectanguloRelleno(f, 7, yCen, 1, hCen, Paleta::CREMA_SOM2);  // Nivel 5: sombra
    grafico::rectanguloRelleno(f, 8, yCen, 1, hCen, Paleta::CREMA_SOM1);  // Nivel 6: contacto

    // Borde derecho (x = 119..124 en tonos crema, x = 125 sigue en MARCO_BORDE)
    grafico::rectanguloRelleno(f, 119, yCen, 1, hCen, Paleta::CREMA_SOM1); // Nivel 6: contacto
    grafico::rectanguloRelleno(f, 120, yCen, 1, hCen, Paleta::CREMA_LUZ);  // Nivel 5: luz interior
    grafico::rectanguloRelleno(f, 121, yCen, 1, hCen, Paleta::CREMA_SOM1); // Nivel 4: ranura
    grafico::rectanguloRelleno(f, 122, yCen, 2, hCen, Paleta::CREMA);      // Nivel 3: cuerpo
    grafico::rectanguloRelleno(f, 124, yCen, 1, hCen, Paleta::CREMA_SOM2); // Nivel 2: sombra ext.

    // =============================================================
    // 4. INTERIOR CREMA UNIFORME (x = 9..118, y = 34..150)
    // =============================================================
    grafico::rectanguloRelleno(f, 9, 34, 110, 117, Paleta::CREMA);
    }
