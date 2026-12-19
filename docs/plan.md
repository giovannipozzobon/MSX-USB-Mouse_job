# Piano di ricerca

## Passi

1. ~~**Scheda da sola.**~~ Fatto il 19-dic-2026 con il firmware stesso (console
   USB-C): **R13 va rimossa**, altrimenti il mouse non viene riconosciuto.
   Compilare ed eseguire la demo `Host_hid_to_device_cdc` di
   Waveshare e vedere i report del mouse tramite il CDC dell'USB-C. Provare con
   vari mouse (incluso qualcuno low-speed) e verificare se serve rimuovere R13.
2. ~~**Schema elettrico.**~~ Fatto il 04-nov-2026: striscia P1, R13 = pull-up di
   D+ (va rimossa, verificato il 19-dic-2026),
   VSYS = VBUS dell'USB-C e dell'USB-A senza protezione. Vedi
   [placa-rp2350-usb-a.md](placa-rp2350-usb-a.md).
3. ~~**Scegliere i pin**~~ Proposta: GPIO0-3 = pin 1-4, GPIO4/5 = pulsanti,
   GPIO6 = pin 8 (in [placa-rp2350-usb-a.md](placa-rp2350-usb-a.md)). Resta da
   confermare la tolleranza a 5 V nel datasheet dell'RP2350.
4. **Misurare l'MSX.** Con l'analizzatore (o l'OWON) catturare il pin 8 durante
   GTPAD e, se se ne ha uno, con un vero mouse MSX: tempo tra `OUT` e `IN`, fase
   iniziale del pin 8, ogni quanto legge il BIOS e dopo quanto tempo di riposo
   il mouse riavvia la sequenza.
5. ~~**Firmware**~~: 0.3 provato su MSX il 19-dic-2026 con `MOUSETST.COM`,
   funzionante ([firmware.md](firmware.md)). Resta la prova dal BASIC. Prima sulla scheda da sola
   (che il mouse compaia nella console), poi sull'MSX con un programma BASIC
   che chiami `PAD(12)`, `PAD(13)`, `PAD(14)`.
6. **Software reale**: MSX-DOS 2 con un programma che usi il mouse, Graph
   Saurus, giochi con supporto mouse (Arkanoid no: usa il paddle).
7. Opzionale: protocollo esteso (rotella, pulsanti 3-5).

## Domande aperte

- Alimentare tutto dal pin 5 del joystick: quanta corrente fornisce l'MSX su
  quel pin e quanto consumano la scheda + un mouse USB (gli ottici moderni
  ~20-100 mA). Se non basta, alimentare dall'USB-C. VSYS è collegato
  direttamente al VBUS dell'USB-C: serve un diodo tra il pin 5 e VSYS per poter
  programmare con l'MSX collegato.
- Se si alimenta dall'USB-C e l'MSX è spento, evitare che l'MSX venga alimentato
  tramite i GPIO (l'open-drain lo evita sulle uscite; controllare il pin 8).
- Tolleranza reale a 5 V dell'RP2350 sul pin 8 (datasheet, sezione GPIO).
- Che fare con i mouse con report non-boot (report protocol): TinyUSB richiede
  per default il boot protocol; se qualche mouse non lo supporta, bisogna
  analizzare il descrittore.
- Se conviene aggiungere anche una modalità **joystick** (mouse → direzioni)
  per i giochi senza supporto mouse.

## Riferimenti

- Waveshare wiki: https://www.waveshare.com/wiki/RP2350-USB-A
- CNX Software: https://www.cnx-software.com/2025/02/03/rp2350-usb-a-raspberry-pi-rp2350-board-usb-type-a-port-pio-implementation/
- Pico-PIO-USB: https://github.com/sekigon-gonnoc/Pico-PIO-USB
- HID Remapper: https://github.com/jfedor2/hid-remapper
- MSX wiki, mouse: https://www.msx.org/wiki/Mouse/Trackball
- msx.org, "Use ~10€ to connect modern mouse to MSX": https://msx.org/node/43569
- msx.org, "MSX mouse details": https://msx.org/node/66787
