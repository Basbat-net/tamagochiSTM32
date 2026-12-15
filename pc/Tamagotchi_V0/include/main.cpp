#include <iostream>
#include <iomanip>
#include <conio.h>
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

enum class EstadoApp {
    PANTALLA_PRINCIPAL,
    JUGANDO_CORRER,
    JUGANDO_DUCHA,
    JUGANDO_COCINA,
    JUGANDO_TOQUES,     
    JUGANDO_SECUENCIA,  
    JUGANDO_ENFERMERIA,
    JUGANDO_PELOTA,
    SALIR
};

void limpiarBufferTeclado() {
    while (_kbhit()) {
        _getch();
    }
}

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

void dibujarPantallaPrincipal(const Mascota& mascota) {
    std::cout << "\033[2J\033[H";
    std::cout << "========================================\n";
    std::cout << "          MI TAMAGOTCHI STM32           \n";
    std::cout << "========================================\n\n";

    std::cout << "  Estado:     " << mascota.obtenerNombreEstado() << "\n";
    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        std::cout << "  Causa:      " << mascota.obtenerCausaMuerte() << "\n";
    }
    std::cout << "  Peso:       " << std::fixed << std::setprecision(2) << mascota.obtenerPeso() << " kg\n";
    std::cout << "  Comida:     " << mascota.obtenerComida() << " / 100\n";
    std::cout << "  Felicidad:  " << mascota.obtenerFelicidad() << " / 100\n";
    std::cout << "  Energia:    " << mascota.obtenerEnergia() << " / 100\n";
    std::cout << "  Suciedad:   " << mascota.obtenerSuciedad() << " / 100\n";
    std::cout << "  Venenos:    " << mascota.obtenerVenenos() << "  (enferma con "       
              << Mascota::VENENOS_ENFERMEDAD_LEVE << ", muere con " << Mascota::VENENOS_MORTAL << ")\n\n";

    std::cout << "----------------------------------------\n";
    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        std::cout << "  Tu mascota ha muerto... [ESC] Salir\n";
    }
    else {
        
        if (mascota.estaEnferma()) {
            std::cout << "  (x_x) ESTA ENFERMA! Necesita " << mascota.obtenerDosisPendientes()
                      << " dosis de medicina\n";
            std::cout << "  [E]     ENFERMERIA: preparar la medicina\n";
            std::cout << "  [X]     No puede jugar hasta que se cure\n";
        }
        else if (mascota.obtenerSuciedad() >= 90) {
            std::cout << "  [X] Demasiado sucia (>=90), se niega a correr\n";
        }
        else {
            std::cout << "  [INTRO] Jugar a Correr y Saltar\n";
        }
        std::cout << "  [C]     Ir a la Cocina (Alimentar)\n";
        std::cout << "  [D]     Duchar a la mascota\n";
        if (!mascota.estaEnferma()) {                                  
            std::cout << "  [T]     Juego de toques (reaccion)\n";     
            std::cout << "  [M]     Juego de memoria (secuencia)\n";   
            std::cout << "  [P]     Juego de la pelota (cabeza)\n";
        }
        std::cout << "  [ESC]   Salir\n";
    }
    std::cout << "========================================\n";
}

void dibujarPantallaDucha(const Mascota& mascota) {
    std::cout << "\033[2J\033[H";
    std::cout << "========================================\n";
    std::cout << "           MINIJUEGO: DUCHA             \n";
    std::cout << "========================================\n\n";

    std::cout << "              .  *  .  *  .\n";
    std::cout << "               \\ | / \\ | /\n";
    std::cout << "                  ( @ )\n\n";

    int llenos = mascota.obtenerSuciedad() / 10;
    std::cout << "  Suciedad: [";
    for (int i = 0; i < 10; ++i) {
        std::cout << (i < llenos ? '#' : '.');
    }
    std::cout << "] " << mascota.obtenerSuciedad() << " / 100\n\n";

    if (mascota.obtenerSuciedad() == 0) {
        std::cout << "  Esta reluciente!\n\n";
    }

    std::cout << "----------------------------------------\n";
    std::cout << "  [INTRO] Enjabonar (-10 suciedad)\n";
    std::cout << "  [ESC]   Volver al menu principal\n";
    std::cout << "========================================\n";
}

