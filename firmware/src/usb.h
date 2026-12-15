#ifndef USB_H
#define USB_H

// Host USB sull'USB-A; usb_tarea() gestisce anche la console dell'USB-C.
// Entrambe dal core 0.
void usb_init(void);
void usb_tarea(void);

#endif
