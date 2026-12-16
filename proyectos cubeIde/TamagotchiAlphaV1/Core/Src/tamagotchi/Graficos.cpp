#include "Graficos.h"
#include <cstring>

const uint16_t PALETA_RGB565[Pantalla::TAM_PALETA] = {
    0x0000, // 0:  TRANSPARENTE
    0x0000, // 1:  NEGRO
    0xFFFF, // 2:  BLANCO
    0xF800, // 3:  ROJO
    0x07E0, // 4:  VERDE
    0x001F, // 5:  AZUL
    0xFFE0, // 6:  AMARILLO
    0xFC42, // 7:  NARANJA (pelaje corgi)
    0xFD13, // 8:  ROSA (orejas corgi)
    0x07FF, // 9:  CIAN
    0x6371, // 10: GRIS_OSC
    0xAD9F, // 11: GRIS_CLARO
    0x4A4D, // 12: MORADO
    0x03E0, // 13: VERDE_OSC
    0xE733, // 14: CREMA (#E6E49E)
    0x8200, // 15: MARRON

    // Colores dedicados de la interfaz
    0x18C5, // 16: FONDO_OSC     (#1C1829)
    0x420C, // 17: MARCO_BORDE   (#464064)
    0xBE5B, // 18: MARCO_LUZ     (#B8C8DC)
    0x7CB5, // 19: MARCO_MEDIO   (#7E94AC)
    0x532F, // 20: MARCO_OSC     (#52647A)
    0x9D99, // 21: MARCO_INT_LUZ (#9EB2C8)
    0x6391, // 22: MARCO_INT_OSC (#607288)
    0xB5DF, // 23: TITULO_BG     (#B4B8FA)
    0x8CBB, // 24: TITULO_SOMBRA (#8F95DF)
    0x3149, // 25: TITULO_TXT    (#32294C)
    0xF797, // 26: CREMA_LUZ     (#F5F3BE)
    0xD671, // 27: CREMA_SOM1    (#D2CF88)
    0xB58D, // 28: CREMA_SOM2    (#B6B26E)
    0xDBC6, // 29: STAT_COM      (#D97A34)
    0x4CC9, // 30: STAT_FEL      (#489848)
    0x3C17, // 31: STAT_ENE      (#3A82B8)
    0x8AC6, // 32: STAT_SUC      (#8C5830)
    0xCA07, // 33: STAT_ROJO     (#C84038)
    0x5A71, // 34: STAT_MORADO   (#5E4E8E)
    0x4A6B, // 35: TXT_GRIS      (#4C4C5A)
    0xE34F, // 36: CORAZON       (#E2687A)

    // [STM32] Colores de los sprites nuevos
    0x2968, // 37: AZUL_NOCHE (pinguino)
    0x9E9F, // 38: CELESTE (elefante)
    0x653A, // 39: CELESTE_OSC (elefante sombra)
    0xD75F, // 40: CELESTE_CLARO (elefante brillo)
    0xD456, // 41: ROSA_OREJA (orejas elefante)
    0xBAB1, // 42: ROSA_OSC (orejas elefante oscuro)
    0xFD51, // 43: SALMON (oreja perro)
    0xFE08, // 44: AMARILLO_PICO (pico y patas pinguino)
    0xFF5A, // 45: CREMA_GATO (gato)
    0xE447, // 46: NARANJA_GATO (gato)
    0x5206, // 47: MARRON_GATO (gato)
    0xE5D3, // 48: BEIGE_GATO (gato)
    0xEBC9, // 49: CORAL (dino)
    0xCAA7, // 50: CORAL_OSC (dino)
    0xFE13, // 51: MELOCOTON (dino barriga)
    0x31A7  // 52: GRIS_PANDA (panda)
};

Lienzo::Lienzo() : destino(nullptr) {
}

void Lienzo::enlazarFrame(uint16_t* pixeles) {
    destino = pixeles;
}

static inline uint16_t colorARgb565(uint8_t color) {
    return PALETA_RGB565[color < NUM_COLORES ? color : 0];
}

void Lienzo::limpiar(uint8_t color) {
    if (!destino) return;
    const uint16_t rgb = colorARgb565(color);
    const int total = Pantalla::ANCHO * Pantalla::ALTO;
    for (int i = 0; i < total; ++i) {
        destino[i] = rgb;
    }
}

