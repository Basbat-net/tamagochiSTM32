#ifndef USUARIO_HPP
#define USUARIO_HPP

#include <stdint.h>

// ---- Codigo de usuario sin RTOS ----
// Define setup() y loop() en tu fichero y listo, no hay que crear tareas ni tocar app.cpp. Por debajo las llama una tarea (usuario.cpp),
// y la IMU, la pantalla y los botones siguen trabajando en las suyas. Solo puede haber un setup() y un loop() activos a la vez.

void setup();                  // una vez, con todo ya iniciado
void loop();                   // una y otra vez

void esperar(uint32_t ms);     // para el codigo de usuario ese tiempo, sin parar lo demas. Usar esto en vez de HAL_Delay

// Solo para main(): crea la tarea que llama a setup() y loop()
void usuarioIniciar();

#endif /* USUARIO_HPP */
