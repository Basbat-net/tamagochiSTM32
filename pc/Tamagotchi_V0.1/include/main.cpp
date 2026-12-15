// Sirve para eliminar la ventana negra de consola y deja únicamente la ventana gráfica
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")

#include <cstdio>
#include <windows.h>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>
#include "Pet.h"
#include "RunnerGame.h"
#include "JuegoCocina.h"
#include "JuegoToques.h"
#include "JuegoSecuencia.h"
#include "JuegoEnfermeria.h"
#include "JuegoPelota.h"
#include "Graficos.h"
#include "VentanaPC.h"
#include "Sprites.h"
#include "CargadorPNG.h"

enum class EstadoApp {
    PANTALLA_INICIO,
    MENU_ESTADISTICAS,
    MENU_JUEGOS,
    JUGANDO_CORRER,
    JUGANDO_DUCHA,
    JUGANDO_COCINA,
    JUGANDO_TOQUES,
    JUGANDO_SECUENCIA,
    JUGANDO_ENFERMERIA,
    JUGANDO_PELOTA,
    SALIR
};

bool teclaRecienPulsada(int codigoTecla, bool& estabaPulsada) {
    bool ahora = (GetAsyncKeyState(codigoTecla) & 0x8000) != 0;
    bool flanco = ahora && !estabaPulsada;
    estabaPulsada = ahora;
    return flanco;
}

uint32_t msDesdeUltimaVez(std::chrono::steady_clock::time_point& anterior) {
    auto ahora = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(ahora - anterior).count();
    anterior = ahora;
    if (ms < 0) ms = 0;
    if (ms > 200) ms = 200;
    return static_cast<uint32_t>(ms);
}

// Espera manteniendo viva la ventana de Windows (evita que se congele)
void esperarConVentana(VentanaPC& ventana, int msTotales) {
    int transcurrido = 0;
    while (transcurrido < msTotales && ventana.estaAbierta()) {
        ventana.procesarEventos();
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        transcurrido += 15;
    }
}

// =====================================================================
//  1. MENÚS (128x160 - 8 bits)
// =====================================================================
// 
// Selecciona el sprite de la pantalla de inicio según salud, sueño y estadísticas
PoseMascota obtenerPoseInicio(const Mascota& m) {
    if (m.obtenerEstado() == EstadoMascota::MUERTO || m.obtenerVenenos() >= 4) {
        return PoseMascota::POS5_MUY_ENFERMA; // Fila 2 Col 2: 4+ venenos
    }
    if (m.obtenerVenenos() >= 1) {
        return PoseMascota::POS6_ENFERMA;     // Fila 2 Col 3: 1, 2 o 3 venenos
    }
    if (m.obtenerEstado() == EstadoMascota::DURMIENDO) {
        return PoseMascota::POS4_DORMIDA;     // Fila 2 Col 1: dormida sin venenos
    }
    if (m.obtenerEnergia() == 100 && m.obtenerFelicidad() == 100 && m.obtenerComida() == 100) {
        return PoseMascota::POS8_FELIZ;       // Fila 3 Col 2: 100 / 100 / 100
    }
    return PoseMascota::POS2_DEFAULT;         // Fila 1 Col 2: sana por defecto
}

void dibujarPantallaInicio(Lienzo& lienzo, const Mascota& mascota, const HojaMascota& hoja) {
    Sprites::dibujarFondoMenu(lienzo, "TAMAGOTCHI V0.1");

    // Mascota centrada (48x48 px) con corazones laterales
    PoseMascota pose = obtenerPoseInicio(mascota);
    lienzo.dibujarSprite(40, 42, HojaMascota::ANCHO, HojaMascota::ALTO,
        hoja.obtener(pose), 2);
    Sprites::dibujarCorazon(lienzo, 25, 60, Color::CORAZON);
    Sprites::dibujarCorazon(lienzo, 98, 66, Color::CORAZON);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "ESTADO: %s", mascota.obtenerNombreEstado());
    lienzo.dibujarTextoCentrado(97, buf, Color::STAT_MORADO, 1);

    lienzo.dibujarTextoCentrado(116, "[INTRO] STATS", Color::NEGRO, 1);
    lienzo.dibujarTextoCentrado(130, "[ESC] SALIR", Color::TXT_GRIS, 1);
}

