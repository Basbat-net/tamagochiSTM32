// 1 = ejemplo activado, 0 = desactivado. Solo uno de los ejemplos o tests que dibujan en la pantalla puede estar a 1
#define ACTIVAR_EJEMPLO_PANTALLA 1

// (pend) EJEMPLO DE LA PANTALLA: siete demos, se pasa a la siguiente con el boton azul
//
// NO PROBADO EN LA PLACA todavia.
//
//   1. Formas     2. Texto      3. Colores
//   4. Sprites    5. Perro andando (se da la vuelta en los bordes)    6. Movimiento lineal y suavizado
//   7. Fondo: un sprite de 128x160 detras de todo
//
// Como se usa la pantalla, en cada vuelta de loop():
//   PrestamoFrame frame = pantallaObtener();    // un frame para dibujar
//   grafico::rellenar(frame, ...);  ...         // se dibuja SIEMPRE la imagen entera
//   frame.presentar();                          // se manda (solo lo que cambia, eso va por debajo)
//
// Montaje de la pantalla: ver ejemplo_imu.cpp. Los sprites del perro se generan con tools/png_a_sprites.py

#if ACTIVAR_EJEMPLO_PANTALLA

#include "main.h"
#include <stdio.h>
#include "usuario.hpp"
#include "pantalla.hpp"
#include "grafico.hpp"
#include "animacion.hpp"
#include "botones.hpp"
#include "sprites/perro.hpp"
#include "sprites/pradera.hpp"

