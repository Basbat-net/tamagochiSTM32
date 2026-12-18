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
//  botones, esperas y pasos van por sus librerías. Las líneas
//  cambiadas llevan la marca [UNIFICADO]. App_Iniciar() y App_Fotograma() se llaman desde setup() y loop()
//  en Core/Src/app/juego.cpp (cada llamada hace un fotograma y vuelve).
//
//  [UNIFICADO] 17/12: todo el dibujo va con la pantalla y grafico:: de
//  Guillermo (pantallaObtener, PrestamoFrame, presentar), los colores son
//  de 16 bits (Paleta:: en dibujo.h) y los animales son los Sprite de 16 bits
//  de su script (POSE_*). Ya no existen Lienzo, PantallaTFT ni HojaMascota.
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
#include "JuegoLaberinto.h"    // [NUEVO] laberinto aleatorio con acelerometro/IMU
#include "dibujo.h"           // [UNIFICADO] pantalla y grafico:: de Guillermo (antes Graficos.h, PantallaTFT.h y Sprites.h)
#include "SpritesJuego.h"      // [UNIFICADO] comida, arbusto, pajaro y balon en 16 bits
#include "usuario.hpp"         // [UNIFICADO] esperar() de Guillermo
#include "common/compartido.hpp"   // [UNIFICADO] Compartido<T> de Guillermo
#include "animacion.hpp"       // [UNIFICADO] animaciones de Guillermo (ida y vuelta, suavizar)
#include "haptica.hpp"         // [TamagotchiAlphaV1] vibracion en huevo y nacimiento
#include "ldr.hpp"             // [TamagotchiAlphaV1] sensor de luz LDR (ciclo dia/noche)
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
    JUGANDO_LABERINTO,  // [NUEVO] laberinto con IMU
    CONTROLES,          // [NUEVO] explicación antes de cada juego
    POKEDEX,            // [NUEVO]
    HUEVO,              // [NUEVO]
    NACIMIENTO,         // [NUEVO] ha salido algo del huevo
    JUGANDO_DORMIR,     // [NUEVO] dormir en la cama
    PONER_NOMBRE,       // [NUEVO] escribir el nombre con los 3 botones
    SALIR
};

// [STM32] Antes con std::chrono; ahora con el reloj de la HAL (1 ms)
static uint32_t dtMs = 0;   // [UNIFICADO] milisegundos desde el fotograma anterior (el movimiento va con esto)
uint32_t msDesdeUltimaVez(uint32_t& anterior) {
    uint32_t ahora = HAL_GetTick();
    uint32_t ms = ahora - anterior;
    anterior = ahora;
    if (ms > 200) ms = 200;
    return ms;
}

// =====================================================================
//  [UNIFICADO] Botones de Guillermo
//  En setup() (Core/Src/app/juego.cpp) cada evento de sus botones se liga con escribirBoton() a estas
//  variables Compartido<>, como en su ejemplo_botones.cpp. Aqui solo se leen una vez por fotograma.
//    B (PE7) = IZQUIERDO      A (azul, PA0) = CENTRO      C (PE8) = DERECHO
//    CENTRO corto = INTRO / OK          CENTRO largo (800 ms) = ESC / volver
// =====================================================================
extern Compartido<bool> imuOk;                                                 // [TamagotchiAlphaV1] estado del MPU6050
extern Compartido<float> inclinacionX, inclinacionY;                           // [NUEVO] inclinacion IMU para el laberinto
extern Compartido<bool> izqPulsado, centroPulsado, derPulsado;                 // apretado ahora mismo
extern Compartido<uint8_t> izqPulsaciones, centroPulsaciones, derPulsaciones;   // cuentan pulsaciones
extern Compartido<uint8_t> centroCortas, centroLargas;                         // cortas y largas del CENTRO

// Lo que ha pasado en este fotograma
static bool pulsoIzq, pulsoCen, pulsoDer;            // se ha apretado (una vez por pulsacion)
static bool mantieneIzq, mantieneCen, mantieneDer;   // esta apretado ahora mismo
static bool pulsoIntro, pulsoEsc;                    // CENTRO corto / CENTRO largo

// Los contadores que ya se han atendido: si el de Guillermo es distinto, hay pulsacion nueva
static uint8_t vistasIzq, vistasCen, vistasDer, vistasCortas, vistasLargas;
static bool ignorarCentro = false;   // el CENTRO seguia apretado al olvidar: esa pulsacion ya no cuenta

static void leerBotones() {
    uint8_t izq = izqPulsaciones.leer(), cen = centroPulsaciones.leer(), der = derPulsaciones.leer();
    uint8_t cortas = centroCortas.leer(), largas = centroLargas.leer();
    pulsoIzq = (izq != vistasIzq);
    pulsoCen = (cen != vistasCen);
    pulsoDer = (der != vistasDer);
    pulsoIntro = (cortas != vistasCortas);
    pulsoEsc = (largas != vistasLargas);
    vistasIzq = izq; vistasCen = cen; vistasDer = der; vistasCortas = cortas; vistasLargas = largas;
    mantieneIzq = izqPulsado.leer();
    mantieneCen = centroPulsado.leer();
    mantieneDer = derPulsado.leer();
    if (ignorarCentro) {
        pulsoIntro = pulsoEsc = false;
        if (!mantieneCen) ignorarCentro = false;   // ya se ha soltado
    }
}

// Descarta las pulsaciones pendientes (al cambiar de pantalla)
static void olvidarBotones() {
    leerBotones();
    pulsoIzq = pulsoCen = pulsoDer = pulsoIntro = pulsoEsc = false;
    ignorarCentro = mantieneCen;
}

// [UNIFICADO] Antes paraba el programa con un cartel en pantalla. Ahora no se para nada: el juego queda
// "en pausa" ese tiempo (App_Fotograma vuelve enseguida sin hacer nada) y loop() sigue dando vueltas.
// Lo que se dibuje mientras tanto no se ve, para no tapar el cartel.
static bool enPausa = false;
static uint32_t finPausa = 0;
void esperarConVentana(int msTotales) {
    enPausa = true;
    finPausa = HAL_GetTick() + static_cast<uint32_t>(msTotales);
    Dibujo::congelar(true);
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
enum class OpcionMenu : uint8_t { CORRER, MUY_SUCIA, TOQUES, MEMORIA, PELOTA, LABERINTO, ENFERMERIA, COCINA, DUCHA, DORMIR };

int construirMenuJuegos(const Mascota& mascota, OpcionMenu opciones[9]) {
    int n = 0;
    if (mascota.estaEnferma()) {
        opciones[n++] = OpcionMenu::ENFERMERIA;
    }
    else {
        opciones[n++] = (mascota.obtenerSuciedad() >= 90) ? OpcionMenu::MUY_SUCIA : OpcionMenu::CORRER;
        opciones[n++] = OpcionMenu::TOQUES;
        opciones[n++] = OpcionMenu::MEMORIA;
        opciones[n++] = OpcionMenu::PELOTA;
        opciones[n++] = OpcionMenu::LABERINTO;
    }
    opciones[n++] = OpcionMenu::COCINA;
    opciones[n++] = OpcionMenu::DUCHA;
    opciones[n++] = OpcionMenu::DORMIR;   // [NUEVO]
    return n;
}

// [LDR] Regla de sueno segun ciclo dia/noche:
//   - DIA:   no puede dormir salvo que tenga menos de 10 de energia (< 10)
//   - NOCHE: puede irse a dormir cuando quiera si tiene menos de 90 de energia (< 90)
static bool puedeDormirAhora(const Mascota& mascota) {
    return Dibujo::esModoNoche() ? (mascota.obtenerEnergia() < 90) : (mascota.obtenerEnergia() < 10);
}

void dibujarMenuJuegos(PrestamoFrame& f, const Mascota& mascota, int cursor) {
    Dibujo::fondoMenu(f, "MENU JUEGOS");

    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        Dibujo::textoCentrado(f, 64, "MASCOTA MUERTA!", Dibujo::colorStatRojo());
        Dibujo::textoCentrado(f, 138, "[MANTEN C] VOLVER", Dibujo::colorTextoGris());
        return;
    }

    OpcionMenu opciones[9];
    int n = construirMenuJuegos(mascota, opciones);

    // Interfaz nueva de Javier: opciones centradas (8 opciones caben en y = 38..116)
    int y = 38;
    if (mascota.estaEnferma()) {
        Dibujo::textoCentrado(f, y, "ENFERMA! CURALA", Dibujo::colorStatRojo()); y += 12;
    }
    for (int i = 0; i < n; ++i) {
        const char* texto = "";
        Pixel color = Dibujo::colorTexto();
        switch (opciones[i]) {
        case OpcionMenu::ENFERMERIA: texto = "ENFERMERIA";  color = Dibujo::colorStatRojo(); break;
        case OpcionMenu::MUY_SUCIA:  texto = "MUY SUCIA";   color = Dibujo::colorStatSuc(); break;
        case OpcionMenu::CORRER:     texto = "CORRER";      break;
        case OpcionMenu::TOQUES:     texto = "TOQUES";      break;
        case OpcionMenu::MEMORIA:    texto = "MEMORIA";     break;
        case OpcionMenu::PELOTA:     texto = "PELOTA";      break;
        case OpcionMenu::LABERINTO:  texto = "LABERINTO";   color = Dibujo::colorStatCom(); break;
        case OpcionMenu::COCINA:     texto = "COCINA";      color = Dibujo::colorStatFel(); break;
        case OpcionMenu::DUCHA:      texto = "DUCHA";       color = Dibujo::colorStatEne(); break;
        case OpcionMenu::DORMIR:     texto = "DORMIR";      color = puedeDormirAhora(mascota) ? Dibujo::colorStatMorado() : Dibujo::colorTextoGris(); break;
        }
        if (i == cursor) {
            grafico::rectanguloRelleno(f, 14, y - 1, 100, 10, Dibujo::colorTituloBg());
            grafico::rectanguloRelleno(f, 14, y + 8, 100, 1, Dibujo::colorTituloSombra());
            grafico::texto(f, ">", 17, y, Dibujo::colorTituloTxt(), 1);
        }
        Dibujo::textoCentrado(f, y, texto, color);
        y += 10;
    }

    Dibujo::textoCentrado(f, 126, "[I/D] MOVER [C] OK", Dibujo::colorTexto());
    Dibujo::textoCentrado(f, 138, "[MANTEN C] VOLVER", Dibujo::colorTextoGris());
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

// Huevo dibujado a mano: óvalo crema con manchas del color de la especie
// (así, como en Pokémon GO, el huevo da una pista de lo que va a salir).
// grietas = 0..3, desplX = tambaleo
void dibujarHuevo(PrestamoFrame& f, int cx, int cy, int radioX, int radioY,
    uint8_t especie, int grietas, int desplX) {
    cx += desplX;
    const Pixel colorCascara = Dibujo::esModoNoche() ? crearColor(186, 188, 196) : Paleta::CREMA;
    for (int dy = -radioY; dy <= radioY; ++dy) {
        // Un poco más estrecho por arriba, como un huevo de verdad
        float t = static_cast<float>(dy) / radioY;
        float ancho = radioX * std::sqrt(1.0f - t * t) * (dy < 0 ? (0.85f + 0.15f * (1.0f + t)) : 1.0f);
        int w = static_cast<int>(ancho + 0.5f);
        grafico::rectanguloRelleno(f, cx - w, cy + dy, 2 * w + 1, 1, colorCascara);
        grafico::pixel(f, cx - w - 1, cy + dy, Paleta::NEGRO);
        grafico::pixel(f, cx + w + 1, cy + dy, Paleta::NEGRO);
    }
    grafico::rectanguloRelleno(f, cx - 2, cy - radioY - 1, 5, 1, Paleta::NEGRO);
    grafico::rectanguloRelleno(f, cx - 2, cy + radioY + 1, 5, 1, Paleta::NEGRO);

    Pixel mancha = Especies::obtener(especie).colorCuerpo;
    int r = radioX / 4;
    grafico::rectanguloRelleno(f, cx - radioX / 2, cy - radioY / 3, r + 1, r + 1, mancha);
    grafico::rectanguloRelleno(f, cx + radioX / 4, cy + radioY / 6, r + 2, r + 1, mancha);
    grafico::rectanguloRelleno(f, cx - radioX / 5, cy + radioY / 2, r, r, mancha);

    // Grietas en zigzag
    for (int g = 0; g < grietas && g < 3; ++g) {
        int y0 = cy - radioY / 2 + g * (radioY / 2);
        int x = cx - radioX / 2 + (g % 2) * 3;
        int y = y0;
        for (int paso = 0; paso < radioX - 3; ++paso) {
            grafico::pixel(f, x + paso, y, Paleta::NEGRO);
            if (paso % 3 == 2) y += ((paso / 3) % 2 == 0) ? 1 : -1;
            grafico::pixel(f, x + paso, y, Paleta::NEGRO);
        }
    }
}

// --- Pantalla de controles antes de cada juego -------------------------
void dibujarPantallaControles(PrestamoFrame& f, OpcionMenu juego) {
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
    case OpcionMenu::LABERINTO:
        titulo = "LABERINTO";
        lineas[0] = "CAMINA PARA DAR";
        lineas[1] = "PASOS (SIN BOTON)";
        lineas[2] = "INCLINA EN CRUCES";
        lineas[3] = "DE 20 A 70 PASOS";
        lineas[4] = "[C] CENTRAR IMU";
        lineas[5] = "FEL:+1  ENE:-0.5";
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
        lineas[5] = "DIA:<10 NOCHE:<90";
        break;
    default:
        break;
    }

    Dibujo::fondoMenu(f, titulo);
    grafico::texto(f, "CONTROLES:", 13, 38, Dibujo::colorStatMorado(), 1);
    for (int i = 0; i < 6; ++i) {
        grafico::texto(f, lineas[i], 13, 52 + i * 11, Dibujo::colorTexto(), 1);
    }
    Dibujo::textoCentrado(f, 124, "[C] EMPEZAR", Dibujo::colorStatFel());
    Dibujo::textoCentrado(f, 138, "[MANTEN C] VOLVER", Dibujo::colorTextoGris());
}

