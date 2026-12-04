<p align="center">
  <img src="docs/assets/portada-campuspark.png" alt="CampusPark: ilustración de un estacionamiento universitario de dos niveles" width="100%">
</p>

<p align="center">
  <strong>Un proyecto de Estructura de Datos para organizar el estacionamiento.</strong><br>
  Versión web con HTML, CSS y JavaScript · Versión de consola con C++17
</p>

<p align="center">
  <img src="docs/assets/tecnologias.svg" alt="C++17 · JavaScript sin frameworks · Datos locales · Proyecto académico" width="630">
</p>

<p align="center">
  <a href="#vista-previa">Vista previa</a> ·
  <a href="#probar-el-proyecto">Cómo ejecutarlo</a> ·
  <a href="#qué-incluye">Funciones</a> ·
  <a href="#pruebas-de-consola">Pruebas</a>
</p>

## ¿Qué es CampusPark?

CampusPark es un trabajo académico de la Universidad Privada de Santa Cruz de la Sierra (UPSA). La idea es representar un estacionamiento por pisos y plazas, registrar los vehículos y calcular cuánto deben pagar al salir.

El programa original usa matrices, arreglos y funciones en C++. La versión web presenta las operaciones en una interfaz visual. Ambas versiones guardan sus propios datos de forma local; no están conectadas entre sí.

## Vista previa

### Panel principal

Vehículos activos, plazas disponibles, ocupación por piso y últimas salidas en una misma pantalla.

![Panel real de CampusPark con 4 vehículos activos, 5 plazas libres y Bs 24 recaudados](docs/assets/panel-principal.png)

### Mapa del estacionamiento

Cada plaza indica su estado y permite acceder a la operación correspondiente: asignar un vehículo, registrar su salida o habilitar la plaza.

![Mapa real con dos pisos y plazas libres, ocupadas y en mantenimiento](docs/assets/mapa-plazas.png)

<details>
<summary><strong>Ver el formulario en una pantalla móvil</strong></summary>
<br>
<p align="center">
  <img src="docs/assets/registro-movil.png" alt="Formulario real de registro de ingreso en una pantalla móvil" width="320">
</p>
</details>

Las capturas muestran la app ejecutándose con datos ficticios de ejemplo. La portada es una ilustración generada con IA, no una fotografía del campus. [Detalles de las imágenes](docs/assets/README.md).

## Probar el proyecto

### Aplicación web

No requiere Node.js ni instalar dependencias.

1. Descargá el repositorio o clonalo:

   ```bash
   git clone https://github.com/Thedarklord32/CampusPark.git
   cd CampusPark
   ```

2. Abrí `index.html` en el navegador. También podés usar **Live Server** en Visual Studio Code.
3. Entrá a **Configuración**, elegí los pisos y plazas, y registrá el primer vehículo.

Si tenés Python, otra opción es servir la carpeta localmente:

```bash
python -m http.server 8000
```

