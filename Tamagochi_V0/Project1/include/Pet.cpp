#include "Pet.h"

Pet::Pet(float initialWeight, int initialEnergy, int initialHappiness)
    : weight(initialWeight), energy(initialEnergy), happiness(initialHappiness) {
}

void Pet::exercise(uint32_t score) {
    // Adelgaza según los obstáculos saltados (mínimo 2.0 kg)
    weight -= score * 0.1f;
    if (weight < 2.0f) weight = 2.0f;

    // Gasta energía (mínimo 0)
    energy -= static_cast<int>(score * 2);
    if (energy < 0) energy = 0;

    // Sube la felicidad (máximo 100)
    happiness += static_cast<int>(score * 3);
    if (happiness > 100) happiness = 100;
}

float Pet::getWeight() const { return weight; }
int Pet::getEnergy() const { return energy; }
int Pet::getHappiness() const { return happiness; }