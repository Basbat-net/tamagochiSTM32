// =====================================================================
//  Tamagotchi V0.1 (Javier Lerin) adaptado a la STM32F411E-DISCO
//
//  Es el main.cpp de la versión de Windows con estos cambios, y nada más:
//    - VentanaPC (ventana de Windows)  -> PantallaTFT (ST7735S por SPI4)
//    - GetAsyncKeyState (teclado)      -> Botones (PC6, PA0, PC8)
//    - CargadorPNG (leer PET.png)      -> CargadorSprites (PET.png ya en flash)
//    - sleep_for / chrono              -> HAL_GetTick (reloj de la placa)
//    - printf con %f                   -> textoPeso() (newlib-nano no trae %f)
//    - Menú de juegos con teclas C/D/T/M/P/E -> cursor IZQ/DER + CENTRO
//  La clase Mascota y los minijuegos son exactamente los de Javier.
//  Las líneas cambiadas llevan la marca [STM32].
//
//  [UNIFICADO] 16/12: metido en el proyecto de Guillermo (FreeRTOS). Pantalla,
//  botones, esperas y pasos van por sus librerías (ver puente.h). Las líneas
//  cambiadas llevan la marca [UNIFICADO]. App_Ejecutar() se llama desde loop()
//  en Core/Src/app/juego.cpp y no vuelve nunca.
// =====================================================================

#include "app.h"
#include "main.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "Pet.h"
#include "RunnerGame.h"
#include "JuegoCocina.h"
#include "JuegoToques.h"
#include "JuegoSecuencia.h"
#include "JuegoEnfermeria.h"
#include "JuegoPelota.h"
#include "Graficos.h"
#include "PantallaTFT.h"       // [STM32] antes VentanaPC.h
#include "Sprites.h"
#include "CargadorSprites.h"   // [STM32] antes CargadorPNG.h
#include "Botones.h"           // [STM32] nuevo: sustituye al teclado
#include "puente.h"            // [UNIFICADO] pantalla, botones, esperar y pasos de Guillermo
#include "Especies.h"          // [NUEVO] Pokedex: especies
#include "Pokedex.h"           // [NUEVO] Pokedex, huevo y guardado en flash
#include <cmath>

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
    CONTROLES,          // [NUEVO] explicación antes de cada juego
    POKEDEX,            // [NUEVO]
    HUEVO,              // [NUEVO]
    NACIMIENTO,         // [NUEVO] ha salido algo del huevo
    JUGANDO_DORMIR,     // [NUEVO] dormir en la cama
    PONER_NOMBRE,       // [NUEVO] escribir el nombre con los 3 botones
    SALIR
};

// [STM32] Antes con std::chrono; ahora con el reloj de la HAL (1 ms)
uint32_t msDesdeUltimaVez(uint32_t& anterior) {
    uint32_t ahora = HAL_GetTick();
    uint32_t ms = ahora - anterior;
    anterior = ahora;
    if (ms > 200) ms = 200;
    return ms;
}

// [STM32] Antes esperarConVentana(): aquí no hay ventana que mantener viva
void esperarConVentana(PantallaTFT&, int msTotales) {
    puenteEsperar(static_cast<uint32_t>(msTotales));   // [UNIFICADO] antes HAL_Delay
    Botones::actualizar();
    Botones::olvidar();
}

// [STM32] newlib-nano no imprime %f sin tocar opciones del proyecto: lo hacemos a mano
struct TextoNum { char txt[12]; };
TextoNum textoPeso(float kg, int decimales) {
    TextoNum t;
    int escala = (decimales == 1) ? 10 : 100;
    int v = static_cast<int>(kg * escala + (kg >= 0 ? 0.5f : -0.5f));
    if (v < 0) v = 0;
    if (decimales == 1) std::snprintf(t.txt, sizeof(t.txt), "%d.%01d", v / 10, v % 10);
    else                std::snprintf(t.txt, sizeof(t.txt), "%d.%02d", v / 100, v % 100);
    return t;
}

// [STM32] Menú de juegos: en el PC cada juego tenía su tecla (C, D, T, M, P, E).
// Con 3 botones se elige con un cursor. Las condiciones son las mismas de Javier.
enum class OpcionMenu : uint8_t { CORRER, MUY_SUCIA, TOQUES, MEMORIA, PELOTA, ENFERMERIA, COCINA, DUCHA, DORMIR };

int construirMenuJuegos(const Mascota& mascota, OpcionMenu opciones[8]) {
    int n = 0;
    if (mascota.estaEnferma()) {
        opciones[n++] = OpcionMenu::ENFERMERIA;
    }
    else {
        opciones[n++] = (mascota.obtenerSuciedad() >= 90) ? OpcionMenu::MUY_SUCIA : OpcionMenu::CORRER;
        opciones[n++] = OpcionMenu::TOQUES;
        opciones[n++] = OpcionMenu::MEMORIA;
        opciones[n++] = OpcionMenu::PELOTA;
    }
    opciones[n++] = OpcionMenu::COCINA;
    opciones[n++] = OpcionMenu::DUCHA;
    opciones[n++] = OpcionMenu::DORMIR;   // [NUEVO]
    return n;
}

void dibujarMenuJuegos(Lienzo& lienzo, const Mascota& mascota, int cursor) {
    Sprites::dibujarFondoMenu(lienzo, "MENU JUEGOS");

    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        lienzo.dibujarTextoCentrado(64, "MASCOTA MUERTA!", Color::STAT_ROJO, 1);
        lienzo.dibujarTextoCentrado(138, "[MANTEN C] VOLVER", Color::TXT_GRIS, 1);
        return;
    }

    OpcionMenu opciones[8];
    int n = construirMenuJuegos(mascota, opciones);

    // Interfaz nueva de Javier: opciones centradas
    int y = 39;
    if (mascota.estaEnferma()) {
        lienzo.dibujarTextoCentrado(y, "ENFERMA! CURALA", Color::STAT_ROJO, 1); y += 12;
    }
    for (int i = 0; i < n; ++i) {
        const char* texto = "";
        uint8_t color = Color::NEGRO;
        switch (opciones[i]) {
        case OpcionMenu::ENFERMERIA: texto = "ENFERMERIA";  color = Color::STAT_ROJO; break;
        case OpcionMenu::MUY_SUCIA:  texto = "MUY SUCIA";   color = Color::STAT_SUC; break;
        case OpcionMenu::CORRER:     texto = "CORRER";      break;
        case OpcionMenu::TOQUES:     texto = "TOQUES";      break;
        case OpcionMenu::MEMORIA:    texto = "MEMORIA";     break;
        case OpcionMenu::PELOTA:     texto = "PELOTA";      break;
        case OpcionMenu::COCINA:     texto = "COCINA";      color = Color::STAT_FEL; break;
        case OpcionMenu::DUCHA:      texto = "DUCHA";       color = Color::STAT_ENE; break;
        case OpcionMenu::DORMIR:     texto = "DORMIR";      color = Color::STAT_MORADO; break;   // [NUEVO]
        }
        if (i == cursor) {
            lienzo.dibujarRect(14, y - 2, 100, 11, Color::TITULO_BG, true);
            lienzo.dibujarRect(14, y + 7, 100, 2, Color::TITULO_SOMBRA, true);
            lienzo.dibujarTexto(17, y, ">", Color::TITULO_TXT, 1);
        }
        lienzo.dibujarTextoCentrado(y, texto, color, 1);
        y += 11;
    }

    lienzo.dibujarTextoCentrado(126, "[I/D] MOVER [C] OK", Color::NEGRO, 1);
    lienzo.dibujarTextoCentrado(138, "[MANTEN C] VOLVER", Color::TXT_GRIS, 1);
}


// =====================================================================
//  [NUEVO] Menú principal, pantalla de controles, Pokédex y huevo
// =====================================================================

// Opciones del menú principal (pantalla de inicio)
enum class OpcionPrincipal : uint8_t { ESTADISTICAS, POKEDEX, HUEVO, TOTAL };

const char* textoOpcionPrincipal(OpcionPrincipal o) {
    switch (o) {
    case OpcionPrincipal::ESTADISTICAS: return "ESTADISTICAS";
    case OpcionPrincipal::POKEDEX:      return "POKEDEX";
    case OpcionPrincipal::HUEVO:        return "HUEVO";
    default:                            return "";
    }
}

// Texto centrado en la pantalla (cada letra ocupa 5 px por escala)
void dibujarTextoCentrado(Lienzo& lienzo, int y, const char* texto, uint8_t color, int escala = 1) {
    int n = 0;
    while (texto[n]) ++n;
    int ancho = n * 6 * escala - escala;   // fuente 5x7 nueva: 6 px por letra
    lienzo.dibujarTexto((Pantalla::ANCHO - ancho) / 2, y, texto, color, escala);
}

// Sprite de una especie (con su color). silueta = todo gris (no descubierta)
void dibujarEspecie(Lienzo& lienzo, int x, int y, uint8_t especie, PoseMascota pose,
    int escala, bool silueta) {
    const uint8_t* datos = Especies::obtener(especie).hoja[static_cast<int>(pose)];
    for (int sy = 0; sy < HojaMascota::ALTO; ++sy) {
        for (int sx = 0; sx < HojaMascota::ANCHO; ++sx) {
            uint8_t c = datos[sy * HojaMascota::ANCHO + sx];
            if (c == Color::TRANSPARENTE) continue;
            c = silueta ? Color::GRIS_OSC : Especies::colorPixel(especie, c);
            lienzo.dibujarRect(x + sx * escala, y + sy * escala, escala, escala, c, true);
        }
    }
}

// Huevo dibujado a mano: óvalo crema con manchas del color de la especie
// (así, como en Pokémon GO, el huevo da una pista de lo que va a salir).
// grietas = 0..3, desplX = tambaleo
void dibujarHuevo(Lienzo& lienzo, int cx, int cy, int radioX, int radioY,
    uint8_t especie, int grietas, int desplX) {
    cx += desplX;
    for (int dy = -radioY; dy <= radioY; ++dy) {
        // Un poco más estrecho por arriba, como un huevo de verdad
        float t = static_cast<float>(dy) / radioY;
        float ancho = radioX * std::sqrt(1.0f - t * t) * (dy < 0 ? (0.85f + 0.15f * (1.0f + t)) : 1.0f);
        int w = static_cast<int>(ancho + 0.5f);
        lienzo.dibujarRect(cx - w, cy + dy, 2 * w + 1, 1, Color::CREMA, true);
        lienzo.dibujarPixel(cx - w - 1, cy + dy, Color::NEGRO);
        lienzo.dibujarPixel(cx + w + 1, cy + dy, Color::NEGRO);
    }
    lienzo.dibujarRect(cx - 2, cy - radioY - 1, 5, 1, Color::NEGRO, true);
    lienzo.dibujarRect(cx - 2, cy + radioY + 1, 5, 1, Color::NEGRO, true);

    uint8_t mancha = Especies::obtener(especie).colorCuerpo;
    int r = radioX / 4;
    lienzo.dibujarRect(cx - radioX / 2, cy - radioY / 3, r + 1, r + 1, mancha, true);
    lienzo.dibujarRect(cx + radioX / 4, cy + radioY / 6, r + 2, r + 1, mancha, true);
    lienzo.dibujarRect(cx - radioX / 5, cy + radioY / 2, r, r, mancha, true);

    // Grietas en zigzag
    for (int g = 0; g < grietas && g < 3; ++g) {
        int y0 = cy - radioY / 2 + g * (radioY / 2);
        int x = cx - radioX / 2 + (g % 2) * 3;
        int y = y0;
        for (int paso = 0; paso < radioX - 3; ++paso) {
            lienzo.dibujarPixel(x + paso, y, Color::NEGRO);
            if (paso % 3 == 2) y += ((paso / 3) % 2 == 0) ? 1 : -1;
            lienzo.dibujarPixel(x + paso, y, Color::NEGRO);
        }
    }
}

