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
- Cálculo de tarifas por horas iniciadas.
- Historial de salidas, ranking de cobros y cierre del día.
- Persistencia de datos en `campuspark_datos.txt`.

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

La versión final guarda la información del sistema en `campuspark_datos.txt`, en la carpeta desde la que se ejecuta el programa.

## Estado de publicación

Este repositorio contiene actualmente los dos códigos C++. El paquete de evidencias Word está disponible en la conversación, pero no se ha agregado al repositorio. Tampoco se recibió un ZIP con los archivos de la aplicación web, por lo que esa parte queda pendiente.
