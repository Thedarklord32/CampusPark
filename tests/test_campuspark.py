"""Ejecutar desde la raíz con python tests/test_campuspark.py."""

import subprocess
import tempfile
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
A = "2 ABC123 1 1 08:00 "
B = "2 XYZ777 2 3 08:15 "
BASE = A + B + "2 abc123 2 OTR123 1 1 3 XYZ777 08:45 3 ABC123 09:10 5 1 1 2 1 6 9 8"

casos = [
    (
        "Base oficial",
        BASE,
        [
            "ya esta estacionada",
            "plaza esta ocupada",
            "Duracion: 30",
            "Cobro total: Bs 5",
            "Duracion: 70",
            "Cobro total: Bs 8",
            "[L] [M] [L]",
            "Plazas libres: 5",
            "Plazas ocupadas: 0",
            "Plazas en mantenimiento: 1",
            "Total recaudado: Bs 13",
            "Cantidad de salidas: 2",
            "Duracion promedio: 50.00",
            "Piso con mas salidas: 1",
            "RANKING DE COBROS",
            "ABC123",
            "Cobro: Bs 8",
            "XYZ777",
            "Cobro: Bs 5",
        ],
    ),
    (
        "Piso y plaza",
        "2 ABC123 0 1 4 1 08:00 4 abc123",
        ["valor entre 1 y 2", "valor entre 1 y 3", "Hora de ingreso: 08:00"],
    ),
    (
        "Placa vacía y símbolos",
        "2  AB-12 ABC12 1 1 00:00",
        ["alfanumericos"] * 2 + ["Ingreso: 00:00"],
    ),
    (
        "Hora fuera de rango",
        "2 ABC123 1 1 24:10 23:59 3 ABC123 6",
        ["hora invalida", "Ingreso: 23:59", "sigue activo", "Plazas ocupadas: 1"],
    ),
    (
        "Salida sin ingreso",
        "3 " + A + "3 ZZZ99 6",
        [
            "No hay vehiculos estacionados",
            "no existe un vehiculo",
            "Plazas ocupadas: 1",
        ],
    ),
    (
        "Salida igual o anterior",
        A + "3 ABC123 08:00 07:59 08:01 9",
        ["debe ser posterior"] * 2 + ["Duracion: 1 minutos", "Cantidad de salidas: 1"],
    ),
    (
        "Mantenimiento ocupado",
        A + "5 1 1 1 1",
        ["No se puede modificar", "[O] [L] [L]"],
    ),
    (
        "Bloqueo y reapertura",
        "5 1 1 1 2 AUTO1 1 1 5 2 1 1 " + A,
        [
            "plaza esta en mantenimiento",
            "MANTENIMIENTO DESACTIVADO",
            "INGRESO REGISTRADO",
        ],
    ),
    (
        "Sin operativas",
        "".join(f"5 1 {i} {j} " for i in (1, 2) for j in (1, 2, 3)) + "6",
        ["operativas: 0", "ocupacion: N/A"],
    ),
    (
        "Historial vacío",
        "8 9",
        ["No hay salidas", "Cantidad de salidas: 0", "Duracion promedio: 0.00"],
    ),
    ("Empate de pisos", A + B + "6", ["Piso mas ocupado: 1"]),
    (
        "Lleno",
        "".join(f"2 AUTO{i}{j} {i} {j} 00:00 " for i in (1, 2) for j in (1, 2, 3))
        + "2 6",
        ["no hay plazas libres", "Plazas ocupadas: 6", "ocupacion: 100"],
    ),
    (
        "Ranking estable",
        "".join(f"2 AUTO{i} 1 1 0{i}:00 3 AUTO{i} 0{i}:30 " for i in range(6)) + "8 7",
        ["RANKING DE COBROS"]
        + [f"AUTO{i}" for i in range(5)]
        + ["Registros mostrados: 5"]
        + [f"AUTO{i}" for i in range(6)],
    ),
    (
        "Reserva 500",
        "".join(
            f"2 AUTO1 1 1 {i//60:02}:{i%60:02} 3 AUTO1 {(i+1)//60:02}:{(i+1)%60:02} "
            for i in range(499)
        )
        + "2 ULT99 1 1 10:00 2 3 ULT99 10:01 2 9",
        [
            "historial lleno",
            "SALIDA REGISTRADA",
            "historial lleno",
            "Total recaudado: Bs 2500",
            "Cantidad de salidas: 500",
        ],
    ),
    (
        "Medianoche",
        "2 AUTO1 1 1 23:58 3 AUTO1 00:01 23:59",
        ["debe ser posterior", "Duracion: 1 minutos"],
    ),
]
casos.extend(
    [
        (
            "Dimensiones máximas",
            "2 ABCD1234 4 10 00:00 4 abcd1234 6",
            ["Piso: 4", "Plaza: 10", "Hora de ingreso: 00:00", "Plazas operativas: 40"],
        ),
        (
            "Dimensiones inválidas",
            "6",
            [
                "numero entero",
                "valor entre 2 y 4",
                "valor entre 3 y 10",
                "Plazas operativas: 6",
            ],
        ),
        (
            "Longitud de placa",
            "2 ABCD ABCD12345 ABCDE 1 1 00:00",
            ["alfanumericos"] * 2 + ["Ingreso: 00:00"],
        ),
        (
            "Ocupación parcial",
            A + "5 1 1 2 6",
            ["Plazas operativas: 5", "ocupacion: 20.00"],
        ),
    ]
)
for hora, minutos, horas, bs in [
    ("08:30", 30, 1, 5),
    ("09:00", 60, 1, 5),
    ("09:01", 61, 2, 8),
    ("10:01", 121, 3, 11),
]:
    casos.append(
        (
            f"Tarifa {minutos} min",
            A + "3 ABC123 " + hora,
            [
                f"Duracion: {minutos} minutos",
                f"Horas cobradas: {horas}",
                f"Cobro total: Bs {bs}",
            ],
        )
    )