// --- Pantalla de controles antes de cada juego -------------------------
void dibujarPantallaControles(Lienzo& lienzo, OpcionMenu juego) {
    const char* titulo = "";
    const char* lineas[6] = { "", "", "", "", "", "" };
    switch (juego) {
    case OpcionMenu::CORRER:
        titulo = "CORRER";
        lineas[0] = "[C] SALTAR";
        lineas[1] = "SALTA ARBUSTOS";
        lineas[2] = "PAJARO: NO SALTES";
        lineas[3] = "PASA POR DEBAJO";
        lineas[4] = "SALTAR GASTA ENE";
        break;
    case OpcionMenu::COCINA:
        titulo = "COCINA";
        lineas[0] = "MANTEN [I] O [D]";
        lineas[1] = "PARA MOVERTE";
        lineas[2] = "COMIDA:+VIDA+FEL";
        lineas[3] = "MEDUSA: VENENO";
        lineas[4] = "HIELO: CONGELA";
        lineas[5] = "FUEGO: QUEMA";
        break;
    case OpcionMenu::TOQUES:
        titulo = "TOQUES";
        lineas[0] = "PULSA [I] LO MAS";
        lineas[1] = "RAPIDO QUE PUEDAS";
        lineas[2] = "TIENES 3 SEGUNDOS";
        break;
    case OpcionMenu::MEMORIA:
        titulo = "MEMORIA";
        lineas[0] = "MIRA LA SECUENCIA";
        lineas[1] = "Y REPITELA CON";
        lineas[2] = "[I] [C] [D]";
        lineas[3] = "CADA RONDA ES UNO";
        lineas[4] = "MAS LARGA";
        break;
    case OpcionMenu::PELOTA:
        titulo = "PELOTA";
        lineas[0] = "MANTEN [I] O [D]";
        lineas[1] = "PARA MOVERTE";
        lineas[2] = "DA TOQUES CON LA";
        lineas[3] = "CABEZA. QUE NO";
        lineas[4] = "TOQUE EL SUELO!";
        break;
    case OpcionMenu::ENFERMERIA:
        titulo = "ENFERMERIA";
        lineas[0] = "[I][D] FRASCO";
        lineas[1] = "[C] CAMBIAR";
        lineas[2] = "MIX: [C] PROBAR";
        lineas[3] = "VERDE: BIEN";
        lineas[4] = "AMARILLO: CASI";
        lineas[5] = "ROJO: NO VA";
        break;
    case OpcionMenu::DUCHA:
        titulo = "DUCHA";
        lineas[0] = "[C] ECHAR JABON";
        lineas[1] = "CADA JABON QUITA";
        lineas[2] = "10 DE SUCIEDAD";
        lineas[3] = "SI ESTA SUCIA:";
        lineas[4] = "SUBE LA FELICIDAD";
        break;
    case OpcionMenu::DORMIR:
        titulo = "DORMIR";
        lineas[0] = "LA MASCOTA DUERME";
        lineas[1] = "Y RECUPERA ENERGIA";
        lineas[2] = "AL DESPERTAR SUBE";
        lineas[3] = "LA FELICIDAD";
        lineas[4] = "[C] DESPERTAR";
        break;
    default:
        break;
    }

    Sprites::dibujarFondoMenu(lienzo, titulo);
    lienzo.dibujarTexto(13, 38, "CONTROLES:", Color::STAT_MORADO, 1);
    for (int i = 0; i < 6; ++i) {
        lienzo.dibujarTexto(13, 52 + i * 11, lineas[i], Color::NEGRO, 1);
    }
    lienzo.dibujarTextoCentrado(124, "[C] EMPEZAR", Color::STAT_FEL, 1);
    lienzo.dibujarTextoCentrado(138, "[MANTEN C] VOLVER", Color::TXT_GRIS, 1);
}

// --- Pokédex: ver las especies y cambiar de personaje ---------------------
// Color de cada categoría
uint8_t colorRareza(const char* r) {
    switch (r[0]) {
    case 'E': return Color::STAT_ENE;      // ESPECIAL
    case 'M': return Color::STAT_MORADO;   // MITICO
    case 'L': return Color::STAT_COM;      // LEGENDARIO
    default:  return Color::TXT_GRIS;      // COMUN
    }
}

void dibujarPokedex(Lienzo& lienzo, int cursor, uint32_t muertas) {   // muertas: bit e = especie muerta
    Sprites::dibujarFondoMenu(lienzo, "POKEDEX");
    const DatosPokedex& d = Pokedex::datos();

    // Cuadrícula 3x2 (sin nombres: los largos no caben; se ve abajo)
    for (int e = 0; e < NUM_ESPECIES; ++e) {
        int col = e % 3, fila = e / 3;
        int cx = 10 + col * 37, cy = 36 + fila * 30;
        bool conocida = Pokedex::estaDesbloqueada(static_cast<uint8_t>(e));
        if (e == cursor) {
            lienzo.dibujarRect(cx, cy, 34, 28, Color::TITULO_BG, true);
            lienzo.dibujarRect(cx, cy, 34, 28, Color::MARCO_BORDE, false);
        }
        if (e == d.actual) lienzo.dibujarRect(cx + 1, cy + 1, 32, 26, Color::STAT_FEL, false);
        bool muerta = conocida && (muertas & (1ul << e));
        dibujarEspecie(lienzo, cx + 5, cy + 2, static_cast<uint8_t>(e),
            muerta ? PoseMascota::POS4_DORMIDA : PoseMascota::POS2_DEFAULT, 1, !conocida);   // muerta: tumbada
    }

    char buf[32];
    int conseguidas = 0;
    for (int e = 0; e < NUM_ESPECIES; ++e) if (Pokedex::estaDesbloqueada(static_cast<uint8_t>(e))) ++conseguidas;

    const Especie& sel = Especies::obtener(static_cast<uint8_t>(cursor));
    bool conocida = Pokedex::estaDesbloqueada(static_cast<uint8_t>(cursor));
    lienzo.dibujarTexto(13, 98, conocida ? Pokedex::nombreDe(static_cast<uint8_t>(cursor)) : "???", Color::TITULO_TXT, 1);
    std::snprintf(buf, sizeof(buf), "%d/%d", conseguidas, NUM_ESPECIES);
    lienzo.dibujarTexto(115 - 6 * static_cast<int>(std::strlen(buf)), 98, buf, Color::TXT_GRIS, 1);
    // [NUEVO] Si tiene nombre propio, debajo se ve la especie y la categoría
    if (conocida && Pokedex::tieneNombre(static_cast<uint8_t>(cursor)))
        std::snprintf(buf, sizeof(buf), "%s %s", sel.nombre, sel.rareza);
    else
        std::snprintf(buf, sizeof(buf), "%s", sel.rareza);
    lienzo.dibujarTexto(13, 108, buf, colorRareza(sel.rareza), 1);
    bool muerta = conocida && (muertas & (1ul << cursor));
    if (muerta)                  { lienzo.dibujarTextoCentrado(118, "MUERTO", Color::STAT_ROJO, 1);
                                   lienzo.dibujarTextoCentrado(127, "SALDRA EN UN HUEVO", Color::TXT_GRIS, 1); }
    else if (cursor == d.actual) lienzo.dibujarTextoCentrado(122, "ES EL QUE TIENES", Color::STAT_FEL, 1);
    else if (conocida)           lienzo.dibujarTextoCentrado(122, "[C] ELEGIR", Color::STAT_FEL, 1);
    else                         lienzo.dibujarTextoCentrado(122, "POR DESCUBRIR...", Color::STAT_MORADO, 1);
    lienzo.dibujarTextoCentrado(138, "[MANTEN C] SALIR", Color::TXT_GRIS, 1);
}

// --- Huevo ---------------------------------------------------------------
void dibujarPantallaHuevo(Lienzo& lienzo, const Mascota& mascota, int tambaleo) {
    Sprites::dibujarFondoMenu(lienzo, "HUEVO");
    const DatosPokedex& d = Pokedex::datos();
    char buf[32];

    if (!d.tieneHuevo) {
        lienzo.dibujarTextoCentrado(38, "NO TIENES HUEVO", Color::STAT_ROJO, 1);
        lienzo.dibujarTextoCentrado(54, "SALE CUANDO TU", Color::NEGRO, 1);
        lienzo.dibujarTextoCentrado(64, "MASCOTA ESTA", Color::NEGRO, 1);
        lienzo.dibujarTextoCentrado(74, "FELIZ Y COMIDA:", Color::NEGRO, 1);
        std::snprintf(buf, sizeof(buf), "FEL: %d/75", mascota.obtenerFelicidad());
        lienzo.dibujarTextoCentrado(90, buf, Color::STAT_FEL, 1);
        std::snprintf(buf, sizeof(buf), "COM: %d/80", mascota.obtenerComida());
        lienzo.dibujarTextoCentrado(101, buf, Color::STAT_COM, 1);
        lienzo.dibujarTextoCentrado(112, "SUC: MENOS DE 75", Color::STAT_SUC, 1);
        lienzo.dibujarTextoCentrado(138, "[MANTEN C] VOLVER", Color::TXT_GRIS, 1);
        return;
    }

    uint16_t necesarios = Pokedex::pasosNecesarios();
    int grietas = (necesarios > 0) ? (d.pasosHuevo * 4) / necesarios : 0;   // 0..3
    dibujarHuevo(lienzo, 64, 66, 16, 22, d.especieHuevo, grietas, tambaleo);

    std::snprintf(buf, sizeof(buf), "PASOS: %u/%u", static_cast<unsigned>(d.pasosHuevo), static_cast<unsigned>(necesarios));
    dibujarTextoCentrado(lienzo, 95, buf, Color::NEGRO, 1);
    lienzo.dibujarBarraRetro(16, 104, 96, 9, d.pasosHuevo, necesarios, Color::STAT_FEL);
    lienzo.dibujarTextoCentrado(117, "ANDA PARA ABRIRLO", Color::STAT_MORADO, 1);
    lienzo.dibujarTextoCentrado(127, "[C] +1 PASO", Color::STAT_ENE, 1);
    lienzo.dibujarTextoCentrado(138, "[MANTEN C] VOLVER", Color::TXT_GRIS, 1);
}

