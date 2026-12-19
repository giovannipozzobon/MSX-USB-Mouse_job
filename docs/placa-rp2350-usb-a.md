# Waveshare RP2350-USB-A

Dati dalla wiki di Waveshare, da CNX Software e dallo schema elettrico
ufficiale
([RP2350-USB-A.pdf](https://files.waveshare.com/wiki/RP2350-USB-A/RP2350-USB-A.pdf),
letto il 04-nov-2026). L'inserzione su MercadoLibre non si è potuta leggere
(403).

## Riepilogo

| Voce | Dato |
|---|---|
| Chip | RP2350A (QFN-60), revisione A4, fino a 150 MHz |
| Memoria | 520 KB SRAM, flash esterna W25Q16JV (**2 MB**) |
| Quarzo | 12 MHz |
| Regolatore | RT9013-33 (LDO da 500 mA), ingresso VSYS |
| USB-C | USB nativo dell'RP2350 (27 Ω in serie), CC1/CC2 con 5,1 kΩ a GND |
| USB-A | **D+ = GPIO12, D- = GPIO13** (27 Ω in serie), VBUS = VSYS |
| LED | WS2812B su **GPIO16**, alimentato da 3V3 |
| Pulsanti | Key1 = BOOT (QSPI_SS), Key2 = RESET (RUN) |
| Dimensioni | 33 x 17,5 mm |

## Striscia P1 (18 pin)

| Pin | Segnale | | Pin | Segnale |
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

I 15 GPIO disponibili sono **GPIO0-10** (consecutivi) e **GPIO26-29** (con
ADC). GPIO11, 14, 15 e 17-25 non sono esposti.

## La porta USB-A (J1)

```
3V3 ──[R10 NC/1.5k]──┬── GPIO13 ──[R11 27Ω]── DATA-
                     
3V3 ──[R13 1.5k]─────┬── GPIO12 ──[R12 27Ω]── DATA+
VSYS ─────────────────────────────────────── VBUS
```

- **R13 è un pull-up da 1,5 kΩ su D+**: fa sì che la porta si presenti come
  *device full-speed*. La FAQ della wiki di Waveshare segnala che per usarla
  come **host** potrebbe servire rimuoverla: con R13 montata l'host vede sempre
  D+ alto, potrebbe non rilevare connessione/disconnessione (hot-swap) e un
  mouse *low-speed* (che mette il suo pull-up su D-) andrebbe in conflitto.
- **Va rimossa** (verificato il 19-dic-2026): con R13 montata la scheda non
  riconosceva il mouse (due mouse diversi, LED bianco tenue, nessuna riga
  `USB: HID ...` in console). Tolta R13, il mouse viene riconosciuto subito.
  Posizione sulla scheda: https://www.waveshare.com/wiki/File:RP2350-USB-A-R13.png
- R10 (su D-, non montata) è l'opzione per un device low-speed. Lasciarla non
  montata.
- I pull-down da 15 kΩ necessari a un host non sono sulla scheda:
  Pico-PIO-USB usa i pull-down interni dell'RP2350. La revisione A4 non ha più
  il problema E9 dei pull-down interni.
- D- = D+ + 1, come richiede Pico-PIO-USB (`pin_dp = 12`).

## Alimentazione: VSYS è un unico nodo

**VBUS dell'USB-C = VSYS = pin 18 della striscia = VBUS dell'USB-A**, senza
diodo, senza fusibile e senza switch. Conseguenze:

- Il mouse prende i 5 V da ciò che alimenta la scheda.
- Se si alimenta VSYS (pin 18) dal **pin 5 del joystick dell'MSX** e in più si
  collega l'USB-C a un PC, **si uniscono i 5 V dell'MSX e quelli del PC**. Per
  lo sviluppo serve un diodo Schottky (o un ideal diode) tra l'MSX e VSYS,
  oppure semplicemente non collegare il pin 5 durante la programmazione.
- Il regolatore da 3,3 V è un LDO da 500 mA alimentato da VSYS: se l'MSX fornisce
  qualcosa meno di 5 V, il margine resta comunque ampio.
- **Uso normale**: basta alimentare la scheda dal pin 5 del DB9 dell'MSX
  (collegato a VSYS). L'USB-C serve solo per programmare e per la console.
- **Mai USB-C al PC e pin 5 dell'MSX insieme senza il diodo Schottky** (anodo
  sul pin 5, catodo su VSYS). Con il diodo il collegamento è sicuro; senza,
  scollegare il pin 5 durante la programmazione.
- Lo Schottky fa cadere ~0,3-0,4 V: la scheda riceve ~4,6 V. Il LDO da 3,3 V ha
  ampio margine; il mouse riceve una tensione un po' più bassa, di solito
  tollerata.
- Consumo da misurare: RP2350 a 150 MHz con PIO-USB (~25-40 mA) + mouse
  (~20-100 mA). Il limite reale è ciò che eroga il pin 5 dell'MSX (dato non
  ancora noto; i mouse ottici con LED forte o retroilluminazione possono
  consumare di più). Prima di costruire tutto: misurare la corrente reale con
  un multimetro, alimentando la scheda da un alimentatore a 5 V con il mouse
  collegato.

## Pin per l'MSX

Usare **GPIO0-10** e lasciare fuori GPIO26-29: i pin con ADC dell'RP2350 **non**
sono tolleranti a 5 V, e i pull-up dell'MSX sono a 5 V.

Proposta (tutti sulla striscia, in ordine):

| GPIO | Pin P1 | DE-9 MSX | Uso |
|---|---|---|---|
| GPIO0 | 1 | 1 | D0 (open-drain) |
| GPIO1 | 2 | 2 | D1 (open-drain) |
| GPIO2 | 3 | 3 | D2 (open-drain) |
| GPIO3 | 4 | 4 | D3 (open-drain) |
| GPIO4 | 5 | 6 | Pulsante sinistro (open-drain) |
| GPIO5 | 6 | 7 | Pulsante destro (open-drain) |
| GPIO6 | 7 | 8 | Strobe dell'MSX (ingresso, senza pull) |
| — | 17 | 9 | GND |
| — | 18 | 5 | +5 V (con diodo, vedi sopra) |

- GPIO0-3 consecutivi: la PIO emette l'intero nibble con `out pindirs, 4`
  (open-drain = valore fisso a 0 e si pilota la direzione: 1 → uscita a 0,
  0 → ingresso e il pull-up dell'MSX dà l'1). Bisogna invertire il nibble
  prima.
- GPIO6 è adiacente così che la stessa SM possa usarlo con `wait pin` /
  `jmp pin`.
- Restano liberi GPIO7-10 (ad esempio per una seconda porta o per scegliere la
  modalità mouse/joystick con un jumper).
- Sul pin 8 conviene una resistenza in serie (1 kΩ) per precauzione: la
  tolleranza a 5 V dell'RP2350 vale solo con IOVDD alimentato, e in fase di
  sviluppo la scheda può essere spenta con l'MSX acceso.
- Disattivare i pull interni su GPIO0-6.

## Componenti: già presenti e da aggiungere

| Componente | Stato |
|---|---|
| R11, R12 (27 Ω in serie su D-/D+) | Già sulla scheda |
| R13 (pull-up 1,5 kΩ su D+) | **Da rimuovere** (necessario per l'host USB) |
| R10 (su D-) | Non montata (NC): lasciarla così |
| Resistenza 1 kΩ in serie sul pin 8 (GPIO6) | **Da aggiungere** |
| Diodo Schottky tra pin 5 MSX e VSYS | **Da aggiungere** (necessario se si collega anche l'USB-C) |
