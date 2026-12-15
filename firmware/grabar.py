#!/usr/bin/env python3
"""Programma il firmware sulla RP2350-USB-A tramite l'USB-C, senza il pulsante BOOT.

    python grabar.py                      programma build/msx_usb_mouse.uf2
    python grabar.py altro.uf2            altro file (da build/, o un percorso)
    python grabar.py -p COM5              se sono collegate più schede

Apre la porta della console a 1200 baud: il pico-sdk la interpreta come
richiesta di riavvio in BOOTSEL (PICO_ENABLE_USB_RESET_VIA_BAUD_RATE, attivo
per default). Attende l'unità RP2350, copia il .uf2 e la scheda si avvia da
sola con il nuovo firmware. Se la scheda è già in BOOTSEL, copia direttamente.
Se il firmware è bloccato non risponde alla richiesta: serve il pulsante.

Richiede pyserial (pip install pyserial).
"""
import argparse
import os
import shutil
import sys
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit("Manca pyserial: pip install pyserial")

VID_RPI = 0x2E8A
ETIQUETA = "RP2350"
AQUI = os.path.dirname(os.path.abspath(__file__))


def unidad_bootsel():
    """La radice dell'unità RP2350, oppure None."""
    if os.name == "nt":
        import ctypes
        k32 = ctypes.windll.kernel32
        k32.SetErrorMode(1)     # senza finestre di errore per lettori vuoti
        mascara = k32.GetLogicalDrives()
        for i in range(26):
            if not mascara & (1 << i):
                continue
            raiz = chr(65 + i) + ":\\"
            if k32.GetDriveTypeW(raiz) != 2:        # rimovibile
                continue
            nombre = ctypes.create_unicode_buffer(64)
            if k32.GetVolumeInformationW(raiz, nombre, 64, None, None, None, None, 0) \
                    and nombre.value == ETIQUETA:
                return raiz
        return None
    usuario = os.environ.get("USER", "")
    for raiz in (f"/media/{usuario}/{ETIQUETA}", f"/run/media/{usuario}/{ETIQUETA}",
                 f"/Volumes/{ETIQUETA}"):
        if os.path.isdir(raiz):
            return raiz
    return None


def puertos_pico():
    return [p.device for p in list_ports.comports() if p.vid == VID_RPI]


def esperar(condicion, segundos):
    limite = time.monotonic() + segundos
    while time.monotonic() < limite:
        r = condicion()
        if r:
            return r
        time.sleep(0.25)
    return None


def main():
    ap = argparse.ArgumentParser(description="Programma il firmware sulla RP2350-USB-A via USB.")
    ap.add_argument("archivo", nargs="?", default="msx_usb_mouse.uf2",
                    help="il .uf2 (da build/ se non è un percorso esistente)")
    ap.add_argument("-p", "--puerto", help="porta COM della scheda")
    a = ap.parse_args()

    archivo = a.archivo
    if not os.path.exists(archivo):
        archivo = os.path.join(AQUI, "build", a.archivo)
    if not os.path.exists(archivo):
        sys.exit(f"Non trovato: {archivo} (compilare prima)")

    unidad = unidad_bootsel()
    if not unidad:
        puerto = a.puerto
        if not puerto:
            puertos = puertos_pico()
            if not puertos:
                sys.exit("La scheda non è visibile via USB (né la sua porta COM né l'unità RP2350)")
            if len(puertos) > 1:
                sys.exit(f"Ci sono più schede ({', '.join(puertos)}): sceglierne una con -p")
            puerto = puertos[0]

        print(f"Riavvio della scheda su {puerto} in BOOTSEL...")
        try:
            serial.Serial(puerto, 1200).close()
        except serial.SerialException:
            pass    # il dispositivo può sparire prima della chiusura: non è un errore

        unidad = esperar(unidad_bootsel, 15)
        if not unidad:
            sys.exit("L'unità RP2350 non è comparsa: il firmware non ha gestito la richiesta "
                     "(usare il pulsante BOOTSEL)")

    print(f"Copia di {os.path.basename(archivo)} su {unidad}...")
    shutil.copyfile(archivo, os.path.join(unidad, os.path.basename(archivo)))

    # Al termine della copia la scheda si riavvia con il nuovo firmware
    if not esperar(lambda: not unidad_bootsel(), 15):
        sys.exit("L'unità RP2350 è ancora presente: la copia non è stata completata?")
    nuevos = esperar(puertos_pico, 15)
    if nuevos:
        print(f"Fatto: la scheda si è avviata con il nuovo firmware, console su {nuevos[0]}.")
    else:
        print("Programmato. La console USB non è ancora comparsa.")


if __name__ == "__main__":
    main()
