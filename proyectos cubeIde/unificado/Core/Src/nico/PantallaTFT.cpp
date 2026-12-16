// [UNIFICADO] Antes mandaba el lienzo por SPI4. Ahora lo hace la pantalla de Guillermo.
#include "PantallaTFT.h"
#include "puente.h"

void PantallaTFT::mostrar(const Lienzo&) {
    puentePantallaMostrar();
}
