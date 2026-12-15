#pragma once
#include <windows.h>
#include "Graficos.h"

class VentanaPC {
private:
    static constexpr int ESCALA = 4; // 128x160 -> ventana de 512x640
    HWND hwnd;
    bool abierta;
    uint32_t pixelesBGRA[Pantalla::ANCHO * Pantalla::ALTO];

    static LRESULT CALLBACK procVentana(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

public:
    VentanaPC(const char* titulo = "Tamagotchi STM32 - ST7735 (128x160)");
    ~VentanaPC();

    bool estaAbierta() const;
    void procesarEventos();
    void mostrar(const Lienzo& lienzo);
};