void dibujarNacimiento(Lienzo& lienzo, uint8_t especie, bool repetida) {
    Sprites::dibujarFondoMenu(lienzo, "HA NACIDO!");
    const Especie& e = Especies::obtener(especie);
    dibujarEspecie(lienzo, 40, 36, especie, PoseMascota::POS2_DEFAULT, 2, false);
    dibujarTextoCentrado(lienzo, 88, e.nombre, Color::TITULO_TXT, 2);
    dibujarTextoCentrado(lienzo, 106, e.rareza, colorRareza(e.rareza), 1);
    dibujarTextoCentrado(lienzo, 118, repetida ? "HA VUELTO A NACER!" : "NUEVO EN POKEDEX!",
        repetida ? Color::TXT_GRIS : Color::STAT_FEL, 1);
    lienzo.dibujarTextoCentrado(138, "[C] CONTINUAR", Color::TXT_GRIS, 1);
}

// --- [NUEVO] Poner nombre con los 3 botones --------------------------------
// La rueda de letras: A..Z y '<' (borrar la última)
static const char LETRAS_NOMBRE[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ<";
static constexpr int NUM_LETRAS_NOMBRE = sizeof(LETRAS_NOMBRE) - 1;

void dibujarPonerNombre(Lienzo& lienzo, uint8_t especie, const char* nombre, int pos, int letra, uint32_t ahora) {
    Sprites::dibujarFondoMenu(lienzo, "PON UN NOMBRE");
    dibujarEspecie(lienzo, 52, 36, especie, PoseMascota::POS2_DEFAULT, 1, false);

    // Letra elegida en grande, con las de antes y después en pequeño
    char c[2] = { LETRAS_NOMBRE[letra], 0 };
    char a[2] = { LETRAS_NOMBRE[(letra + NUM_LETRAS_NOMBRE - 1) % NUM_LETRAS_NOMBRE], 0 };
    char b[2] = { LETRAS_NOMBRE[(letra + 1) % NUM_LETRAS_NOMBRE], 0 };
    lienzo.dibujarRect(51, 62, 26, 20, Color::TITULO_BG, true);
    lienzo.dibujarRect(51, 80, 26, 2, Color::TITULO_SOMBRA, true);
    if (c[0] == '<') lienzo.dibujarTextoCentrado(68, "BORRA", Color::STAT_ROJO, 1);
    else             lienzo.dibujarTexto(59, 65, c, Color::TITULO_TXT, 2);
    lienzo.dibujarTexto(36, 69, a, Color::TXT_GRIS, 1);
    lienzo.dibujarTexto(87, 69, b, Color::TXT_GRIS, 1);
    lienzo.dibujarTexto(22, 69, "<", Color::STAT_ENE, 1);
    lienzo.dibujarTexto(101, 69, ">", Color::STAT_ENE, 1);

    // Las 8 casillas del nombre
    for (int i = 0; i < MAX_LETRAS_NOMBRE; ++i) {
        int x = 17 + i * 12;
        bool actual = (i == pos);
        lienzo.dibujarRect(x, 99, 9, 1, actual ? Color::STAT_ENE : Color::TXT_GRIS, true);
        char l[2] = { nombre[i], 0 };
        if (i < pos) lienzo.dibujarTexto(x + 2, 90, l, Color::NEGRO, 1);
        else if (actual && c[0] != '<' && (ahora / 300) % 2) lienzo.dibujarTexto(x + 2, 90, c, Color::STAT_ENE, 1);
    }

    lienzo.dibujarTextoCentrado(106, "[I/D] LETRA", Color::NEGRO, 1);
    lienzo.dibujarTextoCentrado(116, "[C] SIGUIENTE", Color::STAT_FEL, 1);
    lienzo.dibujarTextoCentrado(126, "[MANTEN C]", Color::TXT_GRIS, 1);
    lienzo.dibujarTextoCentrado(136, "TERMINAR", Color::TXT_GRIS, 1);
}

// Cartel encima de lo que haya en pantalla
void dibujarCartel(Lienzo& lienzo, const char* l1, const char* l2, uint8_t fondo) {
    lienzo.dibujarRect(10, 62, 108, 32, fondo, true);
    lienzo.dibujarRect(10, 62, 108, 32, Color::BLANCO, false);
    dibujarTextoCentrado(lienzo, 68, l1, Color::BLANCO, 1);
    dibujarTextoCentrado(lienzo, 80, l2, Color::AMARILLO, 1);
}

// [NUEVO] Pasos del acelerómetro. De momento 0: cuando se conecte el
// cuentapasos (actividad.c), aquí va: return Actividad_PasosNuevos();
// [UNIFICADO] Ya conectado: los cuenta la IMU de Guillermo (imuPasosIniciar en juego.cpp).
// Devuelve los pasos nuevos desde la ultima vez que se llamo.
uint16_t pasosDelSensor() {
    static bool primeraVez = true;
    static uint32_t anteriores = 0;
    uint32_t total = puentePasosTotales();
    if (primeraVez) {            // los que hubiera antes de arrancar el juego no cuentan
        primeraVez = false;
        anteriores = total;
        return 0;
    }
    uint32_t nuevos = total - anteriores;
    anteriores = total;
    return static_cast<uint16_t>(nuevos > 0xFFFF ? 0xFFFF : nuevos);
}

// =====================================================================
//  [NUEVO] Comida y venenos de la Cocina: sprites de 8x8 y efectos
// =====================================================================

// Letras -> colores de la paleta (así los dibujos se leen fácil aquí)
static uint8_t colorLetra(char c) {
    switch (c) {
    case 'k': return Color::NEGRO;      case 'w': return Color::BLANCO;
    case 'r': return Color::ROJO;       case 'g': return Color::VERDE;
    case 'G': return Color::VERDE_OSC;  case 'y': return Color::AMARILLO;
    case 'o': return Color::NARANJA;    case 'p': return Color::ROSA;
    case 'm': return Color::MORADO;     case 'c': return Color::CIAN;
    case 'b': return Color::AZUL;       case 'n': return Color::MARRON;
    default:  return Color::TRANSPARENTE;
    }
}

static const char* const SPRITES_COMIDA[6][8] = {
    { // ZANAHORIA
      ".....g.g",
      "......g.",
      ".....oG.",
      "....ooo.",
      "...ooo..",
      "..ooo...",
      ".oo.....",
      "o.......", },
    { // MUSLO DE POLLO (antes lechuga)
      ".....ww.",
      "....wwww",
      ".....ww.",
      "....nw..",
      "..nnon..",
      ".nooonn.",
      "nooonnn.",
      ".nnnnn..", },
    { // TOMATE
      "...gG...",
      "..rgGr..",
      ".rrrrrr.",
      "rwrrrrrr",
      "rrrrrrrr",
      "rrrrrrrr",
      ".rrrrrr.",
      "..rrrr..", },
    { // MEDUSA
      "..mmmm..",
      ".mppppm.",
      "mpwppwpm",
      "mppppppm",
      "mmmmmmmm",
      ".p.m.p..",
      "p.m.p.m.",
      ".m...p..", },
    { // HIELO
      "wwwwwww.",
      "wcccccwb",
      "wcwcccwb",
      "wccwccwb",
      "wcccccwb",
      "wcccccwb",
      "wwwwwwwb",
      ".bbbbbbb", },
    { // FUEGO
      "...r....",
      "..rr..r.",
      ".rror.rr",
      ".roorror",
      "rooyyoor",
      "royyyyor",
      "roywwyor",
      ".rooyor.", },
};

void dibujarComida(Lienzo& lienzo, int x, int y, TipoComida tipo, int escala = 1) {
    int t = static_cast<int>(tipo);
    if (t < 0 || t >= 6) return;
    for (int fy = 0; fy < 8; ++fy)
        for (int fx = 0; fx < 8; ++fx) {
            uint8_t c = colorLetra(SPRITES_COMIDA[t][fy][fx]);
            if (c == Color::TRANSPARENTE) continue;
            lienzo.dibujarRect(x + fx * escala, y + fy * escala, escala, escala, c, true);
        }
}

// Igual que dibujarComida pero a un tamaño cualquiera en píxeles (p. ej. 12)
void dibujarComidaTam(Lienzo& lienzo, int x, int y, TipoComida tipo, int tam) {
    int t = static_cast<int>(tipo);
    if (t < 0 || t >= 6 || tam <= 0) return;
    for (int py = 0; py < tam; ++py)
        for (int px = 0; px < tam; ++px) {
            uint8_t c = colorLetra(SPRITES_COMIDA[t][py * 8 / tam][px * 8 / tam]);
            if (c == Color::TRANSPARENTE) continue;
            lienzo.dibujarPixel(x + px, y + py, c);
        }
}

// ---- Efectos de los venenos ------------------------------------------
// "Vida" = ENERGIA de la mascota (si llega a 0, muere: Pet.cpp)
namespace Efectos {
    // AJUSTES
    constexpr uint32_t DURACION_VENENO_MS   = 5000;  // medusa
    constexpr int      VIDA_VENENO          = 10;
    constexpr uint32_t DURACION_QUEMADO_MS  = 5000;  // fuego
    constexpr int      VIDA_QUEMADO         = 15;
    constexpr uint32_t DURACION_CONGELADO_MS = 1500; // hielo

    struct Dano {
        uint32_t inicio = 0;
        int total = 0;        // vida que quita en total
        int quitada = 0;      // la que lleva quitada
        bool activo = false;
    };
    static Dano veneno, quemado;
    static uint32_t finCongelado = 0;

    static void empezarDano(Dano& d, int vida, uint32_t ahora) {
        // Si ya estaba activo, se suma lo que le faltaba y vuelve a empezar
        int pendiente = d.activo ? (d.total - d.quitada) : 0;
        d.inicio = ahora;
        d.total = pendiente + vida;
        d.quitada = 0;
        d.activo = true;
    }

    void empezar(TipoComida tipo, uint32_t ahora) {
        if (tipo == TipoComida::MEDUSA) empezarDano(veneno, VIDA_VENENO, ahora);
        else if (tipo == TipoComida::FUEGO) empezarDano(quemado, VIDA_QUEMADO, ahora);
        else if (tipo == TipoComida::HIELO) finCongelado = ahora + DURACION_CONGELADO_MS;
    }

    static void avanzarDano(Dano& d, uint32_t duracion, Mascota& m, uint32_t ahora) {
        if (!d.activo) return;
        uint32_t t = ahora - d.inicio;
        if (t > duracion) t = duracion;
        // Lo que debería llevar quitado a estas alturas (reparto uniforme en el tiempo)
        int debido = static_cast<int>((static_cast<uint32_t>(d.total) * t) / duracion);
        if (debido > d.quitada) {
            m.registrarJuego(0, debido - d.quitada);   // solo baja la energía
            d.quitada = debido;
        }
        if (t >= duracion) d.activo = false;
    }

    // Llamar en cada fotograma
    void actualizar(Mascota& m, uint32_t ahora) {
        avanzarDano(veneno, DURACION_VENENO_MS, m, ahora);
        avanzarDano(quemado, DURACION_QUEMADO_MS, m, ahora);
    }

    bool envenenada()             { return veneno.activo; }
    bool quemada()                { return quemado.activo; }
    bool congelada(uint32_t ahora) { return static_cast<int32_t>(finCongelado - ahora) > 0; }

    void quitarTodo() { veneno.activo = quemado.activo = false; finCongelado = 0; }
}

// Adornos encima de la mascota según el efecto (fase = animación)
void dibujarEfectosMascota(Lienzo& lienzo, int x, int y, int /*fase*/, uint32_t ahora) {
    int fase = static_cast<int>(ahora / 150);   // animación por tiempo (aunque no se mueva)

    if (Efectos::congelada(ahora)) {
        // Bloque de hielo alrededor
        lienzo.dibujarRect(x - 1, y - 1, HojaMascota::ANCHO + 2, HojaMascota::ALTO + 2, Color::CIAN, false);
        lienzo.dibujarRect(x - 2, y - 2, HojaMascota::ANCHO + 4, HojaMascota::ALTO + 4, Color::AZUL, false);
        lienzo.dibujarPixel(x + 3, y + 2, Color::BLANCO);
        lienzo.dibujarPixel(x + 4, y + 3, Color::BLANCO);
        lienzo.dibujarPixel(x + 19, y + 5, Color::BLANCO);
        // Copos de nieve cayendo por toda la cocina
        for (int i = 0; i < 14; ++i) {
            int cx = (i * 37 + 11) % 120 + 4 + ((fase + i) % 4 < 2 ? 0 : 1);   // vaivén
            int cy = 38 + static_cast<int>((ahora / 25 + i * 53) % 104);
            lienzo.dibujarPixel(cx, cy, Color::AZUL);
            lienzo.dibujarPixel(cx - 1, cy, Color::CIAN);
            lienzo.dibujarPixel(cx + 1, cy, Color::CIAN);
            lienzo.dibujarPixel(cx, cy - 1, Color::CIAN);
            lienzo.dibujarPixel(cx, cy + 1, Color::CIAN);
            if (i % 3 == 0) {   // algunos copos más grandes
                lienzo.dibujarPixel(cx - 2, cy, Color::CIAN);
                lienzo.dibujarPixel(cx + 2, cy, Color::CIAN);
                lienzo.dibujarPixel(cx, cy - 2, Color::CIAN);
                lienzo.dibujarPixel(cx, cy + 2, Color::CIAN);
            }
        }
    }
    if (Efectos::envenenada()) {   // burbujas moradas que suben (más y más grandes)
        static const int8_t BX[5] = { 1, 8, 15, 21, 4 };
        static const int8_t BT[5] = { 4, 3, 5, 3, 2 };   // tamaño de cada burbuja
        for (int i = 0; i < 5; ++i) {
            int by = y - 2 - BT[i] - static_cast<int>((ahora / 60 + i * 9) % 16);
            int bx = x + BX[i];
            lienzo.dibujarRect(bx, by, BT[i], BT[i], Color::MORADO, true);
            lienzo.dibujarPixel(bx, by, Color::ROSA);   // brillo
        }
    }
    if (Efectos::quemada()) {
        // Tres llamas grandes (el sprite del fuego) que bailan alrededor
        int a = fase % 2, b = (fase + 1) % 2;
        dibujarComidaTam(lienzo, x - 11, y + 9 - a, TipoComida::FUEGO, 12);
        dibujarComidaTam(lienzo, x + 23, y + 8 - b, TipoComida::FUEGO, 12);
        dibujarComidaTam(lienzo, x + 6, y - 15 - b, TipoComida::FUEGO, 12);
        // Chispas que suben
        for (int i = 0; i < 5; ++i) {
            int sx = x + 2 + i * 5;
            int sy = y - 2 - static_cast<int>((ahora / 40 + i * 7) % 14);
            lienzo.dibujarPixel(sx, sy, (i % 2) ? Color::AMARILLO : Color::NARANJA);
        }
        // Borde rojo parpadeante en la mascota
        if (fase % 2 == 0) {
            lienzo.dibujarRect(x - 1, y - 1, HojaMascota::ANCHO + 2, HojaMascota::ALTO + 2, Color::ROJO, false);
        }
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

void dibujarPantallaInicio(Lienzo& lienzo, const Mascota& mascota, const HojaMascota& hoja,
    OpcionPrincipal opcion) {   // [NUEVO] opción marcada del menú principal
    Sprites::dibujarFondoMenu(lienzo, "TAMAGOTCHI V0.1");

    // Mascota centrada (48x48 px) con corazones laterales (interfaz nueva de Javier)
    PoseMascota pose = obtenerPoseInicio(mascota);
    lienzo.dibujarSprite(40, 48, HojaMascota::ANCHO, HojaMascota::ALTO,
        hoja.obtener(pose), 2);
    Sprites::dibujarCorazon(lienzo, 25, 66, Color::CORAZON);
    Sprites::dibujarCorazon(lienzo, 98, 72, Color::CORAZON);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "ESTADO: %s", mascota.obtenerNombreEstado());
    lienzo.dibujarTextoCentrado(102, buf, Color::STAT_MORADO, 1);

    // [NUEVO] Nombre de la especie, aviso de huevo y menú principal (antes: "[INTRO] STATS / [ESC] SALIR")
    dibujarTextoCentrado(lienzo, 38, Pokedex::nombreDe(Pokedex::datos().actual), Color::TITULO_TXT, 1);
    if (Pokedex::datos().tieneHuevo) {
        dibujarHuevo(lienzo, 108, 44, 4, 6, Pokedex::datos().especieHuevo, 0, 0);
    }
    std::snprintf(buf, sizeof(buf), "< %s >", textoOpcionPrincipal(opcion));
    lienzo.dibujarRect(10, 117, 108, 13, Color::TITULO_BG, true);
    lienzo.dibujarRect(10, 128, 108, 2, Color::TITULO_SOMBRA, true);
    dibujarTextoCentrado(lienzo, 120, buf, Color::TITULO_TXT, 1);
    dibujarTextoCentrado(lienzo, 138, "[I/D] MENU [C] OK", Color::TXT_GRIS, 1);
}

void dibujarMenuEstadisticas(Lienzo& lienzo, const Mascota& mascota) {
    Sprites::dibujarFondoMenu(lienzo, "ESTADISTICAS");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "EST: %s", mascota.obtenerNombreEstado());
    lienzo.dibujarTextoCentrado(38, buf, Color::STAT_MORADO, 1);

    std::snprintf(buf, sizeof(buf), "PESO: %s KG", textoPeso(mascota.obtenerPeso(), 2).txt);  // [STM32] sin %f
    lienzo.dibujarTextoCentrado(49, buf, Color::NEGRO, 1);

    // Bloque de barras redondeadas y transparentes centrado (x = 15..112)
    const int bx = 15;
    const int barraX = 36;
    const int barraAncho = 56;
    const int numX = 95;

    lienzo.dibujarTexto(bx, 62, "COM", Color::STAT_COM, 1);
    lienzo.dibujarBarraRetro(barraX, 61, barraAncho, 8, mascota.obtenerComida(), 100, Color::STAT_COM);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerComida());
    lienzo.dibujarTexto(numX, 62, buf, Color::STAT_COM, 1);

    lienzo.dibujarTexto(bx, 73, "FEL", Color::STAT_FEL, 1);
    lienzo.dibujarBarraRetro(barraX, 72, barraAncho, 8, mascota.obtenerFelicidad(), 100, Color::STAT_FEL);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerFelicidad());
    lienzo.dibujarTexto(numX, 73, buf, Color::STAT_FEL, 1);

    lienzo.dibujarTexto(bx, 84, "ENE", Color::STAT_ENE, 1);
    lienzo.dibujarBarraRetro(barraX, 83, barraAncho, 8, mascota.obtenerEnergia(), 100, Color::STAT_ENE);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerEnergia());
    lienzo.dibujarTexto(numX, 84, buf, Color::STAT_ENE, 1);

    lienzo.dibujarTexto(bx, 95, "SUC", Color::STAT_SUC, 1);
    lienzo.dibujarBarraRetro(barraX, 94, barraAncho, 8, mascota.obtenerSuciedad(), 100, Color::STAT_SUC);
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerSuciedad());
    lienzo.dibujarTexto(numX, 95, buf, Color::STAT_SUC, 1);

    std::snprintf(buf, sizeof(buf), "VENENOS: %d/%d", mascota.obtenerVenenos(), Mascota::VENENOS_MORTAL);
    lienzo.dibujarTextoCentrado(108, buf, Color::STAT_ROJO, 1);

    // [STM32] Botones de la placa en vez de INTRO/ESC
    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        lienzo.dibujarTextoCentrado(123, "MASCOTA MUERTA!", Color::STAT_ROJO, 1);
        lienzo.dibujarTextoCentrado(136, "[MANTEN C] INICIO", Color::TXT_GRIS, 1);
    }
    else {
        lienzo.dibujarTextoCentrado(123, "[C] JUEGOS", Color::STAT_FEL, 1);
        lienzo.dibujarTextoCentrado(136, "[MANTEN C] INICIO", Color::TXT_GRIS, 1);
    }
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

    lienzo.dibujarTexto(12, 129, "[C] JABON -10", Color::AZUL, 1);
    lienzo.dibujarTexto(12, 140, "[MANTEN C] VOLVER", Color::GRIS_OSC, 1);
}