void dibujarJuegoCorrer(const JuegoCorrer& juego, const Mascota& mascota) {
    const int ANCHO = 64;
    const int ALTO = 16;
    char pantalla[ALTO][ANCHO + 1];

    for (int y = 0; y < ALTO; ++y) {
        for (int x = 0; x < ANCHO; ++x) {
            pantalla[y][x] = (y == JuegoCorrer::SUELO_Y / 4) ? '_' : ' ';
        }
        pantalla[y][ANCHO] = '\0';
    }

    Entidad m = juego.obtenerMascota();
    int mx = static_cast<int>(m.x) / 2;
    int my = static_cast<int>(m.y) / 4;
    if (mx >= 0 && mx < ANCHO && my >= 0 && my < ALTO) pantalla[my][mx] = '@';

    Entidad o = juego.obtenerObstaculo();
    int ox = static_cast<int>(o.x) / 2;
    int oy = static_cast<int>(o.y) / 4;
    if (ox >= 0 && ox < ANCHO && oy >= 0 && oy < ALTO) pantalla[oy][ox] = '#';

    std::cout << "\033[H";
    std::cout << "=== CORRER ===  Puntos: " << std::setw(3) << juego.obtenerPuntuacion()
        << "  [ESPACIO Saltar]  [ESC Salir]\n";
    std::cout << "Energia: " << std::setw(3) << mascota.obtenerEnergia()
        << " | Comida: " << std::setw(3) << mascota.obtenerComida()
        << " | Suciedad: " << std::setw(3) << mascota.obtenerSuciedad()
        << " | Peso: " << std::fixed << std::setprecision(2) << mascota.obtenerPeso() << " kg   \n";

    for (int y = 0; y < ALTO; ++y) {
        std::cout << pantalla[y] << '\n';
    }
}

void dibujarJuegoCocina(const JuegoCocina& cocina, const Mascota& mascota, bool modoDesobediente) {
    const int ANCHO = 64;
    const int ALTO = 16;
    char pantalla[ALTO][ANCHO + 1];

    for (int y = 0; y < ALTO; ++y) {
        for (int x = 0; x < ANCHO; ++x) {
            pantalla[y][x] = (y == ALTO - 1) ? '=' : ' ';
        }
        pantalla[y][ANCHO] = '\0';
    }

    const ObjetoCocina* objetos = cocina.obtenerObjetos();
    for (int i = 0; i < JuegoCocina::MAX_OBJETOS; ++i) {
        if (!objetos[i].activo) continue;
        int ox = static_cast<int>(objetos[i].x) / 2;
        int oy = static_cast<int>(objetos[i].y) / 4;
        if (ox >= 0 && ox < ANCHO && oy >= 0 && oy < ALTO - 1) {
            pantalla[oy][ox] = objetos[i].esVeneno ? '%' : '$';
        }
    }

    int mx = static_cast<int>(cocina.obtenerMascotaX()) / 2;
    int my = static_cast<int>(cocina.obtenerMascotaY()) / 4;
    if (my >= 0 && my < ALTO - 1) {
        if (mx >= 0 && mx < ANCHO) pantalla[my][mx] = '<';
        if (mx + 1 >= 0 && mx + 1 < ANCHO) pantalla[my][mx + 1] = '@';
        if (mx + 2 >= 0 && mx + 2 < ANCHO) pantalla[my][mx + 2] = '>';
    }

    std::cout << "\033[H";
    std::cout << "=== COCINA ===  [<- / -> Mover]  [ESC Salir]  ($)+10  (%)-10\n";
    std::cout << "Comida: " << std::setw(3) << mascota.obtenerComida()
        << (modoDesobediente ? "/250" : "/100")
        << " | Suciedad: " << std::setw(3) << mascota.obtenerSuciedad() << "/100"
        << " | Peso: " << std::fixed << std::setprecision(2) << mascota.obtenerPeso() << " kg   \n";

    if (modoDesobediente) {
        std::cout << "[!] HAMBRE EXTREMA: No se detendra en 100! Pulsa ESC para evitar empache!\n";
    }
    else {
        std::cout << "                                                                        \n";
    }

    for (int y = 0; y < ALTO; ++y) {
        std::cout << pantalla[y] << '\n';
    }
}

