// Configurazione di TinyUSB: device sull'USB-C (console) e host sull'USB-A
// (mouse, tramite PIO).
//
// L'host NON viene dichiarato con CFG_TUSB_RHPORT1_MODE di proposito: così
// tusb_init(), chiamato da pico_stdio_usb, avvia solo il device, e l'host lo
// avvia usb.c con tuh_init(1) dopo aver configurato i pin di Pico-PIO-USB.

#ifndef TUSB_CONFIG_H_
#define TUSB_CONFIG_H_

#ifndef CFG_TUSB_MCU
#error CFG_TUSB_MCU deve provenire dall'SDK
#endif

#ifndef CFG_TUSB_OS
#define CFG_TUSB_OS             OPT_OS_PICO
#endif
#ifndef CFG_TUSB_DEBUG
#define CFG_TUSB_DEBUG          0
#endif

// Device: USB nativo (rhport 0), solo CDC per la console di pico_stdio_usb.
#define CFG_TUSB_RHPORT0_MODE   OPT_MODE_DEVICE
#define CFG_TUD_ENDPOINT0_SIZE  64
#define CFG_TUD_CDC             1
#define CFG_TUD_CDC_RX_BUFSIZE  64
#define CFG_TUD_CDC_TX_BUFSIZE  256
#define CFG_TUD_CDC_EP_BUFSIZE  64
#define CFG_TUD_VENDOR          0

// Host: Pico-PIO-USB sul rhport 1. Con hub, nel caso il mouse sia un ricevitore
// wireless che si presenta dietro a uno.
#define CFG_TUH_ENABLED             1
#define CFG_TUH_RPI_PIO_USB         1
#define CFG_TUH_ENUMERATION_BUFSIZE 256
#define CFG_TUH_HUB                 1
#define CFG_TUH_DEVICE_MAX          4
#define CFG_TUH_HID                 (3 * CFG_TUH_DEVICE_MAX)
#define CFG_TUH_HID_EPIN_BUFSIZE    64
#define CFG_TUH_HID_EPOUT_BUFSIZE   64

#endif