void dibujarMenuEstadisticas(Lienzo& lienzo, const Mascota& mascota) {
    Sprites::dibujarFondoMenu(lienzo, "ESTADISTICAS");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "EST: %s", mascota.obtenerNombreEstado());
    lienzo.dibujarTextoCentrado(38, buf, Color::STAT_MORADO, 1);

    std::snprintf(buf, sizeof(buf), "PESO: %.2f KG", mascota.obtenerPeso());
    lienzo.dibujarTextoCentrado(49, buf, Color::NEGRO, 1);

    // Bloque de barras redondeadas y transparentes centrado (x = 15..112)
    const int bx = 15;
    const int barraX = 36;
    const int barraAncho = 56;
    const int numX = 95;

    // COM (naranja)
    lienzo.dibujarTexto(bx, 62, "COM", Color::STAT_COM, 1);
    lienzo.dibujarBarraRetro(barraX, 61, barraAncho, 8, mascota.obtenerComida(), 100, Color::STAT_COM);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerComida());
    lienzo.dibujarTexto(numX, 62, buf, Color::STAT_COM, 1);

    // FEL (verde)
    lienzo.dibujarTexto(bx, 73, "FEL", Color::STAT_FEL, 1);
    lienzo.dibujarBarraRetro(barraX, 72, barraAncho, 8, mascota.obtenerFelicidad(), 100, Color::STAT_FEL);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerFelicidad());
    lienzo.dibujarTexto(numX, 73, buf, Color::STAT_FEL, 1);

    // ENE (azul)
    lienzo.dibujarTexto(bx, 84, "ENE", Color::STAT_ENE, 1);
    lienzo.dibujarBarraRetro(barraX, 83, barraAncho, 8, mascota.obtenerEnergia(), 100, Color::STAT_ENE);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerEnergia());
    lienzo.dibujarTexto(numX, 84, buf, Color::STAT_ENE, 1);

    // SUC (marron)
    lienzo.dibujarTexto(bx, 95, "SUC", Color::STAT_SUC, 1);
    lienzo.dibujarBarraRetro(barraX, 94, barraAncho, 8, mascota.obtenerSuciedad(), 100, Color::STAT_SUC);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerSuciedad());
    lienzo.dibujarTexto(numX, 95, buf, Color::STAT_SUC, 1);

    // Venenos
    std::snprintf(buf, sizeof(buf), "VENENOS: %d/%d", mascota.obtenerVenenos(), Mascota::VENENOS_MORTAL);
    lienzo.dibujarTextoCentrado(108, buf, Color::STAT_ROJO, 1);

    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        lienzo.dibujarTextoCentrado(123, "MASCOTA MUERTA!", Color::STAT_ROJO, 1);
        lienzo.dibujarTextoCentrado(136, "[ESC] INICIO", Color::TXT_GRIS, 1);
    }
    else {
        lienzo.dibujarTextoCentrado(123, "[INTRO] JUEGOS", Color::STAT_FEL, 1);
        lienzo.dibujarTextoCentrado(136, "[ESC] INICIO", Color::TXT_GRIS, 1);
    }
}

void dibujarMenuJuegos(Lienzo& lienzo, const Mascota& mascota) {
    Sprites::dibujarFondoMenu(lienzo, "MENU JUEGOS");

    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        lienzo.dibujarTextoCentrado(64, "MASCOTA MUERTA!", Color::STAT_ROJO, 1);
        lienzo.dibujarTextoCentrado(134, "[ESC] VOLVER", Color::TXT_GRIS, 1);
        return;
    }

    int y = 42;
    if (mascota.estaEnferma()) {
        lienzo.dibujarTextoCentrado(y, "ENFERMA! CURALA", Color::STAT_ROJO, 1); y += 13;
        lienzo.dibujarTextoCentrado(y, "[E] ENFERMERIA", Color::STAT_ROJO, 1); y += 13;
    }
    else {
        if (mascota.obtenerSuciedad() >= 90) {
            lienzo.dibujarTextoCentrado(y, "[X] MUY SUCIA", Color::STAT_SUC, 1); y += 12;
        }
        else {
            lienzo.dibujarTextoCentrado(y, "[INTRO] CORRER", Color::NEGRO, 1); y += 12;
        }
        lienzo.dibujarTextoCentrado(y, "[T] TOQUES", Color::NEGRO, 1); y += 12;
        lienzo.dibujarTextoCentrado(y, "[M] MEMORIA", Color::NEGRO, 1); y += 12;
        lienzo.dibujarTextoCentrado(y, "[P] PELOTA", Color::NEGRO, 1); y += 12;
    }

    lienzo.dibujarTextoCentrado(y, "[C] COCINA", Color::STAT_FEL, 1); y += 12;
    lienzo.dibujarTextoCentrado(y, "[D] DUCHA", Color::STAT_ENE, 1);

    lienzo.dibujarTextoCentrado(134, "[ESC] VOLVER", Color::TXT_GRIS, 1);
}

// =====================================================================
//  2. MINIJUEGOS EN LA MISMA VENTANA GRÁFICA (128x160 - 8 bits)
// =====================================================================

void dibujarPantallaDucha(Lienzo& lienzo, const Mascota& mascota,
    const HojaMascota& hoja, bool espuma) {
    Sprites::dibujarFondoMenu(lienzo, "DUCHA");

    for (int x = 36; x <= 92; x += 14) {
        lienzo.dibujarRect(x, 34, 2, 5, Color::AZUL, true);
        lienzo.dibujarRect(x + 6, 40, 2, 4, Color::CIAN, true);
    }

    PoseMascota pose = (mascota.obtenerSuciedad() == 0) ? PoseMascota::POS8_FELIZ
        : PoseMascota::POS2_DEFAULT;
    lienzo.dibujarSprite(40, 44, HojaMascota::ANCHO, HojaMascota::ALTO,
        hoja.obtener(pose), 2);

    if (espuma) {
        lienzo.dibujarRect(38, 50, 6, 6, Color::BLANCO, true);
        lienzo.dibujarRect(82, 56, 7, 7, Color::BLANCO, true);
        lienzo.dibujarRect(58, 42, 5, 5, Color::BLANCO, true);
    }

    char buf[32];
    std::snprintf(buf, sizeof(buf), "SUCIEDAD: %d/100", mascota.obtenerSuciedad());
    lienzo.dibujarTexto(16, 95, buf, Color::NEGRO, 1);
    lienzo.dibujarBarra(16, 104, 96, 8, mascota.obtenerSuciedad(), 100, Color::MARRON, Color::NEGRO);

    if (mascota.obtenerSuciedad() == 0) {
        lienzo.dibujarTexto(20, 116, "RELUCIENTE!", Color::VERDE_OSC, 1);
    }

    lienzo.dibujarTexto(12, 129, "[INTRO] JABON -10", Color::AZUL, 1);
    lienzo.dibujarTexto(12, 140, "[ESC]   VOLVER", Color::GRIS_OSC, 1);
}