// --- Pokédex: ver las especies y cambiar de personaje ---------------------
// Color de cada categoría
Pixel colorRareza(const char* r) {
    switch (r[0]) {
    case 'E': return Dibujo::colorStatEne();      // ESPECIAL
    case 'M': return Dibujo::colorStatMorado();   // MITICO
    case 'L': return Dibujo::colorStatCom();      // LEGENDARIO
    default:  return Dibujo::colorTextoGris();    // COMUN
    }
}

void dibujarPokedex(PrestamoFrame& f, int cursor, uint32_t muertas) {   // muertas: bit e = especie muerta
    Dibujo::fondoMenu(f, "POKEDEX");
    const DatosPokedex& d = Pokedex::datos();

    // Cuadrícula 3x2 (sin nombres: los largos no caben; se ve abajo)
    for (int e = 0; e < NUM_ESPECIES; ++e) {
        int col = e % 3, fila = e / 3;
        int cx = 10 + col * 37, cy = 36 + fila * 30;
        bool conocida = Pokedex::estaDesbloqueada(static_cast<uint8_t>(e));
        if (e == cursor) {
            grafico::rectanguloRelleno(f, cx, cy, 34, 28, Dibujo::colorTituloBg());
            grafico::rectangulo(f, cx, cy, 34, 28, Dibujo::colorMarcoBorde());
        }
        if (e == d.actual) grafico::rectangulo(f, cx + 1, cy + 1, 32, 26, Dibujo::colorStatFel());
        bool muerta = conocida && (muertas & (1ul << e));
        Dibujo::mascota(f, static_cast<uint8_t>(e), muerta ? POSE_DORMIDA : POSE_DEFAULT,
            cx + 5, cy + 2, 24, false, !conocida);   // [UNIFICADO] reducido a 24 px para que quepa   // muerta: tumbada
    }

    char buf[32];
    int conseguidas = 0;
    for (int e = 0; e < NUM_ESPECIES; ++e) if (Pokedex::estaDesbloqueada(static_cast<uint8_t>(e))) ++conseguidas;

    const Especie& sel = Especies::obtener(static_cast<uint8_t>(cursor));
    bool conocida = Pokedex::estaDesbloqueada(static_cast<uint8_t>(cursor));
    grafico::texto(f, conocida ? Pokedex::nombreDe(static_cast<uint8_t>(cursor)) : "???", 13, 98, Dibujo::colorTituloTxt(), 1);
    std::snprintf(buf, sizeof(buf), "%d/%d", conseguidas, NUM_ESPECIES);
    grafico::texto(f, buf, 115 - 6 * static_cast<int>(std::strlen(buf)), 98, Dibujo::colorTextoGris(), 1);
    // [NUEVO] Si tiene nombre propio, debajo se ve la especie y la categoría
    if (conocida && Pokedex::tieneNombre(static_cast<uint8_t>(cursor)))
        std::snprintf(buf, sizeof(buf), "%s %s", sel.nombre, sel.rareza);
    else
        std::snprintf(buf, sizeof(buf), "%s", sel.rareza);
    grafico::texto(f, buf, 13, 108, colorRareza(sel.rareza), 1);
    bool muerta = conocida && (muertas & (1ul << cursor));
    if (muerta)                  { Dibujo::textoCentrado(f, 118, "MUERTO", Dibujo::colorStatRojo());
                                   Dibujo::textoCentrado(f, 127, "SALDRA EN UN HUEVO", Dibujo::colorTextoGris()); }
    else if (cursor == d.actual) Dibujo::textoCentrado(f, 122, "ES EL QUE TIENES", Dibujo::colorStatFel());
    else if (conocida)           Dibujo::textoCentrado(f, 122, "[C] ELEGIR", Dibujo::colorStatFel());
    else                         Dibujo::textoCentrado(f, 122, "POR DESCUBRIR...", Dibujo::colorStatMorado());
    Dibujo::textoCentrado(f, 138, "[MANTEN C] SALIR", Dibujo::colorTextoGris());
}

// --- Huevo ---------------------------------------------------------------
void dibujarPantallaHuevo(PrestamoFrame& f, const Mascota& mascota, int tambaleo) {
    Dibujo::fondoMenu(f, "HUEVO");
    const DatosPokedex& d = Pokedex::datos();
    char buf[32];

    if (!d.tieneHuevo) {
        Dibujo::textoCentrado(f, 38, "NO TIENES HUEVO", Dibujo::colorStatRojo());
        Dibujo::textoCentrado(f, 54, "SALE CUANDO TU", Dibujo::colorTexto());
        Dibujo::textoCentrado(f, 64, "MASCOTA ESTA", Dibujo::colorTexto());
        Dibujo::textoCentrado(f, 74, "FELIZ Y COMIDA:", Dibujo::colorTexto());
        std::snprintf(buf, sizeof(buf), "FEL: %d/75", mascota.obtenerFelicidad());
        Dibujo::textoCentrado(f, 90, buf, Dibujo::colorStatFel());
        std::snprintf(buf, sizeof(buf), "COM: %d/80", mascota.obtenerComida());
        Dibujo::textoCentrado(f, 101, buf, Dibujo::colorStatCom());
        Dibujo::textoCentrado(f, 112, "SUC: MENOS DE 75", Dibujo::colorStatSuc());
        Dibujo::textoCentrado(f, 138, "[MANTEN C] VOLVER", Dibujo::colorTextoGris());
        return;
    }

    uint16_t necesarios = Pokedex::pasosNecesarios();
    int grietas = (necesarios > 0) ? (d.pasosHuevo * 4) / necesarios : 0;   // 0..3
    dibujarHuevo(f, 64, 66, 16, 22, d.especieHuevo, grietas, tambaleo);

    std::snprintf(buf, sizeof(buf), "PASOS: %u/%u", static_cast<unsigned>(d.pasosHuevo), static_cast<unsigned>(necesarios));
    Dibujo::textoCentrado(f, 95, buf, Dibujo::colorTexto(), 1);
    Dibujo::barraRetro(f, 16, 104, 96, 9, d.pasosHuevo, necesarios, Dibujo::colorStatFel());
    Dibujo::textoCentrado(f, 117, imuOk.leer() ? "IMU OK: ANDA!" : "ANDA PARA ABRIRLO", Dibujo::colorStatMorado());
    Dibujo::textoCentrado(f, 127, "[C] +1 PASO", Dibujo::colorStatEne());
    Dibujo::textoCentrado(f, 138, "[MANTEN C] VOLVER", Dibujo::colorTextoGris());
}

void dibujarNacimiento(PrestamoFrame& f, uint8_t especie, bool repetida) {
    Dibujo::fondoMenu(f, "HA NACIDO!");
    const Especie& e = Especies::obtener(especie);
    Dibujo::mascota(f, especie, POSE_DEFAULT, 40, 36, 48);   // [UNIFICADO] a su tamano
    Dibujo::textoCentrado(f, 88, e.nombre, Dibujo::colorTituloTxt(), 2);
    Dibujo::textoCentrado(f, 106, e.rareza, colorRareza(e.rareza), 1);
    Dibujo::textoCentrado(f, 118, repetida ? "HA VUELTO A NACER!" : "NUEVO EN POKEDEX!",
        repetida ? Dibujo::colorTextoGris() : Dibujo::colorStatFel(), 1);
    Dibujo::textoCentrado(f, 138, "[C] CONTINUAR", Dibujo::colorTextoGris());
}

