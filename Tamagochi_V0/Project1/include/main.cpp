#include <iostream>
#include <conio.h>  // Para leer el teclado sin pausar el juego (_kbhit, _getch)
#include <thread>
#include <chrono>
#include "Pet.h"
 #include "RunnerGame.h"

// Dibuja el estado del juego escalado a una consola de 64x16 caracteres
void renderConsole(const RunnerGame& game) {
    const int W = 64;
    const int H = 16;
    char screen[H][W + 1];

    // Limpiar buffer
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            screen[y][x] = (y == RunnerGame::GROUND_Y / 4) ? '_' : ' ';
        }
        screen[y][W] = '\0';
    }

    // Dibujar mascota ('@')
    Entity p = game.getPet();
    int px = static_cast<int>(p.x) / 2;
    int py = static_cast<int>(p.y) / 4;
    if (px >= 0 && px < W && py >= 0 && py < H) screen[py][px] = '@';

    // Dibujar obstáculo ('#')
    Entity o = game.getObstacle();
    int ox = static_cast<int>(o.x) / 2;
    int oy = static_cast<int>(o.y) / 4;
    if (ox >= 0 && ox < W && oy >= 0 && oy < H) screen[oy][ox] = '#';

    // Mover el cursor arriba a la izquierda sin parpadeo
    std::cout << "\033[H";
    std::cout << "=== TAMAGOTCHI RUNNER ===  Puntos: " << game.getScore() << "   [ESPACIO para saltar]\n";
    for (int y = 0; y < H; ++y) {
        std::cout << screen[y] << '\n';
    }
}

int main() {
    Pet myPet(6.5f, 100, 50);
    RunnerGame game;

    std::cout << "\033[2J"; // Limpiar pantalla inicial

    while (!game.isGameOver()) {
        bool jump = false;

        // Leer teclado sin bloquear
        if (_kbhit()) {
            char key = _getch();
            if (key == ' ') jump = true;
        }

        game.update(jump);
        renderConsole(game);

        // Esperar ~33 ms (30 FPS)
        std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }

    // Aplicar ejercicio al terminar la partida
    myPet.exercise(game.getScore());

    std::cout << "\n--- GAME OVER ---\n";
    std::cout << "Puntuacion final: " << game.getScore() << "\n";
    std::cout << "Peso actual:      " << myPet.getWeight() << " kg\n";
    std::cout << "Energia:          " << myPet.getEnergy() << "/100\n";
    std::cout << "Felicidad:        " << myPet.getHappiness() << "/100\n";

    return 0;
}