def ejecutar():
    informe = []
    with tempfile.TemporaryDirectory() as carpeta:
        exe = Path(carpeta) / "cp.exe"
        subprocess.run(
            [
                "g++",
                "-std=c++20",
                "-Wall",
                "-Wextra",
                "-Wpedantic",
                "-Werror",
                ROOT / "cpp/CampusPark_Final.cpp",
                "-o",
                exe,
            ],
            check=True,
        )
        for n, (nombre, acciones, esperados) in enumerate(casos, 1):
            config = {
                "Dimensiones máximas": "4 10 ",
                "Dimensiones inválidas": "abc 5 2 2 3 ",
            }.get(nombre, "2 3 ")
            datos = (config + acciones.strip() + " 0").replace(" ", "\n") + "\n"
            salida = subprocess.run(
                [exe],
                cwd=carpeta,
                input=datos,
                text=True,
                capture_output=True,
                check=True,
                timeout=30,
            ).stdout
            cursor = 0
            lineas = []
            for valor in esperados + ["GRACIAS"]:
                pos = salida.find(valor, cursor)
                if pos < 0:
                    raise AssertionError((nombre, valor, salida[cursor:][:650]))
                lineas.append(
                    salida[
                        salida.rfind("\n", 0, pos) + 1 : salida.index("\n", pos)
                    ].strip()
                )
                cursor = pos + len(valor)
            print(n, nombre, "OK")
            informe.append(
                f"{n:02} | {nombre}\nEntrada (una línea por campo)\n"
                + datos
                + "Esperado en orden\n"
                + " / ".join(esperados)
                + "\nObtenido (extractos de consola)\n"
                + "\n".join(lineas)
                + "\n"
            )
            if n == 1 and "--evidencias" in sys.argv:
                (ROOT / "pruebas/base.txt").write_text(salida, encoding="utf-8")
    if "--evidencias" in sys.argv:
        (ROOT / "pruebas/resultados.txt").write_text(
            "\n".join(informe), encoding="utf-8"
        )


if __name__ == "__main__":
    ejecutar()