void dibujarJuegoCorrer(Lienzo& lienzo, const JuegoCorrer& juego,
    const Mascota& mascota, const HojaMascota& hoja, int frameAnim) {
    lienzo.limpiar(Color::CIAN);
    lienzo.dibujarRect(0, 0, Pantalla::ANCHO, 32, Color::NEGRO, true);

    const int offsetY = 74;
    const int sueloY = offsetY + JuegoCorrer::SUELO_Y;
    lienzo.dibujarRect(0, sueloY, Pantalla::ANCHO, 6, Color::VERDE, true);
    lienzo.dibujarRect(0, sueloY + 6, Pantalla::ANCHO, Pantalla::ALTO - (sueloY + 6), Color::MARRON, true);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "PTS:%u  %.1fKG", juego.obtenerPuntuacion(), mascota.obtenerPeso());
    lienzo.dibujarTexto(4, 4, buf, Color::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "E:%d C:%d S:%d", mascota.obtenerEnergia(),
        mascota.obtenerComida(), mascota.obtenerSuciedad());
    lienzo.dibujarTexto(4, 14, buf, Color::BLANCO, 1);
    lienzo.dibujarTexto(4, 24, "[ESP]SALTA [ESC]SAL", Color::GRIS_CLARO, 1);

    // En carrera alterna POS9 y POS3 en espejo (corre a la derecha); al parar usa POS1
    Entidad m = juego.obtenerMascota();
    PoseMascota pose = PoseMascota::POS1_REPOSO;
    bool espejo = false;
    if (!juego.esFinJuego()) {
        pose = (frameAnim % 2 == 0) ? PoseMascota::POS9_MOV_IZQ_1 : PoseMascota::POS3_MOV_IZQ_2;
        espejo = true;
    }

    lienzo.dibujarSprite(static_cast<int>(m.x) - 6, offsetY + static_cast<int>(m.y) - 12,
        HojaMascota::ANCHO, HojaMascota::ALTO, hoja.obtener(pose), 1, espejo);

    Entidad o = juego.obtenerObstaculo();
    int ox = static_cast<int>(o.x);
    int oy = offsetY + static_cast<int>(o.y);
    lienzo.dibujarRect(ox, oy, o.ancho, o.alto, Color::VERDE_OSC, true);
    lienzo.dibujarRect(ox + 1, oy + 1, o.ancho - 2, o.alto - 2, Color::VERDE, true);
}

void dibujarJuegoCocina(Lienzo& lienzo, const JuegoCocina& cocina,
    const Mascota& mascota, const HojaMascota& hoja,
    bool modoDesobediente, int dirMov, int frameAnim) {
    lienzo.limpiar(Color::CREMA);
    lienzo.dibujarRect(0, 0, Pantalla::ANCHO, 36, Color::NEGRO, true);

    const int techoY = 38;
    const int sueloY = 142;
    lienzo.dibujarRect(0, sueloY, Pantalla::ANCHO, Pantalla::ALTO - sueloY, Color::MARRON, true);
    lienzo.dibujarRect(0, sueloY, Pantalla::ANCHO, 2, Color::NEGRO, true);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "COM:%d/%d SUC:%d",
        mascota.obtenerComida(), modoDesobediente ? 250 : 100, mascota.obtenerSuciedad());
    lienzo.dibujarTexto(4, 4, buf, Color::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "PESO:%.2fKG [ESC]", mascota.obtenerPeso());
    lienzo.dibujarTexto(4, 14, buf, Color::BLANCO, 1);

    if (modoDesobediente) {
        lienzo.dibujarTexto(4, 25, "HAMBRE! PULSA ESC!", Color::ROJO, 1);
    }
    else {
        lienzo.dibujarTexto(4, 25, "VERDE:COM MORADO:VEN", Color::GRIS_CLARO, 1);
    }

    const float escalaY = static_cast<float>(sueloY - techoY) / static_cast<float>(JuegoCocina::SUELO_Y);
    const ObjetoCocina* objetos = cocina.obtenerObjetos();
    for (int i = 0; i < JuegoCocina::MAX_OBJETOS; ++i) {
        if (!objetos[i].activo) continue;
        int ox = static_cast<int>(objetos[i].x);
        int oy = techoY + static_cast<int>(objetos[i].y * escalaY);
        if (objetos[i].esVeneno) {
            lienzo.dibujarRect(ox, oy, 7, 7, Color::MORADO, true);
            lienzo.dibujarRect(ox + 2, oy + 2, 3, 3, Color::ROJO, true);
        }
        else {
            lienzo.dibujarRect(ox, oy, 7, 7, Color::VERDE_OSC, true);
            lienzo.dibujarRect(ox + 1, oy + 1, 5, 5, Color::VERDE, true);
            lienzo.dibujarPixel(ox + 3, oy + 2, Color::AMARILLO);
        }
    }

    // Quieto = POS7 (espaldas). Movimiento lateral = POS9/POS3 (espejo si va a la derecha)
    PoseMascota pose = PoseMascota::POS7_ESPALDAS;
    bool espejo = false;
    if (dirMov != 0) {
        pose = (frameAnim % 2 == 0) ? PoseMascota::POS9_MOV_IZQ_1 : PoseMascota::POS3_MOV_IZQ_2;
        espejo = (dirMov > 0);
    }

    int mx = static_cast<int>(cocina.obtenerMascotaX()) - 7;
    lienzo.dibujarSprite(mx, sueloY - HojaMascota::ALTO,
        HojaMascota::ANCHO, HojaMascota::ALTO, hoja.obtener(pose), 1, espejo);
}