void dibujarJuegoToques(const JuegoToques& juego, const Mascota& mascota) {
    std::cout << "\033[H";
    std::cout << "========================================\n";
    std::cout << "      MINIJUEGO: TOQUES (REACCION)      \n";
    std::cout << "========================================\n";
    std::cout << "  [<-] Boton IZQUIERDO     [ESC] Salir   \n\n";
    std::cout << "  Record: " << std::setw(3) << juego.obtenerRecord()
              << "    Energia: " << std::setw(3) << mascota.obtenerEnergia() << "      \n\n";

    switch (juego.obtenerFase()) {
    case FaseToques::PREPARADO:
        std::cout << "  Preparados... " << static_cast<int>(juego.obtenerSegundosRestantes())
                  << "                         \n\n";
        std::cout << "  Cuando empiece, pulsa [<-] lo mas rapido   \n";
        std::cout << "  que puedas durante 3 segundos!             \n";
        break;

    case FaseToques::JUGANDO: {
        int llenos = juego.obtenerPorcentajeRestante() / 5;   // barra de 20
        std::cout << "  YA! Tiempo: [";
        for (int i = 0; i < 20; ++i) std::cout << (i < llenos ? '#' : '.');
        std::cout << "]           \n\n";
        std::cout << "  TOQUES: " << std::setw(3) << juego.obtenerToques()
                  << "                                \n";
        std::cout << "                                             \n";
        break;
    }

    case FaseToques::FIN:
        std::cout << "  TIEMPO!                                    \n\n";
        std::cout << "  TOQUES: " << std::setw(3) << juego.obtenerToques()
                  << (juego.esNuevoRecord() ? "   *** NUEVO RECORD! ***" : "                       ")
                  << "     \n";
        std::cout << "  Felicidad +" << juego.obtenerFelicidadGanada()
                  << "   Energia -" << juego.obtenerEnergiaGastada() << "                \n";
        break;
    }
}

void dibujarJuegoSecuencia(const JuegoSecuencia& juego) {
    Boton encendido = juego.obtenerBotonIluminado();

    std::cout << "\033[H";
    std::cout << "========================================\n";
    std::cout << "     MINIJUEGO: MEMORIA (SECUENCIA)     \n";
    std::cout << "========================================\n";
    std::cout << "  [<-] I    [v] C    [->] D    [ESC] Salir\n\n";
    std::cout << "  Ronda: " << std::setw(2) << (juego.obtenerPuntuacion() + 1)
              << "  (" << std::setw(2) << static_cast<int>(juego.obtenerLongitud()) << " pasos)"
              << "   Record: " << std::setw(2) << juego.obtenerRecord() << "     \n\n";

    // Tres "botones" dibujados; el encendido se rellena con #
    const Boton botones[3] = { Boton::IZQUIERDO, Boton::CENTRO, Boton::DERECHO };
    std::cout << "    ";
    for (int i = 0; i < 3; ++i) std::cout << "+-------+   ";
    std::cout << "\n    ";
    for (int i = 0; i < 3; ++i) {
        bool on = (botones[i] == encendido);
        std::cout << (on ? "|#######|   " : "|       |   ");
    }
    std::cout << "\n    ";
    for (int i = 0; i < 3; ++i) {
        bool on = (botones[i] == encendido);
        char l = JuegoSecuencia::letraBoton(botones[i]);
        if (on) std::cout << "|## " << l << " ##|   ";
        else    std::cout << "|   " << l << "   |   ";
    }
    std::cout << "\n    ";
    for (int i = 0; i < 3; ++i) {
        bool on = (botones[i] == encendido);
        std::cout << (on ? "|#######|   " : "|       |   ");
    }
    std::cout << "\n    ";
    for (int i = 0; i < 3; ++i) std::cout << "+-------+   ";
    std::cout << "\n\n";

    switch (juego.obtenerFase()) {
    case FaseSecuencia::MOSTRANDO:
        std::cout << "  Observa la secuencia...                    \n";
        std::cout << "                                             \n";
        break;
    case FaseSecuencia::TU_TURNO: {
        std::cout << "  TU TURNO: " << static_cast<int>(juego.obtenerPasoActual()) << " / "
                  << static_cast<int>(juego.obtenerLongitud()) << "                         \n";
        int llenos = juego.obtenerPorcentajeTiempoTurno() / 5;
        std::cout << "  Tiempo: [";
        for (int i = 0; i < 20; ++i) std::cout << (i < llenos ? '#' : '.');
        std::cout << "]           \n";
        break;
    }
    case FaseSecuencia::ACIERTO:
        std::cout << "  BIEN! Siguiente ronda...                   \n";
        std::cout << "                                             \n";
        break;
    case FaseSecuencia::FALLO:
        if (juego.obtenerBotonEsperado() != Boton::NINGUNO) {
            std::cout << "  FALLO! Tocaba: " << JuegoSecuencia::letraBoton(juego.obtenerBotonEsperado())
                      << "                          \n";
        } else {
            std::cout << "  INCREIBLE! Secuencia maxima completada!    \n";
        }
        std::cout << "  Rondas superadas: " << juego.obtenerPuntuacion()
                  << (juego.esNuevoRecord() ? "   *** NUEVO RECORD! ***" : "                       ")
                  << "\n";
        break;
    }
}

