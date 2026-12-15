#include "VentanaPC.h"

static uint32_t rgb565aBGRA(uint16_t c) {
    uint8_t r = static_cast<uint8_t>(((c >> 11) & 0x1F) * 255 / 31);
    uint8_t g = static_cast<uint8_t>(((c >> 5) & 0x3F) * 255 / 63);
    uint8_t b = static_cast<uint8_t>((c & 0x1F) * 255 / 31);
    return (0xFFu << 24) | (r << 16) | (g << 8) | b;
}

LRESULT CALLBACK VentanaPC::procVentana(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    VentanaPC* self = reinterpret_cast<VentanaPC*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    if (msg == WM_CLOSE || msg == WM_DESTROY) {
        if (self) self->abierta = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

VentanaPC::VentanaPC(const char* titulo) : hwnd(nullptr), abierta(false) {
    HINSTANCE hInst = GetModuleHandleA(nullptr);
    WNDCLASSA wc = {};
    wc.lpfnWndProc = procVentana;
    wc.hInstance = hInst;
    wc.lpszClassName = "TamagotchiST7735Win";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    RECT rect = { 0, 0, Pantalla::ANCHO * ESCALA, Pantalla::ALTO * ESCALA };
    AdjustWindowRect(&rect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    hwnd = CreateWindowExA(
        0, wc.lpszClassName, titulo,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, hInst, nullptr
    );

    if (hwnd) {
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        abierta = true;
    }
}

VentanaPC::~VentanaPC() {
    if (hwnd) DestroyWindow(hwnd);
}

bool VentanaPC::estaAbierta() const { return abierta; }

void VentanaPC::procesarEventos() {
    MSG msg;
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) abierta = false;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

void VentanaPC::mostrar(const Lienzo& lienzo) {
    if (!hwnd || !abierta) return;

    const uint8_t* buf = lienzo.obtenerBuffer();
    for (int i = 0; i < Pantalla::ANCHO * Pantalla::ALTO; ++i) {
        uint8_t idx = buf[i];
        pixelesBGRA[i] = rgb565aBGRA(PALETA_RGB565[idx < Pantalla::TAM_PALETA ? idx : 0]);
    }

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = Pantalla::ANCHO;
    bmi.bmiHeader.biHeight = -Pantalla::ALTO; // Negativo = origen arriba a la izquierda
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC hdc = GetDC(hwnd);
    StretchDIBits(
        hdc,
        0, 0, Pantalla::ANCHO * ESCALA, Pantalla::ALTO * ESCALA,
        0, 0, Pantalla::ANCHO, Pantalla::ALTO,
        pixelesBGRA, &bmi, DIB_RGB_COLORS, SRCCOPY
    );
    ReleaseDC(hwnd, hdc);
}