// --- [NUEVO] Poner nombre con los 3 botones --------------------------------
// La rueda de letras: A..Z y '<' (borrar la última)
static const char LETRAS_NOMBRE[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ<";
static constexpr int NUM_LETRAS_NOMBRE = sizeof(LETRAS_NOMBRE) - 1;

void dibujarPonerNombre(PrestamoFrame& f, uint8_t especie, const char* nombre, int pos, int letra, uint32_t ahora) {
    Dibujo::fondoMenu(f, "PON UN NOMBRE");
    Dibujo::mascota(f, especie, POSE_DEFAULT, 52, 36, 24);

    // Letra elegida en grande, con las de antes y después en pequeño
    char c[2] = { LETRAS_NOMBRE[letra], 0 };
    char a[2] = { LETRAS_NOMBRE[(letra + NUM_LETRAS_NOMBRE - 1) % NUM_LETRAS_NOMBRE], 0 };
    char b[2] = { LETRAS_NOMBRE[(letra + 1) % NUM_LETRAS_NOMBRE], 0 };
    grafico::rectanguloRelleno(f, 51, 62, 26, 20, Dibujo::colorTituloBg());
    grafico::rectanguloRelleno(f, 51, 80, 26, 2, Dibujo::colorTituloSombra());
    if (c[0] == '<') Dibujo::textoCentrado(f, 68, "BORRA", Dibujo::colorStatRojo());
    else             grafico::texto(f, c, 59, 65, Dibujo::colorTituloTxt(), 2);
    grafico::texto(f, a, 36, 69, Dibujo::colorTextoGris(), 1);
    grafico::texto(f, b, 87, 69, Dibujo::colorTextoGris(), 1);
    grafico::texto(f, "<", 22, 69, Dibujo::colorStatEne(), 1);
    grafico::texto(f, ">", 101, 69, Dibujo::colorStatEne(), 1);

    // Las 8 casillas del nombre
    for (int i = 0; i < MAX_LETRAS_NOMBRE; ++i) {
        int x = 17 + i * 12;
        bool actual = (i == pos);
        grafico::rectanguloRelleno(f, x, 99, 9, 1, actual ? Dibujo::colorStatEne() : Dibujo::colorTextoGris());
        char l[2] = { nombre[i], 0 };
        if (i < pos) grafico::texto(f, l, x + 2, 90, Dibujo::colorTexto(), 1);
        else if (actual && c[0] != '<' && (ahora / 300) % 2) grafico::texto(f, c, x + 2, 90, Dibujo::colorStatEne(), 1);
    }

    Dibujo::textoCentrado(f, 106, "[I/D] LETRA", Dibujo::colorTexto());
    Dibujo::textoCentrado(f, 116, "[C] SIGUIENTE", Dibujo::colorStatFel());
    Dibujo::textoCentrado(f, 126, "[MANTEN C]", Dibujo::colorTextoGris());
    Dibujo::textoCentrado(f, 136, "TERMINAR", Dibujo::colorTextoGris());
}

// Cartel encima de lo que haya en pantalla
void dibujarCartel(PrestamoFrame& f, const char* l1, const char* l2, Pixel fondo) {
    grafico::rectanguloRelleno(f, 10, 62, 108, 32, fondo);
    grafico::rectangulo(f, 10, 62, 108, 32, Paleta::BLANCO);
    Dibujo::textoCentrado(f, 68, l1, Paleta::BLANCO, 1);
    Dibujo::textoCentrado(f, 80, l2, Paleta::AMARILLO, 1);
}

// [NUEVO] Pasos del acelerómetro. De momento 0: cuando se conecte el
// cuentapasos (actividad.c), aquí va: return Actividad_PasosNuevos();
// [UNIFICADO] Ya conectado: los cuenta la IMU de Guillermo (imuPasosIniciar en juego.cpp).
// Devuelve los pasos nuevos desde la ultima vez que se llamo.
extern Compartido<uint32_t> pasos;   // [UNIFICADO] la variable de juego.cpp donde la IMU de Guillermo cuenta los pasos

uint16_t pasosDelSensor() {
    static bool primeraVez = true;
    static uint32_t anteriores = 0;
    uint32_t total = pasos.leer();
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

// [UNIFICADO] Los dibujos de 8x8 son ahora Sprite de 16 bits (SpritesJuego.cpp)
void dibujarComida(PrestamoFrame& f, int x, int y, TipoComida tipo) {
    int t = static_cast<int>(tipo);
    if (t < 0 || t >= 6) return;
    Dibujo::sprite(f, SPRITE_COMIDA[t], x, y);
}

// Igual que dibujarComida pero a un tamaño cualquiera en píxeles (p. ej. 12)
void dibujarComidaTam(PrestamoFrame& f, int x, int y, TipoComida tipo, int tam) {
    int t = static_cast<int>(tipo);
    if (t < 0 || t >= 6 || tam <= 0) return;
    Dibujo::spriteEscalado(f, SPRITE_COMIDA[t], x, y, tam, tam);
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
// [UNIFICADO] En los minijuegos la mascota ocupa una caja de 24x24 como antes
static constexpr int TAM_MASCOTA_JUEGO = 24;

void dibujarEfectosMascota(PrestamoFrame& f, int x, int y, int /*fase*/, uint32_t ahora) {
    int fase = static_cast<int>(ahora / 150);   // animación por tiempo (aunque no se mueva)

    if (Efectos::congelada(ahora)) {
        // Bloque de hielo alrededor
        grafico::rectangulo(f, x - 1, y - 1, TAM_MASCOTA_JUEGO + 2, TAM_MASCOTA_JUEGO + 2, Paleta::CIAN);
        grafico::rectangulo(f, x - 2, y - 2, TAM_MASCOTA_JUEGO + 4, TAM_MASCOTA_JUEGO + 4, Paleta::AZUL);
        grafico::pixel(f, x + 3, y + 2, Paleta::BLANCO);
        grafico::pixel(f, x + 4, y + 3, Paleta::BLANCO);
        grafico::pixel(f, x + 19, y + 5, Paleta::BLANCO);
        // Copos de nieve cayendo por toda la cocina
        for (int i = 0; i < 14; ++i) {
            int cx = (i * 37 + 11) % 120 + 4 + ((fase + i) % 4 < 2 ? 0 : 1);   // vaivén
            int cy = 38 + static_cast<int>((ahora / 25 + i * 53) % 104);
            grafico::pixel(f, cx, cy, Paleta::AZUL);
            grafico::pixel(f, cx - 1, cy, Paleta::CIAN);
            grafico::pixel(f, cx + 1, cy, Paleta::CIAN);
            grafico::pixel(f, cx, cy - 1, Paleta::CIAN);
            grafico::pixel(f, cx, cy + 1, Paleta::CIAN);
            if (i % 3 == 0) {   // algunos copos más grandes
                grafico::pixel(f, cx - 2, cy, Paleta::CIAN);
                grafico::pixel(f, cx + 2, cy, Paleta::CIAN);
                grafico::pixel(f, cx, cy - 2, Paleta::CIAN);
                grafico::pixel(f, cx, cy + 2, Paleta::CIAN);
            }
        }
    }
    if (Efectos::envenenada()) {   // burbujas moradas que suben (más y más grandes)
        static const int8_t BX[5] = { 1, 8, 15, 21, 4 };
        static const int8_t BT[5] = { 4, 3, 5, 3, 2 };   // tamaño de cada burbuja
        for (int i = 0; i < 5; ++i) {
            int by = y - 2 - BT[i] - static_cast<int>((ahora / 60 + i * 9) % 16);
            int bx = x + BX[i];
            grafico::rectanguloRelleno(f, bx, by, BT[i], BT[i], Paleta::MORADO);
            grafico::pixel(f, bx, by, Paleta::ROSA);   // brillo
        }
    }
    if (Efectos::quemada()) {
        // Tres llamas grandes (el sprite del fuego) que bailan alrededor
        int a = fase % 2, b = (fase + 1) % 2;
        dibujarComidaTam(f, x - 11, y + 9 - a, TipoComida::FUEGO, 12);
        dibujarComidaTam(f, x + 23, y + 8 - b, TipoComida::FUEGO, 12);
        dibujarComidaTam(f, x + 6, y - 15 - b, TipoComida::FUEGO, 12);
        // Chispas que suben
        for (int i = 0; i < 5; ++i) {
            int sx = x + 2 + i * 5;
            int sy = y - 2 - static_cast<int>((ahora / 40 + i * 7) % 14);
            grafico::pixel(f, sx, sy, (i % 2) ? Paleta::AMARILLO : Paleta::NARANJA);
        }
        // Borde rojo parpadeante en la mascota
        if (fase % 2 == 0) {
            grafico::rectangulo(f, x - 1, y - 1, TAM_MASCOTA_JUEGO + 2, TAM_MASCOTA_JUEGO + 2, Paleta::ROJO);
        }
    }
}
// =====================================================================
//  1. MENÚS (128x160 - 8 bits)
// =====================================================================
// 
// Selecciona el sprite de la pantalla de inicio según salud, sueño y estadísticas
// [UNIFICADO] Pose de los pasos al andar (0, 1, 0, 1...): cambia cada 133 ms, por tiempo y no por fotogramas
static int fasePasos() { return static_cast<int>(HAL_GetTick() / 133); }

// [UNIFICADO] La especie con la que se juega ahora (antes se copiaba su hoja a HojaMascota)
static uint8_t especieActual() { return Pokedex::datos().actual; }

PoseMascota obtenerPoseInicio(const Mascota& m) {
    if (m.obtenerEstado() == EstadoMascota::MUERTO || m.obtenerVenenos() >= 4) {
        return POSE_MUY_ENFERMA; // Fila 2 Col 2: 4+ venenos
    }
    if (m.obtenerVenenos() >= 1) {
        return POSE_ENFERMA;     // Fila 2 Col 3: 1, 2 o 3 venenos
    }
    if (m.obtenerEstado() == EstadoMascota::DURMIENDO) {
        return POSE_DORMIDA;     // Fila 2 Col 1: dormida sin venenos
    }
    if (m.obtenerEnergia() == 100 && m.obtenerFelicidad() == 100 && m.obtenerComida() == 100) {
        return POSE_FELIZ;       // Fila 3 Col 2: 100 / 100 / 100
    }
    return POSE_DEFAULT;         // Fila 1 Col 2: sana por defecto
}

void dibujarPantallaInicio(PrestamoFrame& f, const Mascota& mascota,
    OpcionPrincipal opcion) {   // [NUEVO] opción marcada del menú principal
    Dibujo::fondoMenu(f, "TAMAGOTCHI V0.1");
    Dibujo::iconoCiclo(f, 13, 38);   // [LDR] sol de dia / luna de noche

    // Mascota centrada (48x48 px) con corazones laterales (interfaz nueva de Javier)
    PoseMascota pose = obtenerPoseInicio(mascota);
    Dibujo::mascota(f, especieActual(), pose, 40, 48, 48);   // [UNIFICADO] a su tamano, centrada en la caja de 48
    Dibujo::corazon(f, 25, 66, Paleta::CORAZON);
    Dibujo::corazon(f, 98, 72, Paleta::CORAZON);

    char buf[32];
    std::snprintf(buf, sizeof(buf), "ESTADO: %s", mascota.obtenerNombreEstado());
    Dibujo::textoCentrado(f, 102, buf, Dibujo::colorStatMorado());

    // [NUEVO] Nombre de la especie, aviso de huevo y menú principal (antes: "[INTRO] STATS / [ESC] SALIR")
    Dibujo::textoCentrado(f, 38, Pokedex::nombreDe(Pokedex::datos().actual), Dibujo::colorTituloTxt(), 1);
    if (Pokedex::datos().tieneHuevo) {
        dibujarHuevo(f, 108, 44, 4, 6, Pokedex::datos().especieHuevo, 0, 0);
    }
    std::snprintf(buf, sizeof(buf), "< %s >", textoOpcionPrincipal(opcion));
    grafico::rectanguloRelleno(f, 10, 117, 108, 13, Dibujo::colorTituloBg());
    grafico::rectanguloRelleno(f, 10, 128, 108, 2, Dibujo::colorTituloSombra());
    Dibujo::textoCentrado(f, 120, buf, Dibujo::colorTituloTxt(), 1);
    Dibujo::textoCentrado(f, 138, "[I/D] MENU [C] OK", Dibujo::colorTextoGris(), 1);
}

void dibujarMenuEstadisticas(PrestamoFrame& f, const Mascota& mascota) {
    Dibujo::fondoMenu(f, "ESTADISTICAS");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "EST: %s", mascota.obtenerNombreEstado());
    Dibujo::textoCentrado(f, 38, buf, Dibujo::colorStatMorado());

    std::snprintf(buf, sizeof(buf), "PESO: %s KG", textoPeso(mascota.obtenerPeso(), 2).txt);  // [STM32] sin %f
    Dibujo::textoCentrado(f, 49, buf, Dibujo::colorTexto());

    // Bloque de barras redondeadas y transparentes centrado (x = 15..112)
    const int bx = 15;
    const int barraX = 36;
    const int barraAncho = 56;
    const int numX = 95;

    grafico::texto(f, "COM", bx, 62, Dibujo::colorStatCom(), 1);
    Dibujo::barraRetro(f, barraX, 61, barraAncho, 8, mascota.obtenerComida(), 100, Dibujo::colorStatCom());
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerComida());
    grafico::texto(f, buf, numX, 62, Dibujo::colorStatCom(), 1);

    grafico::texto(f, "FEL", bx, 73, Dibujo::colorStatFel(), 1);
    Dibujo::barraRetro(f, barraX, 72, barraAncho, 8, mascota.obtenerFelicidad(), 100, Dibujo::colorStatFel());
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerFelicidad());
    grafico::texto(f, buf, numX, 73, Dibujo::colorStatFel(), 1);

    grafico::texto(f, "ENE", bx, 84, Dibujo::colorStatEne(), 1);
    Dibujo::barraRetro(f, barraX, 83, barraAncho, 8, mascota.obtenerEnergia(), 100, Dibujo::colorStatEne());
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerEnergia());
    grafico::texto(f, buf, numX, 84, Dibujo::colorStatEne(), 1);

    grafico::texto(f, "SUC", bx, 95, Dibujo::colorStatSuc(), 1);
    Dibujo::barraRetro(f, barraX, 94, barraAncho, 8, mascota.obtenerSuciedad(), 100, Dibujo::colorStatSuc());
    std::snprintf(buf, sizeof(buf), "%3d", mascota.obtenerSuciedad());
    grafico::texto(f, buf, numX, 95, Dibujo::colorStatSuc(), 1);

    std::snprintf(buf, sizeof(buf), "VENENOS: %d/%d", mascota.obtenerVenenos(), Mascota::VENENOS_MORTAL);
    Dibujo::textoCentrado(f, 108, buf, Dibujo::colorStatRojo());

    // [STM32] Botones de la placa en vez de INTRO/ESC
    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        Dibujo::textoCentrado(f, 123, "MASCOTA MUERTA!", Dibujo::colorStatRojo());
        Dibujo::textoCentrado(f, 136, "[MANTEN C] INICIO", Dibujo::colorTextoGris());
    }
    else {
        Dibujo::textoCentrado(f, 123, "[C] JUEGOS", Dibujo::colorStatFel());
        Dibujo::textoCentrado(f, 136, "[MANTEN C] INICIO", Dibujo::colorTextoGris());
    }
}

// =====================================================================
//  2. MINIJUEGOS EN LA MISMA VENTANA GRÁFICA (128x160 - 8 bits)
// =====================================================================

void dibujarPantallaDucha(PrestamoFrame& f, const Mascota& mascota, bool espuma) {
    Dibujo::fondoMenu(f, "DUCHA");

    for (int x = 36; x <= 92; x += 14) {
        grafico::rectanguloRelleno(f, x, 34, 2, 5, Dibujo::colorStatEne());
        grafico::rectanguloRelleno(f, x + 6, 40, 2, 4, Paleta::CIAN);
    }

    PoseMascota pose = (mascota.obtenerSuciedad() == 0) ? POSE_FELIZ
        : POSE_DEFAULT;
    Dibujo::mascota(f, especieActual(), pose, 40, 44, 48);

    if (espuma) {
        grafico::rectanguloRelleno(f, 38, 50, 6, 6, Paleta::BLANCO);
        grafico::rectanguloRelleno(f, 82, 56, 7, 7, Paleta::BLANCO);
        grafico::rectanguloRelleno(f, 58, 42, 5, 5, Paleta::BLANCO);
    }

    char buf[32];
    std::snprintf(buf, sizeof(buf), "SUCIEDAD: %d/100", mascota.obtenerSuciedad());
    grafico::texto(f, buf, 16, 95, Dibujo::colorTexto(), 1);
    Dibujo::barra(f, 16, 104, 96, 8, mascota.obtenerSuciedad(), 100, Paleta::MARRON,
        Dibujo::esModoNoche() ? Paleta::NOCHE_TXT_GRIS : Paleta::NEGRO);

    if (mascota.obtenerSuciedad() == 0) {
        grafico::texto(f, "RELUCIENTE!", 20, 116, Dibujo::colorStatFel(), 1);
    }

    grafico::texto(f, "[C] JABON -10", 12, 129, Dibujo::colorStatEne(), 1);
    grafico::texto(f, "[MANTEN C] VOLVER", 12, 140, Dibujo::colorTextoGris(), 1);
}

// =====================================================================
//  [NUEVO] Sprites de Correr (arbusto, pájaro) y balón de fútbol
// =====================================================================
// [UNIFICADO] Ahora son Sprite de 16 bits: SPRITE_ARBUSTO, SPRITE_PAJARO[2] y SPRITE_BALON[2] (SpritesJuego.cpp)