void dibujarJuegoToques(Lienzo& lienzo, const JuegoToques& juego,
    const Mascota& mascota, const HojaMascota& hoja) {
    Sprites::dibujarFondoMenu(lienzo, "TOQUES");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "REC:%u  ENE:%d", juego.obtenerRecord(), mascota.obtenerEnergia());
    lienzo.dibujarTexto(12, 36, buf, Color::MORADO, 1);

    PoseMascota pose = PoseMascota::POS1_REPOSO;

    switch (juego.obtenerFase()) {
    case FaseToques::PREPARADO:
        lienzo.dibujarTexto(24, 50, "PREPARADOS...", Color::NEGRO, 1);
        std::snprintf(buf, sizeof(buf), "%u", juego.obtenerSegundosRestantes());
        lienzo.dibujarTexto(54, 64, buf, Color::ROJO, 3);
        lienzo.dibujarTexto(14, 125, "PULSA [IZQ] RAPIDO!", Color::AZUL, 1);
        break;

    case FaseToques::JUGANDO:
        lienzo.dibujarTexto(52, 46, "YA!", Color::VERDE_OSC, 2);
        lienzo.dibujarBarra(16, 60, 96, 8, juego.obtenerPorcentajeRestante(), 100, Color::VERDE, Color::NEGRO);
        std::snprintf(buf, sizeof(buf), "%u", juego.obtenerToques());
        lienzo.dibujarTexto(52, 74, buf, Color::ROJO, 3);
        // Cada toque alterna POS9 y POS3 hacia la izquierda
        pose = (juego.obtenerToques() % 2 == 0) ? PoseMascota::POS9_MOV_IZQ_1 : PoseMascota::POS3_MOV_IZQ_2;
        break;

    case FaseToques::FIN:
        lienzo.dibujarTexto(34, 46, "TIEMPO!", Color::ROJO, 2);
        std::snprintf(buf, sizeof(buf), "TOQUES: %u", juego.obtenerToques());
        lienzo.dibujarTexto(24, 66, buf, Color::NEGRO, 1);
        if (juego.esNuevoRecord()) {
            lienzo.dibujarTexto(20, 78, "NUEVO RECORD!", Color::NARANJA, 1);
        }
        std::snprintf(buf, sizeof(buf), "FEL:%d  ENE:-%d",
            juego.obtenerFelicidadGanada(), juego.obtenerEnergiaGastada());
        lienzo.dibujarTexto(18, 124, buf, Color::VERDE_OSC, 1);
        break;
    }

    lienzo.dibujarSprite(52, 95, HojaMascota::ANCHO, HojaMascota::ALTO, hoja.obtener(pose), 1, false);
    lienzo.dibujarTexto(12, 138, "[ESC] SALIR", Color::GRIS_OSC, 1);
}

void dibujarJuegoSecuencia(Lienzo& lienzo, const JuegoSecuencia& juego) {
    Sprites::dibujarFondoMenu(lienzo, "MEMORIA");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "RONDA:%u REC:%u", juego.obtenerPuntuacion() + 1, juego.obtenerRecord());
    lienzo.dibujarTexto(12, 36, buf, Color::MORADO, 1);

    // Tres botones de colores: Izquierdo (Rojo), Centro (Amarillo), Derecho (Azul)
    const Boton botones[3] = { Boton::IZQUIERDO, Boton::CENTRO, Boton::DERECHO };
    const uint8_t coloresOn[3] = { Color::ROJO, Color::AMARILLO, Color::AZUL };
    const char* letras[3] = { "I", "C", "D" };
    Boton encendido = juego.obtenerBotonIluminado();

    for (int i = 0; i < 3; ++i) {
        int bx = 14 + i * 35;
        int by = 56;
        bool on = (botones[i] == encendido);
        lienzo.dibujarRect(bx, by, 30, 32, on ? coloresOn[i] : Color::GRIS_OSC, true);
        lienzo.dibujarRect(bx, by, 30, 32, coloresOn[i], false);
        lienzo.dibujarTexto(bx + 11, by + 11, letras[i], on ? Color::NEGRO : Color::BLANCO, 2);
    }

    switch (juego.obtenerFase()) {
    case FaseSecuencia::MOSTRANDO:
        lienzo.dibujarTexto(16, 100, "OBSERVA SECUENCIA", Color::NEGRO, 1);
        break;

    case FaseSecuencia::TU_TURNO:
        std::snprintf(buf, sizeof(buf), "TURNO: %u/%u", juego.obtenerPasoActual(), juego.obtenerLongitud());
        lienzo.dibujarTexto(16, 98, buf, Color::VERDE_OSC, 1);
        lienzo.dibujarBarra(16, 110, 96, 8, juego.obtenerPorcentajeTiempoTurno(), 100, Color::AZUL, Color::NEGRO);
        break;

    case FaseSecuencia::ACIERTO:
        lienzo.dibujarTexto(36, 102, "BIEN!", Color::VERDE_OSC, 2);
        break;

    case FaseSecuencia::FALLO:
        if (juego.obtenerBotonEsperado() != Boton::NINGUNO) {
            std::snprintf(buf, sizeof(buf), "FALLO! ERA: %c",
                JuegoSecuencia::letraBoton(juego.obtenerBotonEsperado()));
            lienzo.dibujarTexto(14, 98, buf, Color::ROJO, 1);
        }
        else {
            lienzo.dibujarTexto(14, 98, "MAX COMPLETADA!", Color::VERDE_OSC, 1);
        }
        std::snprintf(buf, sizeof(buf), "PUNTOS: %u", juego.obtenerPuntuacion());
        lienzo.dibujarTexto(14, 112, buf, Color::NEGRO, 1);
        break;
    }

    lienzo.dibujarTexto(12, 138, "[I/C/D] [ESC]SAL", Color::GRIS_OSC, 1);
}

