# CampusPark
UPSA · Estructura de Datos · Proyecto Integrador 01
## Equipo
Alejandro Ismael Mendoza Diaz, Pablo Mamani, Sebastian Arandia y Neil Aldrin Serrano Vargas.
## Objetivo
Controlar una jornada de estacionamiento universitario desde la consola. El operador asigna plazas, consulta vehículos activos, registra salidas y calcula la recaudación. La entrega académica es cpp/CampusPark_Final.cpp.
## Compilación y ejecución
Desde la raíz, con g++ compatible con C++20, ejecutar en PowerShell o en una terminal de Linux o macOS.
~~~
g++ -std=c++20 -Wall -Wextra -Wpedantic cpp/CampusPark_Final.cpp -o cp.exe
./cp.exe
~~~
No se requieren dependencias externas para el programa. Elegir de 2 a 4 pisos y de 3 a 10 plazas por piso. Escribir cada respuesta en una línea. Las posiciones visibles comienzan en 1.
## Menú
~~~
Inicio -> Configuración -> Menú
                             |-- 1   Mapa con totales por piso
                             |-- 2   Ingreso por placa y ubicación
                             |-- 3   Salida y cobro
                             |-- 4   Buscar por placa
                             |-- 5   Activar o quitar mantenimiento
                             |-- 6   Ocupación y piso más ocupado
                             |-- 7   Historial en orden de salida
                             |-- 8   Cinco mayores cobros
                             |-- 9   Cierre del día
                             +-- 0   Fin
Las opciones 1 a 9 vuelven al menú. El cierre conserva los datos.
~~~
## Ejemplo rápido
Elegir 2 pisos y 3 plazas. Con la opción 2, ingresar ABC123 en el piso 1, plaza 1 a las 08:00. Elegir 3, escribir abc123 y salir a las 09:01. La consola debe informar 61 minutos, 2 horas cobradas y Bs 8.
---
# Datos y operación
## Matrices y arreglos
estado, placaActiva y entradaMin tienen 4 filas y 10 columnas. Cada posición representa la misma plaza en las tres matrices. El estado permite distinguir una entrada a medianoche de una plaza vacía.
~~~
Ejemplo después del paso 7 de la prueba base
             Plaza 1    Plaza 2    Plaza 3
Piso 1         [L]        [M]        [L]
Piso 2         [L]        [L]        [L]
L = libre (0)    O = ocupada (1)    M = mantenimiento (2)
~~~
Los siete arreglos histPlaca, histPiso, histPlaza, histEntrada, histSalida, histDuracion e histCobro comparten índice. Cada activo reserva un lugar entre las 500 salidas posibles.
## Funciones principales
- registrarIngreso valida la disponibilidad, la placa alfanumérica de 5 a 8 caracteres y el horario. buscarVehiculoActivo compara placas normalizadas y evita duplicados.
- leerHora acepta HH:MM de 00:00 a 23:59. registrarSalida exige una hora posterior, llama a calcularCobro, guarda el registro y libera la plaza. La primera hora iniciada cuesta Bs 5 y cada adicional Bs 3.
- administrarMantenimiento cambia solo plazas sin vehículo. mostrarEstadoOcupacion excluye las plazas en mantenimiento y muestra N/A si todas están bloqueadas.
- mostrarRankingCobros ordena índices por burbuja estable. mostrarCierreDia calcula el promedio y el total. Los empates entre pisos favorecen al menor.
## Pruebas reproducibles
Con Python 3 y g++ en PATH, ejecutar python tests/test_campuspark.py. Para renovar las evidencias, añadir --evidencias. Consultar pruebas/base.txt y pruebas/resultados.txt. El informe incluye el análisis de los 23 casos.
## Límites
Cada ejecución comienza vacía. La opción 0 descarta los datos. No se admiten estancias nocturnas. Un ingreso a las 23:59 no tiene hora de salida válida ese día. No se controla la cronología global entre vehículos.

## Informes del proyecto
- [Informe de Estructura de Datos de Grupo serio](CampusPark_Informe_Grupo_serio.pdf) con diagramas, pruebas de escritorio y resultados de la consola C++20.
- [Informe técnico](Informe_Tecnico_CampusPark.pdf) organizado según los apartados de la consigna.

## Otras versiones del repositorio
La aplicación web se inicia abriendo [index.html](index.html). La consola con fechas y respaldos se conserva en [extras/CampusPark_Multidia.cpp](extras/CampusPark_Multidia.cpp) y se comprueba con `python extras/test_multidia.py`. La beta y estas versiones quedan fuera del ZIP académico.
