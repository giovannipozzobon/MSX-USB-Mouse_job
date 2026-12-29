# Wiring diagram

*[Versione italiana](schema.md)*

Connection between the **Waveshare RP2350-USB-A** and the MSX joystick port
(DE-9). Pins and values taken from [placa-rp2350-usb-a.md](placa-rp2350-usb-a.md)
(in Italian) and from `firmware/src/pines.h`.

## Block diagram

```mermaid
flowchart LR
    M[USB mouse] -->|USB-A<br/>D+ GPIO12 / D- GPIO13| R[RP2350A<br/>PIO-USB host]
    R -->|USB-C<br/>console / programming| PC[PC]
    R -->|GPIO0-5 open-drain<br/>GPIO6 input| J[MSX joystick port<br/>DE-9]
```

## Connections to the MSX

```
   RP2350-USB-A (header P1)                        MSX DE-9 (joystick port)
  ┌──────────────────────────┐
  │ P1-1   GPIO0  (D0) ──────┼──────────────────────────  pin 1  (D0 / Up)
  │ P1-2   GPIO1  (D1) ──────┼──────────────────────────  pin 2  (D1 / Down)
  │ P1-3   GPIO2  (D2) ──────┼──────────────────────────  pin 3  (D2 / Left)
  │ P1-4   GPIO3  (D3) ──────┼──────────────────────────  pin 4  (D3 / Right)
  │ P1-5   GPIO4  (BTN L) ───┼──────────────────────────  pin 6  (Trigger A)
  │ P1-6   GPIO5  (BTN R) ───┼──────────────────────────  pin 7  (Trigger B)
  │ P1-7   GPIO6  (STROBE) ──┼──[ 1 kΩ ]────────────────  pin 8  (Strobe, MSX output)
  │ P1-17  GND ──────────────┼──────────────────────────  pin 9  (GND)
  │ P1-18  VSYS ─────────────┼──◄|── (Schottky) ────────  pin 5  (+5 V)
  └──────────────────────────┘
```

Notes:

- GPIO0-5 are **open-drain**: the firmware never drives the pin to 3.3 V, it
  only pulls it to GND or leaves it floating; the high level comes from the
  MSX's 5 V pull-ups.
- Internal pulls disabled on GPIO0-6.
- The Schottky diode (anode on the MSX pin 5 side, cathode on VSYS) keeps the
  MSX's 5 V from being joined to the PC's when the USB-C is connected. During
  development pin 5 can be left disconnected.
- GPIO7-10 remain free (second port, mouse/joystick selection).
- **Do not connect an Amiga mouse** to this port.

## DE-9 pinout (seen from the MSX)

| Pin | Joystick | MSX mouse | GPIO | Direction for the RP2350 |
|---|---|---|---|---|
| 1 | Up | D0 | GPIO0 | open-drain output |
| 2 | Down | D1 | GPIO1 | open-drain output |
| 3 | Left | D2 | GPIO2 | open-drain output |
| 4 | Right | D3 | GPIO3 | open-drain output |
| 5 | +5 V | +5 V | VSYS (through diode) | power supply |
| 6 | Trigger A | Left button | GPIO4 | open-drain output |
| 7 | Trigger B | Right button | GPIO5 | open-drain output |
| 8 | Output | Strobe | GPIO6 (through 1 kΩ) | input |
| 9 | GND | GND | GND | — |

## USB-A side and power supply

This block shows the board **as it leaves the factory**: R10-R13 are already on
the Waveshare board. **R13 must be removed** (see below). The only components to
add are the 1 kΩ resistor on pin 8 and the Schottky diode on the +5 V.

```
 3V3 ──[R13 1.5k]──┬── GPIO12 ──[R12 27Ω]── D+ ┐
                   │                           │  USB-A (J1)
 3V3 ──[R10 NC]────┬── GPIO13 ──[R11 27Ω]── D- ┤  → mouse
                                               │
 VSYS ──────────────────────────────────── VBUS┘

 USB-C: VBUS ── VSYS ── header pin 18 ── USB-A VBUS     (same node,
                                                         no diode or fuse)
 WS2812B LED ── GPIO16 (powered from 3V3)
```

- **Power supply in use**: the +5 V from pin 5 of the MSX DB9 is enough (through
  the diode, to VSYS); the USB-C is only for programming and for the console.
  Never connect the USB-C to the PC with the MSX pin 5 connected without the
  diode.
- The Schottky drops ~0.3-0.4 V (board at ~4.6 V): the 3.3 V LDO has plenty of
  margin.
- The current available on the MSX pin 5 is still to be measured (estimate:
  25-40 mA for the board + 20-100 mA for the mouse).
- **R13 (pull-up on D+) must be removed**: with R13 fitted the mouse is not
  recognised (verified on 19 December 2026).
- R10 is not fitted.
- Pico-PIO-USB uses PIO0; the MSX protocol uses PIO2; the LED uses PIO1.
