// Lato MSX: protocollo del mouse nella porta joystick.
//
// Il core 0 (USB) scala il movimento e lo accumula in due totali che possono
// solo crescere o decrescere; il core 1 ricorda quanto ha già consegnato e a
// ogni lettura dell'MSX invia la differenza, saturata a 8 bit. Ciò che non
// entra viene scartato: se restasse per la lettura successiva, dopo un
// movimento rapido il cursore continuerebbe a muoversi a mano ferma. Ogni
// totale è scritto da un solo core ed è una parola a 32 bit, quindi non serve
// alcun lock.

#include "msx.h"
#include "pines.h"
#include "msx.pio.h"

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"

#define PIO_MSX     pio2        // pio0 è di Pico-PIO-USB
#define SM_MSX      0

// Se il pin 8 resta fermo più di questo, la lettura successiva parte da X alto.
// Valore provvisorio: resta da misurarlo su un MSX con un mouse originale
// (docs/plan.md, passo 4). Per come è fatta l'attesa nella PIO, il limite
// reale cade tra 1 e 1,5 volte questo valore.
#define TIEMPO_REINICIO_US  1000

// Scale del movimento (frazione di ogni conteggio USB che arriva all'MSX). Un
// mouse USB ha molti più conteggi per centimetro di uno MSX a sfera.
static const struct { uint8_t num, den; } escalas[] = {
    {1, 1}, {1, 2}, {1, 3}, {1, 4},
};
#define ESCALAS         (sizeof escalas / sizeof escalas[0])
#define ESCALA_INICIAL  1       // 1/2

static volatile int32_t total_x, total_y;      // scritto dal core 0
static volatile uint32_t lecturas;             // scritto dal core 1

// Solo core 0: scala scelta e resto della divisione per asse.
static unsigned escala = ESCALA_INICIAL;
static int32_t resto_x, resto_y;

static void pin_open_drain(uint pin)
{
    gpio_init(pin);
    gpio_disable_pulls(pin);
    gpio_put(pin, 0);
    gpio_set_dir(pin, GPIO_IN);                 // rilasciato = 1 per l'MSX
}

void msx_init(void)
{
    pin_open_drain(PIN_BOTON_IZQ);
    pin_open_drain(PIN_BOTON_DER);

    uint offset = pio_add_program(PIO_MSX, &msx_mouse_program);
    pio_sm_config c = msx_mouse_program_get_default_config(offset);
    sm_config_set_out_pins(&c, PIN_DATOS, 4);
    sm_config_set_in_pins(&c, PIN_STROBE);
    sm_config_set_jmp_pin(&c, PIN_STROBE);
    sm_config_set_out_shift(&c, true, false, 32);  // a destra: prima X alto
    sm_config_set_clkdiv(&c, 1.0f);

    for (uint i = 0; i < 4; i++) {
        uint pin = PIN_DATOS + i;
        pio_gpio_init(PIO_MSX, pin);
        gpio_disable_pulls(pin);
        // OE invertita: pindirs 1 = rilasciato (1), pindirs 0 = a GND (0).
        gpio_set_oeover(pin, GPIO_OVERRIDE_INVERT);
    }
    gpio_init(PIN_STROBE);
    gpio_disable_pulls(PIN_STROBE);
    gpio_set_dir(PIN_STROBE, GPIO_IN);

    pio_sm_init(PIO_MSX, SM_MSX, offset, &c);
    pio_sm_set_pins_with_mask(PIO_MSX, SM_MSX, 0, 0xFu << PIN_DATOS);
    // Parte mostrando 0 sui quattro pin (nessun movimento).
    pio_sm_set_pindirs_with_mask(PIO_MSX, SM_MSX, 0, 0xFu << PIN_DATOS);

    // Limite di attesa nell'ISR, contato con il giro da 2 cicli (con il
    // pin 8 a 1 il giro è da 3 e il limite cade 1,5 volte più tardi).
    uint32_t mhz = clock_get_hz(clk_sys) / 1000000;
    pio_sm_put_blocking(PIO_MSX, SM_MSX, TIEMPO_REINICIO_US * mhz / 2);
    pio_sm_exec(PIO_MSX, SM_MSX, pio_encode_pull(false, true));
    pio_sm_exec(PIO_MSX, SM_MSX, pio_encode_mov(pio_isr, pio_osr));

    pio_interrupt_clear(PIO_MSX, 0);
    pio_sm_set_enabled(PIO_MSX, SM_MSX, true);
}

// Movimento in sospeso su un asse, saturato a ciò che entra in un byte con
// segno. Si mantiene in -127..127 per poterne invertire il segno senza
// overflow. L'eccesso viene scartato (si considera tutto consegnato).
static inline int8_t tomar(int32_t total, int32_t *entregado)
{
    int32_t d = total - *entregado;
    if (d > 127) d = 127;
    if (d < -127) d = -127;
    *entregado = total;
    return (int8_t)d;
}

void __not_in_flash_func(msx_nucleo1)(void)
{
    int32_t entregado_x = 0, entregado_y = 0;

    for (;;) {
        // Attesa attiva, senza interrupt su questo core: è ciò che permette
        // di rispondere in poche centinaia di ns.
        while (!pio_interrupt_get(PIO_MSX, 0))
            tight_loop_contents();
        pio_interrupt_clear(PIO_MSX, 0);

        // L'MSX conta X positivo a sinistra e Y positivo verso l'alto:
        // al contrario dell'USB.
        uint8_t x = (uint8_t)(-tomar(total_x, &entregado_x));
        uint8_t y = (uint8_t)(-tomar(total_y, &entregado_y));

        uint32_t palabra = (x >> 4) | (x & 0xF) << 4
                         | (y >> 4) << 8 | (y & 0xF) << 12;
        pio_sm_put(PIO_MSX, SM_MSX, palabra);
        lecturas++;
    }
}

// Scala un asse conservando il resto, così i movimenti lenti non si perdono
// per arrotondamento. La divisione in C tronca verso 0: il resto mantiene il
// segno e si compensa da solo al ritorno.
static inline int32_t escalar(int d, int32_t *resto)
{
    int32_t v = *resto + d * escalas[escala].num;
    int32_t q = v / escalas[escala].den;
    *resto = v - q * escalas[escala].den;
    return q;
}

void msx_mover(int dx, int dy)
{
    total_x += escalar(dx, &resto_x);
    total_y += escalar(dy, &resto_y);
}

unsigned msx_escala(void)
{
    return escala;
}

unsigned msx_escala_siguiente(uint8_t *num, uint8_t *den)
{
    escala = (escala + 1) % ESCALAS;
    resto_x = resto_y = 0;
    *num = escalas[escala].num;
    *den = escalas[escala].den;
    return escala;
}

void msx_botones(bool izquierdo, bool derecho)
{
    // Premuto = pin a GND.
    gpio_set_dir(PIN_BOTON_IZQ, izquierdo ? GPIO_OUT : GPIO_IN);
    gpio_set_dir(PIN_BOTON_DER, derecho ? GPIO_OUT : GPIO_IN);
}

uint32_t msx_lecturas(void)
{
    return lecturas;
}
