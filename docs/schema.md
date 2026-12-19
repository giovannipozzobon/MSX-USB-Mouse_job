# Schema di collegamento

Collegamento tra la **Waveshare RP2350-USB-A** e la porta joystick dell'MSX
(DE-9). Pin e valori ricavati da [placa-rp2350-usb-a.md](placa-rp2350-usb-a.md)
e da `firmware/src/pines.h`.

## Schema a blocchi

```mermaid
flowchart LR
    M[Mouse USB] -->|USB-A<br/>D+ GPIO12 / D- GPIO13| R[RP2350A<br/>host PIO-USB]
    R -->|USB-C<br/>console / programmazione| PC[PC]
    R -->|GPIO0-5 open-drain<br/>GPIO6 ingresso| J[Porta joystick MSX<br/>DE-9]
```

## Collegamenti verso l'MSX

```
   RP2350-USB-A (striscia P1)                      MSX DE-9 (porta joystick)
  ┌──────────────────────────┐
  │ P1-1   GPIO0  (D0) ──────┼──────────────────────────  pin 1  (D0 / Su)
  │ P1-2   GPIO1  (D1) ──────┼──────────────────────────  pin 2  (D1 / Giù)
  │ P1-3   GPIO2  (D2) ──────┼──────────────────────────  pin 3  (D2 / Sinistra)
  │ P1-4   GPIO3  (D3) ──────┼──────────────────────────  pin 4  (D3 / Destra)
  │ P1-5   GPIO4  (BTN SX) ──┼──────────────────────────  pin 6  (Fuoco A)
  │ P1-6   GPIO5  (BTN DX) ──┼──────────────────────────  pin 7  (Fuoco B)
  │ P1-7   GPIO6  (STROBE) ──┼──[ 1 kΩ ]────────────────  pin 8  (Strobe, uscita MSX)
  │ P1-17  GND ──────────────┼──────────────────────────  pin 9  (GND)
  │ P1-18  VSYS ─────────────┼──◄|── (Schottky) ────────  pin 5  (+5 V)
  └──────────────────────────┘
```

Note:

- GPIO0-5 sono **open-drain**: il firmware non porta mai il pin a 3,3 V, lo
  porta solo a GND o lo lascia flottante; il livello alto lo danno i pull-up a
  5 V dell'MSX.
- Pull interni disattivati su GPIO0-6.
- Il diodo Schottky (anodo lato MSX pin 5, catodo su VSYS) serve per non unire i
  5 V dell'MSX con quelli del PC quando l'USB-C è collegato. Durante lo sviluppo
  si può lasciare scollegato il pin 5.
- GPIO7-10 restano liberi (seconda porta, selezione mouse/joystick).
- **Non collegare un mouse Amiga** a questa porta.

## Piedinatura del DE-9 (visto dall'MSX)

| Pin | Joystick | Mouse MSX | GPIO | Direzione per l'RP2350 |
|---|---|---|---|---|
| 1 | Su | D0 | GPIO0 | uscita open-drain |
| 2 | Giù | D1 | GPIO1 | uscita open-drain |
| 3 | Sinistra | D2 | GPIO2 | uscita open-drain |
| 4 | Destra | D3 | GPIO3 | uscita open-drain |
| 5 | +5 V | +5 V | VSYS (via diodo) | alimentazione |
| 6 | Fuoco A | Pulsante sinistro | GPIO4 | uscita open-drain |
| 7 | Fuoco B | Pulsante destro | GPIO5 | uscita open-drain |
| 8 | Uscita | Strobe | GPIO6 (via 1 kΩ) | ingresso |
| 9 | GND | GND | GND | — |

## Lato USB-A e alimentazione

Questo blocco mostra la scheda **com'è fatta di fabbrica**: R10-R13 sono già
sulla scheda Waveshare. **R13 va rimossa** (vedi sotto). Gli unici componenti da
aggiungere sono la resistenza da 1 kΩ sul pin 8 e il diodo Schottky sul +5 V.

```
 3V3 ──[R13 1,5k]──┬── GPIO12 ──[R12 27Ω]── D+ ┐
                   │                           │  USB-A (J1)
 3V3 ──[R10 NC]────┬── GPIO13 ──[R11 27Ω]── D- ┤  → mouse
                                               │
 VSYS ──────────────────────────────────── VBUS┘

 USB-C: VBUS ── VSYS ── pin 18 striscia ── VBUS USB-A   (stesso nodo,
                                                         senza diodo né fusibile)
 LED WS2812B ── GPIO16 (alimentato da 3V3)
```

- **Alimentazione in uso**: basta il +5 V del pin 5 del DB9 dell'MSX (tramite
  diodo, su VSYS); l'USB-C serve solo per programmare e per la console. Non
  collegare mai l'USB-C al PC con il pin 5 dell'MSX collegato senza il diodo.
- Lo Schottky fa cadere ~0,3-0,4 V (scheda a ~4,6 V): il LDO da 3,3 V ha ampio
  margine.
- La corrente disponibile sul pin 5 dell'MSX è da misurare (stima: 25-40 mA
  scheda + 20-100 mA mouse).
- **R13 (pull-up di D+) va rimossa**: con R13 montata il mouse non viene
  riconosciuto (verificato il 19-dic-2026).
- R10 non è montata.
- Pico-PIO-USB usa PIO0; il protocollo MSX usa PIO2; il LED usa PIO1.