// =====================================================================
//  [NUEVO] Sprites de Correr (arbusto, pájaro) y balón de fútbol
// =====================================================================
static uint8_t colorMapa(char c) {
    switch (c) {
    case 'k': return Color::NEGRO;     case 'w': return Color::BLANCO;
    case 'g': return Color::VERDE_OSC; case 'G': return Color::VERDE;
    case 'r': return Color::ROJO;      case 'n': return Color::NARANJA;   case 'y': return Color::AMARILLO;
    case 'm': return Color::MARRON;    case 'b': return Color::STAT_ENE;
    case 'B': return Color::CIAN;      case 'p': return Color::GRIS_OSC;
    default:  return Color::TRANSPARENTE;
    }
}
static void dibujarMapa(Lienzo& lienzo, int x, int y, const char* const* filas, int alto, bool espejo = false) {
    for (int fy = 0; fy < alto; ++fy)
        for (int fx = 0; filas[fy][fx]; ++fx) {
            int ancho = 0; while (filas[fy][ancho]) ++ancho;
            uint8_t c = colorMapa(filas[fy][espejo ? ancho - 1 - fx : fx]);
            if (c != Color::TRANSPARENTE) lienzo.dibujarPixel(x + fx, y + fy, c);
        }
}
static const char* const ARBUSTO[10] = {
    "...gg..gg...",
    "..gGGggGGg..",
    ".gGGGGGGrGg.",
    ".gGrGGGGGGg.",
    "gGGGGGGGGGGg",
    "gGGGGrGGGGGg",
    "gGGGGGGGGrGg",
    "gGrGGGGGGGGg",
    ".gGGGGGGGGg.",
    "..gmmmmmmg..",
};
static const char* const PAJARO[2][10] = {   // blanco con pico amarillo, 16x10
    {   "......k.........",     // alas arriba
        ".....kwk...kk...",
        ".....kwwk.kwwk..",
        "..kkk.kwwkwwk...",
        ".kwwwkkwwwwwk...",
        "yykwkwwwwwwwwkk.",
        ".kwwwwwwwwwwwwwk",
        "..kkwwwwwwwwwkk.",
        "....kkkkkkkkk...",
        "................" },
    {   "................",     // alas abajo
        "................",
        "................",
        "..kkk...........",
        ".kwwwkkkkkkk....",
        "yykwkwwwwwwwwkk.",
        ".kwwwwwwwwwwwwwk",
        "..kkwwwkwwwwwkk.",
        "....kkkwwkwwk...",
        ".......kwwkkk..." },
};
static const char* const BALON[2][8] = {
    {   "..kkkk..",
        ".kwkkwk.",
        "kwwkkwwk",
        "kkwwwwkk",
        "kwwwwwwk",
        "kwkwwkwk",
        ".kkwwkk.",
        "..kkkk.." },
    {   "..kkkk..",
        ".kwwwkk.",
        "kkwwwkkk",
        "kwwkwwwk",
        "kwkkkwwk",
        "kwwkwwkk",
        ".kwwwwk.",
        "..kkkk.." },
};

