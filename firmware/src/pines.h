// Pin dell'adattatore (docs/placa-rp2350-usb-a.md).
//
// Tutto ciò che va all'MSX è su GPIO0-6: i GPIO26-29 (ADC) non tollerano 5 V e
// l'MSX ha pull-up a 5 V nella porta joystick.

#ifndef PINES_H
#define PINES_H

// Porta joystick dell'MSX
#define PIN_DATOS       0   // GPIO0-3 -> pin 1-4 (D0-D3), open-drain
#define PIN_BOTON_IZQ   4   // GPIO4   -> pin 6 (fuoco A), open-drain
#define PIN_BOTON_DER   5   // GPIO5   -> pin 7 (fuoco B), open-drain
#define PIN_STROBE      6   // GPIO6   <- pin 8 (con 1 kohm in serie)

// LED RGB WS2812B della scheda
#define PIN_LED         16

// USB-A (host tramite PIO). D- è D+ + 1. R13 (pull-up di D+) va rimossa
// dalla scheda, altrimenti il mouse non viene riconosciuto.
#define PIN_USB_DP      12

// Frequenza di sistema: Pico-PIO-USB richiede un multiplo di 12 MHz.
#define RELOJ_KHZ       120000

#endif
