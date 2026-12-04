#include <iostream>
#include <iomanip>
#include <conio.h>
#include <thread>
#include <chrono>
#include "Pet.h"
#include "RunnerGame.h"

enum class AppState {
    MAIN_SCREEN,
    PLAYING_RUNNER,
    PLAYING_SHOWER,
    EXIT
};

// Dibuja la pantalla principal con todas las estadísticas
void renderMainScreen(const Pet& pet) {
    std::cout << "\033[2J\033[H";
    std::cout << "========================================\n";
    std::cout << "          MI TAMAGOTCHI STM32           \n";
    std::cout << "========================================\n\n";

    std::cout << "  Estado:     " << pet.getStateName() << "\n";
    std::cout << "  Peso:       " << std::fixed << std::setprecision(1) << pet.getWeight() << " kg\n";
    std::cout << "  Felicidad:  " << pet.getHappiness() << " / 100\n";
    std::cout << "  Energia:    " << pet.getEnergy() << " / 100\n";
    std::cout << "  Suciedad:   " << pet.getDirtiness() << " / 100\n\n";

    std::cout << "----------------------------------------\n";
    if (pet.getState() == PetState::DEAD) {
        std::cout << "  Tu mascota ha muerto... [ESC] Salir\n";
    }
    else {
        if (pet.getState() == PetState::SLEEPING) {
            std::cout << "  Esta durmiendo (sin energia para correr)\n";
        }
        else {
            std::cout << "  [INTRO] Jugar a Correr y Saltar\n";
        }
        std::cout << "  [D]     Duchar a la mascota\n";
        std::cout << "  [ESC]   Salir\n";
    }
    std::cout << "========================================\n";
}

// Dibuja la pantalla del minijuego de ducha
void renderShowerScreen(const Pet& pet) {
    std::cout << "\033[2J\033[H";
    std::cout << "========================================\n";
    std::cout << "           MINIJUEGO: DUCHA             \n";
    std::cout << "========================================\n\n";

    std::cout << "              .  *  .  *  .\n";
    std::cout << "               \\ | / \\ | /\n";
    std::cout << "                  ( @ )\n\n";

    // Barra visual de suciedad (10 bloques)
    int filled = pet.getDirtiness() / 10;
    std::cout << "  Suciedad: [";
    for (int i = 0; i < 10; ++i) {
        std::cout << (i < filled ? '#' : '.');
    }
    std::cout << "] " << pet.getDirtiness() << " / 100\n\n";

    if (pet.getDirtiness() == 0) {
        std::cout << "  ¡Esta reluciente!\n\n";
    }

    std::cout << "----------------------------------------\n";
    std::cout << "  [INTRO] Enjabonar (-10 suciedad)\n";
    std::cout << "  [ESC]   Volver al menu principal\n";
    std::cout << "========================================\n";
}

// Dibuja el minijuego de correr en consola
void renderRunner(const RunnerGame& game) {
    const int W = 64;
    const int H = 16;
    char screen[H][W + 1];

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            screen[y][x] = (y == RunnerGame::GROUND_Y / 4) ? '_' : ' ';
        }
        screen[y][W] = '\0';
    }

    Entity p = game.getPet();
    int px = static_cast<int>(p.x) / 2;
    int py = static_cast<int>(p.y) / 4;
    if (px >= 0 && px < W && py >= 0 && py < H) screen[py][px] = '@';

    Entity o = game.getObstacle();
    int ox = static_cast<int>(o.x) / 2;
    int oy = static_cast<int>(o.y) / 4;
    if (ox >= 0 && ox < W && oy >= 0 && oy < H) screen[oy][ox] = '#';

    std::cout << "\033[H";
    std::cout << "=== TAMAGOTCHI RUNNER ===  Puntos: " << game.getScore() << "   [ESPACIO para saltar]\n";
    for (int y = 0; y < H; ++y) {
        std::cout << screen[y] << '\n';
    }
}

int main() {
    Pet myPet(6.5f, 100, 50, 40); // Empezamos con 40 de suciedad para probar la ducha
    RunnerGame game;
    AppState currentState = AppState::MAIN_SCREEN;
    bool needsRedraw = true;

    while (currentState != AppState::EXIT) {
        if (currentState == AppState::MAIN_SCREEN) {
            if (needsRedraw) {
                renderMainScreen(myPet);
                needsRedraw = false;
            }

            if (_kbhit()) {
                int key = _getch();
                if (key == 13 && myPet.getState() != PetState::DEAD && myPet.getState() != PetState::SLEEPING) {
                    game.reset();
                    std::cout << "\033[2J";
                    currentState = AppState::PLAYING_RUNNER;
                }
                else if ((key == 'd' || key == 'D') && myPet.getState() != PetState::DEAD) {
                    currentState = AppState::PLAYING_SHOWER;
                    needsRedraw = true;
                }
                else if (key == 27) {
                    currentState = AppState::EXIT;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        else if (currentState == AppState::PLAYING_SHOWER) {
            if (needsRedraw) {
                renderShowerScreen(myPet);
                needsRedraw = false;
            }

            if (_kbhit()) {
                int key = _getch();
                if (key == 13) { // INTRO: baja 10 de suciedad
                    myPet.clean(10);
                    needsRedraw = true;
                }
                else if (key == 27) { // ESC: vuelve al menú principal
                    currentState = AppState::MAIN_SCREEN;
                    needsRedraw = true;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        else if (currentState == AppState::PLAYING_RUNNER) {
            bool jump = false;
            if (_kbhit()) {
                int key = _getch();
                if (key == ' ') jump = true;
            }

            game.update(jump);
            renderRunner(game);

            if (game.isGameOver()) {
                myPet.exercise(game.getScore());
                std::cout << "\n--- GAME OVER --- Puntuacion: " << game.getScore() << "\n";
                std::cout << "Pulsa cualquier tecla para volver a la pantalla principal...\n";
                _getch();
                currentState = AppState::MAIN_SCREEN;
                needsRedraw = true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
    }

    return 0;
}