void dibujarJuegoCorrer(Lienzo& lienzo, const JuegoCorrer& juego,
    const Mascota& mascota, const HojaMascota& hoja, int frameAnim) {
    lienzo.limpiar(Color::CIAN);
    lienzo.dibujarRect(0, 0, Pantalla::ANCHO, 32, Color::NEGRO, true);

    const int offsetY = 74;
    const int sueloY = offsetY + JuegoCorrer::SUELO_Y;
    lienzo.dibujarRect(0, sueloY, Pantalla::ANCHO, 6, Color::VERDE, true);
    lienzo.dibujarRect(0, sueloY + 6, Pantalla::ANCHO, Pantalla::ALTO - (sueloY + 6), Color::MARRON, true);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "PTS:%u  %sKG", static_cast<unsigned>(juego.obtenerPuntuacion()), textoPeso(mascota.obtenerPeso(), 1).txt);
    lienzo.dibujarTexto(4, 4, buf, Color::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "E:%d C:%d S:%d", mascota.obtenerEnergia(),
        mascota.obtenerComida(), mascota.obtenerSuciedad());
    lienzo.dibujarTexto(4, 14, buf, Color::BLANCO, 1);
    lienzo.dibujarTexto(4, 23, "[C] SALTAR", Color::GRIS_CLARO, 1);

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
    // [NUEVO] Antes un rectángulo verde: ahora arbusto o pájaro que aletea
    if (juego.obstaculoEsPajaro()) dibujarMapa(lienzo, ox, oy, PAJARO[(frameAnim / 2) % 2], 10);
    else                           dibujarMapa(lienzo, ox, oy, ARBUSTO, 10);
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
    // [STM32] Con la letra nueva (6 px) no cabe todo: COM y PESO arriba,
    // VIDA en medio y la suciedad abajo cuando no hay ningún efecto
    std::snprintf(buf, sizeof(buf), "COM:%d/%d", mascota.obtenerComida(), modoDesobediente ? 250 : 100);
    lienzo.dibujarTexto(4, 3, buf, Color::AMARILLO, 1);
    std::snprintf(buf, sizeof(buf), "%sKG", textoPeso(mascota.obtenerPeso(), 1).txt);
    lienzo.dibujarTexto(124 - 6 * static_cast<int>(std::strlen(buf)), 3, buf, Color::BLANCO, 1);
    // [NUEVO] Barra de vida (= energía), para ver cuánto quitan los venenos
    {
        int vida = mascota.obtenerEnergia();
        if (vida < 0) vida = 0;
        if (vida > 100) vida = 100;
        uint8_t cv = (vida > 50) ? Color::VERDE : (vida > 25) ? Color::AMARILLO : Color::ROJO;
        bool sufriendo = Efectos::envenenada() || Efectos::quemada();
        if (sufriendo && (HAL_GetTick() / 200) % 2) cv = Color::ROJO;   // parpadea al perder vida
        lienzo.dibujarTexto(4, 14, "VIDA", Color::BLANCO, 1);
        lienzo.dibujarBarraRetro(32, 13, 66, 9, vida, 100, cv, Color::NEGRO);
        std::snprintf(buf, sizeof(buf), "%d", vida);
        lienzo.dibujarTexto(102, 14, buf, cv, 1);
    }

    if (modoDesobediente) {
        lienzo.dibujarTexto(4, 25, "HAMBRE! MANTEN C", Color::ROJO, 1);
    }
    // [NUEVO] Efecto activo (antes: "VERDE:COM MORADO:VEN")
    else if (Efectos::congelada(HAL_GetTick()) || Efectos::quemada() || Efectos::envenenada()) {
        bool hi = Efectos::congelada(HAL_GetTick()), fu = Efectos::quemada(), ve = Efectos::envenenada();
        int n = hi + fu + ve;
        if (n == 1) {
            if (hi)      lienzo.dibujarTexto(4, 25, "CONGELADA!", Color::CIAN, 1);
            else if (fu) lienzo.dibujarTexto(4, 25, "QUEMADA! -VIDA", Color::NARANJA, 1);
            else         lienzo.dibujarTexto(4, 25, "ENVENENADA! -VIDA", Color::ROSA, 1);
        }
        else {   // varios a la vez: cada palabra en su color
            int x = 4;
            if (hi) { lienzo.dibujarTexto(x, 25, "HIELO", Color::CIAN, 1);    x += 36; }
            if (fu) { lienzo.dibujarTexto(x, 25, "FUEGO", Color::NARANJA, 1); x += 36; }
            if (ve) { lienzo.dibujarTexto(x, 25, "VENENO", Color::ROSA, 1);   x += 36; }
            lienzo.dibujarTexto(x, 25, "!", Color::BLANCO, 1);
        }
    }
    else {
        std::snprintf(buf, sizeof(buf), "SUC:%d  COME VERDURA", mascota.obtenerSuciedad());
        lienzo.dibujarTexto(4, 25, buf, Color::GRIS_CLARO, 1);
    }

    const float escalaY = static_cast<float>(sueloY - techoY) / static_cast<float>(JuegoCocina::SUELO_Y);
    const ObjetoCocina* objetos = cocina.obtenerObjetos();
    for (int i = 0; i < JuegoCocina::MAX_OBJETOS; ++i) {
        if (!objetos[i].activo) continue;
        int ox = static_cast<int>(objetos[i].x);
        int oy = techoY + static_cast<int>(objetos[i].y * escalaY);
        dibujarComida(lienzo, ox - 1, oy - 1, objetos[i].tipo);   // [NUEVO] antes cuadrados verde/morado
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
    dibujarEfectosMascota(lienzo, mx, sueloY - HojaMascota::ALTO, frameAnim, HAL_GetTick());   // [NUEVO]
}

void dibujarJuegoToques(Lienzo& lienzo, const JuegoToques& juego,
    const Mascota& mascota, const HojaMascota& hoja) {
    Sprites::dibujarFondoMenu(lienzo, "TOQUES");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "REC:%u  ENE:%d", static_cast<unsigned>(juego.obtenerRecord()), mascota.obtenerEnergia());
    lienzo.dibujarTexto(12, 36, buf, Color::MORADO, 1);

    PoseMascota pose = PoseMascota::POS1_REPOSO;

    switch (juego.obtenerFase()) {
    case FaseToques::PREPARADO:
        lienzo.dibujarTexto(24, 50, "PREPARADOS...", Color::NEGRO, 1);
        std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(juego.obtenerSegundosRestantes()));
        lienzo.dibujarTexto(54, 64, buf, Color::ROJO, 3);
        lienzo.dibujarTexto(14, 125, "PULSA [I] RAPIDO!", Color::AZUL, 1);
        break;

    case FaseToques::JUGANDO:
        lienzo.dibujarTexto(52, 46, "YA!", Color::VERDE_OSC, 2);
        lienzo.dibujarBarra(16, 60, 96, 8, juego.obtenerPorcentajeRestante(), 100, Color::VERDE, Color::NEGRO);
        std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(juego.obtenerToques()));
        lienzo.dibujarTexto(52, 74, buf, Color::ROJO, 3);
        // Cada toque alterna POS9 y POS3 hacia la izquierda
        pose = (juego.obtenerToques() % 2 == 0) ? PoseMascota::POS9_MOV_IZQ_1 : PoseMascota::POS3_MOV_IZQ_2;
        break;

    case FaseToques::FIN:
        lienzo.dibujarTexto(34, 46, "TIEMPO!", Color::ROJO, 2);
        std::snprintf(buf, sizeof(buf), "TOQUES: %u", static_cast<unsigned>(juego.obtenerToques()));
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
    lienzo.dibujarTextoCentrado(138, "[MANTEN C] SALIR", Color::TXT_GRIS, 1);
}

void dibujarJuegoSecuencia(Lienzo& lienzo, const JuegoSecuencia& juego) {
    Sprites::dibujarFondoMenu(lienzo, "MEMORIA");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "RONDA:%u REC:%u", static_cast<unsigned>(juego.obtenerPuntuacion() + 1), static_cast<unsigned>(juego.obtenerRecord()));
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
        std::snprintf(buf, sizeof(buf), "TURNO: %u/%u", static_cast<unsigned>(juego.obtenerPasoActual()), static_cast<unsigned>(juego.obtenerLongitud()));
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
        std::snprintf(buf, sizeof(buf), "PUNTOS: %u", static_cast<unsigned>(juego.obtenerPuntuacion()));
        lienzo.dibujarTexto(14, 112, buf, Color::NEGRO, 1);
        break;
    }

    lienzo.dibujarTextoCentrado(138, "[MANTEN C] SALIR", Color::TXT_GRIS, 1);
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
        std::snprintf(buf, sizeof(buf), "%u:", static_cast<unsigned>(n + 1));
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
    std::snprintf(buf, sizeof(buf), "TOQ:%u REC:%u", static_cast<unsigned>(juego.obtenerPuntuacion()), static_cast<unsigned>(juego.obtenerRecord()));
    lienzo.dibujarTexto(4, 4, buf, Color::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "ENE:%d FEL:%d", mascota.obtenerEnergia(), mascota.obtenerFelicidad());
    lienzo.dibujarTexto(4, 15, buf, Color::BLANCO, 1);

    const float escalaY = static_cast<float>(sueloY - techoY) / static_cast<float>(JuegoPelota::SUELO_Y);

    int px = static_cast<int>(juego.obtenerPelotaX());
    int py = techoY + static_cast<int>(juego.obtenerPelotaY() * escalaY);
    // [NUEVO] Balón de fútbol redondo (gira: cambia de dibujo según se mueve)
    dibujarMapa(lienzo, px - 2, py - 2, BALON[((px + py) / 6) % 2], 8);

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
//  [NUEVO] DORMIR: habitación de noche, cama, ventana con luna y estrellas
// =====================================================================
static void elipseRellena(Lienzo& l, int cx, int cy, int rx, int ry, uint8_t c) {
    for (int y = -ry; y <= ry; ++y)
        for (int x = -rx; x <= rx; ++x)
            if (x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry) l.dibujarPixel(cx + x, cy + y, c);
}

static void circuloRelleno(Lienzo& l, int cx, int cy, int r, uint8_t c) {
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x)
            if (x * x + y * y <= r * r) l.dibujarPixel(cx + x, cy + y, c);
}

