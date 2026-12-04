# CampusPark — Sistema de estacionamiento UPSA

Proyecto académico de Estructura de Datos para administrar las plazas de un estacionamiento.

## Contenido

- `cpp/CampusPark_Final.cpp`: versión final con las mejoras más recientes.
- `cpp/CampusPark_Beta.cpp`: versión beta anterior, conservada como referencia.

## Funcionalidades principales

- Configuración de pisos y plazas.
- Representación del estacionamiento mediante matrices.
- Registro de ingresos y salidas de vehículos.
- Validación y normalización de placas.
- Búsqueda de vehículos activos.
- Administración de plazas en mantenimiento.
- Registro de fecha y hora de ingreso y salida, incluso para varios días.
- Cálculo de tarifas por horas iniciadas: Bs 5 la primera y Bs 3 cada adicional.
- Historial de salidas, ranking de cobros y consulta del cierre por fecha.
- Guardado en `campuspark_datos.txt` con respaldo en `campuspark_datos.bak`.
- Archivo del historial para liberar espacio sin retirar vehículos activos.

## Requisitos

- Compilador C++ compatible con C++17 (por ejemplo, g++).
- Terminal o consola.

## Compilar

Desde la raíz del repositorio:

```bash
g++ -std=c++17 cpp/CampusPark_Final.cpp -o CampusPark_Final
```

Para ejecutar en Linux/macOS:

```bash
./CampusPark_Final
```

En Windows, el ejecutable puede generarse como `CampusPark_Final.exe`.

Para compilar la versión beta:

```bash
g++ -std=c++17 cpp/CampusPark_Beta.cpp -o CampusPark_Beta
```

## Archivo de datos

La versión final guarda la información en la carpeta desde la que se ejecuta el programa. Primero termina de escribir un archivo temporal y luego conserva el archivo anterior como respaldo. Si el principal falta o está dañado, al elegir continuar intenta recuperar el respaldo. Este puede no incluir la última operación. Si los dos archivos son inválidos, termina sin sobrescribirlos.

Los archivos nuevos usan el formato `CAMPUSPARK_V2`. Para abrir un archivo antiguo `CAMPUSPARK_V1`, el programa pide una fecha base para sus entradas. Las salidas cuya hora sea menor se ubican al día siguiente. Como el formato anterior no guardaba fechas, hay que revisar esta asignación: no se pueden recuperar las fechas reales de varios días. Conviene copiar el archivo antiguo antes de migrarlo.

## Ejemplo de uso

1. Configurar 2 pisos y 3 plazas por piso.
2. Elegir la opción 2 y registrar `ABC123` en el piso 1, plaza 1, con fecha `2026-12-04` y hora `10:00`.
3. Elegir la opción 3 y registrar su salida el `2026-12-05` a las `10:00`.
4. El resultado es una estancia de 1440 minutos y un cobro de Bs 74.
5. En la opción 9, consultar `2026-12-05`: debe mostrar una salida y Bs 74 recaudados.

El cierre es una consulta: suma los cobros de las salidas de la fecha elegida, sin borrar registros. Los vehículos activos que muestra son los que están estacionados actualmente, no una reconstrucción de esa fecha.

## Límite y archivo del historial

Se mantienen matrices de hasta 4 pisos y 10 plazas, y arreglos para 500 salidas. Cada vehículo activo reserva un lugar en el historial para poder registrar su salida.

La opción 10 permite guardar todas las salidas en un archivo numerado como `campuspark_historial_1.txt`. Si el guardado se completa, libera el historial y conserva los vehículos activos. Los archivos anteriores no se sobrescriben. Los registros archivados se consultan en esos archivos; ya no entran en el cierre ni en el ranking del programa.

## Pruebas

Con Python 3 y `g++` disponibles, ejecutar desde la raíz:

```bash
python tests/test_campuspark.py
```

Las pruebas compilan el programa y usan carpetas temporales, sin tocar los datos del usuario. Comprueban cobros, estancias de varios días, fechas inválidas, años bisiestos, cierre por fecha, recuperación del respaldo, migración y archivo del historial lleno.

## Alcance

Es un proyecto de consola para Estructura de Datos. Conserva las matrices, los arreglos y las funciones del trabajo original. Acepta fechas entre 2000 y 2099, usa horas ingresadas manualmente y está pensado para una sola ejecución a la vez. La versión beta queda como referencia y no incorpora estas correcciones.