namespace
    {
	// todo esto da igual son cosas de la demo
    constexpr int NUM_DEMOS = 7;
    constexpr uint32_t ESPERA_ENTRE_FRAMES_MS = 16;

    constexpr Pixel FONDO = Color::Blanco;
    constexpr Pixel TEXTO = crearColor(40, 40, 40);
    constexpr Pixel GRIS = crearColor(150, 150, 150);

    Compartido<int> demo(0);

    int siguienteDemo(int actual)
        {
        return (actual + 1) % NUM_DEMOS;
        }

    // ---- 1. Formas ----
    // Ejemplo de cómo usar las formas, he implementado estas 6
    // - pixel: No recomiendo usarla a no ser que sea estrictamente necesario porque por cosas internas del código es lento ir
    // 			pixel a pixel y sale mejor hacer formas enteras (los sprites son otro rollo pero está enseñado más abajo)
    // 			param: (frame (explico abajo que es), posX, posY, color)
    // - linea: para horizontales y verticales es un relleno en esa direccion y ya, para angulos arbitrarios he
    // 			implementado el algoritmo de Bresenham
    //			param: (frame, x0, y0, x1, y1, color, grosor)        de (x0, y0) a (x1, y1)
    // - Rectángulo/rectanguloRelleno: la logica es diferente asi que lo separo por separado
    //			param: (frame, x, y, ancho, alto, color, grosor)     (x, y) es la esquina de arriba a la izquierda
    // - Circulo/circuloRelleno: La logica da un poco igual xq es rara, solo que estan igual separados y ya
    //			param: (frame, xcentro, ycentro, radio, color, grosor)
    // El grosor es opcional (si no se pone es 1) y solo lo tienen linea, rectangulo y circulo: las formas rellenas no lo necesitan.
    // En rectangulo y circulo el borde engorda hacia dentro
    //
    // En pantalla, en cada fila: a la izquierda con grosor 1 y a la derecha con grosor 4
    void demoFormas(PrestamoFrame &frame, uint32_t)
        {
        for (int16_t x = 8; x < 120; x += 4)
            {
            grafico::pixel(frame, x, 18, Color::Negro);
            }

        // Lineas horizontales y en diagonal
        grafico::linea(frame, 8, 28, 58, 28, Color::Rojo);               // sin grosor: 1
        grafico::linea(frame, 70, 28, 120, 28, Color::Rojo, 4);
        grafico::linea(frame, 8, 36, 56, 64, Color::Negro);
        grafico::linea(frame, 70, 36, 118, 64, Color::Negro, 4);

        // Rectangulos
        grafico::rectangulo(frame, 8, 72, 50, 34, Color::Negro);
        grafico::rectangulo(frame, 70, 72, 50, 34, Color::Negro, 4);

        // Circulos: centro y radio
        grafico::circulo(frame, 33, 126, 14, Color::Azul);
        grafico::circulo(frame, 95, 126, 14, Color::Azul, 4);

        // Las formas rellenas
        grafico::rectanguloRelleno(frame, 8, 144, 50, 14, Color::Verde);
        grafico::circuloRelleno(frame, 95, 151, 7, Color::Azul);
        }

    // ---- 2. Texto ----
    // Para el texto he implementado 3 escalas un poco arbitrarias, 1 es por defecto y luego 2 y 3
    // param: (frame, texto, x,y, color, escala)
    void demoTexto(PrestamoFrame &frame, uint32_t ms)
        {
        grafico::texto(frame, "Escala 1", 4, 24, TEXTO);
        grafico::texto(frame, "Escala 2", 4, 40, TEXTO, 2);
        grafico::texto(frame, "Tres", 4, 66, TEXTO, 3);

        // Importante, como la funcion lee chars si quieres que lea numeros en el array el numero tiene que ser un char no un int
        char numero[24];
        // esto da un poco igual simplemente pone el numero del milisegundo y ya
        snprintf(numero, sizeof(numero), "%lu", (unsigned long)(ms / 100));

        grafico::texto(frame, "Un numero:", 4, 104, TEXTO);
        grafico::texto(frame, numero, 4, 118, Color::Rojo, 3);
        }

    // ---- 3. Colores ----
    // Esto es un ejemplo del tema de los colores (es un poco pijada pero control arbitrario siempre molaj

    void demoColores(PrestamoFrame &frame, uint32_t)
        {
        // Nota: en pantalla.hpp he predefinido estos colores basicos para los ejemplos, si quereis meter
    	// mas podeis cambiar eso sin problema
    	const Pixel colores[] = {Color::Negro, Color::Rojo, Color::Verde, Color::Azul, Color::Amarillo};
    	// ejemplo de dibujo con los colores tira del ejemplo anterior
        for (int i = 0; i < 5; i++)
            {
            grafico::rectanguloRelleno(frame, static_cast<int16_t>(4 + i * 24), 24, 22, 30, colores[i]);
            }

        // esto es para si en algun momento del código quereis usar un color arbitrario, pues asi (los valores son RGB)
        grafico::texto(frame, "crearColor", 4, 62, TEXTO);
        grafico::rectanguloRelleno(frame, 4, 74, 120, 20, crearColor(160, 60, 200));

        // Esto os recomiendo que lo useis queda chulo, es un degradado entre dos colores
        grafico::texto(frame, "mezclarColores", 4, 102, TEXTO);
        for (int16_t x = 0; x < 120; x++)
            {
            Pixel color = mezclarColores(Color::Rojo, Color::Azul, static_cast<uint8_t>(x * 255 / 119));
            grafico::linea(frame, static_cast<int16_t>(4 + x), 114, static_cast<int16_t>(4 + x), 143, color);
            }
        }

    // ---- 4. Sprites ----
    // Nota: para este ejemplo me he inventado los nombres de las poses para un set de sprites que he pillado del repo,
    //esto lo usais de ejemplo pero para el vuestro haced lo que os apetezca
    void demoSprites(PrestamoFrame &frame, uint32_t ms)
        {

        static const char *const NOMBRES[9] = {"REPOSO", "DEFAULT", "MOV_IZQ_2", "DORMIDA", "MUY_ENFERMA",
                                               "ENFERMA", "ESPALDAS", "FELIZ", "MOV_IZQ_1"};
        const int marcada = static_cast<int>((ms / 1000) % 9);       // cada segundo se senala una
        // este codigo no es más que dibuja los 9 sprites en posiciones a ojo y cada segundo cambia el recuadro de sitio
        for (int i = 0; i < 9; i++)
            {
            const int16_t x = static_cast<int16_t>(8 + (i % 3) * 40);
            const int16_t y = static_cast<int16_t>(20 + (i / 3) * 40);

            // Esta es la que importa, la referencia PERRO[i] viene porque arriba he importado #include "sprites/perro.hpp", y ahi
            // está que este sprite se llama perro, tendreis que cambiar para cada sprite invidual
            // IMPORTANTE: las coordenadas xy son LA PARTE SUPERIOR IZQUIERDA DEL SPRITE
            grafico::dibujarSprite(frame, PERRO[i], x, y);
            if (i == marcada)
                {
                grafico::rectangulo(frame, static_cast<int16_t>(x - 2), static_cast<int16_t>(y - 2), 36, 36, Color::Rojo);
                }
            }
        // esto es meramente estetico es parar que diga el texto de que está seleccionando
        grafico::texto(frame, "POSE_", 4, 146, TEXTO);
        grafico::texto(frame, NOMBRES[marcada], 34, 146, TEXTO);
        }

    // ---- 5. El perro andando ----
    // Variables ejemplo dan un poco igual
    constexpr uint32_t DURACION_TRAMO_MS = 2000;     // de un borde al otro
    constexpr uint32_t DURACION_GIRO_MS = 300;       // parado en el borde, dandose la vuelta
    constexpr uint32_t DURACION_PASO_MS = 150;       // cada cuanto cambia de pata
    constexpr PoseMascota POSE_GIRO = POSE_DEFAULT;  // de frente: la pose intermedia entre mirar a un lado y al otro
    constexpr int16_t X_MAXIMA = PANTALLA_ANCHO - 32;

    // Este es un ejemplo de una animación que al ser de sprites, que vaya como a pasos tiene su gracia, pero la idea es que
    // las animaciones las hagais como el paso 6, está comentado más abajo

    void demoPaseo(PrestamoFrame &frame, uint32_t ms)
        {
    	// Definicion del ciclo, solo del ejemplo
        const uint32_t medio = DURACION_TRAMO_MS + DURACION_GIRO_MS;
        const uint32_t t = ms % (2 * medio);
        const bool haciaLaDerecha = t < medio;
        const uint32_t enTramo = t % medio;
        const int32_t desde = haciaLaDerecha ? 0 : X_MAXIMA;
        const int32_t hasta = haciaLaDerecha ? X_MAXIMA : 0;

        grafico::linea(frame, 0, 112, PANTALLA_ANCHO - 1, 112, GRIS);      // el suelo
        if (enTramo < DURACION_TRAMO_MS)
            {
            const uint16_t progreso = static_cast<uint16_t>(enTramo * ANIMACION_ESCALA / DURACION_TRAMO_MS);
            const int16_t x = static_cast<int16_t>(animacionInterpolar(desde, hasta, progreso));
            const PoseMascota pose = ((ms / DURACION_PASO_MS) % 2) ? POSE_MOV_IZQ_1 : POSE_MOV_IZQ_2;
            // Esto es el ejemplo del dibujo. Tiene un helper (no teneis que usarlo pero está porsiaca) que la ultima variable
            // despues de las coordenadas es un booleano para darle la vuelta al script, aqui esta usada de ejemplo pero si no pones
            // nada como en el ejemplo 4 funciona
            grafico::dibujarSprite(frame, PERRO[pose], x, 80, haciaLaDerecha);
            }
        else
            {
            grafico::dibujarSprite(frame, PERRO[POSE_GIRO], static_cast<int16_t>(hasta), 80);
            }
        }

    // ---- 6. Movimiento lineal y suavizado ----
    // esto es un ejemplo de animación más en condiciones, y os recomiendo encarecidamente que en todo lo posible useis esto.
    // el tema es que para que no tengais que planchar un for loop cada vez que haceis una animación, los pasos a seguir son
    // los del código
    // param: (x
    void demoMovimiento(PrestamoFrame &frame, uint32_t ms)
        {
    	// 1 - Definir duración total de la animación (DURACION_MS)
        constexpr uint32_t DURACION_MS = 1500;
        // 2 - Definir una manera de ver cómo de avanzado estás en la animación (en este caso es el input ms)
        const uint32_t t = ms % (DURACION_MS + 500);

        // 3 - Interpolar o linealmente o suave (recomiendo usar suave) la posición (copiapegais estas lineas y ya)
        const uint16_t lineal = static_cast<uint16_t>(t >= DURACION_MS ? ANIMACION_ESCALA : t * ANIMACION_ESCALA / DURACION_MS);
        const uint16_t suave = animacionSuavizar(t, DURACION_MS);

        // 4- Cuando hagais el dibujo (o bien con grafico o con sprite) en el parámetro x e y
        // planchais esto "static_cast<int16_t>(animacionInterpolar(x/y inicial, x/y final, variable del paso 3))", en tanto el x como
        // el y, para el caso de la x usais xinicial xfinal y para la y yinicial yfinal. y ya el resto os sale solo
        grafico::texto(frame, "Lineal", 4, 24, TEXTO);
        grafico::rectanguloRelleno(frame, static_cast<int16_t>(animacionInterpolar(4, 112, lineal)),
                                   static_cast<int16_t>(animacionInterpolar(36, 76, lineal)), 12, 12, Color::Rojo);
        grafico::texto(frame, "animacionSuavizar", 4, 94, TEXTO);
        grafico::rectanguloRelleno(frame, static_cast<int16_t>(animacionInterpolar(4, 112, suave)),
                                   static_cast<int16_t>(animacionInterpolar(106, 146, suave)), 12, 12, Color::Azul);
        }

    // ---- 7. Fondo ----
    // grafico::dibujarFondo pinta un sprite en toda la pantalla. Va lo primero: todo lo que se dibuje despues queda encima
    void demoFondo(PrestamoFrame &frame, uint32_t)
        {
        grafico::dibujarFondo(frame, PRADERA);
        grafico::dibujarSprite(frame, PERRO[POSE_DEFAULT], 48, 80);
        // El fondo ha tapado el titulo: se vuelve a poner, con un recuadro blanco para que se lea
        grafico::rectanguloRelleno(frame, 2, 2, 58, 12, Color::Blanco);
        grafico::texto(frame, "7/7 Fondo", 4, 4, TEXTO);
        }

    struct Demo
        {
        const char *titulo;
        void (*dibujar)(PrestamoFrame &frame, uint32_t ms);      // ms: lo que lleva en pantalla esta demo
        };

    const Demo DEMOS[NUM_DEMOS] =
        {
        {"1/7 Formas", demoFormas},
        {"2/7 Texto", demoTexto},
        {"3/7 Colores", demoColores},
        {"4/7 Sprites", demoSprites},
        {"5/7 Paseo", demoPaseo},
        {"6/7 Movimiento", demoMovimiento},
        {"7/7 Fondo", demoFondo},
        };

    int demoEnPantalla = 0;
    uint32_t inicioDemoMs = 0;
    }

void setup()
    {
    escribirBoton(EventoBoton::Pulsacion, Boton::A, {crearEjecucionFunciones(siguienteDemo, demo, demo)});
    inicioDemoMs = HAL_GetTick();
    }

void loop()
    {
    const int actual = demo.leer();
    if (actual != demoEnPantalla)       // demo nueva: su tiempo empieza en 0
        {
        demoEnPantalla = actual;
        inicioDemoMs = HAL_GetTick();
        }

    PrestamoFrame frame = pantallaObtener();
    grafico::rellenar(frame, FONDO);
    grafico::texto(frame, DEMOS[actual].titulo, 4, 4, TEXTO);
    DEMOS[actual].dibujar(frame, HAL_GetTick() - inicioDemoMs);
    frame.presentar();
    esperar(ESPERA_ENTRE_FRAMES_MS);
    }

#endif /* ACTIVAR_EJEMPLO_PANTALLA */
