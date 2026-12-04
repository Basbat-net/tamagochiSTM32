#include "RunnerGame.h"

RunnerGame::RunnerGame() {
    reset();
}

void RunnerGame::reset() {
    pet = { 15.0f, static_cast<float>(GROUND_Y - 12), 12, 12 };
    petVelY = 0.0f;
    isJumping = false;

    obstacle = { static_cast<float>(SCREEN_W), static_cast<float>(GROUND_Y - 12), 8, 12 };
    speed = 3.0f;

    score = 0;
    gameOver = false;
}

bool RunnerGame::checkCollision() const {
    return (pet.x < obstacle.x + obstacle.w) &&
        (pet.x + pet.w > obstacle.x) &&
        (pet.y < obstacle.y + obstacle.h) &&
        (pet.y + pet.h > obstacle.y);
}

void RunnerGame::update(bool jumpPressed) {
    if (gameOver) return;

    // 1. Iniciar salto
    if (jumpPressed && !isJumping) {
        petVelY = JUMP_FORCE;
        isJumping = true;
    }

    // 2. Física vertical (gravedad)
    pet.y += petVelY;
    petVelY += GRAVITY;

    // Tope del suelo
    if (pet.y >= GROUND_Y - pet.h) {
        pet.y = static_cast<float>(GROUND_Y - pet.h);
        petVelY = 0.0f;
        isJumping = false;
    }

    // 3. Mover obstáculo
    obstacle.x -= speed;
    if (obstacle.x + obstacle.w < 0) {
        obstacle.x = static_cast<float>(SCREEN_W + 10);
        score++;
        if (speed < 7.0f) speed += 0.2f; // Aumenta la dificultad
    }

    // 4. Comprobar colisión
    if (checkCollision()) {
        gameOver = true;
    }
}

bool RunnerGame::isGameOver() const { return gameOver; }
uint32_t RunnerGame::getScore() const { return score; }
Entity RunnerGame::getPet() const { return pet; }
Entity RunnerGame::getObstacle() const { return obstacle; }