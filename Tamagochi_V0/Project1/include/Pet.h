#pragma once
#include <cstdint>

class Pet {
private:
    float weight;       // Peso en kg
    int energy;         // 0 a 100
    int happiness;      // 0 a 100

public:
    Pet(float initialWeight = 5.0f, int initialEnergy = 100, int initialHappiness = 50);

    // Aplica el resultado del minijuego a la mascota
    void exercise(uint32_t score);

    float getWeight() const;
    int getEnergy() const;
    int getHappiness() const;
};