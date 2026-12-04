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

enum class EstadoApp {
    PANTALLA_PRINCIPAL,
    JUGANDO_CORRER,
    JUGANDO_DUCHA,
    JUGANDO_COCINA,
    SALIR
};

void limpiarBufferTeclado() {
    while (_kbhit()) {
        _getch();
    }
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
    std::cout << "  Suciedad:   " << mascota.obtenerSuciedad() << " / 100\n\n";

    std::cout << "----------------------------------------\n";
    if (mascota.obtenerEstado() == EstadoMascota::MUERTO) {
        std::cout << "  Tu mascota ha muerto... [ESC] Salir\n";
    }
    else {
        if (mascota.obtenerSuciedad() >= 90) {
            std::cout << "  [X] Demasiado sucia (>=90), se niega a correr\n";
        }
        else {
            std::cout << "  [INTRO] Jugar a Correr y Saltar\n";
        }
        std::cout << "  [C]     Ir a la Cocina (Alimentar)\n";
        std::cout << "  [D]     Duchar a la mascota\n";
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

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    Mascota miMascota(6.5f, 100, 50, 40, 50);
    JuegoCorrer juegoCorrer;
    JuegoCocina juegoCocina;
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
                if (tecla == 13 && miMascota.obtenerEstado() != EstadoMascota::MUERTO && miMascota.obtenerSuciedad() < 90) {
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