# Waveshare RP2350-USB-A

*[Versione italiana](placa-rp2350-usb-a.md)*

Data from the Waveshare wiki, from CNX Software and from the official
schematic
([RP2350-USB-A.pdf](https://files.waveshare.com/wiki/RP2350-USB-A/RP2350-USB-A.pdf),
read on 4 November 2026). The MercadoLibre listing could not be read (403).

## Summary

| Item | Data |
|---|---|
| Chip | RP2350A (QFN-60), revision A4, up to 150 MHz |
| Memory | 520 KB SRAM, external W25Q16JV flash (**2 MB**) |
| Crystal | 12 MHz |
| Regulator | RT9013-33 (500 mA LDO), VSYS input |
| USB-C | Native USB of the RP2350 (27 Ω in series), CC1/CC2 with 5.1 kΩ to GND |
| USB-A | **D+ = GPIO12, D- = GPIO13** (27 Ω in series), VBUS = VSYS |
| LED | WS2812B on **GPIO16**, powered from 3V3 |
| Buttons | Key1 = BOOT (QSPI_SS), Key2 = RESET (RUN) |
| Size | 33 x 17.5 mm |

## Header P1 (18 pins)

| Pin | Signal | | Pin | Signal |
|---|---|---|---|---|
| 1 | GPIO0 | | 10 | GPIO9 |
| 2 | GPIO1 | | 11 | GPIO10 |
| 3 | GPIO2 | | 12 | GPIO26 / ADC0 |
| 4 | GPIO3 | | 13 | GPIO27 / ADC1 |
| 5 | GPIO4 | | 14 | GPIO28 / ADC2 |
| 6 | GPIO5 | | 15 | GPIO29 / ADC3 |
| 7 | GPIO6 | | 16 | 3V3 |
| 8 | GPIO7 | | 17 | GND |
| 9 | GPIO8 | | 18 | **VSYS** |

The 15 available GPIOs are **GPIO0-10** (consecutive) and **GPIO26-29** (with
ADC). GPIO11, 14, 15 and 17-25 are not brought out.

## The USB-A port (J1)

```
3V3 ──[R10 NC/1.5k]──┬── GPIO13 ──[R11 27Ω]── DATA-
                     
3V3 ──[R13 1.5k]─────┬── GPIO12 ──[R12 27Ω]── DATA+
VSYS ─────────────────────────────────────── VBUS
```

- **R13 is a 1.5 kΩ pull-up on D+**: it makes the port present itself as a
  *full-speed device*. The FAQ in the Waveshare wiki notes that it may have to be
  removed to use the port as a **host**: with R13 fitted the host always sees D+
  high, it might not detect connection/disconnection (hot-swap), and a
  *low-speed* mouse (which puts its own pull-up on D-) would conflict with it.
- **It must be removed** (verified on 19 December 2026): with R13 fitted the
  board did not recognise the mouse (two different mice, dim white LED, no
  `USB: HID ...` line in the console). With R13 removed, the mouse is recognised
  at once. Position on the board:
  https://www.waveshare.com/wiki/File:RP2350-USB-A-R13.png
- R10 (on D-, not fitted) is the option for a low-speed device. Leave it
  unfitted.
- The 15 kΩ pull-downs that a host needs are not on the board: Pico-PIO-USB uses
  the internal pull-downs of the RP2350. Revision A4 no longer has the E9 problem
  with the internal pull-downs.
- D- = D+ + 1, as Pico-PIO-USB requires (`pin_dp = 12`).

## Power supply: VSYS is a single node

**USB-C VBUS = VSYS = header pin 18 = USB-A VBUS**, with no diode, no fuse and no
switch. Consequences:

- The mouse takes its 5 V from whatever powers the board.
- If VSYS (pin 18) is powered from **pin 5 of the MSX joystick port** and the
  USB-C is also connected to a PC, **the 5 V of the MSX and of the PC are joined
  together**. For development you need a Schottky diode (or an ideal diode)
  between the MSX and VSYS, or simply leave pin 5 disconnected while programming.
- The 3.3 V regulator is a 500 mA LDO powered from VSYS: if the MSX supplies
  slightly less than 5 V, there is still plenty of margin.
- **Normal use**: it is enough to power the board from pin 5 of the MSX DB9
  (connected to VSYS). The USB-C is only for programming and for the console.
- **Never connect the USB-C to the PC and the MSX pin 5 together without the
  Schottky diode** (anode on pin 5, cathode on VSYS). With the diode the
  connection is safe; without it, disconnect pin 5 while programming.
- The Schottky drops ~0.3-0.4 V: the board receives ~4.6 V. The 3.3 V LDO has
  plenty of margin; the mouse receives a slightly lower voltage, which is usually
  tolerated.
- Consumption still to be measured: RP2350 at 150 MHz with PIO-USB (~25-40 mA) +
  mouse (~20-100 mA). The real limit is what pin 5 of the MSX can supply (not yet
  known; optical mice with a bright LED or backlighting may draw more). Before
  building everything: measure the actual current with a multimeter, powering the
  board from a 5 V supply with the mouse connected.

## Pins for the MSX

Use **GPIO0-10** and leave out GPIO26-29: the RP2350 pins with ADC are **not** 5 V
tolerant, and the MSX pull-ups are at 5 V.

Proposal (all on the header, in order):

| GPIO | P1 pin | MSX DE-9 | Use |
|---|---|---|---|
| GPIO0 | 1 | 1 | D0 (open-drain) |
| GPIO1 | 2 | 2 | D1 (open-drain) |
| GPIO2 | 3 | 3 | D2 (open-drain) |
| GPIO3 | 4 | 4 | D3 (open-drain) |
| GPIO4 | 5 | 6 | Left button (open-drain) |
| GPIO5 | 6 | 7 | Right button (open-drain) |
| GPIO6 | 7 | 8 | MSX strobe (input, no pull) |
| — | 17 | 9 | GND |
| — | 18 | 5 | +5 V (with diode, see above) |

- GPIO0-3 consecutive: the PIO outputs the whole nibble with `out pindirs, 4`
  (open-drain = value fixed at 0 and the direction is driven: 1 → output at 0,
  0 → input, and the MSX pull-up gives the 1). The nibble must be inverted first.
- GPIO6 is adjacent so that the same SM can use it with `wait pin` / `jmp pin`.
- GPIO7-10 remain free (for example for a second port, or to choose mouse/joystick
  mode with a jumper).
- A series resistor (1 kΩ) on pin 8 is advisable as a precaution: the RP2350's 5 V
  tolerance only holds with IOVDD powered, and during development the board may be
  off while the MSX is on.
- Disable the internal pulls on GPIO0-6.

## Components: already present and to be added

| Component | Status |
|---|---|
| R11, R12 (27 Ω in series on D-/D+) | Already on the board |
| R13 (1.5 kΩ pull-up on D+) | **To be removed** (necessary for the USB host) |
| R10 (on D-) | Not fitted (NC): leave it like that |
| 1 kΩ resistor in series on pin 8 (GPIO6) | **To be added** |
| Schottky diode between MSX pin 5 and VSYS | **To be added** (necessary if the USB-C is connected too) |
