# MSX-USB-Mouse

Adattatore per usare un mouse USB nella porta joystick di un MSX, con una
**Waveshare RP2350-USB-A** (RP2350A).

Stato: **firmware 0.3, provato e funzionante su MSX (19-dic-2026)** con
`MOUSETST.COM`: movimento corretto su entrambi gli assi senza inversione,
pulsanti sinistro e destro, LED e cambio di scala
([docs/firmware.md](docs/firmware.md)).

> **Importante: togliere R13** (pull-up da 1,5 kΩ su D+ della porta USB-A).
> Con R13 montata la scheda non riconosce il mouse (LED bianco tenue, nessuna
> riga `USB: HID ...` in console). Posizione sulla scheda: https://www.waveshare.com/wiki/File:RP2350-USB-A-R13.png

## Uso

- **Pulsante centrale (rotella):** cambia la scala del movimento (1/1, 1/2, 1/3,
  1/4; parte da 1/2). Un mouse USB ha una risoluzione molto più alta di uno MSX,
  e con la scala si recupera la precisione.
- **LED della scheda:** il colore indica la scala (rosso 1/1, verde 1/2, blu
  1/3, viola 1/4) e lampeggia mentre il mouse viene usato. Bianco tenue =
  nessun mouse collegato.

## Idea

```
mouse USB ──> USB-A (PIO-USB host, GP12/GP13) ──> RP2350 ──> puerto joystick MSX (DE-9)
                                                     │        GPIO0-5 → pines 1-4, 6, 7 (open-drain)
                                                     └──────  GPIO6  ← pin 8 (strobe)

Per usarla come host bisogna rimuovere R13 (pull-up da 1,5 k su D+):
verificato il 19-dic-2026, con R13 montata il mouse non viene riconosciuto.
```

1. L'RP2350 fa da **host USB** sul connettore USB-A usando
   [Pico-PIO-USB](https://github.com/sekigon-gonnoc/Pico-PIO-USB) + TinyUSB
   (è ciò che include la demo di Waveshare).
2. Accumula gli spostamenti dei report HID del mouse (boot protocol).
3. Sul lato MSX emula un **mouse MSX** (protocollo a nibble con il pin 8 come
   clock): una macchina a stati PIO o un'interrupt GPIO segue i fronti del
   pin 8 e mette il nibble corrispondente sui pin 1-4.

## Documenti

- [docs/schema.md](docs/schema.md) — schema di collegamento scheda ↔ porta joystick MSX
- [docs/placa-rp2350-usb-a.md](docs/placa-rp2350-usb-a.md) — ciò che si sa della scheda e ciò che resta da verificare
- [docs/protocolo-mouse-msx.md](docs/protocolo-mouse-msx.md) — porta joystick e protocollo del mouse MSX
- [docs/plan.md](docs/plan.md) — passi della ricerca e domande aperte
- [docs/firmware.md](docs/firmware.md) — come compilare e com'è strutturato il firmware

## Compilare e programmare

```
cd firmware
.\build.ps1
python grabar.py
```

pico-sdk 2.3.0 in C (stessa struttura di `MSX-SDF-Pico`), TinyUSB host su
Pico-PIO-USB 0.7.3 (copia in `firmware/lib`). `grabar.py` (richiede pyserial)
riavvia la scheda in BOOTSEL tramite l'USB-C e copia il `.uf2`, senza toccare i
pulsanti. La prima volta, con un firmware precedente alla 0.2, si programma a
mano: tenere premuto BOOT, premere RESET e copiare il `.uf2` sull'unità
RP2350.

## Programma di prova per l'MSX

[msx/mousetst.asm](msx/mousetst.asm) → `MOUSETST.COM`, da eseguire da MSX-DOS
(MSX1 o MSX2). Entra in SCREEN 2, legge il mouse direttamente dal PSG, muove un
cursore e disegna (pulsante sinistro) o cancella (destro). In basso mostra la
porta, i byte grezzi X/Y in esadecimale (FF FF = nessun mouse), i pulsanti e la
posizione. Tasti: ESC esce, C cancella, P cambia porta, I inverte gli assi,
1-9 colore.

All'avvio legge la **porta 1**. Se il cursore va in basso a destra e i byte
grezzi restano **FF FF**, prima di sospettare hardware o firmware controllare
che la porta mostrata sia quella in cui è collegato l'adattatore (tasto **P**).

```
cd msx
C:\workspace\bin\sjasmplus\sjasmplus.exe mousetst.asm
```
