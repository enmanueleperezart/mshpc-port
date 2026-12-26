#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Crea rom/mshex.zip: Marvel Super Heroes EX rc3 (USA), de Steve Gordon (strygo), sobre tus ROMs.

Uso: python3 aplicar_ex.py CARPETA

La carpeta tiene mshj.zip, msh.zip, mshj.key y el kit de https://arcadepatches.com/msh-ex/ (msh-ex-rc3-kit.zip). Hace
lo mismo que el apply.py del kit con --platform hbmame, pero también con el Python 3.9 de las herramientas de Apple.
Los parches salen del kit, que no está incluido aquí; cada archivo se comprueba con las sumas que trae el propio kit.
"""
import hashlib
import json
import os
import sys
import zipfile
from pathlib import Path


def error(texto):
    print("ERROR: " + texto, file=sys.stderr)
    sys.exit(1)


def sha256(datos):
    return hashlib.sha256(datos).hexdigest()


def ips(datos, parche):
    if parche[:5] != b"PATCH":
        error("el kit tiene un parche dañado: descárgalo otra vez")
    salida, n = bytearray(datos), 5
    while parche[n:n + 3] != b"EOF" or n + 6 < len(parche):
        if n + 5 > len(parche):
            error("el kit tiene un parche incompleto: descárgalo otra vez")
        lugar, largo = int.from_bytes(parche[n:n + 3], "big"), int.from_bytes(parche[n + 3:n + 5], "big")
        n += 5
        if largo:
            trozo = parche[n:n + largo]
            n += largo
        else:
            trozo = parche[n + 2:n + 3] * int.from_bytes(parche[n:n + 2], "big")
            n += 3
        salida[lugar:lugar + len(trozo)] = trozo
    n += 3
    return bytes(salida[:int.from_bytes(parche[n:n + 3], "big")]) if len(parche) == n + 3 else bytes(salida)


def abrir(ruta):
    try:
        return zipfile.ZipFile(ruta)
    except (OSError, zipfile.BadZipFile):
        error(ruta.name + " está dañado: descárgalo o cópialo otra vez")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    carpeta = Path(sys.argv[1])
    salida = carpeta / "mshex.zip"
    kits = sorted(carpeta.glob("msh-ex-*kit*.zip"))
    zips = [r for r in sorted(carpeta.glob("*.zip")) if r not in kits and r != salida]
    if not kits:
        if salida.is_file():
            print("== Marvel Super Heroes EX: ya está en rom/mshex.zip")
            return
        error("falta msh-ex-rc3-kit.zip en la carpeta rom/ (https://arcadepatches.com/msh-ex/)")
    kit = abrir(kits[-1])
    try:
        manifiesto = json.loads(kit.read("manifest.json"))
        edicion = next(v for v in manifiesto["variants"] if v["key"] == "usa")
        nombres = edicion["hbmame"]["renames"]
        piezas = edicion["members"]
    except (KeyError, StopIteration, ValueError):
        error(kits[-1].name + " no es el kit rc3 de Marvel Super Heroes EX")

    # (ya hecho, y con todas las piezas bien: nada que hacer)
    if salida.is_file():
        try:
            with zipfile.ZipFile(salida) as hecho:
                if all(sha256(hecho.read(nombres.get(p["name"], p["name"]))) == p["output_sha256"] for p in piezas):
                    print("== Marvel Super Heroes EX: ya está en rom/mshex.zip")
                    return
        except (OSError, KeyError, zipfile.BadZipFile):
            pass

    # Las ROMs, por su contenido y no por su nombre
    donde = {}
    for ruta in zips:
        archivo = abrir(ruta)
        for dato in archivo.infolist():
            donde.setdefault((dato.CRC, dato.file_size), (archivo, dato))
    sueltas = [r for r in carpeta.iterdir() if r.suffix.lower() == ".key" and r.stat().st_size == 20]

    def original(pieza):
        hallada = donde.get((int(pieza["stock_crc32"], 16), pieza["size"]))
        datos = [hallada[0].read(hallada[1])] if hallada else []
        datos += [r.read_bytes() for r in sueltas] if pieza["size"] == 20 else []
        return next((d for d in datos if sha256(d) == pieza["stock_sha256"]), None)

    print("== Marvel Super Heroes EX (de strygo) sobre tus ROMs")
    faltan, hechas = [], []
    for pieza in piezas:
        datos = original(pieza)
        if datos is None:
            faltan.append(pieza["name"])
            continue
        if pieza["action"] == "patch":
            datos = ips(datos, kit.read("ips/usa/" + pieza["name"] + ".ips"))
        if sha256(datos) != pieza["output_sha256"]:
            error("la pieza " + pieza["name"] + " no quedó como dice el kit: descarga el kit otra vez")
        hechas.append((nombres.get(pieza["name"], pieza["name"]), datos))
    if faltan:
        error("faltan piezas del juego en rom/: " + ", ".join(faltan) + ".\nHacen falta mshj.zip (Japan 951117), msh.zip y mshj.key.")
    nuevo = salida.with_suffix(".tmp")
    with zipfile.ZipFile(nuevo, "w", zipfile.ZIP_DEFLATED) as zip_nuevo:
        for nombre, datos in sorted(hechas):
            zip_nuevo.writestr(zipfile.ZipInfo(nombre), datos, zipfile.ZIP_DEFLATED)
    os.replace(nuevo, salida)
    print("   creado rom/mshex.zip")


if __name__ == "__main__":
    main()