void dibujarJuegoEnfermeria(const JuegoEnfermeria& juego, const Mascota& mascota) {
    std::cout << "\033[H";
    std::cout << "==================================================\n";
    std::cout << "        ENFERMERIA: PREPARA LA MEDICINA (x_x)     \n";
    std::cout << "==================================================\n";
    std::cout << "  [<-][->] Mover   [v] Cambiar / Mezclar   [ESC] Salir\n";
    std::cout << "  Dosis que faltan: " << mascota.obtenerDosisPendientes() << "                \n\n";

    std::cout << "  Ingredientes: ";
    for (uint8_t i = 0; i < JuegoEnfermeria::NUM_INGREDIENTES; ++i) {
        std::cout << JuegoEnfermeria::letraIngrediente(i) << "=" << JuegoEnfermeria::nombreIngrediente(i) << "  ";
    }
    std::cout << "\n  Adivina que ingrediente va en cada frasco (3 distintos)\n";
    std::cout << "  Pistas:  OK = en su sitio   ~ = va en otro frasco   x = no va\n\n";

    // Historial de mezclas
    const IntentoFormula* hist = juego.obtenerHistorial();
    for (uint8_t n = 0; n < JuegoEnfermeria::MAX_INTENTOS; ++n) {
        std::cout << "  Mezcla " << static_cast<int>(n + 1) << ":  ";
        if (n < juego.obtenerNumIntentos()) {
            for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
                std::cout << "[" << JuegoEnfermeria::letraIngrediente(hist[n].ingredientes[f]) << "] ";
            }
            std::cout << "  ->  ";
            for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
                std::cout << std::setw(2) << JuegoEnfermeria::textoPista(hist[n].pistas[f]) << "  ";
            }
        }
        else {
            std::cout << "[ ] [ ] [ ]                       ";
        }
        std::cout << "     \n";
    }
    std::cout << "\n";

    // Mezcla que se está preparando, con el cursor
    if (!juego.esFinJuego()) {
        const uint8_t* prop = juego.obtenerPropuesta();
        uint8_t cur = juego.obtenerCursor();
        std::cout << "  Tu formula:  ";
        for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
            std::cout << "[ " << JuegoEnfermeria::letraIngrediente(prop[f]) << " ]  ";
        }
        std::cout << "[MEZCLAR]          \n";
        std::cout << "               ";
        for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
            std::cout << (cur == f ? " ^^^   " : "       ");
        }
        std::cout << (cur == JuegoEnfermeria::POSICION_MEZCLAR ? " ^^^^^^^ " : "         ") << "\n";
        std::cout << "  Frasco seleccionado: ";
        if (cur < JuegoEnfermeria::NUM_FRASCOS) {
            std::cout << JuegoEnfermeria::nombreIngrediente(prop[cur]) << "  ([v] para cambiar)       \n";
        } else {
            std::cout << "MEZCLAR  ([v] para probar la formula)   \n";
        }
    }
    else if (juego.haCurado()) {
        std::cout << "  MEDICINA LISTA! Formula correcta en " << static_cast<int>(juego.obtenerNumIntentos())
                  << (juego.obtenerNumIntentos() == 1 ? " intento" : " intentos") << ".                \n";
        std::cout << "                                                    \n\n";
    }
    else {
        const uint8_t* sol = juego.obtenerFormula();
        std::cout << "  La medicina no ha salido bien... La formula era: ";
        for (uint8_t f = 0; f < JuegoEnfermeria::NUM_FRASCOS; ++f) {
            std::cout << "[" << JuegoEnfermeria::letraIngrediente(sol[f]) << "] ";
        }
        std::cout << "\n  Tu mascota sigue enferma y se ha debilitado (Energia -"
                  << juego.obtenerEnergiaGastada() << ")\n\n";
    }
}

