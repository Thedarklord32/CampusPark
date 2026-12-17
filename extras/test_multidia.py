"""Pruebas de consola. Ejecutar: python extras/test_multidia.py"""
from pathlib import Path
import subprocess
import tempfile
import unittest


RAIZ = Path(__file__).resolve().parents[1]


def datos(firma="CAMPUSPARK_V2", salidas=0, activo=False):
    texto = f"{firma}\n2 3\n{salidas} {int(activo)}\n"
    texto += "1 ABC123 600\n" if activo else "0 - 0\n"
    texto += "0 - 0\n" * 5
    texto += "XYZ789 1 2 600 660 60 5\n" * salidas
    return texto


class PruebasCampusPark(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.compilacion = tempfile.TemporaryDirectory(prefix="campuspark_compilar_")
        cls.ejecutable = Path(cls.compilacion.name) / "campuspark.exe"
        subprocess.run([
            "g++", "-std=c++20", "-Wall", "-Wextra", "-Wpedantic",
            str(RAIZ / "extras/CampusPark_Multidia.cpp"), "-o", str(cls.ejecutable)
        ], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.compilacion.cleanup()

    def setUp(self):
        self.carpeta = tempfile.TemporaryDirectory(prefix="campuspark_prueba_")
        self.addCleanup(self.carpeta.cleanup)
        self.ruta = Path(self.carpeta.name)
        self.archivo = self.ruta / "campuspark_datos.txt"

    def ejecutar(self, entrada, codigo=0):
        resultado = subprocess.run(
            [str(self.ejecutable)], input=entrada, text=True,
            capture_output=True, cwd=self.ruta, timeout=10
        )
        self.assertEqual(resultado.returncode, codigo, resultado.stdout + resultado.stderr)
        return resultado.stdout

    def test_fechas_cobros_y_cierre_por_dia(self):
        salida = self.ejecutar(
            "2\n3\n"
            "2\nabc123\n1\n1\n2026-12-04\n10:00\n"
            "3\nABC123\n2026-12-05\n10:00\n"
            "2\nxyz789\n1\n1\n2026-12-05\n23:30\n"
            "3\nXYZ789\n2026-12-06\n00:31\n"
            "2\nMULTI1\n1\n1\n2026-12-06\n10:00\n"
            "3\nMULTI1\n2026-12-08\n10:01\n0\n"
        )
        self.assertIn("Duracion: 1440 minutos", salida)
        self.assertIn("Cobro total: Bs 74", salida)
        self.assertIn("Duracion: 61 minutos", salida)
        self.assertIn("Cobro total: Bs 8", salida)
        self.assertIn("Duracion: 2881 minutos", salida)
        self.assertIn("Cobro total: Bs 149", salida)
        salida = self.ejecutar("1\n9\n2026-12-05\n9\n2026-12-07\n0\n")
        self.assertIn("Total recaudado: Bs 74", salida)
        self.assertIn("Cantidad de salidas: 1", salida)
        self.assertIn("Total recaudado: Bs 0", salida)
        self.assertIn("Cantidad de salidas: 0", salida)

    def test_fecha_invalida_bisiesto_y_salida_anterior(self):
        salida = self.ejecutar(
            "2\n3\n2\nABC123\n1\n1\n2025-02-29\n2024-02-29\n10:00\n"
            "3\nABC123\n2024-02-28\n11:00\n2024-02-29\n10:00\n"
            "2024-03-01\n10:01\n0\n"
        )
        self.assertIn("Error: use una fecha valida", salida)
        self.assertEqual(salida.count("Error: la salida debe ser posterior"), 2)
        self.assertIn("Duracion: 1441 minutos", salida)

    def test_recupera_respaldo_sin_perder_activos(self):
        self.archivo.write_text("archivo danado", encoding="utf-8")
        (self.ruta / "campuspark_datos.bak").write_text(datos(activo=True), encoding="utf-8")
        salida = self.ejecutar("1\n4\nABC123\n0\n")
        self.assertIn("Respaldo recuperado", salida)
        self.assertIn("VEHICULO ENCONTRADO", salida)
        self.assertTrue(self.archivo.read_text().startswith("CAMPUSPARK_V2"))

    def test_recupera_si_falta_principal(self):
        (self.ruta / "campuspark_datos.bak").write_text(datos(activo=True), encoding="utf-8")
        salida = self.ejecutar("1\n4\nABC123\n0\n")
        self.assertIn("Respaldo recuperado", salida)
        self.assertIn("VEHICULO ENCONTRADO", salida)

    def test_archivos_invalidos_no_se_sobrescriben(self):
        self.archivo.write_text("danado", encoding="utf-8")
        respaldo = self.ruta / "campuspark_datos.bak"
        respaldo.write_text("tambien danado", encoding="utf-8")
        self.ejecutar("1\n", codigo=1)
        self.assertEqual(self.archivo.read_text(), "danado")
        self.assertEqual(respaldo.read_text(), "tambien danado")

    def test_migracion_archivo_antiguo(self):
        self.archivo.write_text(datos("CAMPUSPARK_V1", activo=True), encoding="utf-8")
        salida = self.ejecutar("1\n2026-12-04\n3\nABC123\n2026-12-05\n10:00\n0\n")
        self.assertIn("Duracion: 1440 minutos", salida)
        self.assertTrue(self.archivo.read_text().startswith("CAMPUSPARK_V2"))

    def test_migracion_salida_antigua_tras_medianoche(self):
        antiguo = datos("CAMPUSPARK_V1", salidas=1).replace(
            "XYZ789 1 2 600 660 60 5", "XYZ789 1 2 1410 31 61 8"
        )
        self.archivo.write_text(antiguo, encoding="utf-8")
        salida = self.ejecutar("1\n2026-12-04\n9\n2026-12-05\n0\n")
        self.assertIn("Cantidad de salidas: 1", salida)
        self.assertIn("Total recaudado: Bs 8", salida)

    def test_archivar_libera_capacidad_y_conserva_activos(self):
        self.archivo.write_text(datos(salidas=499, activo=True), encoding="utf-8")
        salida = self.ejecutar(
            "1\n2\n10\n0\n10\n1\n"
            "2\nNUEVO1\n1\n2\n2026-12-04\n12:00\n4\nABC123\n0\n"
        )
        self.assertIn("historial lleno", salida)
        self.assertIn("Vehiculos activos conservados: 1", salida)
        self.assertIn("VEHICULO ENCONTRADO", salida)
        self.assertEqual(self.archivo.read_text().splitlines()[2], "0 2")
        copia = self.ruta / "campuspark_historial_1.txt"
        self.assertEqual(len(copia.read_text().splitlines()), 500)

    def test_fallo_de_guardado_conserva_archivo_anterior(self):
        original = datos()
        self.archivo.write_text(original, encoding="utf-8")
        respaldo = self.ruta / "campuspark_datos.bak"
        respaldo.mkdir()
        (respaldo / "no_borrar.txt").write_text("prueba", encoding="utf-8")
        salida = self.ejecutar("1\n2\nABC123\n1\n1\n2026-12-04\n10:00\n0\n")
        self.assertIn("no se pudieron guardar", salida)
        self.assertEqual(self.archivo.read_text(), original)

    def test_fallo_al_archivar_no_vacia_historial(self):
        original = datos(salidas=500)
        self.archivo.write_text(original, encoding="utf-8")
        (self.ruta / "campuspark_historial_1.txt").write_text("copia anterior", encoding="utf-8")
        respaldo = self.ruta / "campuspark_datos.bak"
        respaldo.mkdir()
        (respaldo / "no_borrar.txt").write_text("prueba", encoding="utf-8")
        salida = self.ejecutar("1\n10\n1\n7\n0\n")
        self.assertIn("El historial sigue activo", salida)
        self.assertIn("Total de salidas: 500", salida)
        self.assertEqual(self.archivo.read_text(), original)
        self.assertEqual((self.ruta / "campuspark_historial_1.txt").read_text(), "copia anterior")
        self.assertEqual(len((self.ruta / "campuspark_historial_2.txt").read_text().splitlines()), 501)


if __name__ == "__main__":
    unittest.main(verbosity=2)