void dibujarJuegoCorrer(PrestamoFrame& f, const JuegoCorrer& juego,
    const Mascota& mascota, int frameAnim) {
    grafico::rectanguloRelleno(f, 0, 0, PANTALLA_ANCHO, 32, Paleta::NEGRO);

    const int offsetY = 74;
    const int sueloY = offsetY + JuegoCorrer::SUELO_Y;
    Dibujo::cieloJuego(f, 32, sueloY, HAL_GetTick());   // [LDR] cian de dia, azul marino + luna/estrellas de noche
    grafico::rectanguloRelleno(f, 0, sueloY, PANTALLA_ANCHO, 6, Dibujo::colorCesped());
    grafico::rectanguloRelleno(f, 0, sueloY + 6, PANTALLA_ANCHO, PANTALLA_ALTO - (sueloY + 6), Dibujo::colorTierra());

    char buf[32];
    std::snprintf(buf, sizeof(buf), "PTS:%u  %sKG", static_cast<unsigned>(juego.obtenerPuntuacion()), textoPeso(mascota.obtenerPeso(), 1).txt);
    grafico::texto(f, buf, 4, 4, Paleta::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "E:%d C:%d S:%d", mascota.obtenerEnergia(),
        mascota.obtenerComida(), mascota.obtenerSuciedad());
    grafico::texto(f, buf, 4, 14, Paleta::BLANCO, 1);
    grafico::texto(f, "[C] SALTAR", 4, 23, Paleta::GRIS_CLARO, 1);

    // En carrera alterna POS9 y POS3 en espejo (corre a la derecha); al parar usa POS1
    Entidad m = juego.obtenerMascota();
    PoseMascota pose = POSE_REPOSO;
    bool espejo = false;
    if (!juego.esFinJuego()) {
        pose = (frameAnim % 2 == 0) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
        espejo = true;
    }

    Dibujo::mascota(f, especieActual(), pose, static_cast<int>(m.x) - 6, offsetY + static_cast<int>(m.y) - 12,
        TAM_MASCOTA_JUEGO, espejo);

    Entidad o = juego.obtenerObstaculo();
    int ox = static_cast<int>(o.x);
    int oy = offsetY + static_cast<int>(o.y);
    // [NUEVO] Antes un rectángulo verde: ahora arbusto o pájaro que aletea
    if (juego.obstaculoEsPajaro()) Dibujo::sprite(f, SPRITE_PAJARO[(frameAnim / 2) % 2], ox, oy);
    else                           Dibujo::sprite(f, SPRITE_ARBUSTO[0], ox, oy);
}

void dibujarJuegoCocina(PrestamoFrame& f, const JuegoCocina& cocina,
    const Mascota& mascota,
    bool modoDesobediente, int dirMov, int frameAnim) {
    grafico::rellenar(f, Dibujo::colorPanel());
    grafico::rectanguloRelleno(f, 0, 0, PANTALLA_ANCHO, 36, Paleta::NEGRO);

    const int techoY = 38;
    const int sueloY = 142;
    grafico::rectanguloRelleno(f, 0, sueloY, PANTALLA_ANCHO, PANTALLA_ALTO - sueloY, Dibujo::colorTierra());
    grafico::rectanguloRelleno(f, 0, sueloY, PANTALLA_ANCHO, 2, Paleta::NEGRO);

    char buf[32];
    // [STM32] Con la letra nueva (6 px) no cabe todo: COM y PESO arriba,
    // VIDA en medio y la suciedad abajo cuando no hay ningún efecto
    std::snprintf(buf, sizeof(buf), "COM:%d/%d", mascota.obtenerComida(), modoDesobediente ? 250 : 100);
    grafico::texto(f, buf, 4, 3, Paleta::AMARILLO, 1);
    std::snprintf(buf, sizeof(buf), "%sKG", textoPeso(mascota.obtenerPeso(), 1).txt);
    grafico::texto(f, buf, 124 - 6 * static_cast<int>(std::strlen(buf)), 3, Paleta::BLANCO, 1);
    // [NUEVO] Barra de vida (= energía), para ver cuánto quitan los venenos
    {
        int vida = mascota.obtenerEnergia();
        if (vida < 0) vida = 0;
        if (vida > 100) vida = 100;
        Pixel cv = (vida > 50) ? Paleta::VERDE : (vida > 25) ? Paleta::AMARILLO : Paleta::ROJO;
        bool sufriendo = Efectos::envenenada() || Efectos::quemada();
        if (sufriendo && (HAL_GetTick() / 200) % 2) cv = Paleta::ROJO;   // parpadea al perder vida
        grafico::texto(f, "VIDA", 4, 14, Paleta::BLANCO, 1);
        Dibujo::barraRetro(f, 32, 13, 66, 9, vida, 100, cv, Paleta::NEGRO);
        std::snprintf(buf, sizeof(buf), "%d", vida);
        grafico::texto(f, buf, 102, 14, cv, 1);
    }

    if (modoDesobediente) {
        grafico::texto(f, "HAMBRE! MANTEN C", 4, 25, Paleta::ROJO, 1);
    }
    // [NUEVO] Efecto activo (antes: "VERDE:COM MORADO:VEN")
    else if (Efectos::congelada(HAL_GetTick()) || Efectos::quemada() || Efectos::envenenada()) {
        bool hi = Efectos::congelada(HAL_GetTick()), fu = Efectos::quemada(), ve = Efectos::envenenada();
        int n = hi + fu + ve;
        if (n == 1) {
            if (hi)      grafico::texto(f, "CONGELADA!", 4, 25, Paleta::CIAN, 1);
            else if (fu) grafico::texto(f, "QUEMADA! -VIDA", 4, 25, Paleta::NARANJA, 1);
            else         grafico::texto(f, "ENVENENADA! -VIDA", 4, 25, Paleta::ROSA, 1);
        }
        else {   // varios a la vez: cada palabra en su color
            int x = 4;
            if (hi) { grafico::texto(f, "HIELO", x, 25, Paleta::CIAN, 1);    x += 36; }
            if (fu) { grafico::texto(f, "FUEGO", x, 25, Paleta::NARANJA, 1); x += 36; }
            if (ve) { grafico::texto(f, "VENENO", x, 25, Paleta::ROSA, 1);   x += 36; }
            grafico::texto(f, "!", x, 25, Paleta::BLANCO, 1);
        }
    }
    else {
        std::snprintf(buf, sizeof(buf), "SUC:%d  COME VERDURA", mascota.obtenerSuciedad());
        grafico::texto(f, buf, 4, 25, Paleta::GRIS_CLARO, 1);
    }

    const float escalaY = static_cast<float>(sueloY - techoY) / static_cast<float>(JuegoCocina::SUELO_Y);
    const ObjetoCocina* objetos = cocina.obtenerObjetos();
    for (int i = 0; i < JuegoCocina::MAX_OBJETOS; ++i) {
        if (!objetos[i].activo) continue;
        int ox = static_cast<int>(objetos[i].x);
        int oy = techoY + static_cast<int>(objetos[i].y * escalaY);
        dibujarComida(f, ox - 1, oy - 1, objetos[i].tipo);   // [NUEVO] antes cuadrados verde/morado
    }

    // Quieto = POS7 (espaldas). Movimiento lateral = POS9/POS3 (espejo si va a la derecha)
    PoseMascota pose = POSE_ESPALDAS;
    bool espejo = false;
    if (dirMov != 0) {
        pose = (frameAnim % 2 == 0) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
        espejo = (dirMov > 0);
    }

    int mx = static_cast<int>(cocina.obtenerMascotaX()) - 7;
    Dibujo::mascota(f, especieActual(), pose, mx, sueloY - TAM_MASCOTA_JUEGO, TAM_MASCOTA_JUEGO, espejo);
    dibujarEfectosMascota(f, mx, sueloY - TAM_MASCOTA_JUEGO, frameAnim, HAL_GetTick());   // [NUEVO]
}

void dibujarJuegoToques(PrestamoFrame& f, const JuegoToques& juego,
    const Mascota& mascota) {
    Dibujo::fondoMenu(f, "TOQUES");
    char buf[32];
    const Pixel bordeBarra = Dibujo::esModoNoche() ? Paleta::NOCHE_TXT_GRIS : Paleta::NEGRO;

    std::snprintf(buf, sizeof(buf), "REC:%u  ENE:%d", static_cast<unsigned>(juego.obtenerRecord()), mascota.obtenerEnergia());
    grafico::texto(f, buf, 12, 36, Dibujo::colorStatMorado(), 1);

    PoseMascota pose = POSE_REPOSO;

    switch (juego.obtenerFase()) {
    case FaseToques::PREPARADO:
        grafico::texto(f, "PREPARADOS...", 24, 50, Dibujo::colorTexto(), 1);
        std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(juego.obtenerSegundosRestantes()));
        grafico::texto(f, buf, 54, 64, Dibujo::colorStatRojo(), 3);
        grafico::texto(f, "PULSA [I] RAPIDO!", 14, 125, Dibujo::colorStatEne(), 1);
        break;

    case FaseToques::JUGANDO:
        grafico::texto(f, "YA!", 52, 46, Dibujo::colorStatFel(), 2);
        Dibujo::barra(f, 16, 60, 96, 8, juego.obtenerPorcentajeRestante(), 100, Paleta::VERDE, bordeBarra);
        std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(juego.obtenerToques()));
        grafico::texto(f, buf, 52, 74, Dibujo::colorStatRojo(), 3);
        // Cada toque alterna POS9 y POS3 hacia la izquierda
        pose = (juego.obtenerToques() % 2 == 0) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
        break;

    case FaseToques::FIN:
        grafico::texto(f, "TIEMPO!", 34, 46, Dibujo::colorStatRojo(), 2);
        std::snprintf(buf, sizeof(buf), "TOQUES: %u", static_cast<unsigned>(juego.obtenerToques()));
        grafico::texto(f, buf, 24, 66, Dibujo::colorTexto(), 1);
        if (juego.esNuevoRecord()) {
            grafico::texto(f, "NUEVO RECORD!", 20, 78, Paleta::NARANJA, 1);
        }
        std::snprintf(buf, sizeof(buf), "FEL:%d  ENE:-%d",
            juego.obtenerFelicidadGanada(), juego.obtenerEnergiaGastada());
        grafico::texto(f, buf, 18, 124, Dibujo::colorStatFel(), 1);
        break;
    }

    Dibujo::mascota(f, especieActual(), pose, 52, 95, TAM_MASCOTA_JUEGO);
    Dibujo::textoCentrado(f, 138, "[MANTEN C] SALIR", Dibujo::colorTextoGris());
}

void dibujarJuegoSecuencia(PrestamoFrame& f, const JuegoSecuencia& juego) {
    Dibujo::fondoMenu(f, "MEMORIA");
    char buf[32];
    const Pixel bordeBarra = Dibujo::esModoNoche() ? Paleta::NOCHE_TXT_GRIS : Paleta::NEGRO;

    std::snprintf(buf, sizeof(buf), "RONDA:%u REC:%u", static_cast<unsigned>(juego.obtenerPuntuacion() + 1), static_cast<unsigned>(juego.obtenerRecord()));
    grafico::texto(f, buf, 12, 36, Dibujo::colorStatMorado(), 1);

    // Tres botones de colores: Izquierdo (Rojo), Centro (Amarillo), Derecho (Azul)
    const Boton botones[3] = { Boton::IZQUIERDO, Boton::CENTRO, Boton::DERECHO };
    const Pixel coloresOn[3] = { Paleta::ROJO, Paleta::AMARILLO, Paleta::AZUL };
    const char* letras[3] = { "I", "C", "D" };
    Boton encendido = juego.obtenerBotonIluminado();

    for (int i = 0; i < 3; ++i) {
        int bx = 14 + i * 35;
        int by = 56;
        bool on = (botones[i] == encendido);
        grafico::rectanguloRelleno(f, bx, by, 30, 32, on ? coloresOn[i] : Paleta::GRIS_OSC);
        grafico::rectangulo(f, bx, by, 30, 32, coloresOn[i]);
        grafico::texto(f, letras[i], bx + 11, by + 11, on ? Paleta::NEGRO : Paleta::BLANCO, 2);
    }

    switch (juego.obtenerFase()) {
    case FaseSecuencia::MOSTRANDO:
        grafico::texto(f, "OBSERVA SECUENCIA", 16, 100, Dibujo::colorTexto(), 1);
        break;

    case FaseSecuencia::TU_TURNO:
        std::snprintf(buf, sizeof(buf), "TURNO: %u/%u", static_cast<unsigned>(juego.obtenerPasoActual()), static_cast<unsigned>(juego.obtenerLongitud()));
        grafico::texto(f, buf, 16, 98, Dibujo::colorStatFel(), 1);
        Dibujo::barra(f, 16, 110, 96, 8, juego.obtenerPorcentajeTiempoTurno(), 100, Paleta::AZUL, bordeBarra);
        break;

    case FaseSecuencia::ACIERTO:
        grafico::texto(f, "BIEN!", 36, 102, Dibujo::colorStatFel(), 2);
        break;

    case FaseSecuencia::FALLO:
        if (juego.obtenerBotonEsperado() != Boton::NINGUNO) {
            std::snprintf(buf, sizeof(buf), "FALLO! ERA: %c",
                JuegoSecuencia::letraBoton(juego.obtenerBotonEsperado()));
            grafico::texto(f, buf, 14, 98, Dibujo::colorStatRojo(), 1);
        }
        else {
            grafico::texto(f, "MAX COMPLETADA!", 14, 98, Dibujo::colorStatFel(), 1);
        }
        std::snprintf(buf, sizeof(buf), "PUNTOS: %u", static_cast<unsigned>(juego.obtenerPuntuacion()));
        grafico::texto(f, buf, 14, 112, Dibujo::colorTexto(), 1);
        break;
    }

    Dibujo::textoCentrado(f, 138, "[MANTEN C] SALIR", Dibujo::colorTextoGris());
}