void Lienzo::dibujarPixel(int x, int y, uint8_t color) {
    if (!destino || color == Color::TRANSPARENTE) return;
    if (x < 0 || x >= Pantalla::ANCHO || y < 0 || y >= Pantalla::ALTO) return;
    destino[y * Pantalla::ANCHO + x] = colorARgb565(color);
}

void Lienzo::dibujarRect(int x, int y, int ancho, int alto, uint8_t color, bool relleno) {
    if (!destino || color == Color::TRANSPARENTE || ancho <= 0 || alto <= 0) return;
    if (relleno) {
        int x0 = (x < 0) ? 0 : x;
        int y0 = (y < 0) ? 0 : y;
        int x1 = x + ancho;
        int y1 = y + alto;
        if (x1 > Pantalla::ANCHO) x1 = Pantalla::ANCHO;
        if (y1 > Pantalla::ALTO) y1 = Pantalla::ALTO;
        if (x0 >= x1 || y0 >= y1) return;
        const uint16_t rgb = colorARgb565(color);
        for (int py = y0; py < y1; ++py) {
            uint16_t* fila = destino + py * Pantalla::ANCHO;
            for (int px = x0; px < x1; ++px) {
                fila[px] = rgb;
            }
        }
    }
    else {
        for (int dx = 0; dx < ancho; ++dx) {
            dibujarPixel(x + dx, y, color);
            dibujarPixel(x + dx, y + alto - 1, color);
        }
        for (int dy = 0; dy < alto; ++dy) {
            dibujarPixel(x, y + dy, color);
            dibujarPixel(x + ancho - 1, y + dy, color);
        }
    }
}

void Lienzo::dibujarBarra(int x, int y, int ancho, int alto, int valor, int maxValor,
    uint8_t colorRelleno, uint8_t colorBorde) {
    if (valor < 0) valor = 0;
    if (valor > maxValor) valor = maxValor;

    dibujarRect(x, y, ancho, alto, Color::NEGRO, true);
    dibujarRect(x, y, ancho, alto, colorBorde, false);

    int interiorAncho = ancho - 2;
    int rellenoAncho = (maxValor > 0) ? (valor * interiorAncho) / maxValor : 0;
    if (rellenoAncho > 0) {
        dibujarRect(x + 1, y + 1, rellenoAncho, alto - 2, colorRelleno, true);
    }
}

void Lienzo::dibujarBarraRetro(int x, int y, int ancho, int alto, int valor, int maxValor,
    uint8_t color, uint8_t colorFondo) {
    if (valor < 0) valor = 0;
    if (valor > maxValor) valor = maxValor;
    if (ancho < 6 || alto < 5) return;

    // Interior transparente (del color del fondo crema)
    dibujarRect(x + 1, y + 1, ancho - 2, alto - 2, colorFondo, true);

    // Borde redondeado de 1 px (esquinas recortadas)
    dibujarRect(x + 1, y, ancho - 2, 1, color, true);
    dibujarRect(x + 1, y + alto - 1, ancho - 2, 1, color, true);
    dibujarRect(x, y + 1, 1, alto - 2, color, true);
    dibujarRect(x + ancho - 1, y + 1, 1, alto - 2, color, true);

    // Relleno separado 1 px del borde en los cuatro lados
    int interiorAncho = ancho - 4;
    int rellenoAncho = (maxValor > 0) ? (valor * interiorAncho) / maxValor : 0;
    if (rellenoAncho > 0) {
        dibujarRect(x + 2, y + 2, rellenoAncho, alto - 4, color, true);
    }
}

void Lienzo::dibujarSprite(int x, int y, int ancho, int alto, const uint8_t* datos,
    int escala, bool espejo) {
    if (!destino || !datos) return;
    for (int sy = 0; sy < alto; ++sy) {
        for (int sx = 0; sx < ancho; ++sx) {
            int srcX = espejo ? (ancho - 1 - sx) : sx;
            uint8_t c = datos[sy * ancho + srcX];
            if (c == Color::TRANSPARENTE) continue;
            if (escala <= 1) {
                dibujarPixel(x + sx, y + sy, c);
            }
            else {
                dibujarRect(x + sx * escala, y + sy * escala, escala, escala, c, true);
            }
        }
    }
}

const uint16_t* Lienzo::obtenerBuffer() const {
    return destino;
}

