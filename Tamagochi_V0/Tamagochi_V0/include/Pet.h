#pragma once
#include <cstdint>

enum class PetState {
    AWAKE,      // Despierto
    SLEEPING,   // Durmiendo
    HAPPY,      // Feliz
    SAD,        // Triste
    DEAD        // Muerto
};

class Pet {
private:
    float weight;       // Peso en kg
    int energy;         // 0 a 100
    int happiness;      // 0 a 100
    int dirtiness;      // 0 (limpio) a 100 (muy sucio)
    PetState state;

    void updateState(); // Recalcula el estado según las estadísticas

public:
    Pet(float initialWeight = 5.0f, int initialEnergy = 100,
        int initialHappiness = 50, int initialDirtiness = 10);

    void exercise(uint32_t score);

    void clean(int amount = 10);
    float getWeight() const;
    int getEnergy() const;
    int getHappiness() const;
    int getDirtiness() const;
    PetState getState() const;
    const char* getStateName() const;
};