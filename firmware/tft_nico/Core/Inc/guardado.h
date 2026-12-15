/*
 * guardado.h - Guardar la partida en la flash interna (sobrevive al apagar)
 *
 * Usa el SECTOR 7 de la flash del STM32F411 (0x08060000, 128 KB).
 * Ese sector se quita del programa en el linker (STM32F411VETX_FLASH.ld:
 * FLASH LENGTH = 384K), asi el programa nunca lo pisa.
 *
 * Como funciona:
 *  - Cada guardado es un "registro": cabecera (magia, version, tamano,
 *    contador) + tus datos + un CRC32 para saber si esta entero.
 *  - Los registros se escriben uno detras de otro. Al arrancar se busca
 *    el ultimo registro con el CRC correcto.
 *  - Solo se borra el sector cuando esta lleno (cada ~1000 guardados),
 *    porque la flash aguanta unos 10 000 borrados.
 *  - Si se va la luz a mitad de un guardado, ese registro tiene el CRC
 *    mal y se usa el anterior.
 */
#ifndef GUARDADO_H
#define GUARDADO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Lee el ultimo guardado bueno en 'datos'.
 * Devuelve 1 si lo ha encontrado con la misma 'version' y el mismo tamano,
 * 0 si no hay partida (o es de una version vieja del juego). */
uint8_t Guardado_Cargar(void *datos, uint16_t tam, uint16_t version);

/* Escribe 'datos' como un registro nuevo. Devuelve 1 si ha ido bien.
 * Normalmente tarda menos de 1 ms. Si el sector esta lleno, primero lo
 * borra (eso tarda 1 o 2 segundos y la placa se queda quieta). */
uint8_t Guardado_Escribir(const void *datos, uint16_t tam, uint16_t version);

/* 1 si el proximo Guardado_Escribir tendra que borrar el sector (lento). */
uint8_t Guardado_NecesitaBorrar(uint16_t tam);

/* Borra toda la partida guardada. */
uint8_t Guardado_BorrarTodo(void);

#ifdef __cplusplus
}
#endif

#endif
