cmake_minimum_required(VERSION 3.13)

# La scheda è già nell'SDK: USB-A su GPIO12/13, flash da 2 MB.
set(PICO_BOARD waveshare_rp2350_usb_a)

# Pico-PIO-USB 0.7.3, copia locale (l'SDK non la include). Va definita prima di
# pico_sdk_init: lì TinyUSB costruisce la libreria tinyusb_pico_pio_usb.
set(PICO_PIO_USB_PATH ${CMAKE_CURRENT_LIST_DIR}/lib/Pico-PIO-USB)

include(pico_sdk_import.cmake)

project(msx_usb_mouse C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_compile_options(-Wall -O2)

add_executable(msx_usb_mouse
    src/main.c
    src/led.c
    src/msx.c
    src/usb.c
)

pico_generate_pio_header(msx_usb_mouse ${CMAKE_CURRENT_LIST_DIR}/src/msx.pio)
pico_generate_pio_header(msx_usb_mouse ${CMAKE_CURRENT_LIST_DIR}/src/led.pio)

# src/ per primo: lì c'è tusb_config.h con device (USB-C) e host (USB-A).
target_include_directories(msx_usb_mouse PRIVATE src)

# Console tramite l'USB-C. L'USB-A è l'host via PIO.
pico_enable_stdio_usb(msx_usb_mouse 1)
pico_enable_stdio_uart(msx_usb_mouse 0)

# Collegando tinyusb_host, pico_stdio_usb presume che l'applicazione gestisca
# tutto TinyUSB e disattiva i propri descriptor e il proprio tusb_init(). Li si
# riattiva. Il task di background no: tud_task() sta nel ciclo principale
# insieme a tuh_task(), così device e host non si interrompono a vicenda. Per lo
# stesso motivo viene disattivato il riavvio in BOOTSEL all'apertura della
# console a 1200 baud, usato da grabar.py.
target_compile_definitions(msx_usb_mouse PRIVATE
    PICO_STDIO_USB_USE_DEFAULT_DESCRIPTORS=1
    PICO_STDIO_USB_ENABLE_TINYUSB_INIT=1
    PICO_STDIO_USB_ENABLE_IRQ_BACKGROUND_TASK=0
    PICO_ENABLE_USB_RESET_VIA_BAUD_RATE=1
)

target_link_libraries(msx_usb_mouse
    pico_stdlib
    pico_multicore
    hardware_pio
    tinyusb_host
    tinyusb_pico_pio_usb
)

pico_add_extra_outputs(msx_usb_mouse)