void dibujarJuegoEnfermeria(PrestamoFrame& f, const JuegoEnfermeria& juego, const Mascota& mascota) {
    Dibujo::fondoMenu(f, "ENFERMERIA");
    char buf[32];

    std::snprintf(buf, sizeof(buf), "DOSIS PEND: %d", mascota.obtenerDosisPendientes());
    grafico::texto(f, buf, 12, 35, Dibujo::colorStatRojo(), 1);

    // Historial de 5 intentos
    const IntentoFormula* hist = juego.obtenerHistorial();
    for (uint8_t n = 0; n < JuegoEnfermeria::MAX_INTENTOS; ++n) {
        int y = 46 + n * 12;
        std::snprintf(buf, sizeof(buf), "%u:", static_cast<unsigned>(n + 1));
        grafico::texto(f, buf, 12, y + 2, Dibujo::colorTexto(), 1);

        for (uint8_t fr = 0; fr < JuegoEnfermeria::NUM_FRASCOS; ++fr) {
            int fx = 26 + fr * 18;
            if (n < juego.obtenerNumIntentos()) {
                Pixel colPista = Paleta::GRIS_OSC;
                if (hist[n].pistas[fr] == Pista::CORRECTO) colPista = Paleta::VERDE;
                else if (hist[n].pistas[fr] == Pista::OTRO_SITIO) colPista = Paleta::AMARILLO;
                else if (hist[n].pistas[fr] == Pista::NO_VA) colPista = Paleta::ROJO;

                grafico::rectanguloRelleno(f, fx, y, 14, 10, colPista);
                grafico::rectangulo(f, fx, y, 14, 10, Paleta::NEGRO);
                char l[2] = { JuegoEnfermeria::letraIngrediente(hist[n].ingredientes[fr]), '\0' };
                grafico::texto(f, l, fx + 5, y + 2, Paleta::NEGRO, 1);
            }
            else {
                grafico::rectangulo(f, fx, y, 14, 10, Dibujo::esModoNoche() ? Paleta::NOCHE_MARCO_LUZ : Paleta::GRIS_CLARO);
            }
        }
    }

    // Propuesta actual + cursor
    if (!juego.esFinJuego()) {
        const uint8_t* prop = juego.obtenerPropuesta();
        uint8_t cur = juego.obtenerCursor();
        int yProp = 110;

        for (uint8_t fr = 0; fr < JuegoEnfermeria::NUM_FRASCOS; ++fr) {
            int fx = 14 + fr * 24;
            bool sel = (cur == fr);
            grafico::rectanguloRelleno(f, fx, yProp, 18, 14, sel ? Paleta::CIAN : Paleta::BLANCO);
            grafico::rectangulo(f, fx, yProp, 18, 14, sel ? Paleta::ROJO : Paleta::NEGRO);
            char l[2] = { JuegoEnfermeria::letraIngrediente(prop[fr]), '\0' };
            grafico::texto(f, l, fx + 7, yProp + 4, Paleta::NEGRO, 1);
        }

        // Botón MEZCLAR
        bool selMezclar = (cur == JuegoEnfermeria::POSICION_MEZCLAR);
        grafico::rectanguloRelleno(f, 88, yProp, 28, 14, selMezclar ? Paleta::VERDE : Paleta::GRIS_OSC);
        grafico::rectangulo(f, 88, yProp, 28, 14, selMezclar ? Paleta::ROJO : Paleta::NEGRO);
        grafico::texto(f, "MIX", 92, yProp + 4, Paleta::BLANCO, 1);

        if (cur < JuegoEnfermeria::NUM_FRASCOS) {
            grafico::texto(f, JuegoEnfermeria::nombreIngrediente(prop[cur]), 12, 129, Dibujo::colorStatMorado(), 1);
        }
        else {
            grafico::texto(f, "PROBAR FORMULA", 12, 129, Dibujo::colorStatFel(), 1);
        }
        grafico::texto(f, "V:OK AM:OTRO R:NO", 12, 140, Dibujo::colorTextoGris(), 1);
    }
    else if (juego.haCurado()) {
        grafico::texto(f, "MEDICINA LISTA!", 14, 114, Dibujo::colorStatFel(), 1);
        grafico::texto(f, "DOSIS APLICADA", 14, 128, Dibujo::colorStatEne(), 1);
    }
    else {
        const uint8_t* sol = juego.obtenerFormula();
        std::snprintf(buf, sizeof(buf), "FALLO! ERA: %c %c %c",
            JuegoEnfermeria::letraIngrediente(sol[0]),
            JuegoEnfermeria::letraIngrediente(sol[1]),
            JuegoEnfermeria::letraIngrediente(sol[2]));
        grafico::texto(f, buf, 12, 118, Dibujo::colorStatRojo(), 1);
    }
}

void dibujarJuegoPelota(PrestamoFrame& f, const JuegoPelota& juego,
    const Mascota& mascota,
    int dirMov, int frameAnim) {
    grafico::rectanguloRelleno(f, 0, 0, PANTALLA_ANCHO, 28, Paleta::NEGRO);

    const int techoY = 30;
    const int sueloY = 142;
    Dibujo::cieloJuego(f, 28, sueloY, HAL_GetTick());   // [LDR] cian de dia, azul marino + luna/estrellas de noche
    grafico::rectanguloRelleno(f, 0, sueloY, PANTALLA_ANCHO, PANTALLA_ALTO - sueloY, Dibujo::colorCesped());
    grafico::rectanguloRelleno(f, 0, sueloY, PANTALLA_ANCHO, 2, Dibujo::colorCespedOsc());

    char buf[32];
    std::snprintf(buf, sizeof(buf), "TOQ:%u REC:%u", static_cast<unsigned>(juego.obtenerPuntuacion()), static_cast<unsigned>(juego.obtenerRecord()));
    grafico::texto(f, buf, 4, 4, Paleta::AMARILLO, 1);

    std::snprintf(buf, sizeof(buf), "ENE:%d FEL:%d", mascota.obtenerEnergia(), mascota.obtenerFelicidad());
    grafico::texto(f, buf, 4, 15, Paleta::BLANCO, 1);

    const float escalaY = static_cast<float>(sueloY - techoY) / static_cast<float>(JuegoPelota::SUELO_Y);

    int px = static_cast<int>(juego.obtenerPelotaX());
    int py = techoY + static_cast<int>(juego.obtenerPelotaY() * escalaY);
    // [NUEVO] Balón de fútbol redondo (gira: cambia de dibujo según se mueve)
    Dibujo::sprite(f, SPRITE_BALON[((px + py) / 6) % 2], px - 2, py - 2);

    // Quieto = POS1 (reposo). Movimiento lateral = POS9/POS3 (espejo si va a la derecha)
    PoseMascota pose = POSE_REPOSO;
    bool espejo = false;
    if (dirMov != 0) {
        pose = (frameAnim % 2 == 0) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
        espejo = (dirMov > 0);
    }

    int mx = static_cast<int>(juego.obtenerMascotaX()) - 6;
    Dibujo::mascota(f, especieActual(), pose, mx, sueloY - TAM_MASCOTA_JUEGO, TAM_MASCOTA_JUEGO, espejo);
}


// =====================================================================
//  [NUEVO] DORMIR: habitación, cama, ventana dinamica (sol de dia / luna de noche)
// =====================================================================
void dibujarJuegoDormir(PrestamoFrame& f, const Mascota& mascota,
    uint32_t ahora, int energiaGanada) {
    // Pared y suelo
    grafico::rellenar(f, Dibujo::esModoNoche() ? Paleta::NOCHE_MARCO_MEDIO : Paleta::MORADO);
    for (int y = 30; y < 140; y += 8)                 // rayas del papel pintado
        for (int x = (y / 8) % 2 * 4; x < 128; x += 8)
            grafico::pixel(f, x, y, Dibujo::esModoNoche() ? Paleta::NOCHE_MARCO_OSC : Paleta::AZUL);
    grafico::rectanguloRelleno(f, 0, 140, 128, 20, Dibujo::colorTierra());
    grafico::rectanguloRelleno(f, 0, 140, 128, 1, Paleta::NEGRO);

    // HUD
    grafico::rectanguloRelleno(f, 0, 0, 128, 26, Paleta::NEGRO);
    grafico::texto(f, "DURMIENDO...", 4, 4, Paleta::CIAN, 1);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "+%d", energiaGanada);
    grafico::texto(f, buf, 98, 4, Paleta::VERDE, 1);
    int ene = mascota.obtenerEnergia();
    grafico::texto(f, "ENE", 4, 15, Paleta::BLANCO, 1);
    Dibujo::barraRetro(f, 26, 14, 72, 9, ene, 100, ene >= 100 ? Paleta::AMARILLO : Paleta::VERDE, Paleta::NEGRO);
    std::snprintf(buf, sizeof(buf), "%d", ene);
    grafico::texto(f, buf, 102, 15, Paleta::BLANCO, 1);

    // Ventana: si es de noche -> cielo azul marino + estrellas + luna; si es de dia -> cielo azul claro + sol
    const int vx = 70, vy = 36, vw = 48, vh = 44;
    grafico::rectanguloRelleno(f, vx - 3, vy - 3, vw + 6, vh + 6, Paleta::MARRON);
    if (Dibujo::esModoNoche()) {
        grafico::rectanguloRelleno(f, vx, vy, vw, vh, Paleta::NOCHE_CIELO);
        static const uint8_t ESTRELLAS[10][2] = {
            {4,5},{14,30},{22,8},{40,4},{8,38},{30,22},{43,34},{18,18},{36,14},{26,38} };
        for (int i = 0; i < 10; ++i) {
            int sx = vx + ESTRELLAS[i][0], sy = vy + ESTRELLAS[i][1];
            int brillo = static_cast<int>((ahora / 250 + i * 3) % 6);
            Pixel c = (brillo == 0) ? Paleta::AMARILLO : Paleta::BLANCO;
            if (brillo == 5) continue;                       // se apaga un momento
            grafico::pixel(f, sx, sy, c);
            if (brillo == 0 || i % 4 == 0) {                 // destello en cruz
                grafico::pixel(f, sx - 1, sy, c); grafico::pixel(f, sx + 1, sy, c);
                grafico::pixel(f, sx, sy - 1, c); grafico::pixel(f, sx, sy + 1, c);
            }
        }
        grafico::circuloRelleno(f, vx + 33, vy + 14, 8, Paleta::AMARILLO);   // luna creciente
        grafico::circuloRelleno(f, vx + 37, vy + 11, 7, Paleta::NOCHE_CIELO);
        grafico::pixel(f, vx + 27, vy + 16, Paleta::NARANJA);                // cráteres
        grafico::pixel(f, vx + 29, vy + 19, Paleta::NARANJA);
    }
    else {
        grafico::rectanguloRelleno(f, vx, vy, vw, vh, Paleta::CIAN);
        grafico::circuloRelleno(f, vx + 34, vy + 13, 7, Paleta::AMARILLO);   // sol de dia
        grafico::circulo(f, vx + 34, vy + 13, 8, Paleta::NARANJA);
    }
    // Marco en cruz y cortinas
    grafico::rectanguloRelleno(f, vx + vw / 2 - 1, vy, 2, vh, Paleta::MARRON);
    grafico::rectanguloRelleno(f, vx, vy + vh / 2 - 1, vw, 2, Paleta::MARRON);
    grafico::rectanguloRelleno(f, vx - 6, vy - 5, 7, vh + 12, Paleta::ROSA);
    grafico::rectanguloRelleno(f, vx + vw - 1, vy - 5, 7, vh + 12, Paleta::ROSA);
    grafico::rectanguloRelleno(f, vx - 8, vy - 7, vw + 16, 3, Paleta::MARRON);

    // Cama de mascota: cojín redondo con borde mullido, en el suelo
    const int cx = 44, cy = 128;
    Dibujo::elipseRellena(f, cx, cy + 3, 42, 12, Paleta::NEGRO);          // sombra
    Dibujo::elipseRellena(f, cx, cy, 41, 13, Paleta::MARRON);             // contorno
    Dibujo::elipseRellena(f, cx, cy, 39, 11, Paleta::ROJO);               // borde mullido
    Dibujo::elipseRellena(f, cx, cy - 2, 31, 7, Paleta::MARRON);
    Dibujo::elipseRellena(f, cx, cy - 2, 30, 6, Paleta::ROSA);            // cojín
    for (int i = -3; i <= 3; ++i)                                      // costuras del borde
        grafico::pixel(f, cx + i * 11, cy + 9 - (i * i) / 3, Paleta::NARANJA);
    for (int i = 0; i < 5; ++i)                                        // huellitas en el cojín
        grafico::pixel(f, cx - 20 + i * 10, cy - 2 + (i % 2), Paleta::BLANCO);

    // Mascota tumbada encima, a tamaño doble (respira: sube y baja 1 px)
    // [UNIFICADO] Respira: sube y baja 2 px suave (animacionIdaYVuelta de Guillermo, por tiempo)
    int resp = animacionInterpolar(0, 2, animacionIdaYVuelta(ahora, 900, 300));
    const int px = cx - 24, py = cy - 48 + 4 + resp;   // caja de 48x48 como antes (24 px a escala 2)
    Dibujo::mascota(f, especieActual(), POSE_DORMIDA, px, py, 48);

    // Zzz que suben
    for (int i = 0; i < 3; ++i) {
        int t = static_cast<int>((ahora / 60 + i * 20) % 60);           // 0..59
        int zx = cx + 6 + t / 3 + i * 2;
        int zy = py + 8 - t / 2;
        int esc = (t > 30) ? 2 : 1;
        Dibujo::caracter(f, zx, zy, 'Z', (t > 45) ? Paleta::GRIS_CLARO : Paleta::BLANCO, esc);
    }

    grafico::texto(f, "[C] DESPERTAR", 4, 150, Paleta::BLANCO, 1);
}

