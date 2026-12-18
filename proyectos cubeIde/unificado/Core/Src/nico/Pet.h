#pragma once
#include <cstdint>

enum class EstadoMascota {
    DESPIERTO,
    DURMIENDO,
    FELIZ,
    TRISTE,
    ENFERMO,    // [NUEVO] por comer venenos; se cura en la enfermería
    MUERTO
};

class Mascota {
private:
    float peso;             // Peso en kg
    int energia;            // 0 a 100
    int felicidad;          // 0 a 100
    int suciedad;           // 0 (limpio) a 100 (muy sucio)
    int comida;             // 0 a 100 (hasta 250 en modo desobediente)
    int contadorSaltos;     // Acumula saltos para bajar 0.1 kg cada 25
    int venenos;            // [NUEVO] venenos comidos desde la última cura
    int dosisPendientes;    // [NUEVO] medicinas que faltan para curarse (0 = sana)
    EstadoMascota estado;
    const char* causaMuerte;

    void actualizarEstado();

public:
    // [NUEVO] Umbrales de la enfermedad
    static constexpr int VENENOS_ENFERMEDAD_LEVE = 3;   // enferma: necesita 1 dosis
    static constexpr int VENENOS_ENFERMEDAD_GRAVE = 5;  // grave: necesita 2 dosis
    static constexpr int VENENOS_MORTAL = 7;            // muere intoxicada

    Mascota(float pesoInicial = 5.0f, int energiaInicial = 100,
        int felicidadInicial = 50, int suciedadInicial = 10, int comidaInicial = 50);

    void registrarSalto();
    void limpiar(int cantidad = 10);
    void descansar(int energiaGanada);   // [NUEVO] sube energía (máx 100): dormir y comida buena
    void cambiarComida(int cantidad,bool modoDesobediente = false);
    // [NUEVO] Al terminar un minijuego de botones: sube felicidad y gasta energía
    void registrarJuego(int felicidadGanada, int energiaGastada);
    // [NUEVO] Laberinto IMU: +1 felicidad/paso, -0.5 energia/paso, misma regeneracion por comida que Correr
    int registrarLaberinto(int pasos);
    // [NUEVO] Enfermedad
    void registrarVeneno();         // se llama sola desde cambiarComida() con cantidad negativa
    void aplicarMedicina();         // una dosis (al resolver el puzzle de la enfermería)
    bool estaEnferma() const;
    int obtenerDosisPendientes() const;
    int obtenerVenenos() const;

    float obtenerPeso() const;
    int obtenerEnergia() const;
    int obtenerFelicidad() const;
    int obtenerSuciedad() const;
    int obtenerComida() const;
    EstadoMascota obtenerEstado() const;
    const char* obtenerNombreEstado() const;
    const char* obtenerCausaMuerte() const;
};