void dibujarJuegoPelota(const JuegoPelota& juego, const Mascota& mascota) {
    const int ANCHO = 64;
    const int ALTO = 16;
    char pantalla[ALTO][ANCHO + 1];

    for (int y = 0; y < ALTO; ++y) {
        for (int x = 0; x < ANCHO; ++x) {
            pantalla[y][x] = (y == ALTO - 1) ? '=' : ' ';
        }
        pantalla[y][ANCHO] = '\0';
    }

    // Dibujar pelota ('O')
    int px = static_cast<int>(juego.obtenerPelotaX()) / 2;
    int py = static_cast<int>(juego.obtenerPelotaY()) / 4;
    if (px >= 0 && px < ANCHO && py >= 0 && py < ALTO - 1) {
        pantalla[py][px] = 'O';
    }

    // Dibujar mascota (<@>)
    int mx = static_cast<int>(juego.obtenerMascotaX()) / 2;
    int my = static_cast<int>(juego.obtenerMascotaY()) / 4;
    if (my >= 0 && my < ALTO - 1) {
        if (mx >= 0 && mx < ANCHO) pantalla[my][mx] = '<';
        if (mx + 1 >= 0 && mx + 1 < ANCHO) pantalla[my][mx + 1] = '@';
        if (mx + 2 >= 0 && mx + 2 < ANCHO) pantalla[my][mx + 2] = '>';
    }

    std::cout << "\033[H";
    std::cout << "=== PELOTA ===  Toques: " << std::setw(3) << juego.obtenerPuntuacion()
        << "  Record: " << std::setw(3) << juego.obtenerRecord()
        << "  [<- / -> Mover]  [ESC Salir]\n";
    std::cout << "Energia: " << std::setw(3) << mascota.obtenerEnergia()
        << " | Felicidad: " << std::setw(3) << mascota.obtenerFelicidad() << "      \n";

    for (int y = 0; y < ALTO; ++y) {
        std::cout << pantalla[y] << '\n';
    }
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    Mascota miMascota(6.5f, 100, 50, 40, 50);
    JuegoCorrer juegoCorrer;
    JuegoCocina juegoCocina;
    JuegoToques juegoToques;         
    JuegoSecuencia juegoSecuencia;   
    JuegoEnfermeria juegoEnfermeria; 
    JuegoPelota juegoPelota;
    
    bool prevIzq = false, prevCentro = false, prevDer = false;
    auto ultimoFotograma = std::chrono::steady_clock::now();
    EstadoApp estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
    bool necesitaRedibujar = true;
    bool cocinaDesobediente = false;

    while (estadoActual != EstadoApp::SALIR) {
        if (estadoActual == EstadoApp::PANTALLA_PRINCIPAL) {
            if (necesitaRedibujar) {
                dibujarPantallaPrincipal(miMascota);
                necesitaRedibujar = false;
            }

            if (_kbhit()) {
                int tecla = _getch();
                if (tecla == 13 && miMascota.obtenerEstado() != EstadoMascota::MUERTO && miMascota.obtenerSuciedad() < 90
                    && !miMascota.estaEnferma()) {   
                    juegoCorrer.reiniciar();
                    std::cout << "\033[2J";
                    estadoActual = EstadoApp::JUGANDO_CORRER;
                }
                else if ((tecla == 'c' || tecla == 'C') && miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
                    if (miMascota.obtenerComida() < 100) {
                        cocinaDesobediente = (miMascota.obtenerComida() == 0);
                        juegoCocina.reiniciar();
                        std::cout << "\033[2J";
                        estadoActual = EstadoApp::JUGANDO_COCINA;
                    }
                }
                else if ((tecla == 'd' || tecla == 'D') && miMascota.obtenerEstado() != EstadoMascota::MUERTO) {
                    estadoActual = EstadoApp::JUGANDO_DUCHA;
                    necesitaRedibujar = true;
                }
               
                else if ((tecla == 't' || tecla == 'T') && miMascota.obtenerEstado() != EstadoMascota::MUERTO && !miMascota.estaEnferma()) {
                    juegoToques.reiniciar();
                    teclaRecienPulsada(VK_LEFT, prevIzq);   
                    ultimoFotograma = std::chrono::steady_clock::now();
                    std::cout << "\033[2J";
                    estadoActual = EstadoApp::JUGANDO_TOQUES;
                }
                else if ((tecla == 'm' || tecla == 'M') && miMascota.obtenerEstado() != EstadoMascota::MUERTO && !miMascota.estaEnferma()) {
                    juegoSecuencia.reiniciar();
                    teclaRecienPulsada(VK_LEFT, prevIzq);
                    teclaRecienPulsada(VK_DOWN, prevCentro);
                    teclaRecienPulsada(VK_RIGHT, prevDer);
                    ultimoFotograma = std::chrono::steady_clock::now();
                    std::cout << "\033[2J";
                    estadoActual = EstadoApp::JUGANDO_SECUENCIA;
                }
               
                else if ((tecla == 'e' || tecla == 'E') && miMascota.estaEnferma()) {
                    juegoEnfermeria.reiniciar();
                    teclaRecienPulsada(VK_LEFT, prevIzq);
                    teclaRecienPulsada(VK_DOWN, prevCentro);
                    teclaRecienPulsada(VK_RIGHT, prevDer);
                    std::cout << "\033[2J";
                    estadoActual = EstadoApp::JUGANDO_ENFERMERIA;
                }
                else if ((tecla == 'p' || tecla == 'P') && miMascota.obtenerEstado() != EstadoMascota::MUERTO && !miMascota.estaEnferma()) {
                    juegoPelota.reiniciar();
                    std::cout << "\033[2J";
                    estadoActual = EstadoApp::JUGANDO_PELOTA;
                }
                else if (tecla == 27) {
                    estadoActual = EstadoApp::SALIR;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        else if (estadoActual == EstadoApp::JUGANDO_DUCHA) {
            if (necesitaRedibujar) {
                dibujarPantallaDucha(miMascota);
                necesitaRedibujar = false;
            }

            if (_kbhit()) {
                int tecla = _getch();
                if (tecla == 13) {
                    miMascota.limpiar(10);
                    necesitaRedibujar = true;
                }
                else if (tecla == 27) {
                    estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                    necesitaRedibujar = true;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        else if (estadoActual == EstadoApp::JUGANDO_COCINA) {
            bool izq = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
            bool der = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
            bool salir = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

            int deltaComida = juegoCocina.actualizar(izq, der);
            if (deltaComida != 0) {
                miMascota.cambiarComida(deltaComida, cocinaDesobediente);
            }

            dibujarJuegoCocina(juegoCocina, miMascota, cocinaDesobediente);

            if (salir) {
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
            }
            else if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                std::cout << "\n--- TU MASCOTA HA MUERTO (" << miMascota.obtenerCausaMuerte() << ") ---\n";
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }
            else if (!cocinaDesobediente && miMascota.obtenerComida() >= 100) {
                std::cout << "\nTu mascota esta satisfecha! Volviendo al menu...\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(1200));
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
        
        else if (estadoActual == EstadoApp::JUGANDO_TOQUES) {
            bool izq = teclaRecienPulsada(VK_LEFT, prevIzq);
            bool salir = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

            bool terminado = juegoToques.actualizar(msDesdeUltimaVez(ultimoFotograma), izq);
            dibujarJuegoToques(juegoToques, miMascota);

            if (salir) {
                
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
            }
            else if (terminado) {
                miMascota.registrarJuego(juegoToques.obtenerFelicidadGanada(),
                                         juegoToques.obtenerEnergiaGastada());
                dibujarJuegoToques(juegoToques, miMascota);
               
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                std::cout << "\nPulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
       
        else if (estadoActual == EstadoApp::JUGANDO_SECUENCIA) {
            bool izq = teclaRecienPulsada(VK_LEFT, prevIzq);
            bool cen = teclaRecienPulsada(VK_DOWN, prevCentro);
            bool der = teclaRecienPulsada(VK_RIGHT, prevDer);
            bool salir = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

            bool terminado = juegoSecuencia.actualizar(msDesdeUltimaVez(ultimoFotograma), izq, cen, der);
            dibujarJuegoSecuencia(juegoSecuencia);

            if (salir) {
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
            }
            else if (terminado) {
                miMascota.registrarJuego(juegoSecuencia.obtenerFelicidadGanada(),
                                         juegoSecuencia.obtenerEnergiaGastada());
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                std::cout << "\n  Felicidad +" << juegoSecuencia.obtenerFelicidadGanada()
                          << "   Energia -" << juegoSecuencia.obtenerEnergiaGastada() << "\n";
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
        
        else if (estadoActual == EstadoApp::JUGANDO_ENFERMERIA) {
            bool izq = teclaRecienPulsada(VK_LEFT, prevIzq);
            bool cen = teclaRecienPulsada(VK_DOWN, prevCentro);
            bool der = teclaRecienPulsada(VK_RIGHT, prevDer);
            bool salir = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

            bool terminado = juegoEnfermeria.actualizar(izq, cen, der);

            if (terminado) {
                if (juegoEnfermeria.haCurado()) {
                    miMascota.aplicarMedicina();
                }
                miMascota.registrarJuego(juegoEnfermeria.obtenerFelicidadGanada(),
                                         juegoEnfermeria.obtenerEnergiaGastada());
            }
            dibujarJuegoEnfermeria(juegoEnfermeria, miMascota);

            if (salir) {
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
            }
            else if (terminado) {
                if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                    std::cout << "--- TU MASCOTA HA MUERTO (" << miMascota.obtenerCausaMuerte() << ") ---\n";
                }
                else if (juegoEnfermeria.haCurado()) {
                    if (miMascota.estaEnferma()) {
                        std::cout << "  Dosis aplicada. Todavia necesita " << miMascota.obtenerDosisPendientes()
                                  << " dosis mas.\n";
                    } else {
                        std::cout << "  CURADA! Tu mascota vuelve a estar sana (Felicidad +"
                                  << juegoEnfermeria.obtenerFelicidadGanada() << ")\n";
                    }
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(800));
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
        //Pelotita
        else if (estadoActual == EstadoApp::JUGANDO_PELOTA) {
            bool izq = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
            bool der = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
            bool salir = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

            bool terminado = juegoPelota.actualizar(izq, der);
            dibujarJuegoPelota(juegoPelota, miMascota);

            if (salir) {
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
            }
            else if (terminado) {
                miMascota.registrarJuego(juegoPelota.obtenerFelicidadGanada(),
                    juegoPelota.obtenerEnergiaGastada());
                std::cout << "\n--- LA PELOTA CAYO AL SUELO! ---\n";
                std::cout << "Toques: " << juegoPelota.obtenerPuntuacion()
                    << (juegoPelota.esNuevoRecord() ? "  *** NUEVO RECORD! ***" : "") << "\n";
                std::cout << "Felicidad +" << juegoPelota.obtenerFelicidadGanada()
                    << "   Energia -" << juegoPelota.obtenerEnergiaGastada() << "\n";
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(33));
            }
        else if (estadoActual == EstadoApp::JUGANDO_CORRER) {
            bool saltar = false;
            bool salir = false;

            if (_kbhit()) {
                int tecla = _getch();
                if (tecla == ' ') saltar = true;
                else if (tecla == 27) salir = true;
            }

            if (salir) {
                limpiarBufferTeclado();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
                continue;
            }

            bool saltoRealizado = juegoCorrer.actualizar(saltar);
            if (saltoRealizado) {
                miMascota.registrarSalto();
            }

            dibujarJuegoCorrer(juegoCorrer, miMascota);

            if (miMascota.obtenerEstado() == EstadoMascota::MUERTO) {
                std::cout << "\n--- TU MASCOTA HA MUERTO (" << miMascota.obtenerCausaMuerte() << ") ---\n";
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }
            else if (miMascota.obtenerSuciedad() >= 90) {
                std::cout << "\n--- DEMASIADO SUCIA (90/100) --- Se niega a seguir corriendo!\n";
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }
            else if (juegoCorrer.esFinJuego()) {
                std::cout << "\n--- GAME OVER --- Puntuacion: " << juegoCorrer.obtenerPuntuacion() << "\n";
                std::cout << "Pulsa cualquier tecla para volver al menu...\n";
                limpiarBufferTeclado();
                _getch();
                estadoActual = EstadoApp::PANTALLA_PRINCIPAL;
                necesitaRedibujar = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
    }

    return 0;
}