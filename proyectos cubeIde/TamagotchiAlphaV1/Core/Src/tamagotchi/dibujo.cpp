// [UNIFICADO] Ayudas de dibujo del juego, todas hechas con la pantalla y grafico:: de Guillermo (ver dibujo.h)
#include "dibujo.h"
#include <string.h>
#include "Especies.h"

// ---------------------------------------------------------------------
//  Modo Dia / Noche (LDR)
// ---------------------------------------------------------------------
static bool modoNocheActivo = false;

void Dibujo::fijarModoNoche(bool noche)
    {
    modoNocheActivo = noche;
    }

bool Dibujo::esModoNoche()
    {
    return modoNocheActivo;
    }

Pixel Dibujo::colorPanel()        { return modoNocheActivo ? Paleta::NOCHE_PANEL         : Paleta::CREMA; }
Pixel Dibujo::colorTexto()        { return modoNocheActivo ? Paleta::NOCHE_TXT_PRINCIPAL : Paleta::NEGRO; }
Pixel Dibujo::colorTextoGris()    { return modoNocheActivo ? Paleta::NOCHE_TXT_GRIS      : Paleta::TXT_GRIS; }
Pixel Dibujo::colorTituloBg()     { return modoNocheActivo ? Paleta::NOCHE_TITULO_BG     : Paleta::TITULO_BG; }
Pixel Dibujo::colorTituloSombra() { return modoNocheActivo ? Paleta::NOCHE_TITULO_SOMBRA : Paleta::TITULO_SOMBRA; }
Pixel Dibujo::colorTituloTxt()    { return modoNocheActivo ? Paleta::NOCHE_TITULO_TXT    : Paleta::TITULO_TXT; }
Pixel Dibujo::colorMarcoBorde()   { return modoNocheActivo ? Paleta::NOCHE_MARCO_BORDE   : Paleta::MARCO_BORDE; }
Pixel Dibujo::colorStatCom()      { return modoNocheActivo ? Paleta::NOCHE_STAT_COM      : Paleta::STAT_COM; }
Pixel Dibujo::colorStatFel()      { return modoNocheActivo ? Paleta::NOCHE_STAT_FEL      : Paleta::STAT_FEL; }
Pixel Dibujo::colorStatEne()      { return modoNocheActivo ? Paleta::NOCHE_STAT_ENE      : Paleta::STAT_ENE; }
Pixel Dibujo::colorStatSuc()      { return modoNocheActivo ? Paleta::NOCHE_STAT_SUC      : Paleta::STAT_SUC; }
Pixel Dibujo::colorStatRojo()     { return modoNocheActivo ? Paleta::NOCHE_STAT_ROJO     : Paleta::STAT_ROJO; }
Pixel Dibujo::colorStatMorado()   { return modoNocheActivo ? Paleta::NOCHE_STAT_MORADO   : Paleta::STAT_MORADO; }
Pixel Dibujo::colorCielo()        { return modoNocheActivo ? Paleta::NOCHE_CIELO         : Paleta::CIAN; }
Pixel Dibujo::colorCesped()       { return modoNocheActivo ? Paleta::NOCHE_CESPED        : Paleta::VERDE; }
Pixel Dibujo::colorCespedOsc()    { return modoNocheActivo ? Paleta::NOCHE_CESPED_OSC    : Paleta::VERDE_OSC; }
Pixel Dibujo::colorTierra()       { return modoNocheActivo ? Paleta::NOCHE_TIERRA        : Paleta::MARRON; }

