# Firmware 0.3

Primo scheletro (04-nov-2026). **Provato su MSX il 19-dic-2026 e funzionante**
con `MOUSETST.COM`: movimento corretto su entrambi gli assi senza inversione,
pulsanti sinistro e destro, LED e cambio di scala con la rotella. Prerequisito:
**R13 rimossa** dalla scheda (vedi [placa-rp2350-usb-a.md](placa-rp2350-usb-a.md)).

## Compilare e caricare

```
cd firmware
.\build.ps1            # oppure .\build.ps1 -Clean
```

Produce `firmware/build/msx_usb_mouse.uf2`. Per caricarlo, con la scheda
collegata tramite l'USB-C:

```
python grabar.py       # richiede pyserial (pip install pyserial)
```

Apre la console a 1200 baud, la scheda si riavvia da sola in BOOTSEL, copia il
`.uf2` sull'unità RP2350 e attende che la console ritorni. Deve gestirlo il
firmware già caricato: la prima volta (o se si è bloccato) bisogna farlo a
mano, tenendo premuto BOOT, premendo RESET, rilasciando BOOT e copiando il
`.uf2` sull'unità che compare (oppure eseguendo `grabar.py`, che se vede già
l'unità copia direttamente).

Collegando `tinyusb_host` l'SDK disattiva quel riavvio a 1200 baud; si riattiva
con `PICO_ENABLE_USB_RESET_VIA_BAUD_RATE=1` in `CMakeLists.txt`.

Usa il bundle di `~/.pico-sdk` (SDK 2.3.0, GCC 14.2), come `MSX-SDF-Pico`.
Pico-PIO-USB **0.7.3** è copiato in `firmware/lib/Pico-PIO-USB` (senza `.git`
né esempi) perché l'SDK non lo include.

## Com'è strutturato

| File | Cosa fa |
|---|---|
| `src/pines.h` | GPIO dell'MSX e dell'USB-A, clock a 120 MHz |
| `src/main.c` | Avvio: clock, console, PIO dell'MSX, core 1, host USB |
| `src/usb.c` | Host USB tramite PIO; mouse in modalità boot; console dell'USB-C |
| `src/msx.c` | Accumulo del movimento, pulsanti, ciclo del core 1 |
| `src/led.c`, `src/led.pio` | LED WS2812B (GPIO16, PIO1): scala e attività |
| `src/msx.pio` | Segue il pin 8 ed emette i 4 nibble |
| `grabar.py` | Programma il `.uf2` tramite l'USB-C senza toccare i pulsanti |
| `src/tusb_config.h` | TinyUSB: device CDC sul rhport 0, host PIO sul rhport 1 |

- **Core 0**: `tud_task()` (console) e `tuh_task()` (mouse) nel ciclo
  principale. Ogni report del mouse viene scalato (vedi sotto), sommato a due
  totali a 32 bit e aggiorna i pulsanti (GPIO4/5 in open-drain, direttamente,
  senza passare dalla PIO).
- **Core 1**: attesa attiva, senza interrupt, in RAM. Quando la PIO segnala
  (IRQ 0) che è arrivato il primo fronte di una lettura, calcola ciò che resta
  da consegnare, lo satura a -127..127, ne inverte il segno (convenzione MSX) e
  invia i 4 nibble tramite la FIFO. Ciò che supera 127 **viene scartato**: se
  restasse in sospeso (come nella 0.1), dopo un movimento rapido il cursore
  continuerebbe a muoversi a mano ferma.
- **PIO2, SM0**: ogni fronte del pin 8 emette il nibble successivo. Se il pin 8
  resta fermo per più di `TIEMPO_REINICIO_US` (1 ms, provvisorio; il limite
  reale cade tra 1 e 1,5 ms), la lettura successiva riparte da X alto.
  Pico-PIO-USB usa PIO0.
- **Open-drain**: i dati si pilotano con `pindirs` e l'OE invertita tramite
  l'override del GPIO; il valore di uscita resta sempre 0. Non vengono mai
  emessi 3,3 V verso l'MSX.
- Clock a 120 MHz: Pico-PIO-USB richiede un multiplo di 12 MHz.

## Scala del movimento (0.2)

Un mouse USB ha molti più conteggi per centimetro di un mouse MSX a sfera, e
nella 0.1 il cursore era troppo brusco. Ora ogni conteggio USB viene
moltiplicato per una frazione (tabella `escalas` in `msx.c`: 1/1, 1/2, 1/3,
1/4; parte da 1/2). Il resto della divisione viene conservato per asse, così i
movimenti lenti non si perdono. Il **pulsante centrale (la rotella)** passa
alla scala successiva e la console mostra `Escala n: a/b`. Non viene salvata:
al riavvio torna a 1/2.

## LED (0.3)

Il WS2812B della scheda (GPIO16) usa PIO1: PIO0 è di Pico-PIO-USB e PIO2
dell'MSX. Il colore indica la scala; mentre arrivano movimenti o pulsanti dal
mouse lampeggia (60 ms acceso, 60 spento) e continua così per 150 ms dopo
l'ultimo.

| LED | Stato |
|---|---|
| Bianco tenue | Nessun mouse |
| Rosso | Scala 1/1 |
| Verde | Scala 1/2 (all'avvio) |
| Blu | Scala 1/3 |
| Viola | Scala 1/4 |

Luminosità bassa di proposito (tabella `colores` in `led.c`).

## Console (USB-C)

- Quando si collega un dispositivo: `USB: HID vvvv:pppp ... mouse` (oppure lo
  ignora se è una tastiera o non ha protocollo boot).
- Mentre l'MSX legge il mouse: `MSX: N lecturas/s` una volta al secondo.
  Con il DB9 scollegato possono comparire righe spurie: GPIO6 non ha pull e
  raccoglie disturbi.
- Il messaggio di avvio `MSX-USB-Mouse 0.3` esce prima che si apra la console
  e di solito non si vede.
- Su macOS: `screen /dev/tty.usbmodemXXXX 115200` (uscita: Ctrl-A, K, Y).

## Ipotesi sull'hardware

Confermate dalla prova del 19-dic-2026 (cursore corretto in `MOUSETST.COM`):

- Ogni fronte fa avanzare un nibble, nell'ordine X alto, X basso, Y alto,
  Y basso.
- Il segno: X positivo = sinistra, Y positivo = su (nessuna inversione
  necessaria).
- D0-D3 sui pin 1-4 in quest'ordine.
- La console sull'USB-C e l'host PIO convivono sul core 0.

Ancora da misurare:

- Il tempo di reinizializzazione della sequenza (`TIEMPO_REINICIO_US`).
- La lettura dal BASIC (`PAD()`) e con software reale.
- La corrente assorbita da scheda + mouse sul pin 5 dell'MSX.

## Cosa manca

- Mouse che parlano solo *report protocol* (bisogna leggere il descrittore).
- Protocollo esteso (rotella, pulsanti 3-5).
- Modalità joystick.