// =====================================================================
//  [NUEVO] LABERINTO CON IMU (20..70 pasos, dificultad variable, dia/noche)
// =====================================================================
void dibujarJuegoLaberinto(PrestamoFrame& f, const JuegoLaberinto& juego,
    const Mascota& mascota, bool hayImu, uint32_t ahora) {
    const bool noche = Dibujo::esModoNoche();
    const Pixel cFondoExt = noche ? Paleta::NOCHE_FONDO_OSC   : Paleta::FONDO_OSC;
    const Pixel cSuelo    = noche ? Paleta::NOCHE_PANEL       : Paleta::CREMA;
    const Pixel cPared    = noche ? Paleta::NOCHE_MARCO_LUZ   : Paleta::MARCO_BORDE;
    const Pixel cRastro   = noche ? Paleta::NOCHE_MARCO_MEDIO : Paleta::TITULO_SOMBRA;
    const Pixel cSalida   = noche ? Paleta::NOCHE_STAT_FEL    : Paleta::VERDE;

    grafico::rellenar(f, cFondoExt);

    // HUD superior (y = 0..25)
    grafico::rectanguloRelleno(f, 0, 0, PANTALLA_ANCHO, 25, Paleta::NEGRO);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "PAS:%d/%d", juego.obtenerPasosDados(), JuegoLaberinto::MAX_PASOS_SALIDA);
    grafico::texto(f, buf, 4, 3, Paleta::AMARILLO, 1);

    const char* dif = juego.nombreDificultad();
    grafico::texto(f, dif, static_cast<int16_t>(124 - 6 * static_cast<int>(std::strlen(dif))), 3, Paleta::CIAN, 1);

    std::snprintf(buf, sizeof(buf), "E:%d C:%d", mascota.obtenerEnergia(), mascota.obtenerComida());
    grafico::texto(f, buf, 4, 14, Paleta::BLANCO, 1);
    const char* txtImu = hayImu ? "IMU OK" : "SIN IMU";
    grafico::texto(f, txtImu, static_cast<int16_t>(124 - 6 * static_cast<int>(std::strlen(txtImu))), 14,
        hayImu ? Paleta::VERDE : Paleta::ROJO, 1);

    // Tablero del laberinto centrado entre y = 26..147
    const int w = juego.obtenerAncho();
    const int h = juego.obtenerAlto();
    const int tam = 120 / ((w > h) ? w : h);
    const int anchoPx = w * tam;
    const int altoPx = h * tam;
    const int ox = (PANTALLA_ANCHO - anchoPx) / 2;
    const int oy = 26 + (122 - altoPx) / 2;

    grafico::rectanguloRelleno(f, static_cast<int16_t>(ox), static_cast<int16_t>(oy),
        static_cast<int16_t>(anchoPx + 1), static_cast<int16_t>(altoPx + 1), cSuelo);

    // Rastro de casillas visitadas
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (juego.estaVisitado(x, y)) {
                int cx = ox + x * tam + tam / 2;
                int cy = oy + y * tam + tam / 2;
                grafico::rectanguloRelleno(f, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 1), 2, 2, cRastro);
            }
        }
    }

    // Casilla de salida (verde con destello amarillo)
    {
        int sx = ox + juego.obtenerSalidaX() * tam;
        int sy = oy + juego.obtenerSalidaY() * tam;
        grafico::rectanguloRelleno(f, static_cast<int16_t>(sx + 2), static_cast<int16_t>(sy + 2),
            static_cast<int16_t>(tam - 3), static_cast<int16_t>(tam - 3), cSalida);
        Pixel brillo = ((ahora / 250) % 2 == 0) ? Paleta::AMARILLO : Paleta::BLANCO;
        int cx = sx + tam / 2;
        int cy = sy + tam / 2;
        grafico::rectanguloRelleno(f, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 1), 3, 3, brillo);
    }

    // Paredes interiores y borde exterior
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const uint8_t p = juego.obtenerPasillos(x, y);
            const int x0 = ox + x * tam;
            const int y0 = oy + y * tam;
            if ((p & DIR_LAB_NORTE) == 0)
                grafico::rectanguloRelleno(f, static_cast<int16_t>(x0), static_cast<int16_t>(y0), static_cast<int16_t>(tam + 1), 1, cPared);
            if ((p & DIR_LAB_SUR) == 0)
                grafico::rectanguloRelleno(f, static_cast<int16_t>(x0), static_cast<int16_t>(y0 + tam), static_cast<int16_t>(tam + 1), 1, cPared);
            if ((p & DIR_LAB_OESTE) == 0)
                grafico::rectanguloRelleno(f, static_cast<int16_t>(x0), static_cast<int16_t>(y0), 1, static_cast<int16_t>(tam + 1), cPared);
            if ((p & DIR_LAB_ESTE) == 0)
                grafico::rectanguloRelleno(f, static_cast<int16_t>(x0 + tam), static_cast<int16_t>(y0), 1, static_cast<int16_t>(tam + 1), cPared);
        }
    }

    // Mascota real (sprite de la especie activa) en su casilla del laberinto
    {
        const int px = ox + juego.obtenerJugadorX() * tam;
        const int py = oy + juego.obtenerJugadorY() * tam;
        const int tamPet = (tam >= 16) ? 16 : 14;
        const int mx = px + (tam - tamPet) / 2;
        const int my = py + (tam - tamPet) / 2;

        PoseMascota pose = POSE_DEFAULT;
        bool espejo = false;
        switch (juego.obtenerDireccion()) {
        case DIR_LAB_ESTE:
            pose = (juego.obtenerPasosDados() % 2 == 0) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
            espejo = true;
            break;
        case DIR_LAB_OESTE:
            pose = (juego.obtenerPasosDados() % 2 == 0) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
            espejo = false;
            break;
        case DIR_LAB_NORTE:
            pose = POSE_ESPALDAS;
            break;
        case DIR_LAB_SUR:
        default:
            pose = POSE_DEFAULT;
            break;
        }
        Dibujo::mascota(f, especieActual(), pose, mx, my, tamPet, espejo);

        // Flecha roja pequena en el borde hacia donde avanzara el proximo paso
        const int cx = px + tam / 2;
        const int cy = py + tam / 2;
        const int d = (tam / 2) - 1;
        switch (juego.obtenerDireccion()) {
        case DIR_LAB_NORTE:
            grafico::rectanguloRelleno(f, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - d), 3, 2, Paleta::ROJO);
            break;
        case DIR_LAB_SUR:
            grafico::rectanguloRelleno(f, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy + d - 1), 3, 2, Paleta::ROJO);
            break;
        case DIR_LAB_OESTE:
            grafico::rectanguloRelleno(f, static_cast<int16_t>(cx - d), static_cast<int16_t>(cy - 1), 2, 3, Paleta::ROJO);
            break;
        case DIR_LAB_ESTE:
            grafico::rectanguloRelleno(f, static_cast<int16_t>(cx + d - 1), static_cast<int16_t>(cy - 1), 2, 3, Paleta::ROJO);
            break;
        default:
            break;
        }
    }

    // Si la IMU no responde, avisa claramente (sin permitir usar botones para hacer trampa)
    if (!hayImu) {
        dibujarCartel(f, "CONECTA LA IMU!", "ANDA PARA SALIR", Paleta::STAT_ROJO);
    }

    // Barra inferior de ayuda
    grafico::rectanguloRelleno(f, 0, 149, PANTALLA_ANCHO, 11, Paleta::NEGRO);
    if (hayImu) {
        Dibujo::textoCentrado(f, 151, "ANDA!  [MANT C] FIN", Paleta::GRIS_CLARO);
    }
    else {
        Dibujo::textoCentrado(f, 151, "SIN IMU [MANT C]FIN", Paleta::ROJO);
    }
}

// =====================================================================
//  3. BUCLE PRINCIPAL (TODO EN UNA SOLA PANTALLA)
// =====================================================================

// [STM32] Objetos grandes fuera de la pila (la pila de la placa es de 1 KB).
// En el PC eran variables locales de main().
// [UNIFICADO] Ya no hay Lienzo (20 KB) ni HojaMascota: se dibuja en los frames de la pantalla de Guillermo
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
static JuegoLaberinto juegoLaberinto;
static float labCeroX = 0.0f, labCeroY = 0.0f;

// [STM32] sustituye a std::this_thread::sleep_for(): espera a que se cumpla
// el periodo del fotograma (así la velocidad de los juegos es la misma que en el PC)
static uint32_t inicioFotograma = 0;
static void esperarFotograma(uint32_t ms) {
    // [UNIFICADO] esperar() de Guillermo en vez de un bucle: deja trabajar a las otras tareas
    uint32_t pasado = HAL_GetTick() - inicioFotograma;
    if (pasado < ms) esperar(ms - pasado);
}

// ---- [UNIFICADO] El estado del juego ----
// Antes eran variables locales de App_Ejecutar(), que tenia su propio bucle infinito. Ahora loop() de juego.cpp
// llama a App_Fotograma() una y otra vez, asi que el estado tiene que quedarse guardado entre llamadas.
static bool semillaPuesta = false;     // [STM32] std::time() no existe aquí: la semilla se toma al pulsar por primera vez
static uint32_t ultimoFotograma = 0;
static EstadoApp estadoActual = EstadoApp::PANTALLA_INICIO;
static bool necesitaRedibujar = true;
static bool cocinaDesobediente = false;
static uint32_t espumaHasta = 0;                   // [UNIFICADO] la espuma de la ducha dura un tiempo (antes 6 fotogramas)
static uint32_t inicioSueno = 0, ultimoDescanso = 0;   // [NUEVO] DORMIR
static char nombreNuevo[MAX_LETRAS_NOMBRE + 1] = {};   // [NUEVO] PONER_NOMBRE
static int posNombre = 0, letraNombre = 0;
static uint8_t especieNombre = 0;
static int energiaDormida = 0;
static int cursorMenu = 0;    // [STM32] nuevo: opción marcada en el menú de juegos
static int opcionPrincipal = 0;                    // [NUEVO] menú principal
static OpcionMenu juegoPendiente = OpcionMenu::CORRER;   // [NUEVO] juego tras la pantalla de controles
static int cursorPokedex = 0;                      // [NUEVO]
static uint8_t especieNacida = SIN_ESPECIE;        // [NUEVO]
static bool nacidaRepetida = false;
static uint32_t ultimoTambaleo = 0;                // [UNIFICADO] cuando empezo a tambalearse el huevo
static bool ultimoModoNoche = false;               // [LDR] ultimo estado dia/noche aplicado a la UI

// [NUEVO] Cambia de personaje: guarda las estadísticas del actual y saca las del nuevo
static void cambiarPersonaje(uint8_t nueva) {
    uint8_t vieja = Pokedex::datos().actual;
    if (nueva == vieja || !Pokedex::elegir(nueva)) return;
    otrasMascotas[vieja] = miMascota;
    miMascota = otrasMascotas[nueva];
}

// [NUEVO] Pone en marcha un juego (antes se hacía directamente desde el menú)
static void empezarJuego(OpcionMenu juego) {
    switch (juego) {
    case OpcionMenu::CORRER:
        juegoCorrer.reiniciar();
        estadoActual = EstadoApp::JUGANDO_CORRER;
        break;
    case OpcionMenu::COCINA:
        cocinaDesobediente = (miMascota.obtenerComida() == 0);
        juegoCocina.reiniciar();
        estadoActual = EstadoApp::JUGANDO_COCINA;
        break;
    case OpcionMenu::DORMIR:   // [NUEVO]
        inicioSueno = ultimoDescanso = HAL_GetTick();
        energiaDormida = 0;
        estadoActual = EstadoApp::JUGANDO_DORMIR;
        break;
    case OpcionMenu::DUCHA:
        espumaHasta = 0;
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
        estadoActual = EstadoApp::JUGANDO_PELOTA;
        break;
    case OpcionMenu::LABERINTO:
        if (!semillaPuesta) {
            std::srand(HAL_GetTick() ^ (SysTick->VAL << 8));
            semillaPuesta = true;
        }
        juegoLaberinto.reiniciar();
        labCeroX = inclinacionX.leer();
        labCeroY = inclinacionY.leer();
        estadoActual = EstadoApp::JUGANDO_LABERINTO;
        break;
    default:
        break;
    }
    olvidarBotones();
}