// Tinte nocturno lunar rapido (~22% hacia azul marino, sin divisiones)
static inline Pixel aplicarTinteNoche(Pixel c)
    {
    constexpr uint32_t R_DEST = (Paleta::NOCHE_TINTE_SPRITE >> 11) & 0x1Fu;
    constexpr uint32_t G_DEST = (Paleta::NOCHE_TINTE_SPRITE >> 5) & 0x3Fu;
    constexpr uint32_t B_DEST =  Paleta::NOCHE_TINTE_SPRITE & 0x1Fu;
    constexpr uint32_t PESO   = 56u;
    constexpr uint32_t RESTO  = 256u - PESO;
    const uint32_t r = (((c >> 11) & 0x1Fu) * RESTO + R_DEST * PESO + 128u) >> 8;
    const uint32_t g = (((c >> 5)  & 0x3Fu) * RESTO + G_DEST * PESO + 128u) >> 8;
    const uint32_t b = (( c        & 0x1Fu) * RESTO + B_DEST * PESO + 128u) >> 8;
    return static_cast<Pixel>((r << 11) | (g << 5) | b);
    }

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
    if (colorFondo == Paleta::TRANSPARENTE)
        {
        colorFondo = colorPanel();
        }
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

void Dibujo::sprite(PrestamoFrame &f, const Sprite &s, int x, int y, bool espejo)
    {
    if (!modoNocheActivo)
        {
        grafico::dibujarSprite(f, s, static_cast<int16_t>(x), static_cast<int16_t>(y), espejo);
        return;
        }
    Frame *frame = f.frame();
    if (frame == nullptr || s.datos == nullptr)
        {
        return;
        }
    int colIni = (x < 0) ? -x : 0;
    int colFin = (x + s.ancho > PANTALLA_ANCHO) ? (PANTALLA_ANCHO - x) : s.ancho;
    int filIni = (y < 0) ? -y : 0;
    int filFin = (y + s.alto > PANTALLA_ALTO) ? (PANTALLA_ALTO - y) : s.alto;
    for (int fila = filIni; fila < filFin; ++fila)
        {
        for (int col = colIni; col < colFin; ++col)
            {
            int origen = espejo ? (s.ancho - 1 - col) : col;
            Pixel c = s.datos[fila * s.ancho + origen];
            if (c != COLOR_TRANSPARENTE)
                {
                frame->pixeles[(y + fila) * PANTALLA_ANCHO + (x + col)] = aplicarTinteNoche(c);
                }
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
            Pixel final = (silueta != Paleta::TRANSPARENTE)
                              ? silueta
                              : (modoNocheActivo ? aplicarTinteNoche(c) : c);
            grafico::pixel(f, static_cast<int16_t>(x + px), static_cast<int16_t>(y + py), final);
            }
        }
    }

void Dibujo::mascota(PrestamoFrame &f, uint8_t especie, PoseMascota pose, int x, int y, int caja,
                     bool espejo, bool silueta)
    {
    const Sprite &s = Especies::obtener(especie).poses[pose];
    Pixel gris = silueta ? (modoNocheActivo ? Paleta::NOCHE_MARCO_LUZ : Paleta::GRIS_OSC)
                         : Paleta::TRANSPARENTE;
    if (s.ancho <= caja && s.alto <= caja)
        {
        // Cabe: a su tamano, centrado en horizontal y apoyado abajo (asi lo deja el script de Guillermo)
        int sx = x + (caja - s.ancho) / 2;
        int sy = y + caja - s.alto;
        if (silueta) spriteEscalado(f, s, sx, sy, s.ancho, s.alto, espejo, gris);
        else         Dibujo::sprite(f, s, sx, sy, espejo);
        }
    else
        {
        spriteEscalado(f, s, x, y, caja, caja, espejo, gris);   // no cabe: se reduce a la caja
        }
    }