// Nueva fuente pixel art 5x7 en negrita (bits 4..0 de cada fila)
static void obtenerGlifo5x7(char c, uint8_t filas[7]) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    static const uint8_t vacio[7] = { 0,0,0,0,0,0,0 };
    const uint8_t* g = vacio;

    static const uint8_t A[7] = { 0x0E,0x1B,0x1B,0x1F,0x1B,0x1B,0x1B };
    static const uint8_t B[7] = { 0x1E,0x1B,0x1B,0x1E,0x1B,0x1B,0x1E };
    static const uint8_t C[7] = { 0x0F,0x18,0x18,0x18,0x18,0x18,0x0F };
    static const uint8_t D[7] = { 0x1E,0x1B,0x1B,0x1B,0x1B,0x1B,0x1E };
    static const uint8_t E[7] = { 0x1F,0x18,0x18,0x1E,0x18,0x18,0x1F };
    static const uint8_t F[7] = { 0x1F,0x18,0x18,0x1E,0x18,0x18,0x18 };
    static const uint8_t G[7] = { 0x0F,0x18,0x18,0x1B,0x1B,0x1B,0x0E };
    static const uint8_t H[7] = { 0x1B,0x1B,0x1B,0x1F,0x1B,0x1B,0x1B };
    static const uint8_t I[7] = { 0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E };
    static const uint8_t J[7] = { 0x07,0x03,0x03,0x03,0x1B,0x1B,0x0E };
    static const uint8_t K[7] = { 0x1B,0x1B,0x1E,0x1C,0x1E,0x1B,0x1B };
    static const uint8_t L[7] = { 0x18,0x18,0x18,0x18,0x18,0x18,0x1F };
    static const uint8_t M[7] = { 0x1B,0x1F,0x1F,0x15,0x11,0x11,0x11 };
    static const uint8_t N[7] = { 0x19,0x19,0x1D,0x1F,0x17,0x13,0x13 };
    static const uint8_t O[7] = { 0x0E,0x1B,0x1B,0x1B,0x1B,0x1B,0x0E };
    static const uint8_t P[7] = { 0x1E,0x1B,0x1B,0x1E,0x18,0x18,0x18 };
    static const uint8_t Q[7] = { 0x0E,0x1B,0x1B,0x1B,0x1B,0x0E,0x03 };
    static const uint8_t R[7] = { 0x1E,0x1B,0x1B,0x1E,0x1C,0x1A,0x1B };
    static const uint8_t S[7] = { 0x0F,0x18,0x18,0x0E,0x03,0x03,0x1E };
    static const uint8_t T[7] = { 0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C };
    static const uint8_t U[7] = { 0x1B,0x1B,0x1B,0x1B,0x1B,0x1B,0x0E };
    static const uint8_t V[7] = { 0x1B,0x1B,0x1B,0x1B,0x1B,0x0E,0x04 };
    static const uint8_t W[7] = { 0x11,0x11,0x11,0x15,0x1F,0x1F,0x1B };
    static const uint8_t X[7] = { 0x1B,0x1B,0x0E,0x0E,0x0E,0x1B,0x1B };
    static const uint8_t Y[7] = { 0x1B,0x1B,0x1B,0x0E,0x04,0x04,0x04 };
    static const uint8_t Z[7] = { 0x1F,0x03,0x06,0x0C,0x18,0x18,0x1F };

    static const uint8_t N0[7] = { 0x0E,0x1B,0x1B,0x1B,0x1B,0x1B,0x0E };
    static const uint8_t N1[7] = { 0x06,0x0E,0x1E,0x06,0x06,0x06,0x1F };
    static const uint8_t N2[7] = { 0x0E,0x1B,0x03,0x06,0x0C,0x18,0x1F };
    static const uint8_t N3[7] = { 0x1E,0x03,0x03,0x0E,0x03,0x03,0x1E };
    static const uint8_t N4[7] = { 0x1B,0x1B,0x1B,0x1F,0x03,0x03,0x03 };
    static const uint8_t N5[7] = { 0x1F,0x18,0x1E,0x03,0x03,0x1B,0x0E };
    static const uint8_t N6[7] = { 0x0E,0x18,0x1E,0x1B,0x1B,0x1B,0x0E };
    static const uint8_t N7[7] = { 0x1F,0x03,0x06,0x06,0x0C,0x0C,0x0C };
    static const uint8_t N8[7] = { 0x0E,0x1B,0x1B,0x0E,0x1B,0x1B,0x0E };
    static const uint8_t N9[7] = { 0x0E,0x1B,0x1B,0x0F,0x03,0x03,0x0E };

    static const uint8_t DOSP[7] = { 0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00 };
    static const uint8_t BARRA[7] = { 0x01,0x03,0x06,0x0C,0x18,0x10,0x00 };
    static const uint8_t PUNTO[7] = { 0x00,0x00,0x00,0x00,0x00,0x0C,0x0C };
    static const uint8_t GUION[7] = { 0x00,0x00,0x00,0x1E,0x00,0x00,0x00 };
    static const uint8_t COR_I[7] = { 0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x0E };
    static const uint8_t COR_D[7] = { 0x0E,0x06,0x06,0x06,0x06,0x06,0x0E };
    static const uint8_t EXCL[7] = { 0x0C,0x0C,0x0C,0x0C,0x00,0x0C,0x0C };
    static const uint8_t MAS[7] = { 0x00,0x04,0x04,0x1F,0x04,0x04,0x00 };
    static const uint8_t INTERR[7] = { 0x0E,0x1B,0x03,0x06,0x0C,0x00,0x0C };   // [STM32] '?' para la Pokedex
    static const uint8_t COMA[7] = { 0x00,0x00,0x00,0x00,0x0C,0x0C,0x18 };     // [STM32] ','
    static const uint8_t MENOR[7] = { 0x03,0x06,0x0C,0x18,0x0C,0x06,0x03 };    // [STM32] '<'
    static const uint8_t MAYOR[7] = { 0x18,0x0C,0x06,0x03,0x06,0x0C,0x18 };    // [STM32] '>'

    switch (c) {
    case 'A': g = A; break; case 'B': g = B; break; case 'C': g = C; break; case 'D': g = D; break;
    case 'E': g = E; break; case 'F': g = F; break; case 'G': g = G; break; case 'H': g = H; break;
    case 'I': g = I; break; case 'J': g = J; break; case 'K': g = K; break; case 'L': g = L; break;
    case 'M': g = M; break; case 'N': g = N; break; case 'O': g = O; break; case 'P': g = P; break;
    case 'Q': g = Q; break; case 'R': g = R; break; case 'S': g = S; break; case 'T': g = T; break;
    case 'U': g = U; break; case 'V': g = V; break; case 'W': g = W; break; case 'X': g = X; break;
    case 'Y': g = Y; break; case 'Z': g = Z; break;
    case '0': g = N0; break; case '1': g = N1; break; case '2': g = N2; break; case '3': g = N3; break;
    case '4': g = N4; break; case '5': g = N5; break; case '6': g = N6; break; case '7': g = N7; break;
    case '8': g = N8; break; case '9': g = N9; break;
    case ':': g = DOSP; break; case '/': g = BARRA; break; case '.': g = PUNTO; break;
    case '-': g = GUION; break; case '[': g = COR_I; break; case ']': g = COR_D; break;
    case '!': g = EXCL; break; case '+': g = MAS; break;
    case '?': g = INTERR; break; case ',': g = COMA; break;   // [STM32]
    case '<': g = MENOR; break; case '>': g = MAYOR; break;   // [STM32]
    default: g = vacio; break;
    }
    for (int i = 0; i < 7; ++i) filas[i] = g[i];
}