Después abrí [localhost:8000](http://localhost:8000). Usá siempre el mismo navegador y dirección para conservar el mismo almacenamiento local.

<details>
<summary>Publicación con GitHub Pages</summary>

El proyecto puede publicarse como sitio estático. Si el propietario habilita GitHub Pages desde la rama `main` y la carpeta raíz, la dirección prevista es [thedarklord32.github.io/CampusPark](https://thedarklord32.github.io/CampusPark/). No hace falta un proceso de compilación para la web.

</details>

### Programa de consola en C++

Necesitás un compilador compatible con **C++17**, como `g++`. Ejecutá los comandos desde la raíz del repositorio.

**Windows · PowerShell**

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic .\cpp\CampusPark_Final.cpp -o CampusPark.exe
.\CampusPark.exe
```

**Linux / macOS**

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic cpp/CampusPark_Final.cpp -o CampusPark
./CampusPark
```

`CampusPark_Final.cpp` es la versión actual. `CampusPark_Beta.cpp` se conserva como referencia del trabajo anterior.

## Qué incluye

| Operación | ¿Para qué sirve? |
| --- | --- |
| Mapa por pisos | Consultar plazas libres, ocupadas o en mantenimiento. |
| Ingresos y salidas | Registrar la placa, asignar una plaza y calcular el cobro. |
| Búsqueda | Encontrar un vehículo por su placa. |
| Mantenimiento | Bloquear o habilitar plazas que no estén ocupadas. |
| Ocupación | Consultar la disponibilidad y la distribución por piso. |
| Historial y ranking | Revisar salidas y los cinco cobros más altos. |
| Resumen de cobros | Consultar la recaudación y la duración promedio. |

### Diferencias entre las versiones

| Aspecto | Web | Consola C++ final |
| --- | --- | --- |
| Interfaz | Panel visual adaptable a pantallas pequeñas | Menú de texto |
| Estructuras | Arreglos y objetos de JavaScript | Matrices y arreglos de C++ |
| Ingreso y salida | Hora; una salida anterior se interpreta como el día siguiente | Fecha y hora; admite estancias de varios días |
| Resumen | Acumulado del historial cargado | Cierre filtrado por fecha de salida |
| Guardado | `localStorage`, exportación e importación JSON | Archivo de texto y respaldo `.bak` |
| Historial lleno | Límite de 500 registros entre salidas y activos | Opción 10 para archivar salidas y liberar espacio |

Las mejoras de fechas, cierre por fecha y archivo del historial pertenecen al programa C++ final; la web todavía usa su lógica de horas.

## Cómo se calcula el cobro

La tarifa usada en el proyecto es **Bs 5 por la primera hora o fracción** y **Bs 3 por cada hora adicional iniciada**.

| Tiempo estacionado | Horas cobradas | Total |
| --- | ---: | ---: |
| 30 minutos | 1 | Bs 5 |
| 60 minutos | 1 | Bs 5 |
| 61 minutos | 2 | Bs 8 |
| 130 minutos | 3 | Bs 11 |
| 24 horas, en C++ final | 24 | Bs 74 |

### Ejemplo en consola

1. Configurá **2 pisos** y **3 plazas por piso**.
2. En la opción **2**, registrá `ABC123` en el piso 1, plaza 1, el `2026-12-04` a las `10:00`.
3. En la opción **3**, registrá su salida el `2026-12-05` a las `10:00`.
4. El programa muestra **1440 minutos** y **Bs 74**.
5. En la opción **9**, consultá `2026-12-05`: debe aparecer una salida y Bs 74 de recaudación.

## Datos y respaldos

**Web.** Los datos quedan en el navegador y equipo donde se registran. No se sincronizan entre personas, dispositivos ni con el programa C++. Borrar los datos del navegador puede eliminar los registros; usá la exportación JSON para conservar una copia.

**C++.** Los archivos se guardan en la carpeta desde la que ejecutás el programa:

| Archivo | Contenido |
| --- | --- |
| `campuspark_datos.txt` | Configuración, vehículos activos e historial actual. |
| `campuspark_datos.bak` | Estado anterior usado como respaldo. |
| `campuspark_historial_1.txt`, `..._2.txt`, etc. | Salidas archivadas con la opción 10. |

Primero se termina de escribir un temporal y después se reemplaza el archivo principal. Si el principal falta o es inválido, al elegir continuar se intenta recuperar el respaldo. Este puede no contener la última operación. Si ambos son inválidos, el programa termina sin sobrescribirlos.

<details>
<summary><strong>Archivos antiguos, cierre diario y capacidad del historial</strong></summary>

### Archivos antiguos

Los datos nuevos usan el formato `CAMPUSPARK_V2`. Al abrir un archivo `CAMPUSPARK_V1`, se pide una fecha base para las entradas. Las salidas cuya hora es menor se ubican al día siguiente. Como el formato anterior no guardaba fechas, no se pueden reconstruir fechas reales de varios días: copiá el archivo antiguo antes de migrarlo y revisá la asignación.

### Cierre por fecha

La opción 9 de C++ suma las salidas de la fecha elegida y no borra los registros. Los vehículos activos que muestra son los estacionados actualmente, no una reconstrucción de esa fecha.

### Archivo del historial

El estacionamiento admite de 2 a 4 pisos, de 3 a 10 plazas por piso y un historial de 500 registros. Cada vehículo activo reserva un lugar para registrar su salida.

La opción 10 guarda todas las salidas en un archivo numerado y libera el historial si el guardado se completa. Conserva los vehículos activos y no sobrescribe archivos de historial anteriores. Los registros archivados se consultan en esos archivos; dejan de entrar en el cierre y en el ranking del programa.

</details>

## Pruebas de consola

Con Python 3 y `g++` disponibles:

```bash
python tests/test_campuspark.py
```

Las **10 pruebas** compilan el programa y trabajan en carpetas temporales, sin tocar tus registros. Cubren cobros, estancias de varios días, fechas inválidas y bisiestos, cierre por fecha, migración, recuperación del respaldo y archivo del historial lleno, incluidos fallos de guardado.

## Estructura del repositorio

```text
CampusPark/
├── index.html                 # Estructura de la aplicación web
├── styles.css                 # Estilos y adaptación a pantallas
├── app.js                     # Operaciones y almacenamiento web
├── cpp/
│   ├── CampusPark_Final.cpp    # Programa de consola actual
│   └── CampusPark_Beta.cpp     # Versión anterior
├── tests/
│   └── test_campuspark.py      # Pruebas de consola
├── docs/assets/               # Portada y capturas del README
└── README.md
```

## Lo que aprendemos con el proyecto

- Representar pisos y plazas con una matriz y recorrer sus posiciones.
- Validar placas, horas y fechas antes de modificar los registros.
- Buscar vehículos y ordenar cobros sin cambiar el historial original.
- Guardar datos, cargarlos y comprobar su consistencia.
- Llevar las operaciones de consola a una interfaz web.

## Alcance y siguientes pasos

Es un proyecto académico para practicar Estructura de Datos. Usa datos locales y está pensado para una sola ejecución de consola a la vez. C++ admite fechas entre 2000 y 2099, ingresadas manualmente.

Como siguientes mejoras quedan unificar el manejo de fechas de la web con C++, añadir pruebas para JavaScript y permitir datos compartidos mediante un backend. Son tareas pendientes, no funciones actuales.

---

<p align="center">CampusPark · Proyecto académico de Estructura de Datos · UPSA</p>