// [NUEVO] Estadísticas de cualquier especie (la actual está en miMascota)
static Mascota& mascotaDe(uint8_t e) {
    return (e == Pokedex::datos().actual) ? miMascota : otrasMascotas[e];
}
// [NUEVO] Especies que tienes y siguen vivas (bit e). Esas no salen de huevos.
static uint32_t especiesVivas() {
    uint32_t m = 0;
    for (uint8_t e = 0; e < NUM_ESPECIES; ++e)
        if (Pokedex::estaDesbloqueada(e) && mascotaDe(e).obtenerEstado() != EstadoMascota::MUERTO)
            m |= (1ul << e);
    return m;
}

// [NUEVO] Si la mascota cumple las condiciones, consigue un huevo (con cartel).
// Si han muerto todas y no tienes huevo, te regala uno para poder seguir.
static bool comprobarHuevo() {
    bool conseguido = false;
    if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
        if (especiesVivas() == 0) conseguido = Pokedex::huevoDeRescate(0);
    }
    else {
        conseguido = Pokedex::comprobarHuevo(miMascota, especiesVivas());
    }
    if (conseguido) {
        vibrar(250);
        dibujarCartel(Dibujo::frame(), "HAS CONSEGUIDO", "UN HUEVO!", Paleta::STAT_MORADO);
        Dibujo::mostrar();
        esperarConVentana(1800);
        necesitaRedibujar = true;
    }
    return conseguido;
}

// [NUEVO] Al nacer: si esa especie había muerto, vuelve a la vida desde cero.
// Si tu mascota actual está muerta, pasas a jugar con la que acaba de nacer.
static void alNacer(uint8_t nace, bool repetida) {
    vibrar(300);
    especieNacida = nace;
    nacidaRepetida = repetida;
    if (repetida) mascotaDe(nace) = Mascota(6.5f, 100, 50, 40, 50);
    if (miMascota.obtenerEstado() == EstadoMascota::MUERTO && nace != Pokedex::datos().actual)
        cambiarPersonaje(nace);
}

// [UNIFICADO] Se llama una vez, desde setup() de juego.cpp
extern "C" void App_Iniciar(void) {
    // [NUEVO] Pokédex: carga la partida de la flash y el personaje elegido
    Pokedex::iniciar();
    for (int e = 0; e < NUM_ESPECIES; ++e) otrasMascotas[e] = Mascota(6.5f, 100, 50, 40, 50);

    // [LDR] Arranca directamente en modo dia o noche segun la luz actual del sensor
    ultimoModoNoche = ldrEsNoche();
    Dibujo::fijarModoNoche(ultimoModoNoche);
    pantallaFijarRetroiluminacion(ultimoModoNoche ? 75 : 100);

    ultimoFotograma = HAL_GetTick();
    estadoActual = EstadoApp::PANTALLA_INICIO;
    necesitaRedibujar = true;
    // [NUEVO] Partida nueva: lo primero es ponerle nombre al perro
    if (!Pokedex::tieneNombre(Pokedex::datos().actual)) {
        especieNombre = Pokedex::datos().actual;
        estadoActual = EstadoApp::PONER_NOMBRE;
    }
    olvidarBotones();
}

