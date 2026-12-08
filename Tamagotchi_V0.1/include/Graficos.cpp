#include "Graficos.h"
#include <cstring>

const uint16_t PALETA_RGB565[16] = {
    0x0000, // 0:  TRANSPARENTE
    0x0000, // 1:  NEGRO
    0xFFFF, // 2:  BLANCO
    0xF800, // 3:  ROJO
    0x07E0, // 4:  VERDE
    0x001F, // 5:  AZUL
    0xFFE0, // 6:  AMARILLO
    0xFC42, // 7:  NARANJA 
    0xFD13, // 8:  ROSA    
    0x07FF, // 9:  CIAN
    0x4208, // 10: GRIS_OSC
    0xC618, // 11: GRIS_CLARO
    0x780F, // 12: MORADO
    0x03E0, // 13: VERDE_OSC
    0xFF5A, // 14: CREMA
    0x8200  // 15: MARRON
};

Lienzo::Lienzo() {
    limpiar(Color::NEGRO);
}

void Lienzo::limpiar(uint8_t color) {
    std::memset(buffer, color, sizeof(buffer));
}

void Lienzo::dibujarPixel(int x, int y, uint8_t color) {
    if (color == Color::TRANSPARENTE) return;
    if (x < 0 || x >= Pantalla::ANCHO || y < 0 || y >= Pantalla::ALTO) return;
    buffer[y * Pantalla::ANCHO + x] = color;
}

void Lienzo::dibujarRect(int x, int y, int ancho, int alto, uint8_t color, bool relleno) {
    if (relleno) {
        for (int dy = 0; dy < alto; ++dy) {
            for (int dx = 0; dx < ancho; ++dx) {
                dibujarPixel(x + dx, y + dy, color);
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

void Lienzo::dibujarSprite(int x, int y, int ancho, int alto, const uint8_t* datos,
    int escala, bool espejo) {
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

const uint8_t* Lienzo::obtenerBuffer() const {
    return buffer;
}
// Fuente pixel 4x5 (cada fila usa los 4 bits bajos)
static void obtenerGlifo4x5(char c, uint8_t filas[5]) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    static const uint8_t vacio[5] = { 0,0,0,0,0 };
    const uint8_t* g = vacio;

    static const uint8_t A[5] = { 0x6,0x9,0xF,0x9,0x9 }, B[5] = { 0xE,0x9,0xE,0x9,0xE };
    static const uint8_t C[5] = { 0x7,0x8,0x8,0x8,0x7 }, D[5] = { 0xE,0x9,0x9,0x9,0xE };
    static const uint8_t E[5] = { 0xF,0x8,0xE,0x8,0xF }, F[5] = { 0xF,0x8,0xE,0x8,0x8 };
    static const uint8_t G[5] = { 0x7,0x8,0xB,0x9,0x7 }, H[5] = { 0x9,0x9,0xF,0x9,0x9 };
    static const uint8_t I[5] = { 0xE,0x4,0x4,0x4,0xE }, J[5] = { 0x7,0x2,0x2,0xA,0x4 };
    static const uint8_t K[5] = { 0x9,0xA,0xC,0xA,0x9 }, L[5] = { 0x8,0x8,0x8,0x8,0xF };
    static const uint8_t M[5] = { 0x9,0xF,0xF,0x9,0x9 }, N[5] = { 0x9,0xD,0xB,0x9,0x9 };
    static const uint8_t O[5] = { 0x6,0x9,0x9,0x9,0x6 }, P[5] = { 0xE,0x9,0xE,0x8,0x8 };
    static const uint8_t Q[5] = { 0x6,0x9,0x9,0xB,0x7 }, R[5] = { 0xE,0x9,0xE,0xA,0x9 };
    static const uint8_t S[5] = { 0x7,0x8,0x6,0x1,0xE }, T[5] = { 0xF,0x4,0x4,0x4,0x4 };
    static const uint8_t U[5] = { 0x9,0x9,0x9,0x9,0x6 }, V[5] = { 0x9,0x9,0x9,0x6,0x6 };
    static const uint8_t W[5] = { 0x9,0x9,0xF,0xF,0x9 }, X[5] = { 0x9,0x6,0x6,0x6,0x9 };
    static const uint8_t Y[5] = { 0x9,0x9,0x6,0x4,0x4 }, Z[5] = { 0xF,0x2,0x4,0x8,0xF };

    static const uint8_t N0[5] = { 0x6,0x9,0x9,0x9,0x6 }, N1[5] = { 0x4,0xC,0x4,0x4,0xE };
    static const uint8_t N2[5] = { 0xE,0x1,0x6,0x8,0xF }, N3[5] = { 0xE,0x1,0x6,0x1,0xE };
    static const uint8_t N4[5] = { 0x9,0x9,0xF,0x1,0x1 }, N5[5] = { 0xF,0x8,0xE,0x1,0xE };
    static const uint8_t N6[5] = { 0x7,0x8,0xE,0x9,0x6 }, N7[5] = { 0xF,0x1,0x2,0x4,0x4 };
    static const uint8_t N8[5] = { 0x6,0x9,0x6,0x9,0x6 }, N9[5] = { 0x6,0x9,0x7,0x1,0xE };

    static const uint8_t DOSP[5] = { 0x0,0x4,0x0,0x4,0x0 }, BARRA[5] = { 0x1,0x2,0x4,0x8,0x0 };
    static const uint8_t PUNTO[5] = { 0x0,0x0,0x0,0x0,0x4 }, GUION[5] = { 0x0,0x0,0xE,0x0,0x0 };
    static const uint8_t COR_I[5] = { 0x6,0x4,0x4,0x4,0x6 }, COR_D[5] = { 0x6,0x2,0x2,0x2,0x6 };
    static const uint8_t EXCL[5] = { 0x4,0x4,0x4,0x0,0x4 };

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
    case '!': g = EXCL; break;
    default: g = vacio; break;
    }
    for (int i = 0; i < 5; ++i) filas[i] = g[i];
}

void Lienzo::dibujarCaracter(int x, int y, char c, uint8_t color, int escala) {
    uint8_t filas[5];
    obtenerGlifo4x5(c, filas);
    for (int fy = 0; fy < 5; ++fy) {
        for (int fx = 0; fx < 4; ++fx) {
            if (filas[fy] & (1 << (3 - fx))) {
                if (escala <= 1) dibujarPixel(x + fx, y + fy, color);
                else dibujarRect(x + fx * escala, y + fy * escala, escala, escala, color, true);
            }
        }
    }
}

void Lienzo::dibujarTexto(int x, int y, const char* texto, uint8_t color, int escala) {
    int cursorX = x;
    int paso = 5 * escala;
    for (int i = 0; texto[i] != '\0'; ++i) {
        dibujarCaracter(cursorX, y, texto[i], color, escala);
        cursorX += paso;
    }
}