void dibujarJuegoEnfermeria(Lienzo& lienzo, const JuegoEnfermeria& juego, const Mascota& mascota) {
    Sprites::dibujarFondoMenu(lienzo, "ENFERMERIA");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "DOSIS PEND: %d", mascota.obtenerDosisPendientes());
    lienzo.dibujarTexto(12, 35, buf, Color::ROJO, 1);

    // Historial de 5 intentos
    const IntentoFormula* hist = juego.obtenerHistorial();
    for (uint8_t n = 0; n < JuegoEnfermeria::MAX_INTENTOS; ++n) {
        int y = 46 + n * 12;
        std::snprintf(buf, sizeof(buf), "%u:", n + 1);
        lienzo.dibujarTexto(12, y + 2, buf, Color::NEGRO, 1);

        for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
            int fx = 26 + f * 18;
            if (n < juego.obtenerNumIntentos()) {
                uint8_t colPista = Color::GRIS_OSC;
                if (hist[n].pistas[f] == Pista::CORRECTO) colPista = Color::VERDE;
                else if (hist[n].pistas[f] == Pista::OTRO_SITIO) colPista = Color::AMARILLO;
                else if (hist[n].pistas[f] == Pista::NO_VA) colPista = Color::ROJO;

                lienzo.dibujarRect(fx, y, 14, 10, colPista, true);
                lienzo.dibujarRect(fx, y, 14, 10, Color::NEGRO, false);
                char l[2] = { JuegoEnfermeria::letraIngrediente(hist[n].ingredientes[f]), '\0' };
                lienzo.dibujarTexto(fx + 5, y + 2, l, Color::NEGRO, 1);
            }
            else {
                lienzo.dibujarRect(fx, y, 14, 10, Color::GRIS_CLARO, false);
            }
        }
    }

    // Propuesta actual + cursor
    if (!juego.esFinJuego()) {
        const uint8_t* prop = juego.obtenerPropuesta();
        uint8_t cur = juego.obtenerCursor();
        int yProp = 110;

        for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
            int fx = 14 + f * 24;
            bool sel = (cur == f);
            lienzo.dibujarRect(fx, yProp, 18, 14, sel ? Color::CIAN : Color::BLANCO, true);
            lienzo.dibujarRect(fx, yProp, 18, 14, sel ? Color::ROJO : Color::NEGRO, false);
            char l[2] = { JuegoEnfermeria::letraIngrediente(prop[f]), '\0' };
            lienzo.dibujarTexto(fx + 7, yProp + 4, l, Color::NEGRO, 1);
        }

        // Botón MEZCLAR
        bool selMezclar = (cur == JuegoEnfermeria::POSICION_MEZCLAR);
        lienzo.dibujarRect(88, yProp, 28, 14, selMezclar ? Color::VERDE : Color::GRIS_OSC, true);
        lienzo.dibujarRect(88, yProp, 28, 14, selMezclar ? Color::ROJO : Color::NEGRO, false);
        lienzo.dibujarTexto(92, yProp + 4, "MIX", Color::BLANCO, 1);

        if (cur < JuegoEnfermeria::NUM_FRASCOS) {
            lienzo.dibujarTexto(12, 129, JuegoEnfermeria::nombreIngrediente(prop[cur]), Color::MORADO, 1);
        }
        else {
            lienzo.dibujarTexto(12, 129, "PROBAR FORMULA", Color::VERDE_OSC, 1);
        }
        lienzo.dibujarTexto(12, 140, "V:OK AM:OTRO R:NO", Color::GRIS_OSC, 1);
    }
    else if (juego.haCurado()) {
        lienzo.dibujarTexto(14, 114, "MEDICINA LISTA!", Color::VERDE_OSC, 1);
        lienzo.dibujarTexto(14, 128, "DOSIS APLICADA", Color::AZUL, 1);
    }
    else {
        const uint8_t* sol = juego.obtenerFormula();
        std::snprintf(buf, sizeof(buf), "FALLO! ERA: %c %c %c",
            JuegoEnfermeria::letraIngrediente(sol[0]),
            JuegoEnfermeria::letraIngrediente(sol[1]),
            JuegoEnfermeria::letraIngrediente(sol[2]));
        lienzo.dibujarTexto(12, 118, buf, Color::ROJO, 1);
    }
}