// [UNIFICADO] Un fotograma del juego: lee los botones, avanza lo que toque segun el tiempo que ha pasado,
// dibuja y vuelve. loop() de juego.cpp lo llama una y otra vez (antes era el cuerpo de un while infinito).
extern "C" void App_Fotograma(void) {
    // [LDR] Muestrea la luz ambiental de forma no bloqueante (cada 150 ms)
    ldrActualizar();

    // [UNIFICADO] Mientras se ve un cartel no se hace nada (ver esperarConVentana)
    if (enPausa) {
        if (static_cast<int32_t>(HAL_GetTick() - finPausa) < 0) {
            esperar(20);
            return;
        }
        enPausa = false;
        Dibujo::congelar(false);
        necesitaRedibujar = true;
        olvidarBotones();
        ultimoFotograma = HAL_GetTick();   // el tiempo del cartel no cuenta para el movimiento
    }

    inicioFotograma = HAL_GetTick();
    dtMs = msDesdeUltimaVez(ultimoFotograma);
    leerBotones();

    // [LDR] Si cambio el ciclo dia <-> noche, actualiza la interfaz y fuerza redibujo inmediato
    const bool nocheAhora = ldrEsNoche();
    if (nocheAhora != ultimoModoNoche) {
        ultimoModoNoche = nocheAhora;
        Dibujo::fijarModoNoche(nocheAhora);
        pantallaFijarRetroiluminacion(nocheAhora ? 75 : 100);
        necesitaRedibujar = true;
    }

    // [NUEVO] Efectos de los venenos de la cocina (van bajando la energía poco a poco)
    Efectos::actualizar(miMascota, HAL_GetTick());

    // [NUEVO] Pasos del sensor (acelerometro IMU): abren el huevo y mueven en el laberinto
    const uint16_t pasosNuevosSensor = pasosDelSensor();
    if (pasosNuevosSensor > 0) {
        uint8_t e = Pokedex::datos().especieHuevo;
        bool repetida = Pokedex::estaDesbloqueada(e);
        uint8_t nace = Pokedex::sumarPasos(pasosNuevosSensor);
        if (nace != SIN_ESPECIE) alNacer(nace, repetida);
        if (estadoActual == EstadoApp::HUEVO) {
            ultimoTambaleo = HAL_GetTick();
            necesitaRedibujar = true;
        }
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
        if (pulsoIzq) {
            opcionPrincipal = (opcionPrincipal + numOpciones - 1) % numOpciones;
            necesitaRedibujar = true;
        }
        if (pulsoDer) {
            opcionPrincipal = (opcionPrincipal + 1) % numOpciones;
            necesitaRedibujar = true;
        }
        if (necesitaRedibujar) {
            dibujarPantallaInicio(Dibujo::frame(), miMascota,
                static_cast<OpcionPrincipal>(opcionPrincipal));
            Dibujo::mostrar();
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
            dibujarMenuEstadisticas(Dibujo::frame(), miMascota);
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }

        if (pulsoIntro && miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
            olvidarBotones();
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
        OpcionMenu opciones[9];
        int numOpciones = construirMenuJuegos(miMascota, opciones);
        if (cursorMenu >= numOpciones) { cursorMenu = 0; necesitaRedibujar = true; }

        // [STM32] IZQ/DER mueven el cursor (en el PC no hacía falta)
        if (pulsoIzq) {
            cursorMenu = (cursorMenu == 0) ? numOpciones - 1 : cursorMenu - 1;
            necesitaRedibujar = true;
        }
        if (pulsoDer) {
            cursorMenu = (cursorMenu + 1) % numOpciones;
            necesitaRedibujar = true;
        }

        if (necesitaRedibujar) {
            dibujarMenuJuegos(Dibujo::frame(), miMascota, cursorMenu);
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }

        // [STM32] CENTRO corto sobre una opción = la tecla de ese juego
        OpcionMenu elegida = opciones[cursorMenu];
        bool pulsoC = pulsoIntro && elegida == OpcionMenu::COCINA;
        bool pulsoD = pulsoIntro && elegida == OpcionMenu::DUCHA;
        bool pulsoT = pulsoIntro && elegida == OpcionMenu::TOQUES;
        bool pulsoM = pulsoIntro && elegida == OpcionMenu::MEMORIA;
        bool pulsoP = pulsoIntro && elegida == OpcionMenu::PELOTA;
        bool pulsoL = pulsoIntro && elegida == OpcionMenu::LABERINTO;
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
            else if (pulsoIntro && elegida == OpcionMenu::DORMIR) {
                if (puedeDormirAhora(miMascota)) {
                    elegido = OpcionMenu::DORMIR;
                }
                else {
                    dibujarMenuJuegos(Dibujo::frame(), miMascota, cursorMenu);
                    if (Dibujo::esModoNoche()) {
                        dibujarCartel(Dibujo::frame(), "NO TIENE SUENO!", "SOLO SI ENE<90", Paleta::AZUL_NOCHE);
                    }
                    else {
                        dibujarCartel(Dibujo::frame(), "ES DE DIA!", "SOLO SI ENE<10", Paleta::AZUL_NOCHE);
                    }
                    Dibujo::mostrar();
                    esperarConVentana(1500);
                    necesitaRedibujar = true;
                }
            }
            else if (pulsoT && !miMascota.estaEnferma()) elegido = OpcionMenu::TOQUES;
            else if (pulsoM && !miMascota.estaEnferma()) elegido = OpcionMenu::MEMORIA;
            else if (pulsoE && miMascota.estaEnferma()) elegido = OpcionMenu::ENFERMERIA;
            else if (pulsoP && !miMascota.estaEnferma()) elegido = OpcionMenu::PELOTA;
            else if (pulsoL && !miMascota.estaEnferma()) elegido = OpcionMenu::LABERINTO;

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
            dibujarPantallaControles(Dibujo::frame(), juegoPendiente);
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }
        if (pulsoIntro) {
            if (juegoPendiente == OpcionMenu::DORMIR && !puedeDormirAhora(miMascota)) {
                dibujarPantallaControles(Dibujo::frame(), juegoPendiente);
                if (Dibujo::esModoNoche()) {
                    dibujarCartel(Dibujo::frame(), "NO TIENE SUENO!", "SOLO SI ENE<90", Paleta::AZUL_NOCHE);
                }
                else {
                    dibujarCartel(Dibujo::frame(), "ES DE DIA!", "SOLO SI ENE<10", Paleta::AZUL_NOCHE);
                }
                Dibujo::mostrar();
                esperarConVentana(1500);
                estadoActual = EstadoApp::MENU_JUEGOS;
                necesitaRedibujar = true;
            }
            else {
                empezarJuego(juegoPendiente);
            }
        }
        else if (pulsoEsc) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(30);
    }
    // [NUEVO] POKÉDEX (desde aquí también se cambia de personaje)
    else if (estadoActual == EstadoApp::POKEDEX) {
        if (pulsoIzq) {
            cursorPokedex = (cursorPokedex + NUM_ESPECIES - 1) % NUM_ESPECIES;
            necesitaRedibujar = true;
        }
        if (pulsoDer) {
            cursorPokedex = (cursorPokedex + 1) % NUM_ESPECIES;
            necesitaRedibujar = true;
        }
        if (pulsoIntro && Pokedex::estaDesbloqueada(static_cast<uint8_t>(cursorPokedex))
            && cursorPokedex != Pokedex::datos().actual
            && mascotaDe(static_cast<uint8_t>(cursorPokedex)).obtenerEstado() != EstadoMascota::MUERTO) {   // [NUEVO] muertas no
            cambiarPersonaje(static_cast<uint8_t>(cursorPokedex));
            dibujarPokedex(Dibujo::frame(), cursorPokedex, ~especiesVivas());
            dibujarCartel(Dibujo::frame(), "AHORA JUEGAS CON", Pokedex::nombreDe(Pokedex::datos().actual), Paleta::VERDE_OSC);
            Dibujo::mostrar();
            esperarConVentana(1200);
            estadoActual = EstadoApp::PANTALLA_INICIO;
            necesitaRedibujar = true;
        }
        // [NUEVO] Elegir uno muerto: aviso y no se cambia
        else if (pulsoIntro && Pokedex::estaDesbloqueada(static_cast<uint8_t>(cursorPokedex))
            && mascotaDe(static_cast<uint8_t>(cursorPokedex)).obtenerEstado() == EstadoMascota::MUERTO) {
            dibujarPokedex(Dibujo::frame(), cursorPokedex, ~especiesVivas());
            dibujarCartel(Dibujo::frame(), "ESTA MUERTO!", "ELIGE OTRO", Paleta::STAT_ROJO);
            Dibujo::mostrar();
            esperarConVentana(1200);
            olvidarBotones();
            necesitaRedibujar = true;
        }
        else if (pulsoEsc) {
            estadoActual = EstadoApp::PANTALLA_INICIO;
            necesitaRedibujar = true;
        }
        if (necesitaRedibujar && estadoActual != EstadoApp::PANTALLA_INICIO) {
            dibujarPokedex(Dibujo::frame(), cursorPokedex, ~especiesVivas());
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }
        esperarFotograma(30);
    }
    // [NUEVO] HUEVO
    else if (estadoActual == EstadoApp::HUEVO) {
        // Tambaleo cada medio segundo mientras se anda
        // [UNIFICADO] Al dar un paso el huevo se tambalea medio segundo (animacionIdaYVuelta de Guillermo)
        int tambaleo = 0;
        if (HAL_GetTick() - ultimoTambaleo < 500) {
            tambaleo = animacionInterpolar(-2, 2, animacionIdaYVuelta(HAL_GetTick() - ultimoTambaleo, 60, 0));
            necesitaRedibujar = true;
        }
        else if (ultimoTambaleo != 0) {
            ultimoTambaleo = 0;            // acaba quieto en el centro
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
            ultimoTambaleo = HAL_GetTick();
            necesitaRedibujar = true;
        }
        else if (pulsoEsc) {
            estadoActual = EstadoApp::PANTALLA_INICIO;
            necesitaRedibujar = true;
        }
        if (necesitaRedibujar && estadoActual == EstadoApp::HUEVO) {
            dibujarPantallaHuevo(Dibujo::frame(), miMascota, tambaleo);
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }
        esperarFotograma(30);
    }
    // [NUEVO] NACIMIENTO
    else if (estadoActual == EstadoApp::NACIMIENTO) {
        if (necesitaRedibujar) {
            dibujarNacimiento(Dibujo::frame(), especieNacida, nacidaRepetida);
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }
        if (pulsoIntro || pulsoEsc) {
            // [NUEVO] Después de nacer, se le pone nombre
            especieNombre = especieNacida;
            for (int i = 0; i <= MAX_LETRAS_NOMBRE; ++i) nombreNuevo[i] = 0;
            posNombre = 0; letraNombre = 0;
            especieNacida = SIN_ESPECIE;
            olvidarBotones();
            estadoActual = EstadoApp::PONER_NOMBRE;
            necesitaRedibujar = true;
        }
        esperarFotograma(30);
    }
    // [NUEVO] PONER NOMBRE: I/D cambian la letra, C corto la confirma,
    // mantener C termina. La letra '<' borra la última.
    else if (estadoActual == EstadoApp::PONER_NOMBRE) {
        if (pulsoIzq) letraNombre = (letraNombre + NUM_LETRAS_NOMBRE - 1) % NUM_LETRAS_NOMBRE;
        if (pulsoDer)   letraNombre = (letraNombre + 1) % NUM_LETRAS_NOMBRE;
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
            dibujarCartel(Dibujo::frame(), "SE LLAMA", Pokedex::nombreDe(especieNombre), Paleta::STAT_FEL);
            Dibujo::mostrar();
            esperarConVentana(1300);
            olvidarBotones();
            estadoActual = EstadoApp::PANTALLA_INICIO;
            necesitaRedibujar = true;
        }
        else {
            dibujarPonerNombre(Dibujo::frame(), especieNombre, nombreNuevo, posNombre, letraNombre, HAL_GetTick());
            Dibujo::mostrar();
        }
        esperarFotograma(30);
    }
    // 4. DUCHA
    else if (estadoActual == EstadoApp::JUGANDO_DUCHA) {
        if (pulsoIntro) {
            // [NUEVO] Si estaba sucia, ducharse la pone contenta
            if (miMascota.obtenerSuciedad() > 0) miMascota.registrarJuego(2, 0);
            miMascota.limpiar(10);
            espumaHasta = HAL_GetTick() + 200;   // [UNIFICADO] la espuma se ve 200 ms
            necesitaRedibujar = true;
        }
        else if (pulsoEsc) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
            return;
        }

        bool hayEspuma = static_cast<int32_t>(espumaHasta - HAL_GetTick()) > 0;
        static bool habiaEspuma = false;
        if (hayEspuma != habiaEspuma) {   // se redibuja al aparecer y al irse la espuma
            habiaEspuma = hayEspuma;
            necesitaRedibujar = true;
        }

        if (necesitaRedibujar) {
            dibujarPantallaDucha(Dibujo::frame(), miMascota, hayEspuma);
            Dibujo::mostrar();
            necesitaRedibujar = false;
        }
        esperarFotograma(30);
    }
    // 5. COCINA
    else if (estadoActual == EstadoApp::JUGANDO_COCINA) {
        bool izq = mantieneIzq;
        bool der = mantieneDer;
        bool salir = pulsoEsc;

        // [NUEVO] Congelada por el hielo: no se puede mover
        if (Efectos::congelada(HAL_GetTick())) { izq = false; der = false; }

        int deltaComida = juegoCocina.actualizar(izq, der, dtMs);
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

        dibujarJuegoCocina(Dibujo::frame(), juegoCocina, miMascota,
            cocinaDesobediente, dirMov, fasePasos());
        Dibujo::mostrar();

        if (salir) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
            grafico::rectanguloRelleno(Dibujo::frame(), 10, 68, 108, 24, Paleta::ROJO);
            grafico::texto(Dibujo::frame(), "HAS MUERTO!", 24, 77, Paleta::BLANCO, 1);
            Dibujo::mostrar();
            esperarConVentana(1500);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (!cocinaDesobediente && miMascota.obtenerComida() >= 100) {
            grafico::rectanguloRelleno(Dibujo::frame(), 10, 68, 108, 24, Paleta::VERDE_OSC);
            grafico::texto(Dibujo::frame(), "SATISFECHA!", 22, 77, Paleta::BLANCO, 1);
            Dibujo::mostrar();
            esperarConVentana(1200);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(15);   // [UNIFICADO] mas fotogramas = pasos de 1-2 px (el movimiento va por tiempo)
    }
    // 6. TOQUES
    else if (estadoActual == EstadoApp::JUGANDO_TOQUES) {
        bool izq = pulsoIzq;
        bool salir = pulsoEsc;

        bool terminado = juegoToques.actualizar(dtMs, izq);
        if (terminado) {
            miMascota.registrarJuego(juegoToques.obtenerFelicidadGanada(),
                juegoToques.obtenerEnergiaGastada());
        }

        dibujarJuegoToques(Dibujo::frame(), juegoToques, miMascota);
        Dibujo::mostrar();

        if (salir) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (terminado) {
            esperarConVentana(1800);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(15);
    }
    // 7. MEMORIA (SECUENCIA)
    else if (estadoActual == EstadoApp::JUGANDO_SECUENCIA) {
        bool izq = pulsoIzq;
        bool cen = pulsoCen;
        bool der = pulsoDer;
        bool salir = pulsoEsc;

        bool terminado = juegoSecuencia.actualizar(dtMs, izq, cen, der);
        if (terminado) {
            miMascota.registrarJuego(juegoSecuencia.obtenerFelicidadGanada(),
                juegoSecuencia.obtenerEnergiaGastada());
        }

        dibujarJuegoSecuencia(Dibujo::frame(), juegoSecuencia);
        Dibujo::mostrar();

        if (salir) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (terminado) {
            esperarConVentana(1800);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(15);
    }
    // 8. ENFERMERÍA
    else if (estadoActual == EstadoApp::JUGANDO_ENFERMERIA) {
        bool izq = pulsoIzq;
        bool cen = pulsoCen;
        bool der = pulsoDer;
        bool salir = pulsoEsc;

        bool terminado = juegoEnfermeria.actualizar(izq, cen, der);
        if (terminado) {
            if (juegoEnfermeria.haCurado()) miMascota.aplicarMedicina();
            miMascota.registrarJuego(juegoEnfermeria.obtenerFelicidadGanada(),
                juegoEnfermeria.obtenerEnergiaGastada());
        }

        dibujarJuegoEnfermeria(Dibujo::frame(), juegoEnfermeria, miMascota);
        Dibujo::mostrar();

        if (salir) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (terminado) {
            esperarConVentana(1800);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(15);
    }
    // 9. PELOTA
    else if (estadoActual == EstadoApp::JUGANDO_PELOTA) {
        bool izq = mantieneIzq;
        bool der = mantieneDer;
        bool salir = pulsoEsc;

        bool terminado = juegoPelota.actualizar(izq, der, dtMs);

        int dirMov = (der ? 1 : 0) - (izq ? 1 : 0);

        dibujarJuegoPelota(Dibujo::frame(), juegoPelota, miMascota, dirMov, fasePasos());
        Dibujo::mostrar();

        if (salir) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (terminado) {
            miMascota.registrarJuego(juegoPelota.obtenerFelicidadGanada(),
                juegoPelota.obtenerEnergiaGastada());
            grafico::rectanguloRelleno(Dibujo::frame(), 10, 66, 108, 28, Paleta::NEGRO);
            grafico::rectangulo(Dibujo::frame(), 10, 66, 108, 28, Paleta::BLANCO);
            char msg[32];
            std::snprintf(msg, sizeof(msg), "FIN! TOQUES:%u", static_cast<unsigned>(juegoPelota.obtenerPuntuacion()));
            grafico::texto(Dibujo::frame(), msg, 18, 76, Paleta::AMARILLO, 1);
            Dibujo::mostrar();
            esperarConVentana(1500);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(15);   // [UNIFICADO] mas fotogramas = pasos de 1-2 px (el movimiento va por tiempo)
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
        dibujarJuegoDormir(Dibujo::frame(), miMascota, ahora, energiaDormida);
        Dibujo::mostrar();

        if (pulsoIntro || pulsoEsc) {
            // 1 de felicidad por cada 5 de energía recuperada (máx 20), y 1 por dormir
            int fel = 1 + energiaDormida / 5;
            if (fel > 20) fel = 20;
            miMascota.registrarJuego(fel, 0);
            char l2[24];
            std::snprintf(l2, sizeof(l2), "ENE +%d  FEL +%d", energiaDormida, fel);
            dibujarCartel(Dibujo::frame(), "BUENOS DIAS!", l2, Paleta::AZUL);
            Dibujo::mostrar();
            esperarConVentana(1500);
            olvidarBotones();
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(50);
    }
    // 10. CORRER
    else if (estadoActual == EstadoApp::JUGANDO_CORRER) {
        bool saltar = mantieneCen;   // [STM32] antes ESPACIO
        bool salir = pulsoEsc;

        if (salir) {
            // [NUEVO] Felicidad por los obstáculos pasados (también si sales antes)
            uint32_t p = juegoCorrer.obtenerPuntuacion();
            if (p > 0) miMascota.registrarJuego(p * 2 > 30 ? 30 : static_cast<int>(p * 2), 0);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
            return;
        }

        bool saltoRealizado = juegoCorrer.actualizar(saltar, dtMs);
        if (saltoRealizado) miMascota.registrarSalto();

        dibujarJuegoCorrer(Dibujo::frame(), juegoCorrer, miMascota, fasePasos());
        Dibujo::mostrar();

        if (miMascota.obtenerEstado() == EstadoMascota::MUERTO ||
            miMascota.obtenerSuciedad() >= 90 ||
            juegoCorrer.esFinJuego()) {
            grafico::rectanguloRelleno(Dibujo::frame(), 10, 66, 108, 28, Paleta::NEGRO);
            grafico::rectangulo(Dibujo::frame(), 10, 66, 108, 28, Paleta::ROJO);
            if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                grafico::texto(Dibujo::frame(), "HAS MUERTO!", 24, 76, Paleta::ROJO, 1);
            }
            else if (miMascota.obtenerSuciedad() >= 90) {
                grafico::texto(Dibujo::frame(), "MUY SUCIA!", 22, 76, Paleta::AMARILLO, 1);
            }
            else {
                // [NUEVO] Felicidad: 2 por jugar + 2 por obstáculo (máx 30)
                uint32_t p = juegoCorrer.obtenerPuntuacion();
                miMascota.registrarJuego(2 + p * 2 > 30 ? 30 : static_cast<int>(2 + p * 2), 0);
                char msg[32];
                std::snprintf(msg, sizeof(msg), "GAME OVER: %u", static_cast<unsigned>(juegoCorrer.obtenerPuntuacion()));
                grafico::texto(Dibujo::frame(), msg, 20, 76, Paleta::BLANCO, 1);
            }
            Dibujo::mostrar();
            esperarConVentana(1500);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(15);   // [UNIFICADO] mas fotogramas = pasos de 1-2 px (el movimiento va por tiempo)
    }
    // 11. LABERINTO CON IMU (20..70 pasos, dificultad aleatoria, +1 FEL/paso, -0.5 ENE/paso con regeneracion por comida)
    else if (estadoActual == EstadoApp::JUGANDO_LABERINTO) {
        const bool hayImu = imuOk.leer();
        const bool salir = pulsoEsc;

        if (salir) {
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
            return;
        }

        // Con IMU activa, pulsar CENTRO corto solo recalibra el 0 de inclinacion (NUNCA mueve la mascota)
        if (hayImu && pulsoIntro) {
            labCeroX = inclinacionX.leer();
            labCeroY = inclinacionY.leer();
        }

        const float dx = inclinacionX.leer() - labCeroX;
        const float dy = inclinacionY.leer() - labCeroY;
        juegoLaberinto.actualizar(hayImu, pasosNuevosSensor, dx, dy);

        dibujarJuegoLaberinto(Dibujo::frame(), juegoLaberinto, miMascota, hayImu, HAL_GetTick());
        Dibujo::mostrar();

        if (juegoLaberinto.haGanado()) {
            vibrar(200);
            const int pasos = juegoLaberinto.obtenerPasosDados();
            const int eneGastada = pasos / 2;
            const int eneRegen = miMascota.registrarLaberinto(pasos);

            if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                dibujarCartel(Dibujo::frame(), "HAS MUERTO!", "SIN ENERGIA", Paleta::ROJO);
            }
            else {
                char l1[24], l2[24];
                std::snprintf(l1, sizeof(l1), "SALISTE! %d PAS", pasos);
                if (eneRegen > 0) {
                    std::snprintf(l2, sizeof(l2), "F+%d E-%d R+%d", pasos, eneGastada, eneRegen);
                }
                else {
                    std::snprintf(l2, sizeof(l2), "FEL+%d ENE-%d", pasos, eneGastada);
                }
                dibujarCartel(Dibujo::frame(), l1, l2, Paleta::VERDE_OSC);
            }
            Dibujo::mostrar();
            esperarConVentana(2000);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        else if (juegoLaberinto.haPerdido()) {
            dibujarCartel(Dibujo::frame(), "LIMITE 70 PASOS", "NO SALISTE!", Paleta::STAT_ROJO);
            Dibujo::mostrar();
            esperarConVentana(1800);
            estadoActual = EstadoApp::MENU_JUEGOS;
            necesitaRedibujar = true;
        }
        esperarFotograma(20);
    }
}