void dibujarJuegoDormir(Lienzo& lienzo, const Mascota& mascota, const HojaMascota& hoja,
    uint32_t ahora, int energiaGanada) {
    // Pared y suelo
    lienzo.limpiar(Color::MORADO);
    for (int y = 30; y < 140; y += 8)                 // rayas del papel pintado
        for (int x = (y / 8) % 2 * 4; x < 128; x += 8)
            lienzo.dibujarPixel(x, y, Color::AZUL);
    lienzo.dibujarRect(0, 140, 128, 20, Color::MARRON, true);
    lienzo.dibujarRect(0, 140, 128, 1, Color::NEGRO, true);

    // HUD
    lienzo.dibujarRect(0, 0, 128, 26, Color::NEGRO, true);
    lienzo.dibujarTexto(4, 4, "DURMIENDO...", Color::CIAN, 1);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "+%d", energiaGanada);
    lienzo.dibujarTexto(98, 4, buf, Color::VERDE, 1);
    int ene = mascota.obtenerEnergia();
    lienzo.dibujarTexto(4, 15, "ENE", Color::BLANCO, 1);
    lienzo.dibujarBarraRetro(26, 14, 72, 9, ene, 100, ene >= 100 ? Color::AMARILLO : Color::VERDE, Color::NEGRO);
    std::snprintf(buf, sizeof(buf), "%d", ene);
    lienzo.dibujarTexto(102, 15, buf, Color::BLANCO, 1);

    // Ventana: cielo, estrellas que titilan y luna
    const int vx = 70, vy = 36, vw = 48, vh = 44;
    lienzo.dibujarRect(vx - 3, vy - 3, vw + 6, vh + 6, Color::MARRON, true);
    lienzo.dibujarRect(vx, vy, vw, vh, Color::NEGRO, true);
    static const uint8_t ESTRELLAS[10][2] = {
        {4,5},{14,30},{22,8},{40,4},{8,38},{30,22},{43,34},{18,18},{36,14},{26,38} };
    for (int i = 0; i < 10; ++i) {
        int sx = vx + ESTRELLAS[i][0], sy = vy + ESTRELLAS[i][1];
        int brillo = static_cast<int>((ahora / 250 + i * 3) % 6);
        uint8_t c = (brillo == 0) ? Color::AMARILLO : Color::BLANCO;
        if (brillo == 5) continue;                       // se apaga un momento
        lienzo.dibujarPixel(sx, sy, c);
        if (brillo == 0 || i % 4 == 0) {                 // destello en cruz
            lienzo.dibujarPixel(sx - 1, sy, c); lienzo.dibujarPixel(sx + 1, sy, c);
            lienzo.dibujarPixel(sx, sy - 1, c); lienzo.dibujarPixel(sx, sy + 1, c);
        }
    }
    circuloRelleno(lienzo, vx + 33, vy + 14, 8, Color::AMARILLO);   // luna creciente
    circuloRelleno(lienzo, vx + 37, vy + 11, 7, Color::NEGRO);
    lienzo.dibujarPixel(vx + 27, vy + 16, Color::NARANJA);          // cráteres
    lienzo.dibujarPixel(vx + 29, vy + 19, Color::NARANJA);
    // Marco en cruz y cortinas
    lienzo.dibujarRect(vx + vw / 2 - 1, vy, 2, vh, Color::MARRON, true);
    lienzo.dibujarRect(vx, vy + vh / 2 - 1, vw, 2, Color::MARRON, true);
    lienzo.dibujarRect(vx - 6, vy - 5, 7, vh + 12, Color::ROSA, true);
    lienzo.dibujarRect(vx + vw - 1, vy - 5, 7, vh + 12, Color::ROSA, true);
    lienzo.dibujarRect(vx - 8, vy - 7, vw + 16, 3, Color::MARRON, true);

    // Cama de mascota: cojín redondo con borde mullido, en el suelo
    const int cx = 44, cy = 128;
    elipseRellena(lienzo, cx, cy + 3, 42, 12, Color::NEGRO);          // sombra
    elipseRellena(lienzo, cx, cy, 41, 13, Color::MARRON);             // contorno
    elipseRellena(lienzo, cx, cy, 39, 11, Color::ROJO);               // borde mullido
    elipseRellena(lienzo, cx, cy - 2, 31, 7, Color::MARRON);
    elipseRellena(lienzo, cx, cy - 2, 30, 6, Color::ROSA);            // cojín
    for (int i = -3; i <= 3; ++i)                                      // costuras del borde
        lienzo.dibujarPixel(cx + i * 11, cy + 9 - (i * i) / 3, Color::NARANJA);
    for (int i = 0; i < 5; ++i)                                        // huellitas en el cojín
        lienzo.dibujarPixel(cx - 20 + i * 10, cy - 2 + (i % 2), Color::BLANCO);

    // Mascota tumbada encima, a tamaño doble (respira: sube y baja 1 px)
    int resp = static_cast<int>((ahora / 700) % 2);
    const int px = cx - HojaMascota::ANCHO, py = cy - 2 * HojaMascota::ALTO + 4 + resp;
    lienzo.dibujarSprite(px, py, HojaMascota::ANCHO, HojaMascota::ALTO,
        hoja.obtener(PoseMascota::POS4_DORMIDA), 2, false);

    // Zzz que suben
    for (int i = 0; i < 3; ++i) {
        int t = static_cast<int>((ahora / 60 + i * 20) % 60);           // 0..59
        int zx = cx + 6 + t / 3 + i * 2;
        int zy = py + 8 - t / 2;
        int esc = (t > 30) ? 2 : 1;
        lienzo.dibujarCaracter(zx, zy, 'Z', (t > 45) ? Color::GRIS_CLARO : Color::BLANCO, esc);
    }

    lienzo.dibujarTexto(4, 150, "[C] DESPERTAR", Color::BLANCO, 1);
}

// =====================================================================
//  3. BUCLE PRINCIPAL (TODO EN UNA SOLA PANTALLA)
// =====================================================================

// [STM32] Objetos grandes fuera de la pila (la pila de la placa es de 1 KB).
// En el PC eran variables locales de main().
static Lienzo lienzo;                 // 20 KB de RAM (la F411 tiene 128 KB)
static HojaMascota hojaMascota;
static Mascota miMascota(6.5f, 100, 50, 40, 50);
// [NUEVO] Cada personaje de la Pokédex tiene sus propias estadísticas.
// miMascota es el que juega ahora; los demás esperan aquí.
static Mascota otrasMascotas[NUM_ESPECIES];
static JuegoCorrer juegoCorrer;
static JuegoCocina juegoCocina;
static JuegoToques juegoToques;
static JuegoSecuencia juegoSecuencia;
static JuegoEnfermeria juegoEnfermeria;
static JuegoPelota juegoPelota;

// [STM32] sustituye a std::this_thread::sleep_for(): espera a que se cumpla
// el periodo del fotograma (así la velocidad de los juegos es la misma que en el PC)
static uint32_t inicioFotograma = 0;
static void esperarFotograma(uint32_t ms) {
    // [UNIFICADO] esperar() de Guillermo en vez de un bucle: deja trabajar a las otras tareas
    uint32_t pasado = HAL_GetTick() - inicioFotograma;
    if (pasado < ms) puenteEsperar(ms - pasado);
}

