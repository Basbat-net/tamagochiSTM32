#pragma comment(lib, "gdiplus.lib")

#include "CargadorPNG.h"
#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <queue>

static uint8_t colorMasCercanoPaleta(uint8_t r, uint8_t g, uint8_t b) {
    uint8_t mejorIndice = Color::NEGRO;
    int mejorDist = 1000000;

    for (int i = 1; i < 16; ++i) {
        uint16_t c = PALETA_RGB565[i];
        int pr = ((c >> 11) & 0x1F) * 255 / 31;
        int pg = ((c >> 5) & 0x3F) * 255 / 63;
        int pb = (c & 0x1F) * 255 / 31;

        int dr = static_cast<int>(r) - pr;
        int dg = static_cast<int>(g) - pg;
        int db = static_cast<int>(b) - pb;
        int dist = dr * dr + dg * dg + db * db;

        if (dist < mejorDist) {
            mejorDist = dist;
            mejorIndice = static_cast<uint8_t>(i);
        }
    }
    return mejorIndice;
}

static bool esCandidatoFondo(const Gdiplus::Color& px) {
    if (px.GetA() < 128) return true;
    return (px.GetR() > 238 && px.GetG() > 238 && px.GetB() > 238);
}

bool CargadorPNG::cargarHojaMascota(const wchar_t* rutaArchivo, HojaMascota& hoja) {
    Gdiplus::GdiplusStartupInput gdipInput;
    ULONG_PTR gdipToken = 0;
    if (Gdiplus::GdiplusStartup(&gdipToken, &gdipInput, nullptr) != Gdiplus::Ok) {
        return false;
    }

    bool cargado = false;
    {
        // Buscar la ruta indicada o ubicaciones habituales del proyecto
        const wchar_t* rutas[] = { rutaArchivo, L"PETpanda.png", L"assets\\PETpanda.png", L"..\\PETpanda.png" };
        Gdiplus::Bitmap* bmp = nullptr;

        for (int r = 0; r < 4; ++r) {
            if (!rutas[r]) continue;
            Gdiplus::Bitmap* intento = Gdiplus::Bitmap::FromFile(rutas[r]);
            if (intento && intento->GetLastStatus() == Gdiplus::Ok) {
                bmp = intento;
                break;
            }
            delete intento;
        }

        if (bmp) {
            int anchoImg = static_cast<int>(bmp->GetWidth());
            int altoImg = static_cast<int>(bmp->GetHeight());

            for (int fila = 0; fila < 3; ++fila) {
                for (int col = 0; col < 3; ++col) {
                    int x0 = (col * anchoImg) / 3;
                    int x1 = ((col + 1) * anchoImg) / 3;
                    int y0 = (fila * altoImg) / 3;
                    int y1 = ((fila + 1) * altoImg) / 3;
                    int cw = x1 - x0;
                    int ch = y1 - y0;
                    if (cw <= 0 || ch <= 0) continue;

                    std::vector<Gdiplus::Color> celda(cw * ch);
                    std::vector<uint8_t> esFondo(cw * ch, 0);

                    for (int y = 0; y < ch; ++y) {
                        for (int x = 0; x < cw; ++x) {
                            bmp->GetPixel(x0 + x, y0 + y, &celda[y * cw + x]);
                        }
                    }

                    // Flood-fill desde los bordes de la celda para quitar solo el fondo exterior
                    std::queue<int> cola;
                    auto intentarMarcar = [&](int x, int y) {
                        int idx = y * cw + x;
                        if (!esFondo[idx] && esCandidatoFondo(celda[idx])) {
                            esFondo[idx] = 1;
                            cola.push(idx);
                        }
                        };

                    for (int x = 0; x < cw; ++x) {
                        intentarMarcar(x, 0);
                        intentarMarcar(x, ch - 1);
                    }
                    for (int y = 0; y < ch; ++y) {
                        intentarMarcar(0, y);
                        intentarMarcar(cw - 1, y);
                    }

                    while (!cola.empty()) {
                        int idx = cola.front();
                        cola.pop();
                        int cx = idx % cw;
                        int cy = idx / cw;
                        if (cx > 0)      intentarMarcar(cx - 1, cy);
                        if (cx + 1 < cw) intentarMarcar(cx + 1, cy);
                        if (cy > 0)      intentarMarcar(cx, cy - 1);
                        if (cy + 1 < ch) intentarMarcar(cx, cy + 1);
                    }

                    // Caja ajustada al sprite sin márgenes vacíos
                    int minX = cw, maxX = -1, minY = ch, maxY = -1;
                    for (int y = 0; y < ch; ++y) {
                        for (int x = 0; x < cw; ++x) {
                            if (!esFondo[y * cw + x]) {
                                if (x < minX) minX = x;
                                if (x > maxX) maxX = x;
                                if (y < minY) minY = y;
                                if (y > maxY) maxY = y;
                            }
                        }
                    }

                    int poseIdx = fila * 3 + col;
                    uint8_t* dst = hoja.sprites[poseIdx];
                    std::memset(dst, Color::TRANSPARENTE, HojaMascota::ANCHO * HojaMascota::ALTO);

                    if (minX > maxX || minY > maxY) continue;

                    int bw = maxX - minX + 1;
                    int bh = maxY - minY + 1;
                    int ladoMax = (bw > bh) ? bw : bh;

                    // Escalar manteniendo proporción y apoyando las patas abajo
                    int dstW = (bw * HojaMascota::ANCHO) / ladoMax;
                    int dstH = (bh * HojaMascota::ALTO) / ladoMax;
                    if (dstW < 1) dstW = 1;
                    if (dstH < 1) dstH = 1;

                    int offX = (HojaMascota::ANCHO - dstW) / 2;
                    int offY = HojaMascota::ALTO - dstH;

                    for (int dy = 0; dy < dstH; ++dy) {
                        for (int dx = 0; dx < dstW; ++dx) {
                            int sx = minX + ((dx * 2 + 1) * bw) / (dstW * 2);
                            int sy = minY + ((dy * 2 + 1) * bh) / (dstH * 2);
                            int sIdx = sy * cw + sx;
                            if (esFondo[sIdx]) continue;

                            const Gdiplus::Color& px = celda[sIdx];
                            dst[(offY + dy) * HojaMascota::ANCHO + (offX + dx)] =
                                colorMasCercanoPaleta(px.GetR(), px.GetG(), px.GetB());
                        }
                    }
                }
            }

            delete bmp;
            cargado = true;
        }
    }

    Gdiplus::GdiplusShutdown(gdipToken);
    return cargado;
}