void Lienzo::dibujarCaracter(int x, int y, char c, uint8_t color, int escala) {
    uint8_t filas[7];
    obtenerGlifo5x7(c, filas);
    for (int fy = 0; fy < 7; ++fy) {
        for (int fx = 0; fx < 5; ++fx) {
            if (filas[fy] & (1 << (4 - fx))) {
                if (escala <= 1) dibujarPixel(x + fx, y + fy, color);
                else dibujarRect(x + fx * escala, y + fy * escala, escala, escala, color, true);
            }
        }
    }
}

void Lienzo::dibujarTexto(int x, int y, const char* texto, uint8_t color, int escala) {
    int cursorX = x;
    int paso = 6 * escala;
    for (int i = 0; texto[i] != '\0'; ++i) {
        dibujarCaracter(cursorX, y, texto[i], color, escala);
        cursorX += paso;
    }
}

void Lienzo::dibujarTextoCentrado(int y, const char* texto, uint8_t color, int escala) {
    int len = 0;
    while (texto[len] != '\0') len++;
    if (len == 0) return;
    int anchoTexto = len * 6 * escala - escala;
    int x = (Pantalla::ANCHO - anchoTexto) / 2;
    if (x < 0) x = 0;
    dibujarTexto(x, y, texto, color, escala);
}