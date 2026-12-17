"""Reproduce las cinco comprobaciones adicionales de la sección 10 del informe."""
from pathlib import Path
import subprocess
import tempfile

RAIZ = Path(__file__).resolve().parents[1]
ENTRADAS = """2 3
2 ABC123 1 1 2026-12-04 10:00
2 XYZ789 1 2 2026-12-04 10:10
5 1 2 3
6
3 ABC123 2026-12-04 11:01
3 XYZ789 2026-12-05 10:10
9 2026-12-04
0"""


def verificar():
    with tempfile.TemporaryDirectory() as carpeta:
        exe = Path(carpeta) / "campuspark.exe"
        subprocess.run([
            "g++", "-std=c++17", "-Wall", "-Wextra", "-Wpedantic",
            str(RAIZ / "cpp/CampusPark_Final.cpp"), "-o", str(exe)
        ], check=True)
        salida = subprocess.run(
            [str(exe)], cwd=carpeta, text=True, capture_output=True,
            input="\n".join(ENTRADAS.split()) + "\n", check=True, timeout=15
        ).stdout
        cursor = 0
        for esperado in (
            "Porcentaje de ocupacion: 40.00%",
            "Duracion: 61 minutos",
            "Cobro total: Bs 8",
            "Duracion: 1440 minutos",
            "Cobro total: Bs 74",
            "Total recaudado: Bs 8",
            "Fecha consultada: 2026-12-04",
            "Cantidad de salidas: 1",
        ):
            pos = salida.find(esperado + "\n", cursor)
            if pos < 0:
                raise AssertionError(f"Falta {esperado!r} en la sesión de consola")
            cursor = pos + len(esperado)
            print(esperado)


if __name__ == "__main__":
    verificar()