void dibujarJuegoPelota(Lienzo& lienzo, const JuegoPelota& juego,
    const Mascota& mascota, const HojaMascota& hoja,
    int dirMov, int frameAnim) {
    lienzo.limpiar(Color::CIAN);
    lienzo.dibujarRect(0, 0, Pantalla::ANCHO, 28, Color::NEGRO, true);

    const int techoY = 30;
    const int sueloY = 142;
    lienzo.dibujarRect(0, sueloY, Pantalla::ANCHO, Pantalla::ALTO - sueloY, Color::VERDE, true);
    lienzo.dibujarRect(0, sueloY, Pantalla::ANCHO, 2, Color::VERDE_OSC, true);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "TOQ:%u REC:%u", juego.obtenerPuntuacion(), juego.obtenerRecord());
    lienzo.dibujarTexto(4, 4, buf, Color::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "ENE:%d FEL:%d [ESC]", mascota.obtenerEnergia(), mascota.obtenerFelicidad());
    lienzo.dibujarTexto(4, 15, buf, Color::BLANCO, 1);

    const float escalaY = static_cast<float>(sueloY - techoY) / static_cast<float>(JuegoPelota::SUELO_Y);

    int px = static_cast<int>(juego.obtenerPelotaX());
    int py = techoY + static_cast<int>(juego.obtenerPelotaY() * escalaY);
    lienzo.dibujarRect(px, py, 6, 6, Color::BLANCO, true);
    lienzo.dibujarRect(px, py, 6, 6, Color::NEGRO, false);
    lienzo.dibujarRect(px + 2, py + 2, 2, 2, Color::ROJO, true);

    // Quieto = POS1 (reposo). Movimiento lateral = POS9/POS3 (espejo si va a la derecha)
    PoseMascota pose = PoseMascota::POS1_REPOSO;
    bool espejo = false;
    if (dirMov != 0) {
        pose = (frameAnim % 2 == 0) ? PoseMascota::POS9_MOV_IZQ_1 : PoseMascota::POS3_MOV_IZQ_2;
        espejo = (dirMov > 0);
    }

    int mx = static_cast<int>(juego.obtenerMascotaX()) - 6;
    lienzo.dibujarSprite(mx, sueloY - HojaMascota::ALTO,
        HojaMascota::ANCHO, HojaMascota::ALTO, hoja.obtener(pose), 1, espejo);
}

