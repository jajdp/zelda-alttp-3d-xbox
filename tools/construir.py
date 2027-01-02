# -*- coding: utf-8 -*-
"""Compila el juego para la consola: con clang y el ABI de Visual C++, y enlazado con ld.lld.

Lo lanza compilar.ps1, que antes carga el entorno «store» de Visual Studio: sin él, INCLUDE y LIB apuntarían a las bibliotecas de
escritorio, y el programa no valdría para la consola.

Compila los mismos archivos que el Makefile del juego. Es clang porque el código usa extensiones de GCC que Visual C++ no tiene, y la
consola exige el ABI de Visual C++. Un archivo se vuelve a compilar si cambian él, una cabecera o las opciones.
"""
import argparse
import hashlib
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

_op = argparse.ArgumentParser(description="Compila el juego para la consola. Lo lanza compilar.ps1.")
_op.add_argument("--juego", type=Path, required=True, help="el código del juego, con el parche puesto")
_op.add_argument("--llvm", type=Path, required=True, help="llvm-mingw, con clang 22")
_op.add_argument("--sdl", type=Path, required=True, help="SDL2 compilada para la consola")
_op.add_argument("--sale", type=Path, required=True, help="donde se deja el programa")
A = _op.parse_args()

JUEGO, SALE, OBJ = A.juego.resolve(), A.sale.resolve(), A.sale.resolve() / "obj"
FUENTES = Path(__file__).resolve().parent.parent / "src"
CLANG, CLANGXX, LLD = (str(A.llvm / "bin" / f"{n}.exe") for n in ("clang", "clang++", "ld.lld"))
TARGET = "--target=x86_64-pc-windows-msvc"
COMUNES = [TARGET, "-O2", "-D_MT", "-D_DLL",                    # el CRT de Visual C++ en una DLL, el único que la consola admite
           "-D__PRFCHWINTRIN_H"]                                # SDL2 y clang declaran la misma función: basta con la de clang
INCLUYE = ["-I", str(JUEGO), "-isystem", str(A.sdl / "include" / "SDL2")]
# Lo del juego, con uwp.h delante de cada archivo: cambia las pocas llamadas que en la consola no sirven
DEL_JUEGO = COMUNES + ["-D_USE_MATH_DEFINES", "-D_CRT_SECURE_NO_WARNINGS", "-DSYSTEM_VOLUME_MIXER_AVAILABLE=0",
                       "-Wno-deprecated-declarations", "-Wno-writable-strings", "-Wno-c++11-narrowing",
                       "-include", str(FUENTES / "uwp.h")] + INCLUYE
# Y solo para lo que salió del cartucho: que clang no dé por hecho que un índice nunca se sale de su tabla. El cartucho sí se sale, y sin esto
# clang quita las preguntas que acaban la acción: Link se quedaba atrapado al usar el arco (docs\HOW-IT-WORKS)
DEL_CARTUCHO = ["-fwrapv-pointer"]
# Lo nuestro. WINAPI_FAMILY_APP, porque sin ella SDL no declara SDL_WinRTRunApp; C++20, porque C++/WinRT pide <coroutine>
NUESTRO = COMUNES + ["-std=c++20", "-DWINAPI_FAMILY=WINAPI_FAMILY_APP", "-w"] + INCLUYE
BIBLIOTECAS = ["SDL2.lib", "WindowsApp.lib", "OneCore.lib", "ntdll.lib", "msvcrt.lib", "msvcprt.lib", "vcruntime.lib", "ucrt.lib"]


def corre(orden):
    r = subprocess.run([str(o) for o in orden], capture_output=True, text=True, encoding="utf-8", errors="replace")
    return r.returncode, r.stdout + r.stderr


def compila(trabajo):
    orden, fuente, objeto, desde = trabajo
    if objeto.exists() and objeto.stat().st_mtime > max(desde, fuente.stat().st_mtime):
        return fuente.name, 0, ""
    return (fuente.name, *corre(orden + ["-c", fuente, "-o", objeto]))


