/*
 * guardado.c - Partida guardada en el sector 7 de la flash (ver guardado.h)
 */
#include "guardado.h"
#include "main.h"
#include <string.h>

#define DIR_SECTOR     0x08060000u          /* sector 7 del STM32F411      */
#define TAM_SECTOR     (128u * 1024u)
#define SECTOR_HAL     FLASH_SECTOR_7
#define MAGIA          0x414D4154u          /* "TAMA" en ASCII             */

typedef struct {
    uint32_t magia;
    uint16_t version;
    uint16_t tam;        /* bytes de datos (sin cabecera ni CRC)            */
    uint32_t contador;   /* sube en cada guardado                           */
} Cabecera_t;

/* Fin del programa en la flash (lo calcula el linker). Sirve para no
 * escribir nunca encima del programa si alguien olvida cambiar el .ld. */
extern uint32_t _sidata, _sdata, _edata;

static uint32_t contador_ultimo = 0;
static uint32_t dir_libre = 0;       /* primer hueco libre (0 = no se sabe aun) */

/* Tamano de un registro completo, redondeado a 4 bytes */
static uint32_t tam_registro(uint16_t tam)
{
    uint32_t datos4 = ((uint32_t)tam + 3u) & ~3u;
    return sizeof(Cabecera_t) + datos4 + 4u;      /* + CRC32 */
}

/* CRC32 normal (el mismo que usan ZIP y Ethernet), sin tablas */
static uint32_t crc32(uint32_t crc, const uint8_t *p, uint32_t n)
{
    crc = ~crc;
    while (n--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

static uint8_t sector_libre_de_programa(void)
{
    uint32_t fin_programa = (uint32_t)&_sidata +
                            ((uint32_t)&_edata - (uint32_t)&_sdata);
    return fin_programa <= DIR_SECTOR;
}

/* Recorre los registros. Devuelve la direccion del primer hueco libre
 * y, si encuentra uno valido con esa version y tamano, lo copia a 'datos'. */
static uint32_t recorrer(void *datos, uint16_t tam, uint16_t version, uint8_t *encontrado)
{
    uint32_t dir = DIR_SECTOR;
    uint32_t fin = DIR_SECTOR + TAM_SECTOR;
    uint32_t mejor_contador = 0;

    *encontrado = 0;
    while (dir + sizeof(Cabecera_t) + 4u <= fin) {
        const Cabecera_t *c = (const Cabecera_t *)dir;

        if (c->magia == 0xFFFFFFFFu) break;            /* hueco libre       */
        if (c->magia != MAGIA || c->tam > 1024u) {
            /* basura (por ejemplo, un corte de luz a mitad de cabecera):
             * no sabemos donde empieza el siguiente, damos el sector por lleno */
            return fin;
        }
        uint32_t tr = tam_registro(c->tam);
        if (dir + tr > fin) return fin;

        uint32_t crc_guardado = *(const uint32_t *)(dir + tr - 4u);
        uint32_t crc = crc32(0, (const uint8_t *)dir, tr - 4u);

        if (crc == crc_guardado) {
            if (c->contador >= mejor_contador) mejor_contador = c->contador;
            contador_ultimo = mejor_contador;
            if (c->version == version && c->tam == tam && datos != 0) {
                memcpy(datos, (const uint8_t *)dir + sizeof(Cabecera_t), tam);
                *encontrado = 1;
            }
        }
        dir += tr;
    }
    return dir;
}

uint8_t Guardado_Cargar(void *datos, uint16_t tam, uint16_t version)
{
    uint8_t encontrado;
    contador_ultimo = 0;
    dir_libre = recorrer(datos, tam, version, &encontrado);
    return encontrado;
}

static uint8_t borrar_sector(void)
{
    FLASH_EraseInitTypeDef borrado = {0};
    uint32_t error = 0;
    HAL_StatusTypeDef r;

    borrado.TypeErase    = FLASH_TYPEERASE_SECTORS;
    borrado.Sector       = SECTOR_HAL;
    borrado.NbSectors    = 1;
    borrado.VoltageRange = FLASH_VOLTAGE_RANGE_3;   /* placa a 3 V */

    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    r = HAL_FLASHEx_Erase(&borrado, &error);
    HAL_FLASH_Lock();
    return (r == HAL_OK);
}

uint8_t Guardado_NecesitaBorrar(uint16_t tam)
{
    uint8_t encontrado;
    if (dir_libre == 0) dir_libre = recorrer(0, 0, 0, &encontrado);
    return dir_libre + tam_registro(tam) > DIR_SECTOR + TAM_SECTOR;
}

uint8_t Guardado_Escribir(const void *datos, uint16_t tam, uint16_t version)
{
    static uint32_t buf[(sizeof(Cabecera_t) + 1024u + 4u) / 4u];
    uint8_t encontrado;
    uint32_t tr = tam_registro(tam);
    uint32_t dir;

    if (tam > 1024u || !sector_libre_de_programa()) return 0;

    if (dir_libre == 0) dir_libre = recorrer(0, 0, 0, &encontrado);
    dir = dir_libre;
    if (dir + tr > DIR_SECTOR + TAM_SECTOR) {
        if (!borrar_sector()) return 0;
        dir = DIR_SECTOR;
    }

    /* Monta el registro en RAM: cabecera + datos + CRC */
    memset(buf, 0, tr);
    Cabecera_t *c = (Cabecera_t *)buf;
    c->magia    = MAGIA;
    c->version  = version;
    c->tam      = tam;
    c->contador = contador_ultimo + 1u;
    memcpy((uint8_t *)buf + sizeof(Cabecera_t), datos, tam);
    buf[tr / 4u - 1u] = crc32(0, (const uint8_t *)buf, tr - 4u);

    /* Escribe palabra a palabra (32 bits) */
    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    for (uint32_t i = 0; i < tr / 4u; i++) {
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, dir + i * 4u, buf[i]) != HAL_OK) {
            HAL_FLASH_Lock();
            dir_libre = 0;              /* que lo vuelva a buscar */
            return 0;
        }
    }
    HAL_FLASH_Lock();

    dir_libre = dir + tr;

    /* Comprueba que se ha escrito bien */
    if (memcmp((const void *)dir, buf, tr) != 0) return 0;
    contador_ultimo = c->contador;
    return 1;
}

uint8_t Guardado_BorrarTodo(void)
{
    if (!sector_libre_de_programa()) return 0;
    contador_ultimo = 0;
    dir_libre = DIR_SECTOR;
    return borrar_sector();
}
