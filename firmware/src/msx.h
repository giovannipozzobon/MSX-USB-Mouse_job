#ifndef MSX_H
#define MSX_H

#include <stdbool.h>
#include <stdint.h>

// Configura la PIO e i pin della porta joystick. Core 0, prima di avviare il
// core 1.
void msx_init(void);

// Ciclo del core 1: risponde al pin 8. Non ritorna.
void msx_nucleo1(void);

// Dal core 0 (report del mouse USB). Convenzione USB: X positivo a destra,
// Y positivo verso il basso.
void msx_mover(int dx, int dy);
void msx_botones(bool izquierdo, bool derecho);

// Passa alla scala di movimento successiva (torna alla prima dopo l'ultima).
// Restituisce il suo indice e in num/den la frazione. Core 0.
unsigned msx_escala_siguiente(uint8_t *num, uint8_t *den);
unsigned msx_escala(void);      // indice della scala attuale

// Numero di letture dell'MSX dall'avvio (per la console).
uint32_t msx_lecturas(void);

#endif
