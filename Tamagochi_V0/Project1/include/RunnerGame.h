#pragma once
#include <cstdint>

struct Entity {
    float x, y;
    uint8_t w, h;
};

class RunnerGame {
public:
    static constexpr uint8_t SCREEN_W = 128;
    static constexpr uint8_t SCREEN_H = 64;
    static constexpr uint8_t GROUND_Y = 54;

private:
    static constexpr float GRAVITY = 1.1f;
    static constexpr float JUMP_FORCE = -9.5f;

    Entity pet;
    float petVelY;
    bool isJumping;

    Entity obstacle;
    float speed;

    uint32_t score;
    bool gameOver;

    bool checkCollision() const;

public:
    RunnerGame();

    void reset();
    void update(bool jumpPressed);

    bool isGameOver() const;
    uint32_t getScore() const;
    Entity getPet() const;
    Entity getObstacle() const;
};