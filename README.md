# CampusPark — Sistema de estacionamiento UPSA

Aplicación académica para administrar un estacionamiento, desarrollada en dos versiones: una aplicación web y un programa de consola en C++.

## Aplicación web

**Abrir CampusPark:** https://thedarklord32.github.io/CampusPark/

La dirección quedará activa después de habilitar GitHub Pages en la configuración del repositorio.

La aplicación está construida con HTML, CSS y JavaScript, sin necesidad de instalar Node.js.

### Funcionalidades

- Panel principal con vehículos activos, plazas disponibles, ocupación y recaudación.
- Mapa visual de pisos y plazas.
- Registro de ingresos y salidas.
- Validación de placas y disponibilidad de plazas.
- Búsqueda de vehículos.
- Administración de mantenimiento.
- Estado de ocupación por piso.
- Historial de salidas y ranking de cobros.
- Cierre del día.
- Configuración de pisos y plazas.
- Guardado local en el navegador y opciones de respaldo JSON.

### Ejecutar localmente

1. Descarga o clona este repositorio.
2. Abre la carpeta en Visual Studio Code.
3. Abre `index.html` en el navegador o utiliza la extensión **Live Server**.

### Nota sobre los datos

La versión web utiliza `localStorage`. Los registros permanecen en el navegador y equipo donde se introducen; no se sincronizan entre distintos usuarios o dispositivos. Para compartir datos en tiempo real se necesitaría incorporar un backend y una base de datos central.

## Programa de consola en C++

Los dos códigos se encuentran en la carpeta `cpp/`:

- `cpp/CampusPark_Final.cpp`: versión final con las mejoras más recientes.
- `cpp/CampusPark_Beta.cpp`: versión beta anterior, conservada como referencia.

### Requisitos

- Compilador compatible con C++17, como g++.
- Terminal o PowerShell.

### Compilar la versión final

Desde la raíz del repositorio:

**Windows (PowerShell):**

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic .\cpp\CampusPark_Final.cpp -o CampusPark.exe
.\CampusPark.exe
```

**Linux / macOS:**

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic cpp/CampusPark_Final.cpp -o CampusPark
./CampusPark
```

Para compilar la versión beta, sustituye `CampusPark_Final.cpp` por `CampusPark_Beta.cpp`.

### Funcionalidades del programa C++

- Configuración de pisos y plazas.
- Representación del estacionamiento mediante matrices.
- Registro de ingresos y salidas de vehículos.
- Validación y normalización de placas.
- Búsqueda de vehículos activos.
- Administración de plazas en mantenimiento.
- Cálculo de tarifas por horas iniciadas.
- Historial de salidas, ranking de cobros y cierre del día.
- Persistencia local mediante `campuspark_datos.txt`.

## Reglas de cobro

- Primera hora o fracción: **Bs 5**.
- Cada hora adicional iniciada: **Bs 3**.

## Estructura del repositorio

```text
CampusPark/
├── index.html
├── styles.css
├── app.js
├── README.md
├── .gitignore
└── cpp/
    ├── CampusPark_Beta.cpp
    └── CampusPark_Final.cpp
```

---

Proyecto académico · Universidad Privada de Santa Cruz de la Sierra (UPSA).