def enlaza(objetos, exe, *mas):
    # Con la versión en /subsystem: ld.lld pone la 6.0, y a una aplicación con menos de la 6.2 la consola no la abre (0x8027025B)
    respuesta = OBJ / f"{exe.stem}.rsp"
    respuesta.write_text("\n".join(f'"{o}"' for o in objetos), encoding="utf-8")
    codigo, dice = corre([LLD, "-flavor", "link", "/nologo", "/machine:x64", "/subsystem:windows,10.0", "/appcontainer", "/dynamicbase",
                          "/nxcompat", *mas, f"/out:{exe}", f"@{respuesta}"])
    print(dice)
    if codigo:
        sys.exit(f"error: {exe.name} no enlaza")
    print(f"{exe}: {exe.stat().st_size:,} bytes")


def main():
    if os.environ.get("VSCMD_ARG_app_plat") != "UWP":
        sys.exit("error: falta el entorno «store» de Visual Studio: esto lo lanza compilar.ps1")
    OBJ.mkdir(parents=True, exist_ok=True)
    lista = [f for m in ("src/*.c", "snes/*.c", "hd2d/*.c", "hd2d/*.cpp") for f in sorted(JUEGO.glob(m))]
    lista += [JUEGO / "third_party/gl_core/gl_core_3_1.c", JUEGO / "third_party/opus-1.3.1-stripped/opus_decoder_amalgam.c"]
    nuevas = [f.stat().st_mtime for m in ("src/*.h", "snes/*.h", "hd2d/*.h") for f in JUEGO.glob(m)]
    nuevas += [f.stat().st_mtime for f in FUENTES.glob("*.h")]
    marca = hashlib.sha256(" ".join(DEL_JUEGO + DEL_CARTUCHO + NUESTRO).encode()).hexdigest()[:8]
    trabajos = []
    for f in lista:
        orden = [CLANGXX, "-std=c++17"] if f.suffix == ".cpp" else [CLANG]
        orden += DEL_JUEGO + (DEL_CARTUCHO if f.parent == JUEGO / "src" else [])
        trabajos.append((orden, f, OBJ / f"{'_'.join(f.relative_to(JUEGO).parts)}.{marca}.obj", max(nuevas)))
    for nombre in ("main.cpp", "recetas.cpp"):
        trabajos.append(([CLANGXX] + NUESTRO, FUENTES / nombre, OBJ / f"uwp_{nombre}.{marca}.obj", max(nuevas)))
    with ThreadPoolExecutor(os.cpu_count() or 4) as hilos:
        hechos = list(hilos.map(compila, trabajos))
    mal = [h for h in hechos if h[1]]
    for nombre, _, dice in mal[:20]:
        print(f"\n--- {nombre}\n{dice}")
    if mal:
        sys.exit(f"error: {len(mal)} archivos no compilan")
    print(f"{len(hechos)} archivos compilados")
    enlaza([t[2] for t in trabajos] + BIBLIOTECAS, SALE / "zelda3.exe", "/largeaddressaware", "/opt:ref", "/opt:icf",
           "/nodefaultlib:libcmt", "/nodefaultlib:libcpmt", "/nodefaultlib:libvcruntime", "/nodefaultlib:libucrt",
           f"/libpath:{A.sdl / 'lib'}", f"/map:{SALE / 'zelda3.map'}")

    # El programa del paquete mínimo, que solo hace falta si la consola dice que no hay sitio (docs\INSTALL)
    codigo, dice = corre([CLANG, TARGET, "-O1", "-c", FUENTES / "semilla.c", "-o", OBJ / "semilla.obj"])
    if codigo:
        sys.exit(f"error: semilla.c\n{dice}")
    enlaza([OBJ / "semilla.obj"], SALE / "semilla.exe", "/nodefaultlib", "/entry:wWinMain")


main()
