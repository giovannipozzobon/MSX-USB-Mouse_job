#ifndef LED_H
#define LED_H

#include <stdbool.h>

// LED RGB della scheda: il colore indica la scala del movimento e lampeggia
// mentre il mouse viene usato. Senza mouse collegato resta bianco tenue.
// Tutto dal core 0.
void led_init(void);
void led_tarea(void);           // nel ciclo principale

void led_mouse(bool conectado);
void led_actividad(void);       // a ogni movimento o cambio di pulsanti

#endif