void Dibujo::cieloJuego(PrestamoFrame &f, int yInicio, int yFin, uint32_t ahora)
    {
    if (yFin <= yInicio) return;
    if (!modoNocheActivo)
        {
        grafico::rectanguloRelleno(f, 0, static_cast<int16_t>(yInicio), PANTALLA_ANCHO,
                                   static_cast<int16_t>(yFin - yInicio), Paleta::CIAN);
        return;
        }

    // Cielo azul marino (modo noche)
    grafico::rectanguloRelleno(f, 0, static_cast<int16_t>(yInicio), PANTALLA_ANCHO,
                               static_cast<int16_t>(yFin - yInicio), Paleta::NOCHE_CIELO);

    // Estrellas que titilan suavemente
    static const uint8_t ESTRELLAS[12][2] = {
        {10, 8}, {26, 20}, {42, 6}, {58, 28}, {74, 12}, {88, 24},
        {16, 42}, {35, 52}, {62, 46}, {82, 50}, {114, 40}, {48, 16}
    };
    const int altoCielo = yFin - yInicio;
    for (int i = 0; i < 12; ++i)
        {
        int sy = yInicio + ESTRELLAS[i][1];
        if (sy >= yFin - 6) continue;
        int sx = ESTRELLAS[i][0];
        int brillo = static_cast<int>((ahora / 300u + static_cast<uint32_t>(i) * 3u) % 6u);
        if (brillo == 5) continue;
        Pixel c = (brillo == 0) ? Paleta::AMARILLO : Paleta::BLANCO;
        grafico::pixel(f, static_cast<int16_t>(sx), static_cast<int16_t>(sy), c);
        if ((brillo == 0 || i % 4 == 0) && altoCielo > 24)
            {
            grafico::pixel(f, static_cast<int16_t>(sx - 1), static_cast<int16_t>(sy), c);
            grafico::pixel(f, static_cast<int16_t>(sx + 1), static_cast<int16_t>(sy), c);
            grafico::pixel(f, static_cast<int16_t>(sx), static_cast<int16_t>(sy - 1), c);
            grafico::pixel(f, static_cast<int16_t>(sx), static_cast<int16_t>(sy + 1), c);
            }
        }

    // Luna creciente en la esquina superior derecha del cielo
    if (altoCielo >= 24)
        {
        const int16_t lx = 108;
        const int16_t ly = static_cast<int16_t>(yInicio + 13);
        grafico::circuloRelleno(f, lx, ly, 7, Paleta::AMARILLO);
        grafico::circuloRelleno(f, static_cast<int16_t>(lx + 3), static_cast<int16_t>(ly - 2), 6, Paleta::NOCHE_CIELO);
        grafico::pixel(f, static_cast<int16_t>(lx - 4), static_cast<int16_t>(ly + 2), Paleta::NARANJA);
        }
    }

