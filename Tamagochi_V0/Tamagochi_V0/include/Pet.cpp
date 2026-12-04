#include "Pet.h"

Pet::Pet(float initialWeight, int initialEnergy, int initialHappiness, int initialDirtiness)
    : weight(initialWeight), energy(initialEnergy),
    happiness(initialHappiness), dirtiness(initialDirtiness),
    state(PetState::AWAKE) {
    updateState();
}

void Pet::updateState() {
    if (state == PetState::DEAD) return;

    // Si llega a suciedad máxima o peso crítico, muere
    if (dirtiness >= 100 || weight <= 1.5f) {
        state = PetState::DEAD;
        return;
    }

    if (energy <= 10) {
        state = PetState::SLEEPING;
    }
    else if (happiness >= 75) {
        state = PetState::HAPPY;
    }
    else if (happiness <= 30 || dirtiness >= 75) {
        state = PetState::SAD;
    }
    else {
        state = PetState::AWAKE;
    }
}

void Pet::exercise(uint32_t score) {
    if (state == PetState::DEAD) return;

    // Adelgaza según los obstáculos saltados
    weight -= score * 0.1f;
    if (weight < 1.5f) weight = 1.5f;

    // Gasta energía
    energy -= static_cast<int>(score * 2);
    if (energy < 0) energy = 0;

    // Sube la felicidad
    happiness += static_cast<int>(score * 3);
    if (happiness > 100) happiness = 100;

    // Se ensucia al correr
    dirtiness += static_cast<int>(score * 2 + 5);
    if (dirtiness > 100) dirtiness = 100;

    updateState();
}

float Pet::getWeight() const { return weight; }
int Pet::getEnergy() const { return energy; }
int Pet::getHappiness() const { return happiness; }
int Pet::getDirtiness() const { return dirtiness; }
PetState Pet::getState() const { return state; }

const char* Pet::getStateName() const {
    switch (state) {
    case PetState::AWAKE:    return "Despierto";
    case PetState::SLEEPING: return "Durmiendo";
    case PetState::HAPPY:    return "Feliz";
    case PetState::SAD:      return "Triste";
    case PetState::DEAD:     return "Muerto";
    default:                 return "Desconocido";
    }
}

void Pet::clean(int amount) {
    if (state == PetState::DEAD) return;

    dirtiness -= amount;
    if (dirtiness < 0) dirtiness = 0;

    updateState();
}