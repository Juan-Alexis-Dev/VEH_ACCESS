#ifndef INDICATORS_H
#define INDICATORS_H

/* LED verde PB0: barrera abierta
   LED rojo PB1: barrera cerrada (parpadea 2 s al rechazar)
   LED amarillo PB10: auto esperando identificarse (parpadea durante el bloqueo)
   Buzzer PB11 (opcional): 1 s al rechazar, 5 s al iniciar el bloqueo */

void ind_init(void);
void ind_update(void);

#endif