void Dibujo::iconoCiclo(PrestamoFrame &f, int x, int y)
    {
    if (!modoNocheActivo)
        {
        // Sol pequeno (9x9)
        grafico::circuloRelleno(f, static_cast<int16_t>(x + 4), static_cast<int16_t>(y + 4), 2, Paleta::AMARILLO);
        grafico::pixel(f, static_cast<int16_t>(x + 4), static_cast<int16_t>(y),     Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x + 4), static_cast<int16_t>(y + 8), Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x),     static_cast<int16_t>(y + 4), Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x + 8), static_cast<int16_t>(y + 4), Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x + 1), static_cast<int16_t>(y + 1), Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x + 7), static_cast<int16_t>(y + 1), Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x + 1), static_cast<int16_t>(y + 7), Paleta::NARANJA);
        grafico::pixel(f, static_cast<int16_t>(x + 7), static_cast<int16_t>(y + 7), Paleta::NARANJA);
        }
    else
        {
        // Luna creciente + estrellita (9x9)
        grafico::circuloRelleno(f, static_cast<int16_t>(x + 4), static_cast<int16_t>(y + 4), 3, Paleta::AMARILLO);
        grafico::circuloRelleno(f, static_cast<int16_t>(x + 6), static_cast<int16_t>(y + 3), 3, Paleta::NOCHE_PANEL);
        grafico::pixel(f, static_cast<int16_t>(x + 8), static_cast<int16_t>(y + 1), Paleta::BLANCO);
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
// Se adapta automaticamente al tema claro (DIA) u oscuro (NOCHE).
void Dibujo::fondoMenu(PrestamoFrame &f, const char *titulo)
    {
    const Pixel cFondoOsc     = modoNocheActivo ? Paleta::NOCHE_FONDO_OSC     : Paleta::FONDO_OSC;
    const Pixel cMarcoBorde   = modoNocheActivo ? Paleta::NOCHE_MARCO_BORDE   : Paleta::MARCO_BORDE;
    const Pixel cMarcoLuz     = modoNocheActivo ? Paleta::NOCHE_MARCO_LUZ     : Paleta::MARCO_LUZ;
    const Pixel cMarcoMedio   = modoNocheActivo ? Paleta::NOCHE_MARCO_MEDIO   : Paleta::MARCO_MEDIO;
    const Pixel cMarcoOsc     = modoNocheActivo ? Paleta::NOCHE_MARCO_OSC     : Paleta::MARCO_OSC;
    const Pixel cMarcoIntLuz  = modoNocheActivo ? Paleta::NOCHE_MARCO_INT_LUZ : Paleta::MARCO_INT_LUZ;
    const Pixel cMarcoIntOsc  = modoNocheActivo ? Paleta::NOCHE_MARCO_INT_OSC : Paleta::MARCO_INT_OSC;
    const Pixel cTituloBorde  = modoNocheActivo ? Paleta::NOCHE_TITULO_BORDE  : Paleta::BLANCO;
    const Pixel cTituloBg     = modoNocheActivo ? Paleta::NOCHE_TITULO_BG     : Paleta::TITULO_BG;
    const Pixel cTituloSombra = modoNocheActivo ? Paleta::NOCHE_TITULO_SOMBRA : Paleta::TITULO_SOMBRA;
    const Pixel cTituloTxt    = modoNocheActivo ? Paleta::NOCHE_TITULO_TXT    : Paleta::TITULO_TXT;
    const Pixel cPanelLuz     = modoNocheActivo ? Paleta::NOCHE_PANEL_LUZ     : Paleta::CREMA_LUZ;
    const Pixel cPanel        = modoNocheActivo ? Paleta::NOCHE_PANEL         : Paleta::CREMA;
    const Pixel cPanelSom1    = modoNocheActivo ? Paleta::NOCHE_PANEL_SOM1    : Paleta::CREMA_SOM1;
    const Pixel cPanelSom2    = modoNocheActivo ? Paleta::NOCHE_PANEL_SOM2    : Paleta::CREMA_SOM2;

    grafico::rellenar(f, cFondoOsc);

    // =============================================================
    // 1. CARTEL SUPERIOR REDONDEADO (x = 8..119, y = 4..23)
    // =============================================================
    // Contorno exterior indigo con esquinas redondeadas
    grafico::rectanguloRelleno(f, 9, 4, 110, 1, cMarcoBorde);
    grafico::rectanguloRelleno(f, 9, 23, 110, 1, cMarcoBorde);
    grafico::rectanguloRelleno(f, 8, 5, 1, 18, cMarcoBorde);
    grafico::rectanguloRelleno(f, 119, 5, 1, 18, cMarcoBorde);
    grafico::pixel(f, 9, 5, cMarcoBorde);
    grafico::pixel(f, 118, 5, cMarcoBorde);
    grafico::pixel(f, 9, 22, cMarcoBorde);
    grafico::pixel(f, 118, 22, cMarcoBorde);

    // Borde interior redondeado
    grafico::rectanguloRelleno(f, 10, 5, 108, 18, cTituloBorde);
    grafico::rectanguloRelleno(f, 9, 6, 110, 16, cTituloBorde);

    // Relleno + sombra sutil inferior/derecha
    grafico::rectanguloRelleno(f, 11, 7, 106, 14, cTituloBg);
    grafico::rectanguloRelleno(f, 11, 19, 106, 2, cTituloSombra);
    grafico::rectanguloRelleno(f, 115, 7, 2, 14, cTituloSombra);

    // Titulo centrado en fuente 5x7
    textoCentrado(f, 10, titulo, cTituloTxt);

    // =============================================================
    // 2. MARCO PRINCIPAL DE 6 NIVELES (x = 2..125, y = 27..157)
    // =============================================================
    // Nivel 1: Contorno exterior indigo continuo
    grafico::rectangulo(f, 2, 27, 124, 131, cMarcoBorde);

    // Nivel 2: Bisel exterior (arriba/izq luz, abajo/der sombra)
    grafico::rectanguloRelleno(f, 3, 28, 122, 1, cMarcoLuz);
    grafico::rectanguloRelleno(f, 3, 28, 1, 129, cMarcoLuz);
    grafico::rectanguloRelleno(f, 3, 156, 122, 1, cMarcoOsc);
    grafico::rectanguloRelleno(f, 124, 29, 1, 128, cMarcoOsc);

    // Nivel 3: Cuerpo medio (2 px de grosor)
    grafico::rectangulo(f, 4, 29, 120, 127, cMarcoMedio);
    grafico::rectangulo(f, 5, 30, 118, 125, cMarcoMedio);

    // Nivel 4: Ranura profunda
    grafico::rectangulo(f, 6, 31, 116, 123, cMarcoOsc);

    // Nivel 5: Bisel interior rehundido (arriba/izq sombra, abajo/der luz)
    grafico::rectanguloRelleno(f, 7, 32, 114, 1, cMarcoIntOsc);
    grafico::rectanguloRelleno(f, 7, 32, 1, 121, cMarcoIntOsc);
    grafico::rectanguloRelleno(f, 7, 152, 114, 1, cMarcoIntLuz);
    grafico::rectanguloRelleno(f, 120, 33, 1, 120, cMarcoIntLuz);

    // Nivel 6: Linea interior de contacto con el panel
    grafico::rectangulo(f, 8, 33, 112, 119, cMarcoBorde);

    // =============================================================
    // 3. TRAMO CENTRAL LATERAL EN 6 NIVELES (y = 48..136)
    //    Mantiene el relieve 3D sin romper el borde en el centro
    // =============================================================
    const int yCen = 48;
    const int hCen = 89;

    // Cierre limpio de los capuchones arriba y abajo
    grafico::rectanguloRelleno(f, 3, yCen - 1, 6, 1, cMarcoOsc);
    grafico::rectanguloRelleno(f, 119, yCen - 1, 6, 1, cMarcoOsc);
    grafico::rectanguloRelleno(f, 3, yCen + hCen, 6, 1, cMarcoLuz);
    grafico::rectanguloRelleno(f, 119, yCen + hCen, 6, 1, cMarcoLuz);

    // Borde izquierdo (x = 2 sigue en cMarcoBorde, x = 3..8 en tonos del panel)
    grafico::rectanguloRelleno(f, 3, yCen, 1, hCen, cPanelLuz);   // Nivel 2: luz
    grafico::rectanguloRelleno(f, 4, yCen, 2, hCen, cPanel);      // Nivel 3: cuerpo
    grafico::rectanguloRelleno(f, 6, yCen, 1, hCen, cPanelSom1);  // Nivel 4: ranura
    grafico::rectanguloRelleno(f, 7, yCen, 1, hCen, cPanelSom2);  // Nivel 5: sombra
    grafico::rectanguloRelleno(f, 8, yCen, 1, hCen, cPanelSom1);  // Nivel 6: contacto

    // Borde derecho (x = 119..124 en tonos del panel, x = 125 sigue en cMarcoBorde)
    grafico::rectanguloRelleno(f, 119, yCen, 1, hCen, cPanelSom1); // Nivel 6: contacto
    grafico::rectanguloRelleno(f, 120, yCen, 1, hCen, cPanelLuz);  // Nivel 5: luz interior
    grafico::rectanguloRelleno(f, 121, yCen, 1, hCen, cPanelSom1); // Nivel 4: ranura
    grafico::rectanguloRelleno(f, 122, yCen, 2, hCen, cPanel);     // Nivel 3: cuerpo
    grafico::rectanguloRelleno(f, 124, yCen, 1, hCen, cPanelSom2); // Nivel 2: sombra ext.

    // =============================================================
    // 4. INTERIOR DEL PANEL (x = 9..118, y = 34..150)
    // =============================================================
    grafico::rectanguloRelleno(f, 9, 34, 110, 117, cPanel);
    }