extern "C" void App_Ejecutar(void) {
    Botones::iniciar();
    PantallaTFT ventana;   // [STM32] antes VentanaPC ventana("Tamagotchi V0.1 - ST7735 (128x160)")

    // [NUEVO] Pokédex: carga la partida de la flash y el personaje elegido
    Pokedex::iniciar();
    for (int e = 0; e < NUM_ESPECIES; ++e) otrasMascotas[e] = Mascota(6.5f, 100, 50, 40, 50);
    Especies::cargarHoja(Pokedex::datos().actual, hojaMascota);   // [STM32] antes CargadorPNG + PET.png

    // [STM32] std::time() no existe aquí: la semilla se toma al pulsar por primera vez
    bool semillaPuesta = false;

    uint32_t ultimoFotograma = HAL_GetTick();
    EstadoApp estadoActual = EstadoApp::PANTALLA_INICIO;
    bool necesitaRedibujar = true;
    bool cocinaDesobediente = false;
    int contadorEspumaDucha = 0;
    uint32_t inicioSueno = 0, ultimoDescanso = 0;   // [NUEVO] DORMIR
    char nombreNuevo[MAX_LETRAS_NOMBRE + 1] = {};   // [NUEVO] PONER_NOMBRE
    int posNombre = 0, letraNombre = 0;
    uint8_t especieNombre = 0;
    // [NUEVO] Partida nueva: lo primero es ponerle nombre al perro
    if (!Pokedex::tieneNombre(Pokedex::datos().actual)) {
        especieNombre = Pokedex::datos().actual;
        estadoActual = EstadoApp::PONER_NOMBRE;
    }
    int energiaDormida = 0;
    int ticksAnim = 0;
    int cursorMenu = 0;    // [STM32] nuevo: opción marcada en el menú de juegos
    int opcionPrincipal = 0;                    // [NUEVO] menú principal
    OpcionMenu juegoPendiente = OpcionMenu::CORRER;   // [NUEVO] juego tras la pantalla de controles
    int cursorPokedex = 0;                      // [NUEVO]
    uint8_t especieNacida = SIN_ESPECIE;        // [NUEVO]
    bool nacidaRepetida = false;
    uint32_t ultimoTambaleo = 0;
    int tambaleo = 0;

    // [NUEVO] Cambia de personaje: guarda las estadísticas del actual y saca las del nuevo
    auto cambiarPersonaje = [&](uint8_t nueva) {
        uint8_t vieja = Pokedex::datos().actual;
        if (nueva == vieja || !Pokedex::elegir(nueva)) return;
        otrasMascotas[vieja] = miMascota;
        miMascota = otrasMascotas[nueva];
        Especies::cargarHoja(nueva, hojaMascota);
    };

    // [NUEVO] Pone en marcha un juego (antes se hacía directamente desde el menú)
    auto empezarJuego = [&](OpcionMenu juego) {
        switch (juego) {
        case OpcionMenu::CORRER:
            juegoCorrer.reiniciar();
            ticksAnim = 0;
            estadoActual = EstadoApp::JUGANDO_CORRER;
            break;
        case OpcionMenu::COCINA:
            cocinaDesobediente = (miMascota.obtenerComida() == 0);
            juegoCocina.reiniciar();
            ticksAnim = 0;
            estadoActual = EstadoApp::JUGANDO_COCINA;
            break;
        case OpcionMenu::DORMIR:   // [NUEVO]
            inicioSueno = ultimoDescanso = HAL_GetTick();
            energiaDormida = 0;
            estadoActual = EstadoApp::JUGANDO_DORMIR;
            break;
        case OpcionMenu::DUCHA:
            contadorEspumaDucha = 0;
            estadoActual = EstadoApp::JUGANDO_DUCHA;
            necesitaRedibujar = true;
            break;
        case OpcionMenu::TOQUES:
            juegoToques.reiniciar();
            ultimoFotograma = HAL_GetTick();
            estadoActual = EstadoApp::JUGANDO_TOQUES;
            break;
        case OpcionMenu::MEMORIA:
            juegoSecuencia.reiniciar();
            ultimoFotograma = HAL_GetTick();
            estadoActual = EstadoApp::JUGANDO_SECUENCIA;
            break;
        case OpcionMenu::ENFERMERIA:
            juegoEnfermeria.reiniciar();
            estadoActual = EstadoApp::JUGANDO_ENFERMERIA;
            break;
        case OpcionMenu::PELOTA:
            juegoPelota.reiniciar();
            ticksAnim = 0;
            estadoActual = EstadoApp::JUGANDO_PELOTA;
            break;
        default:
            break;
        }
        Botones::olvidar();
    };

    // [NUEVO] Estadísticas de cualquier especie (la actual está en miMascota)
    auto mascotaDe = [&](uint8_t e) -> Mascota& {
        return (e == Pokedex::datos().actual) ? miMascota : otrasMascotas[e];
    };
    // [NUEVO] Especies que tienes y siguen vivas (bit e). Esas no salen de huevos.
    auto especiesVivas = [&]() -> uint32_t {
        uint32_t m = 0;
        for (uint8_t e = 0; e < NUM_ESPECIES; ++e)
            if (Pokedex::estaDesbloqueada(e) && mascotaDe(e).obtenerEstado() != EstadoMascota::MUERTO)
                m |= (1ul << e);
        return m;
    };

    // [NUEVO] Si la mascota cumple las condiciones, consigue un huevo (con cartel).
    // Si han muerto todas y no tienes huevo, te regala uno para poder seguir.
    auto comprobarHuevo = [&]() {
        bool conseguido = false;
        if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
            if (especiesVivas() == 0) conseguido = Pokedex::huevoDeRescate(0);
        }
        else {
            conseguido = Pokedex::comprobarHuevo(miMascota, especiesVivas());
        }
        if (conseguido) {
            dibujarCartel(lienzo, "HAS CONSEGUIDO", "UN HUEVO!", Color::STAT_MORADO);
            ventana.mostrar(lienzo);
            esperarConVentana(ventana, 1800);
            necesitaRedibujar = true;
        }
    };

    // [NUEVO] Al nacer: si esa especie había muerto, vuelve a la vida desde cero.
    // Si tu mascota actual está muerta, pasas a jugar con la que acaba de nacer.
    auto alNacer = [&](uint8_t nace, bool repetida) {
        especieNacida = nace;
        nacidaRepetida = repetida;
        if (repetida) mascotaDe(nace) = Mascota(6.5f, 100, 50, 40, 50);
        if (miMascota.obtenerEstado() == EstadoMascota::MUERTO && nace != Pokedex::datos().actual)
            cambiarPersonaje(nace);
    };

    while (estadoActual != EstadoApp::SALIR && ventana.estaAbierta()) {
        ventana.procesarEventos();
        inicioFotograma = HAL_GetTick();
        Botones::actualizar();

        // [STM32] Equivalencias del teclado (ver Botones.h)
        const bool pulsoIntro = Botones::centroCorto();
        const bool pulsoEsc   = Botones::centroLargo();

        // [NUEVO] Efectos de los venenos de la cocina (van bajando la energía poco a poco)
        Efectos::actualizar(miMascota, HAL_GetTick());

        // [NUEVO] Pasos del sensor (cuando esté conectado): abren el huevo
        if (uint16_t pasos = pasosDelSensor()) {
            uint8_t e = Pokedex::datos().especieHuevo;
            bool repetida = Pokedex::estaDesbloqueada(e);
            uint8_t nace = Pokedex::sumarPasos(pasos);
            if (nace != SIN_ESPECIE) alNacer(nace, repetida);
            if (estadoActual == EstadoApp::HUEVO) necesitaRedibujar = true;
        }
        // Si ha nacido algo, se enseña en cuanto estemos en un menú (no a mitad de un juego)
        if (especieNacida != SIN_ESPECIE &&
            (estadoActual == EstadoApp::PANTALLA_INICIO || estadoActual == EstadoApp::MENU_ESTADISTICAS ||
             estadoActual == EstadoApp::MENU_JUEGOS || estadoActual == EstadoApp::HUEVO)) {
            estadoActual = EstadoApp::NACIMIENTO;
            necesitaRedibujar = true;
        }

        // 1. PANTALLA DE INICIO
        if (estadoActual == EstadoApp::PANTALLA_INICIO) {
            comprobarHuevo();
            const int numOpciones = static_cast<int>(OpcionPrincipal::TOTAL);
            if (Botones::pulsado(BotonFisico::IZQUIERDO)) {
                opcionPrincipal = (opcionPrincipal + numOpciones - 1) % numOpciones;
                necesitaRedibujar = true;
            }
            if (Botones::pulsado(BotonFisico::DERECHO)) {
                opcionPrincipal = (opcionPrincipal + 1) % numOpciones;
                necesitaRedibujar = true;
            }
            if (necesitaRedibujar) {
                dibujarPantallaInicio(lienzo, miMascota, hojaMascota,
                    static_cast<OpcionPrincipal>(opcionPrincipal));
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }

            if (pulsoIntro) {
                if (!semillaPuesta) {
                    std::srand(HAL_GetTick() ^ (SysTick->VAL << 8));
                    semillaPuesta = true;
                }
                switch (static_cast<OpcionPrincipal>(opcionPrincipal)) {
                case OpcionPrincipal::POKEDEX:
                    cursorPokedex = Pokedex::datos().actual;
                    estadoActual = EstadoApp::POKEDEX;
                    break;
                case OpcionPrincipal::HUEVO:
                    estadoActual = EstadoApp::HUEVO;
                    break;
                default:
                    estadoActual = EstadoApp::MENU_ESTADISTICAS;
                    break;
                }
                necesitaRedibujar = true;
            }
            // [STM32] ESC = SALIR no tiene sentido en la placa: se ignora
            esperarFotograma(30);
        }
        // 2. MENÚ DE ESTADÍSTICAS
        else if (estadoActual == EstadoApp::MENU_ESTADISTICAS) {
            comprobarHuevo();
            if (necesitaRedibujar) {
                dibujarMenuEstadisticas(lienzo, miMascota);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }

            if (pulsoIntro && miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
                Botones::olvidar();
                cursorMenu = 0;
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else if (pulsoEsc) {
                estadoActual = EstadoApp::PANTALLA_INICIO;
                necesitaRedibujar = true;
            }
            esperarFotograma(30);
        }
        // 3. MENÚ DE JUEGOS
        else if (estadoActual == EstadoApp::MENU_JUEGOS) {
            comprobarHuevo();
            OpcionMenu opciones[8];
            int numOpciones = construirMenuJuegos(miMascota, opciones);
            if (cursorMenu >= numOpciones) { cursorMenu = 0; necesitaRedibujar = true; }

            // [STM32] IZQ/DER mueven el cursor (en el PC no hacía falta)
            if (Botones::pulsado(BotonFisico::IZQUIERDO)) {
                cursorMenu = (cursorMenu == 0) ? numOpciones - 1 : cursorMenu - 1;
                necesitaRedibujar = true;
            }
            if (Botones::pulsado(BotonFisico::DERECHO)) {
                cursorMenu = (cursorMenu + 1) % numOpciones;
                necesitaRedibujar = true;
            }

            if (necesitaRedibujar) {
                dibujarMenuJuegos(lienzo, miMascota, cursorMenu);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }

            // [STM32] CENTRO corto sobre una opción = la tecla de ese juego
            OpcionMenu elegida = opciones[cursorMenu];
            bool pulsoC = pulsoIntro && elegida == OpcionMenu::COCINA;
            bool pulsoD = pulsoIntro && elegida == OpcionMenu::DUCHA;
            bool pulsoT = pulsoIntro && elegida == OpcionMenu::TOQUES;
            bool pulsoM = pulsoIntro && elegida == OpcionMenu::MEMORIA;
            bool pulsoP = pulsoIntro && elegida == OpcionMenu::PELOTA;
            bool pulsoE = pulsoIntro && elegida == OpcionMenu::ENFERMERIA;
            bool pulsoCorrer = pulsoIntro && elegida == OpcionMenu::CORRER;

            if (pulsoEsc) {
                estadoActual = EstadoApp::MENU_ESTADISTICAS;
                necesitaRedibujar = true;
            }
            else if (miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
                // [NUEVO] Mismas condiciones que antes, pero primero se enseñan los controles
                OpcionMenu elegido = OpcionMenu::MUY_SUCIA;   // = ninguno
                if (pulsoCorrer && miMascota.obtenerSuciedad() < 90 && !miMascota.estaEnferma()) elegido = OpcionMenu::CORRER;
                else if (pulsoC && miMascota.obtenerComida() < 100) elegido = OpcionMenu::COCINA;
                else if (pulsoD) elegido = OpcionMenu::DUCHA;
                else if (pulsoIntro && elegida == OpcionMenu::DORMIR) elegido = OpcionMenu::DORMIR;   // [NUEVO]
                else if (pulsoT && !miMascota.estaEnferma()) elegido = OpcionMenu::TOQUES;
                else if (pulsoM && !miMascota.estaEnferma()) elegido = OpcionMenu::MEMORIA;
                else if (pulsoE && miMascota.estaEnferma()) elegido = OpcionMenu::ENFERMERIA;
                else if (pulsoP && !miMascota.estaEnferma()) elegido = OpcionMenu::PELOTA;

                if (elegido != OpcionMenu::MUY_SUCIA) {
                    juegoPendiente = elegido;
                    estadoActual = EstadoApp::CONTROLES;
                    necesitaRedibujar = true;
                }
            }
            esperarFotograma(30);
        }
        // [NUEVO] CONTROLES antes de cada juego
        else if (estadoActual == EstadoApp::CONTROLES) {
            if (necesitaRedibujar) {
                dibujarPantallaControles(lienzo, juegoPendiente);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }
            if (pulsoIntro) {
                empezarJuego(juegoPendiente);
            }
            else if (pulsoEsc) {
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            esperarFotograma(30);
        }
        // [NUEVO] POKÉDEX (desde aquí también se cambia de personaje)
        else if (estadoActual == EstadoApp::POKEDEX) {
            if (Botones::pulsado(BotonFisico::IZQUIERDO)) {
                cursorPokedex = (cursorPokedex + NUM_ESPECIES - 1) % NUM_ESPECIES;
                necesitaRedibujar = true;
            }
            if (Botones::pulsado(BotonFisico::DERECHO)) {
                cursorPokedex = (cursorPokedex + 1) % NUM_ESPECIES;
                necesitaRedibujar = true;
            }
            if (pulsoIntro && Pokedex::estaDesbloqueada(static_cast<uint8_t>(cursorPokedex))
                && cursorPokedex != Pokedex::datos().actual
                && mascotaDe(static_cast<uint8_t>(cursorPokedex)).obtenerEstado() != EstadoMascota::MUERTO) {   // [NUEVO] muertas no
                cambiarPersonaje(static_cast<uint8_t>(cursorPokedex));
                dibujarPokedex(lienzo, cursorPokedex, ~especiesVivas());
                dibujarCartel(lienzo, "AHORA JUEGAS CON", Pokedex::nombreDe(Pokedex::datos().actual), Color::VERDE_OSC);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1200);
                estadoActual = EstadoApp::PANTALLA_INICIO;
                necesitaRedibujar = true;
            }
            // [NUEVO] Elegir uno muerto: aviso y no se cambia
            else if (pulsoIntro && Pokedex::estaDesbloqueada(static_cast<uint8_t>(cursorPokedex))
                && mascotaDe(static_cast<uint8_t>(cursorPokedex)).obtenerEstado() == EstadoMascota::MUERTO) {
                dibujarPokedex(lienzo, cursorPokedex, ~especiesVivas());
                dibujarCartel(lienzo, "ESTA MUERTO!", "ELIGE OTRO", Color::STAT_ROJO);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1200);
                Botones::olvidar();
                necesitaRedibujar = true;
            }
            else if (pulsoEsc) {
                estadoActual = EstadoApp::PANTALLA_INICIO;
                necesitaRedibujar = true;
            }
            if (necesitaRedibujar && estadoActual != EstadoApp::PANTALLA_INICIO) {
                dibujarPokedex(lienzo, cursorPokedex, ~especiesVivas());
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }
            esperarFotograma(30);
        }
        // [NUEVO] HUEVO
        else if (estadoActual == EstadoApp::HUEVO) {
            // Tambaleo cada medio segundo mientras se anda
            if (Pokedex::datos().tieneHuevo && HAL_GetTick() - ultimoTambaleo > 500 && tambaleo != 0) {
                tambaleo = 0;
                necesitaRedibujar = true;
            }
            if (pulsoIntro && Pokedex::datos().tieneHuevo) {
                // [PROVISIONAL] sin acelerómetro: cada pulsación es un paso
                uint8_t e = Pokedex::datos().especieHuevo;
                bool repetida = Pokedex::estaDesbloqueada(e);
                uint8_t nace = Pokedex::sumarPasos(1);
                if (nace != SIN_ESPECIE) {
                    alNacer(nace, repetida);
                    estadoActual = EstadoApp::NACIMIENTO;
                }
                tambaleo = (Pokedex::datos().pasosHuevo % 2) ? 2 : -2;
                ultimoTambaleo = HAL_GetTick();
                necesitaRedibujar = true;
            }
            else if (pulsoEsc) {
                estadoActual = EstadoApp::PANTALLA_INICIO;
                necesitaRedibujar = true;
            }
            if (necesitaRedibujar && estadoActual == EstadoApp::HUEVO) {
                dibujarPantallaHuevo(lienzo, miMascota, tambaleo);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }
            esperarFotograma(30);
        }
        // [NUEVO] NACIMIENTO
        else if (estadoActual == EstadoApp::NACIMIENTO) {
            if (necesitaRedibujar) {
                dibujarNacimiento(lienzo, especieNacida, nacidaRepetida);
                ventana.mostrar(lienzo);
                necesitaRedibujar = false;
            }
            if (pulsoIntro || pulsoEsc) {
                // [NUEVO] Después de nacer, se le pone nombre
                especieNombre = especieNacida;
                for (int i = 0; i <= MAX_LETRAS_NOMBRE; ++i) nombreNuevo[i] = 0;
                posNombre = 0; letraNombre = 0;
                especieNacida = SIN_ESPECIE;
                Botones::olvidar();
                estadoActual = EstadoApp::PONER_NOMBRE;
                necesitaRedibujar = true;
            }
            esperarFotograma(30);
        }
        // [NUEVO] PONER NOMBRE: I/D cambian la letra, C corto la confirma,
        // mantener C termina. La letra '<' borra la última.
        else if (estadoActual == EstadoApp::PONER_NOMBRE) {
            if (Botones::pulsado(BotonFisico::IZQUIERDO)) letraNombre = (letraNombre + NUM_LETRAS_NOMBRE - 1) % NUM_LETRAS_NOMBRE;
            if (Botones::pulsado(BotonFisico::DERECHO))   letraNombre = (letraNombre + 1) % NUM_LETRAS_NOMBRE;
            bool terminar = pulsoEsc;
            if (pulsoIntro) {
                if (LETRAS_NOMBRE[letraNombre] == '<') {
                    if (posNombre > 0) nombreNuevo[--posNombre] = 0;
                }
                else if (posNombre < MAX_LETRAS_NOMBRE) {
                    nombreNuevo[posNombre++] = LETRAS_NOMBRE[letraNombre];
                    if (posNombre == MAX_LETRAS_NOMBRE) terminar = true;   // ya no caben más
                }
            }
            if (terminar) {
                // Sin letras se queda con el nombre de la especie
                Pokedex::ponerNombre(especieNombre, posNombre > 0 ? nombreNuevo : Especies::obtener(especieNombre).nombre);
                dibujarCartel(lienzo, "SE LLAMA", Pokedex::nombreDe(especieNombre), Color::STAT_FEL);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1300);
                Botones::olvidar();
                estadoActual = EstadoApp::PANTALLA_INICIO;
                necesitaRedibujar = true;
            }
            else {
                dibujarPonerNombre(lienzo, especieNombre, nombreNuevo, posNombre, letraNombre, HAL_GetTick());
                ventana.mostrar(lienzo);
            }
            esperarFotograma(30);
        }
        // 4. DUCHA
        else if (estadoActual == EstadoApp::JUGANDO_DUCHA) {
            if (pulsoIntro) {
                // [NUEVO] Si estaba sucia, ducharse la pone contenta
                if (miMascota.obtenerSuciedad() > 0) miMascota.registrarJuego(2, 0);
                miMascota.limpiar(10);
                contadorEspumaDucha = 6;
                necesitaRedibujar = true;
            }
            else if (pulsoEsc) {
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
            esperarFotograma(30);
        }
        // 5. COCINA
        else if (estadoActual == EstadoApp::JUGANDO_COCINA) {
            bool izq = Botones::mantenido(BotonFisico::IZQUIERDO);
            bool der = Botones::mantenido(BotonFisico::DERECHO);
            bool salir = pulsoEsc;

            // [NUEVO] Congelada por el hielo: no se puede mover
            if (Efectos::congelada(HAL_GetTick())) { izq = false; der = false; }

            int deltaComida = juegoCocina.actualizar(izq, der);
            if (deltaComida != 0) miMascota.cambiarComida(deltaComida, cocinaDesobediente);
            // [NUEVO] Cada comida buena: +1 energía y +1 felicidad
            for (uint8_t t = 0; t < 3; ++t)
                if (juegoCocina.obtenerComidos() & (1u << t)) {
                    miMascota.descansar(1);
                    miMascota.registrarJuego(1, 0);
                }
            // [NUEVO] Cada cosa cogida empieza su efecto (veneno, quemado y hielo se pueden juntar)
            for (uint8_t t = 0; t < 6; ++t)
                if (juegoCocina.obtenerComidos() & (1u << t))
                    Efectos::empezar(static_cast<TipoComida>(t), HAL_GetTick());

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
            esperarFotograma(33);
        }
        // 6. TOQUES
        else if (estadoActual == EstadoApp::JUGANDO_TOQUES) {
            bool izq = Botones::pulsado(BotonFisico::IZQUIERDO);
            bool salir = pulsoEsc;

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
            esperarFotograma(15);
        }
        // 7. MEMORIA (SECUENCIA)
        else if (estadoActual == EstadoApp::JUGANDO_SECUENCIA) {
            bool izq = Botones::pulsado(BotonFisico::IZQUIERDO);
            bool cen = Botones::pulsado(BotonFisico::CENTRO);
            bool der = Botones::pulsado(BotonFisico::DERECHO);
            bool salir = pulsoEsc;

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
            esperarFotograma(15);
        }
        // 8. ENFERMERÍA
        else if (estadoActual == EstadoApp::JUGANDO_ENFERMERIA) {
            bool izq = Botones::pulsado(BotonFisico::IZQUIERDO);
            bool cen = Botones::pulsado(BotonFisico::CENTRO);
            bool der = Botones::pulsado(BotonFisico::DERECHO);
            bool salir = pulsoEsc;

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
            esperarFotograma(15);
        }
        // 9. PELOTA
        else if (estadoActual == EstadoApp::JUGANDO_PELOTA) {
            bool izq = Botones::mantenido(BotonFisico::IZQUIERDO);
            bool der = Botones::mantenido(BotonFisico::DERECHO);
            bool salir = pulsoEsc;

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
                std::snprintf(msg, sizeof(msg), "FIN! TOQUES:%u", static_cast<unsigned>(juegoPelota.obtenerPuntuacion()));
                lienzo.dibujarTexto(18, 76, msg, Color::AMARILLO, 1);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1500);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            esperarFotograma(33);
        }
        // [NUEVO] DORMIR: +1 de energía cada 300 ms. Al despertar, felicidad.
        else if (estadoActual == EstadoApp::JUGANDO_DORMIR) {
            uint32_t ahora = HAL_GetTick();
            while (ahora - ultimoDescanso >= 300) {
                ultimoDescanso += 300;
                if (miMascota.obtenerEnergia() < 100) {
                    miMascota.descansar(1);
                    energiaDormida++;
                }
            }
            dibujarJuegoDormir(lienzo, miMascota, hojaMascota, ahora, energiaDormida);
            ventana.mostrar(lienzo);

            if (pulsoIntro || pulsoEsc) {
                // 1 de felicidad por cada 5 de energía recuperada (máx 20), y 1 por dormir
                int fel = 1 + energiaDormida / 5;
                if (fel > 20) fel = 20;
                miMascota.registrarJuego(fel, 0);
                char l2[24];
                std::snprintf(l2, sizeof(l2), "ENE +%d  FEL +%d", energiaDormida, fel);
                dibujarCartel(lienzo, "BUENOS DIAS!", l2, Color::AZUL);
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1500);
                Botones::olvidar();
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            esperarFotograma(50);
        }
        // 10. CORRER
        else if (estadoActual == EstadoApp::JUGANDO_CORRER) {
            bool saltar = Botones::mantenido(BotonFisico::CENTRO);   // [STM32] antes ESPACIO
            bool salir = pulsoEsc;

            if (salir) {
                // [NUEVO] Felicidad por los obstáculos pasados (también si sales antes)
                uint32_t p = juegoCorrer.obtenerPuntuacion();
                if (p > 0) miMascota.registrarJuego(p * 2 > 30 ? 30 : static_cast<int>(p * 2), 0);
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
                    // [NUEVO] Felicidad: 2 por jugar + 2 por obstáculo (máx 30)
                    uint32_t p = juegoCorrer.obtenerPuntuacion();
                    miMascota.registrarJuego(2 + p * 2 > 30 ? 30 : static_cast<int>(2 + p * 2), 0);
                    char msg[32];
                    std::snprintf(msg, sizeof(msg), "GAME OVER: %u", static_cast<unsigned>(juegoCorrer.obtenerPuntuacion()));
                    lienzo.dibujarTexto(20, 76, msg, Color::BLANCO, 1);
                }
                ventana.mostrar(lienzo);
                esperarConVentana(ventana, 1500);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            esperarFotograma(33);
        }
    }

    // [STM32] En el PC aquí terminaba el programa. En la placa nos quedamos parados.
    for (;;) {
        puenteEsperar(1000);   // [UNIFICADO]
    }
}