// =====================================================================
//  3. BUCLE PRINCIPAL (TODO EN UNA SOLA VENTANA)
// =====================================================================

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    static VentanaPC ventana("Tamagotchi V0.1 - ST7735 (128x160)");
    static Lienzo lienzo;
    static HojaMascota hojaMascota;

    if (!CargadorPNG::cargarHojaMascota(L"PETpanda.png", hojaMascota)) {
        MessageBoxA(nullptr, "No se encontro PETpanda.png junto al proyecto (.vcxproj).", "Aviso", MB_ICONWARNING);
    }

    Mascota miMascota(6.5f, 100, 50, 40, 50);
    JuegoCorrer juegoCorrer;
    JuegoCocina juegoCocina;
    JuegoToques juegoToques;
    JuegoSecuencia juegoSecuencia;
    JuegoEnfermeria juegoEnfermeria;
    JuegoPelota juegoPelota;

    bool prevIzq = false, prevCentro = false, prevDer = false;
    bool prevIntro = false, prevEsc = false;
    bool prevC = false, prevD = false, prevT = false, prevM = false, prevP = false, prevE = false;

    auto ultimoFotograma = std::chrono::steady_clock::now();
    EstadoApp estadoActual = EstadoApp::PANTALLA_INICIO;
    bool necesitaRedibujar = true;
    bool cocinaDesobediente = false;
    int contadorEspumaDucha = 0;
    int ticksAnim = 0;

    while (estadoActual != EstadoApp::SALIR && ventana.estaAbierta()) {
        ventana.procesarEventos();

        // 1. PANTALLA DE INICIO
        if (estadoActual == EstadoApp::PANTALLA_INICIO) {
            if (necesitaRedibujar) {
                dibujarPantallaInicio(lienzo, miMascota, hojaMascota);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }

            if (teclaRecienPulsada(VK_RETURN, prevIntro)) {
                estadoActual = EstadoApp::MENU_ESTADISTICAS;
                necesitaRedibujar = true;
            }
            else if (teclaRecienPulsada(VK_ESCAPE, prevEsc)) {
                estadoActual = EstadoApp::SALIR;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
        // 2. MENÚ DE ESTADÍSTICAS
        else if (estadoActual == EstadoApp::MENU_ESTADISTICAS) {
            if (necesitaRedibujar) {
                dibujarMenuEstadisticas(lienzo, miMascota);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }

            if (teclaRecienPulsada(VK_RETURN, prevIntro) && miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
                teclaRecienPulsada('C', prevC);
                teclaRecienPulsada('D', prevD);
                teclaRecienPulsada('T', prevT);
                teclaRecienPulsada('M', prevM);
                teclaRecienPulsada('P', prevP);
                teclaRecienPulsada('E', prevE);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (teclaRecienPulsada(VK_ESCAPE, prevEsc)) {
                estadoActual = EstadoApp::PANTALLA_INICIO;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
        // 3. MENÚ DE JUEGOS
        else if (estadoActual == EstadoApp::MENU_JUEGOS) {
            if (necesitaRedibujar) {
                dibujarMenuJuegos(lienzo, miMascota);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }

            bool pulsoIntro = teclaRecienPulsada(VK_RETURN, prevIntro);
            bool pulsoEsc = teclaRecienPulsada(VK_ESCAPE, prevEsc);
            bool pulsoC = teclaRecienPulsada('C', prevC);
            bool pulsoD = teclaRecienPulsada('D', prevD);
            bool pulsoT = teclaRecienPulsada('T', prevT);
            bool pulsoM = teclaRecienPulsada('M', prevM);
            bool pulsoP = teclaRecienPulsada('P', prevP);
            bool pulsoE = teclaRecienPulsada('E', prevE);

            if (pulsoEsc) {
                estadoActual = EstadoApp::MENU_ESTADISTICAS;
                necesitaRedibujar = true;
            }
            else if (miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
                if (pulsoIntro && miMascota.obtenerSuciedad() < 90 && !miMascota.estaEnferma()) {
                    juegoCorrer.reiniciar();
                    ticksAnim = 0;
                    estadoActual = EstadoApp::JUGANDO_CORRER;
                }
                else if (pulsoC && miMascota.obtenerComida() < 100) {
                    cocinaDesobediente = (miMascota.obtenerComida() == 0);
                    juegoCocina.reiniciar();
                    ticksAnim = 0;
                    estadoActual = EstadoApp::JUGANDO_COCINA;
                }
                else if (pulsoD) {
                    contadorEspumaDucha = 0;
                    estadoActual = EstadoApp::JUGANDO_DUCHA;
                    necesitaRedibujar = true;
                }
                else if (pulsoT && !miMascota.estaEnferma()) {
                    juegoToques.reiniciar();
                    teclaRecienPulsada(VK_LEFT, prevIzq);
                    ultimoFotograma = std::chrono::steady_clock::now();
                    estadoActual = EstadoApp::JUGANDO_TOQUES;
                }
                else if (pulsoM && !miMascota.estaEnferma()) {
                    juegoSecuencia.reiniciar();
                    teclaRecienPulsada(VK_LEFT, prevIzq);
                    teclaRecienPulsada(VK_DOWN, prevCentro);
                    teclaRecienPulsada(VK_RIGHT, prevDer);
                    ultimoFotograma = std::chrono::steady_clock::now();
                    estadoActual = EstadoApp::JUGANDO_SECUENCIA;
                }
                else if (pulsoE && miMascota.estaEnferma()) {
                    juegoEnfermeria.reiniciar();
                    teclaRecienPulsada(VK_LEFT, prevIzq);
                    teclaRecienPulsada(VK_DOWN, prevCentro);
                    teclaRecienPulsada(VK_RIGHT, prevDer);
                    estadoActual = EstadoApp::JUGANDO_ENFERMERIA;
                }
                else if (pulsoP && !miMascota.estaEnferma()) {
                    juegoPelota.reiniciar();
                    ticksAnim = 0;
                    estadoActual = EstadoApp::JUGANDO_PELOTA;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
        // 4. DUCHA
        else if (estadoActual == EstadoApp::JUGANDO_DUCHA) {
            if (teclaRecienPulsada(VK_RETURN, prevIntro)) {
                miMascota.limpiar(10);
                contadorEspumaDucha = 6;
                necesitaRedibujar = true;
            }
            else if (teclaRecienPulsada(VK_ESCAPE, prevEsc)) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
                continue;
            }

            if (contadorEspumaDucha > 0) {
                contadorEspumaDucha--;
                necesitaRedibujar = true;
            }

            if (necesitaRedibujar) {
                dibujarPantallaDucha(lienzo, miMascota, hojaMascota, contadorEspumaDucha > 0);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
        // 5. COCINA
        else if (estadoActual == EstadoApp::JUGANDO_COCINA) {
            bool izq = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
            bool der = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
            bool salir = teclaRecienPulsada(VK_ESCAPE, prevEsc);

            int deltaComida = juegoCocina.actualizar(izq, der);
            if (deltaComida != 0) miMascota.cambiarComida(deltaComida, cocinaDesobediente);

            int dirMov = (der ? 1 : 0) - (izq ? 1 : 0);
            if (dirMov != 0) ticksAnim++;

            dibujarJuegoCocina(lienzo, juegoCocina, miMascota, hojaMascota,
                cocinaDesobediente, dirMov, ticksAnim / 4);
            ventana.mostrar(lienzo);

            if (salir) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                lienzo.dibujarRect(10, 68, 108, 24, Color::ROJO, true);
                lienzo.dibujarTexto(24, 77, "HAS MUERTO!", Color::BLANCO, 1);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1500);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (!cocinaDesobediente && miMascota.obtenerComida() >= 100) {
                lienzo.dibujarRect(10, 68, 108, 24, Color::VERDE_OSC, true);
                lienzo.dibujarTexto(22, 77, "SATISFECHA!", Color::BLANCO, 1);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1200);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
        // 6. TOQUES
        else if (estadoActual == EstadoApp::JUGANDO_TOQUES) {
            bool izq = teclaRecienPulsada(VK_LEFT, prevIzq);
            bool salir = teclaRecienPulsada(VK_ESCAPE, prevEsc);

            bool terminado = juegoToques.actualizar(msDesdeUltimaVez(ultimoFotograma), izq);
            if (terminado) {
                miMascota.registrarJuego(juegoToques.obtenerFelicidadGanada(),
                    juegoToques.obtenerEnergiaGastada());
            }

            dibujarJuegoToques(lienzo, juegoToques, miMascota, hojaMascota);
            ventana.mostrar(lienzo);

            if (salir) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (terminado) {
                esperarConVentana(ventana, 1800);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
        // 7. MEMORIA (SECUENCIA)
        else if (estadoActual == EstadoApp::JUGANDO_SECUENCIA) {
            bool izq = teclaRecienPulsada(VK_LEFT, prevIzq);
            bool cen = teclaRecienPulsada(VK_DOWN, prevCentro);
            bool der = teclaRecienPulsada(VK_RIGHT, prevDer);
            bool salir = teclaRecienPulsada(VK_ESCAPE, prevEsc);

            bool terminado = juegoSecuencia.actualizar(msDesdeUltimaVez(ultimoFotograma), izq, cen, der);
            if (terminado) {
                miMascota.registrarJuego(juegoSecuencia.obtenerFelicidadGanada(),
                    juegoSecuencia.obtenerEnergiaGastada());
            }

            dibujarJuegoSecuencia(lienzo, juegoSecuencia);
            ventana.mostrar(lienzo);

            if (salir) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (terminado) {
                esperarConVentana(ventana, 1800);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
        // 8. ENFERMERÍA
        else if (estadoActual == EstadoApp::JUGANDO_ENFERMERIA) {
            bool izq = teclaRecienPulsada(VK_LEFT, prevIzq);
            bool cen = teclaRecienPulsada(VK_DOWN, prevCentro);
            bool der = teclaRecienPulsada(VK_RIGHT, prevDer);
            bool salir = teclaRecienPulsada(VK_ESCAPE, prevEsc);

            bool terminado = juegoEnfermeria.actualizar(izq, cen, der);
            if (terminado) {
                if (juegoEnfermeria.haCurado()) miMascota.aplicarMedicina();
                miMascota.registrarJuego(juegoEnfermeria.obtenerFelicidadGanada(),
                    juegoEnfermeria.obtenerEnergiaGastada());
            }

            dibujarJuegoEnfermeria(lienzo, juegoEnfermeria, miMascota);
            ventana.mostrar(lienzo);

            if (salir) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (terminado) {
                esperarConVentana(ventana, 1800);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
        // 9. PELOTA
        else if (estadoActual == EstadoApp::JUGANDO_PELOTA) {
            bool izq = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
            bool der = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
            bool salir = teclaRecienPulsada(VK_ESCAPE, prevEsc);

            bool terminado = juegoPelota.actualizar(izq, der);

            int dirMov = (der ? 1 : 0) - (izq ? 1 : 0);
            if (dirMov != 0) ticksAnim++;

            dibujarJuegoPelota(lienzo, juegoPelota, miMascota, hojaMascota, dirMov, ticksAnim / 4);
            ventana.mostrar(lienzo);

            if (salir) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (terminado) {
                miMascota.registrarJuego(juegoPelota.obtenerFelicidadGanada(),
                    juegoPelota.obtenerEnergiaGastada());
                lienzo.dibujarRect(10, 66, 108, 28, Color::NEGRO, true);
                lienzo.dibujarRect(10, 66, 108, 28, Color::BLANCO, false);
                char msg[32];
                std::snprintf(msg, sizeof(msg), "FIN! TOQUES:%u", juegoPelota.obtenerPuntuacion());
                lienzo.dibujarTexto(18, 76, msg, Color::AMARILLO, 1);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1500);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
        // 10. CORRER
        else if (estadoActual == EstadoApp::JUGANDO_CORRER) {
            bool saltar = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
            bool salir = teclaRecienPulsada(VK_ESCAPE, prevEsc);

            if (salir) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
                continue;
            }

            bool saltoRealizado = juegoCorrer.actualizar(saltar);
            if (saltoRealizado) miMascota.registrarSalto();

            ticksAnim++;
            dibujarJuegoCorrer(lienzo, juegoCorrer, miMascota, hojaMascota, ticksAnim / 4);
            ventana.mostrar(lienzo);

            if (miMascota.obtenerEstado() == EstadoMascota::MUERTO ||
                miMascota.obtenerSuciedad() >= 90 ||
                juegoCorrer.esFinJuego()) {
                lienzo.dibujarRect(10, 66, 108, 28, Color::NEGRO, true);
                lienzo.dibujarRect(10, 66, 108, 28, Color::ROJO, false);
                if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                    lienzo.dibujarTexto(24, 76, "HAS MUERTO!", Color::ROJO, 1);
                }
                else if (miMascota.obtenerSuciedad() >= 90) {
                    lienzo.dibujarTexto(22, 76, "MUY SUCIA!", Color::AMARILLO, 1);
                }
                else {
                    char msg[32];
                    std::snprintf(msg, sizeof(msg), "GAME OVER: %u", juegoCorrer.obtenerPuntuacion());
                    lienzo.dibujarTexto(20, 76, msg, Color::BLANCO, 1);
                }
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1500);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
    }

    return 0;
}