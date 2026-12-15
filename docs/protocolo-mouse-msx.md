# Protocollo del mouse MSX

Fonti: [MSX wiki, Mouse/Trackball](https://www.msx.org/wiki/Mouse/Trackball),
thread di msx.org ("Use ~10€ to connect modern mouse to MSX", "MSX mouse
details"). Ciò che non ha una fonte è segnato come *da verificare*.

## Porta joystick (DE-9 maschio sull'MSX)

| Pin | Joystick | Mouse | Direzione (vista dall'MSX) |
|---|---|---|---|
| 1 | Su | D0 del nibble | ingresso (pull-up) |
| 2 | Giù | D1 | ingresso (pull-up) |
| 3 | Sinistra | D2 | ingresso (pull-up) |
| 4 | Destra | D3 | ingresso (pull-up) |
| 5 | +5 V | +5 V | alimentazione |
| 6 | Fuoco A | Pulsante sinistro | ingresso (pull-up), attivo a 0 |
| 7 | Fuoco B | Pulsante destro | ingresso (pull-up), attivo a 0 |
| 8 | Uscita | **Strobe / clock** | uscita dell'MSX (PSG R15) |
| 9 | GND | GND | |

I pin 1-4, 6, 7 si leggono nel registro 14 del PSG; il pin 8 si pilota con il
registro 15 (bit 4 per la porta 1, bit 5 per la porta 2). Assegnazione di D0-D3
ai pin 1-4: *da verificare* con una vera routine di lettura.

Avvertenza (wiki): **non collegare un mouse Amiga**, usa il pin 5 per un
pulsante e manda in corto i 5 V dell'MSX.

## Lettura (protocollo originale)

Ogni cambio di livello del pin 8 fa avanzare un nibble. Il mouse mantiene il
nibble fino al cambio successivo. Sequenza di una lettura (ciò che fa GTPAD):

1. Fronte 1 → nibble alto di **X**
2. Fronte 2 → nibble basso di X
3. Fronte 3 → nibble alto di **Y**
4. Fronte 4 → nibble basso di Y

- X e Y sono **spostamenti con segno a 8 bit** rispetto alla lettura
  precedente.
- Convenzione del segno (wiki): **X positivo = sinistra, Y positivo = su**.
  Un mouse USB dà X positivo a destra e Y positivo in giù, quindi bisogna
  **invertire entrambi**. *Da verificare su una macchina reale.*
- Se il mouse è fermo restituisce 0. Se non c'è nulla collegato, i pull-up
  danno tutti uno (-1, -1) e il puntatore va in basso a destra: così lo
  "rileva" il software.
- Il mouse **riparte con la sequenza** (da X alto) se il pin 8 resta fermo per
  un certo tempo. *Da verificare il valore esatto*; gli adattatori esistenti
  (codice Arduino di NYYRIKKI) sono il miglior riferimento. Bisogna considerare
  anche la fase iniziale del pin 8 (se la sequenza parte su fronte di discesa o
  di salita).

## Protocollo esteso (opzionale, per più avanti)

Dopo X e Y, altri due byte:

- Byte 3: nibble alto = ID (bit 7-6 = `00` per l'identificazione del mouse da
  parte del BIOS, bit 5-4 = `01` per il protocollo esteso); nibble basso =
  pulsanti (bit 0 = pulsante 3/rotella, bit 1 = pulsante 4, bit 2 = pulsante 5).
- Byte 4: delta della **rotella** (Z), con segno, positivo = su.
- Minimo tra i fronti: **0,18 ms**.
- Se i byte 3 e 4 non vengono letti entro **3 ms** dal byte 1, nella lettura
  successiva si rinvia il byte 1 (compatibilità con il vecchio software che
  legge solo 4 nibble).

## Trackball (per distinguere, non lo emuliamo)

Il trackball usa il pin 8 per scegliere l'asse e fornisce un nibble di
"angolo"; i suoi contatori si azzerano a 8 anziché a 0, e il BIOS lo usa per
distinguerlo dal mouse.

## Cosa deve fare il firmware

- Accumulare dx, dy dei report HID (ne possono arrivare diversi tra una lettura
  e l'altra dell'MSX) e **saturare** a -128..127.
- Sul fronte 1 di una nuova sequenza: congelare `X = -dx`, `Y = -dy` e
  sottrarli dall'accumulatore (ciò che non entra in 8 bit resta per la prossima).
- Pulsanti: sinistro → pin 6 a 0, destro → pin 7 a 0, in ogni momento (non
  dipendono dallo strobe).
- Rispondere in fretta: l'MSX legge il nibble pochi microsecondi dopo aver
  mosso il pin 8 (la routine del BIOS attende pochissimo tra `OUT` e `IN`). Per
  questo l'idea è risolverlo con la **PIO** (o IRQ GPIO sul core 1), non nel
  ciclo USB.
