
#include <iostream>
#include <string>
#include <limits>
#include <cctype>
#include <iomanip>

using namespace std;

// ============================================
// 1. CONSTANTES DEL SISTEMA
// ============================================

const int MAX_PISOS = 4;
const int MAX_PLAZAS = 10;
const int MAX_HISTORIAL = 500;

// ============================================
// 2. MATRICES DEL ESTACIONAMIENTO
// ============================================

// 0 = Libre
// 1 = Ocupada
// 2 = Mantenimiento

int estado[MAX_PISOS][MAX_PLAZAS] = {};

string placaActiva[MAX_PISOS][MAX_PLAZAS] = {};

int entradaMin[MAX_PISOS][MAX_PLAZAS] = {};

// ============================================
// 3. ARREGLOS DEL HISTORIAL
// ============================================

string histPlaca[MAX_HISTORIAL];

int histPiso[MAX_HISTORIAL] = {};
int histPlaza[MAX_HISTORIAL] = {};
int histEntrada[MAX_HISTORIAL] = {};
int histSalida[MAX_HISTORIAL] = {};
int histDuracion[MAX_HISTORIAL] = {};
int histCobro[MAX_HISTORIAL] = {};

// ============================================
// 4. VARIABLES DE CONTROL
// ============================================

int pisosActivos = 0;
int plazasActivas = 0;

int nSalidas = 0;
int nActivos = 0;

// ============================================
// 5. LEER UN NUMERO DENTRO DE UN RANGO
// ============================================

bool leerEnteroEnRango(
    string mensaje,
    int minimo,
    int maximo,
    int &valor
) {

    while (true) {

        cout << mensaje;

        if (cin >> valor) {

            if (valor >= minimo && valor <= maximo) {
                return true;
            }

            cout << "Error: ingrese un valor entre "
                 << minimo << " y " << maximo << "." << endl;

        } else {

            if (cin.eof()) {
                return false;
            }

            cout << "Error: debe ingresar un numero entero." << endl;

            cin.clear();

            cin.ignore(
                numeric_limits<streamsize>::max(),
                '\n'
            );
        }
    }
}

// ============================================
// 6. INICIALIZAR TODAS LAS ESTRUCTURAS
// ============================================

void inicializarSistema() {

    for (int i = 0; i < MAX_PISOS; i++) {

        for (int j = 0; j < MAX_PLAZAS; j++) {

            estado[i][j] = 0;

            placaActiva[i][j] = "";

            entradaMin[i][j] = 0;
        }
    }

    for (int i = 0; i < MAX_HISTORIAL; i++) {

        histPlaca[i] = "";

        histPiso[i] = 0;
        histPlaza[i] = 0;
        histEntrada[i] = 0;
        histSalida[i] = 0;
        histDuracion[i] = 0;
        histCobro[i] = 0;
    }

    nSalidas = 0;
    nActivos = 0;
}

// ============================================
// 7. CONFIGURAR EL ESTACIONAMIENTO
// ============================================

bool configurarEstacionamiento() {

    cout << endl;
    cout << "CONFIGURACION DEL ESTACIONAMIENTO" << endl;
    cout << "========================================" << endl;

    if (!leerEnteroEnRango(
        "Ingrese la cantidad de pisos (2-4): ",
        2, 4, pisosActivos
    )) {
        return false;
    }

    cout << endl;

    if (!leerEnteroEnRango(
        "Ingrese las plazas por piso (3-10): ",
        3, 10, plazasActivas
    )) {
        return false;
    }

    inicializarSistema();

    cout << endl;
    cout << "========================================" << endl;
    cout << "     ESTACIONAMIENTO CONFIGURADO" << endl;
    cout << "========================================" << endl;

    cout << "Pisos activos: " << pisosActivos << endl;

    cout << "Plazas por piso: " << plazasActivas << endl;

    cout << "Total de plazas: "
         << pisosActivos * plazasActivas << endl;

    cout << endl;

    cout << "Plazas libres: "
         << pisosActivos * plazasActivas << endl;

    cout << "Plazas ocupadas: 0" << endl;

    cout << "Plazas en mantenimiento: 0" << endl;

    return true;
}

// ============================================
// 8. MOSTRAR MAPA DEL ESTACIONAMIENTO
// ============================================


void mostrarMapa() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "       MAPA DEL ESTACIONAMIENTO" << endl;
    cout << "========================================" << endl;

    for (int i = 0; i < pisosActivos; i++) {

        int libres = 0;
        int ocupadas = 0;
        int mantenimiento = 0;

        cout << endl;
        cout << "PISO " << i + 1 << endl;

        cout << "Plazas: ";

        for (int j = 0; j < plazasActivas; j++) {
            cout << "[" << j + 1 << "] ";
        }

        cout << endl;
        cout << "Estado: ";

        for (int j = 0; j < plazasActivas; j++) {

            switch (estado[i][j]) {

                case 0:
                    cout << "[L] ";
                    libres++;
                    break;

                case 1:
                    cout << "[O] ";
                    ocupadas++;
                    break;

                case 2:
                    cout << "[M] ";
                    mantenimiento++;
                    break;

                default:
                    cout << "[?] ";
                    break;
            }
        }

        cout << endl;
        cout << "Plazas libres: " << libres << endl;
        cout << "Plazas ocupadas: " << ocupadas << endl;

        cout << "Plazas en mantenimiento: "
             << mantenimiento << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "L = Libre | O = Ocupada | M = Mantenimiento" << endl;
    cout << "========================================" << endl;
}


// ============================================
// 9. NORMALIZAR PLACA A MAYUSCULAS
// ============================================

string normalizarPlaca(string placa) {

    for (char &caracter : placa) {

        caracter = static_cast<char>(
            toupper(static_cast<unsigned char>(caracter))
        );
    }

    return placa;
}

// ============================================
// 10. VALIDAR FORMATO DE PLACA
// ============================================

bool validarPlaca(const string &placa) {

    if (placa.length() < 5 || placa.length() > 8) {
        return false;
    }

    for (unsigned char caracter : placa) {

        if (!isalnum(caracter)) {
            return false;
        }
    }

    return true;
}

// ============================================
// 11. BUSCAR PLACA ACTIVA
// ============================================

bool placaYaActiva(const string &placa) {

    for (int i = 0; i < pisosActivos; i++) {

        for (int j = 0; j < plazasActivas; j++) {

            if (estado[i][j] == 1 &&
                placaActiva[i][j] == placa) {

                return true;
            }
        }
    }

    return false;
}

// ============================================
// 12. VALIDAR Y CONVERTIR HORA A MINUTOS
// ============================================

bool convertirHoraAMinutos(
    const string &hora,
    int &minutos
) {

    if (hora.length() != 5 || hora[2] != ':') {
        return false;
    }

    if (!isdigit(static_cast<unsigned char>(hora[0])) ||
        !isdigit(static_cast<unsigned char>(hora[1])) ||
        !isdigit(static_cast<unsigned char>(hora[3])) ||
        !isdigit(static_cast<unsigned char>(hora[4]))) {

        return false;
    }

    int horas = (hora[0] - '0') * 10 + (hora[1] - '0');

    int mins = (hora[3] - '0') * 10 + (hora[4] - '0');

    if (horas < 0 || horas > 23 ||
        mins < 0 || mins > 59) {

        return false;
    }

    minutos = horas * 60 + mins;

    return true;
}

// ============================================
// 13. REGISTRAR INGRESO DE VEHICULO
// ============================================

void registrarIngreso() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "        REGISTRAR INGRESO" << endl;
    cout << "========================================" << endl;

    // Validar capacidad del historial

    if (nSalidas + nActivos >= MAX_HISTORIAL) {

        cout << "Error: se alcanzo la capacidad maxima del dia."
             << endl;

        return;
    }

    // Solicitar placa

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    string placa;

    while (true) {

        cout << "Ingrese la placa del vehiculo: ";

        if (!getline(cin, placa)) {
            return;
        }

        placa = normalizarPlaca(placa);

        if (!validarPlaca(placa)) {

            cout << "Error: la placa debe tener entre 5 y 8 "
                 << "caracteres alfanumericos." << endl;

            continue;
        }

        if (placaYaActiva(placa)) {

            cout << "Error: esta placa ya esta estacionada."
                 << endl;

            continue;
        }

        break;
    }

    // Solicitar piso

    int piso;

    if (!leerEnteroEnRango(
        "Ingrese el piso: ",
        1, pisosActivos, piso
    )) {
        return;
    }

    // Solicitar plaza

    int plaza;

    if (!leerEnteroEnRango(
        "Ingrese la plaza: ",
        1, plazasActivas, plaza
    )) {
        return;
    }

    // Convertir indices visibles a indices de matriz

    int i = piso - 1;
    int j = plaza - 1;

    // Comprobar disponibilidad

    if (estado[i][j] == 1) {

        cout << "Error: la plaza esta ocupada." << endl;

        return;
    }

    if (estado[i][j] == 2) {

        cout << "Error: la plaza esta en mantenimiento." << endl;

        return;
    }

    // Solicitar hora de ingreso

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    string hora;
    int minutosEntrada;

    while (true) {

        cout << "Ingrese la hora de ingreso (HH:MM): ";

        if (!getline(cin, hora)) {
            return;
        }

        if (convertirHoraAMinutos(hora, minutosEntrada)) {
            break;
        }

        cout << "Error: hora invalida. Use HH:MM entre "
             << "00:00 y 23:59." << endl;
    }

    // Registrar vehiculo en las matrices

    estado[i][j] = 1;

    placaActiva[i][j] = placa;

    entradaMin[i][j] = minutosEntrada;

    nActivos++;

    // Confirmar ingreso

    cout << endl;
    cout << "========================================" << endl;
    cout << "       INGRESO REGISTRADO" << endl;
    cout << "========================================" << endl;

    cout << "Placa: " << placa << endl;

    cout << "Piso: " << piso << endl;

    cout << "Plaza: " << plaza << endl;

    cout << "Hora de ingreso: " << hora << endl;

    cout << "Vehiculos activos: " << nActivos << endl;
}

bool buscarVehiculoActivo(
    const string &placa,
    int &fila,
    int &columna
) {

    for (int i = 0; i < pisosActivos; i++) {

        for (int j = 0; j < plazasActivas; j++) {

            if (estado[i][j] == 1 &&
                placaActiva[i][j] == placa) {

                fila = i;
                columna = j;

                return true;
            }
        }
    }

    return false;
}

int calcularCobro(int duracionMin) {

    int horasCobradas = (duracionMin + 59) / 60;

    if (horasCobradas <= 0) {
        return 0;
    }

    int cobro = 5 + (horasCobradas - 1) * 3;

    return cobro;
}

string minutosAHora(int minutos) {

    int horas = minutos / 60;
    int mins = minutos % 60;

    string textoHoras = to_string(horas);
    string textoMinutos = to_string(mins);

    if (textoHoras.length() == 1) {
        textoHoras = "0" + textoHoras;
    }

    if (textoMinutos.length() == 1) {
        textoMinutos = "0" + textoMinutos;
    }

    return textoHoras + ":" + textoMinutos;
}

void registrarSalida() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "         REGISTRAR SALIDA" << endl;
    cout << "========================================" << endl;

    if (nActivos == 0) {

        cout << "No hay vehiculos estacionados." << endl;

        return;
    }

    // Solicitar placa

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    string placa;

    cout << "Ingrese la placa del vehiculo: ";

    if (!getline(cin, placa)) {
        return;
    }

    placa = normalizarPlaca(placa);

    if (!validarPlaca(placa)) {

        cout << "Error: placa invalida." << endl;

        return;
    }

    // Buscar vehiculo

    int fila = -1;
    int columna = -1;

    if (!buscarVehiculoActivo(placa, fila, columna)) {

        cout << "Error: no existe un vehiculo activo "
             << "con esa placa." << endl;

        return;
    }

    // Verificar capacidad del historial

    if (nSalidas >= MAX_HISTORIAL) {

        cout << "Error: historial completo." << endl;

        return;
    }

    // Solicitar hora de salida

    string horaSalida;
    int salidaMinutos;

    while (true) {

        cout << "Ingrese la hora de salida (HH:MM): ";

        if (!getline(cin, horaSalida)) {
            return;
        }

        if (!convertirHoraAMinutos(
            horaSalida,
            salidaMinutos
        )) {

            cout << "Error: hora invalida." << endl;

            continue;
        }

        if (salidaMinutos <= entradaMin[fila][columna]) {

            cout << "Error: la salida debe ser posterior "
                 << "a la entrada." << endl;

            continue;
        }

        break;
    }

    // Calcular duracion

    int entrada = entradaMin[fila][columna];

    int duracion = salidaMinutos - entrada;

    // Calcular cobro

    int cobro = calcularCobro(duracion);

    // Guardar en el historial

    int posicion = nSalidas;

    histPlaca[posicion] = placa;

    histPiso[posicion] = fila + 1;

    histPlaza[posicion] = columna + 1;

    histEntrada[posicion] = entrada;

    histSalida[posicion] = salidaMinutos;

    histDuracion[posicion] = duracion;

    histCobro[posicion] = cobro;

    // Actualizar contador de salidas

    nSalidas++;

    // Liberar plaza

    estado[fila][columna] = 0;

    placaActiva[fila][columna] = "";

    entradaMin[fila][columna] = 0;

    nActivos--;

    // Mostrar resultado

    cout << endl;
    cout << "========================================" << endl;
    cout << "         SALIDA REGISTRADA" << endl;
    cout << "========================================" << endl;

    cout << "Placa: " << placa << endl;

    cout << "Piso: " << fila + 1 << endl;

    cout << "Plaza: " << columna + 1 << endl;

    cout << "Hora de entrada: "
         << minutosAHora(entrada) << endl;

    cout << "Hora de salida: "
         << minutosAHora(salidaMinutos) << endl;

    cout << "Duracion: " << duracion << " minutos" << endl;

    cout << "Cobro total: Bs " << cobro << endl;

    cout << "Vehiculos activos: " << nActivos << endl;

    cout << "Salidas registradas: " << nSalidas << endl;

    cout << "========================================" << endl;
}

 // ============================================
 // 14. BUSCAR VEHICULO POR PLACA
 // ============================================

void buscarVehiculo() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "        BUSCAR VEHICULO" << endl;
    cout << "========================================" << endl;

    // Comprobar si hay vehiculos activos

    if (nActivos == 0) {

        cout << "No hay vehiculos estacionados." << endl;

        return;
    }

    // Solicitar placa

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    string placa;

    cout << "Ingrese la placa del vehiculo: ";

    if (!getline(cin, placa)) {
        return;
    }

    // Normalizar placa

    placa = normalizarPlaca(placa);

    // Validar formato

    if (!validarPlaca(placa)) {

        cout << "Error: placa invalida." << endl;

        return;
    }

    // Buscar en las matrices

    int fila = -1;
    int columna = -1;

    if (!buscarVehiculoActivo(placa, fila, columna)) {

        cout << endl;
        cout << "Vehiculo no encontrado." << endl;

        cout << "No existe un vehiculo activo con la placa "
             << placa << "." << endl;

        return;
    }

    // Mostrar informacion encontrada

    cout << endl;
    cout << "========================================" << endl;
    cout << "       VEHICULO ENCONTRADO" << endl;
    cout << "========================================" << endl;

    cout << "Placa: " << placa << endl;

    cout << "Piso: " << fila + 1 << endl;

    cout << "Plaza: " << columna + 1 << endl;

    cout << "Hora de ingreso: "
         << minutosAHora(entradaMin[fila][columna])
         << endl;

    cout << "Estado: OCUPADO" << endl;

    cout << "========================================" << endl;
}

 // ============================================
 // ADMINISTRAR MANTENIMIENTO
 // ============================================

void administrarMantenimiento() {


    cout << endl;
    cout << "========================================" << endl;
    cout << "      ADMINISTRAR MANTENIMIENTO" << endl;
    cout << "========================================" << endl;

    cout << "1. Activar mantenimiento" << endl;
    cout << "2. Desactivar mantenimiento" << endl;
    cout << "0. Volver al menu principal" << endl;

    cout << "========================================" << endl;

    int opcion;

    if (!leerEnteroEnRango(
        "Seleccione una opcion (0-2): ",
        0, 2, opcion
    )) {
        return;
    }

    if (opcion == 0) {
        return;
    }

    // Solicitar piso

    int piso;

    if (!leerEnteroEnRango(
        "Ingrese el piso: ",
        1, pisosActivos, piso
    )) {
        return;
    }

    // Solicitar plaza

    int plaza;

    if (!leerEnteroEnRango(
        "Ingrese la plaza: ",
        1, plazasActivas, plaza
    )) {
        return;
    }

    // Convertir indices

    int i = piso - 1;
    int j = plaza - 1;

    // No permitir modificar plazas ocupadas

    if (estado[i][j] == 1) {

        cout << endl;
        cout << "ERROR: No se puede modificar el mantenimiento."
             << endl;

        cout << "La plaza esta ocupada por un vehiculo." << endl;

        return;
    }

    // ACTIVAR MANTENIMIENTO

    if (opcion == 1) {

        if (estado[i][j] == 2) {

            cout << "La plaza ya esta en mantenimiento."
                 << endl;

            return;
        }

        estado[i][j] = 2;

        placaActiva[i][j] = "";

        entradaMin[i][j] = 0;

        cout << endl;
        cout << "========================================" << endl;
        cout << "      MANTENIMIENTO ACTIVADO" << endl;
        cout << "========================================" << endl;

        cout << "Piso: " << piso << endl;

        cout << "Plaza: " << plaza << endl;

        cout << "Estado: MANTENIMIENTO" << endl;
    }

    // DESACTIVAR MANTENIMIENTO

    else if (opcion == 2) {

        if (estado[i][j] == 0) {

            cout << "La plaza ya esta libre." << endl;

            return;
        }

        estado[i][j] = 0;

        placaActiva[i][j] = "";

        entradaMin[i][j] = 0;

        cout << endl;
        cout << "========================================" << endl;
        cout << "     MANTENIMIENTO DESACTIVADO" << endl;
        cout << "========================================" << endl;

        cout << "Piso: " << piso << endl;

        cout << "Plaza: " << plaza << endl;

        cout << "Estado: LIBRE" << endl;
    }
}

// ============================================
// ESTADO DE OCUPACION
// ============================================

void mostrarEstadoOcupacion() {

    int libres = 0;
    int ocupadas = 0;
    int mantenimiento = 0;

    int pisoMasOcupado = 1;
    int maxOcupadas = -1;

    cout << endl;
    cout << "========================================" << endl;
    cout << "        ESTADO DE OCUPACION" << endl;
    cout << "========================================" << endl;

    // Recorrer todos los pisos

    for (int i = 0; i < pisosActivos; i++) {

        int ocupadasPiso = 0;

        // Recorrer las plazas de cada piso

        for (int j = 0; j < plazasActivas; j++) {

            if (estado[i][j] == 0) {

                libres++;

            }
            else if (estado[i][j] == 1) {

                ocupadas++;

                ocupadasPiso++;

            }
            else if (estado[i][j] == 2) {

                mantenimiento++;

            }
        }

        cout << "Piso " << i + 1
             << " - Vehiculos: "
             << ocupadasPiso << endl;

        // Identificar el piso mas ocupado

        if (ocupadasPiso > maxOcupadas) {

            maxOcupadas = ocupadasPiso;

            pisoMasOcupado = i + 1;
        }
    }

    // Calcular plazas operativas

    int totalPlazas = pisosActivos * plazasActivas;

    int operativas = totalPlazas - mantenimiento;

    // Mostrar resultados

    cout << endl;

    cout << "Plazas totales: "
         << totalPlazas << endl;

    cout << "Plazas libres: "
         << libres << endl;

    cout << "Plazas ocupadas: "
         << ocupadas << endl;

    cout << "Plazas en mantenimiento: "
         << mantenimiento << endl;

    cout << "Plazas operativas: "
         << operativas << endl;

    cout << endl;

    // Calcular porcentaje de ocupacion

    if (operativas > 0) {

        double porcentaje =
            (ocupadas * 100.0) / operativas;

        cout << "Porcentaje de ocupacion: "
             << porcentaje << "%" << endl;

    }
    else {

        cout << "Porcentaje de ocupacion: N/A"
             << endl;
    }

    cout << "Piso mas ocupado: "
         << pisoMasOcupado << endl;

    cout << "Vehiculos en ese piso: "
         << maxOcupadas << endl;

    cout << "========================================" << endl;
}

 // ============================================
 // HISTORIAL DE SALIDAS
 // ============================================

void mostrarHistorialSalidas() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "        HISTORIAL DE SALIDAS" << endl;
    cout << "========================================" << endl;

    // Comprobar si existen salidas

    if (nSalidas == 0) {

        cout << "No hay salidas registradas." << endl;

        return;
    }

    // Mostrar todos los registros

    for (int i = 0; i < nSalidas; i++) {

        cout << endl;

        cout << "----------------------------------------" << endl;

        cout << "SALIDA #" << i + 1 << endl;

        cout << "----------------------------------------" << endl;

        cout << "Placa: "
             << histPlaca[i] << endl;

        cout << "Piso: "
             << histPiso[i] << endl;

        cout << "Plaza: "
             << histPlaza[i] << endl;

        cout << "Hora de entrada: "
             << minutosAHora(histEntrada[i]) << endl;

        cout << "Hora de salida: "
             << minutosAHora(histSalida[i]) << endl;

        cout << "Duracion: "
             << histDuracion[i] << " minutos" << endl;

        cout << "Cobro: Bs "
             << histCobro[i] << endl;
    }

    cout << endl;
    cout << "========================================" << endl;

    cout << "Total de salidas: "
         << nSalidas << endl;

    cout << "========================================" << endl;
}

void mostrarRankingCobros() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "          RANKING DE COBROS" << endl;
    cout << "========================================" << endl;

    if (nSalidas == 0) {
        cout << "No hay salidas registradas." << endl;
        return;
    }

    // Arreglo de indices para ordenar sin modificar
    // el historial original.

    int orden[MAX_HISTORIAL];

    for (int i = 0; i < nSalidas; i++) {
        orden[i] = i;
    }

    // Ordenamiento burbuja de mayor a menor.
    // Si los cobros son iguales, no intercambiar.

    for (int i = 0; i < nSalidas - 1; i++) {

        for (int j = 0; j < nSalidas - i - 1; j++) {

            if (histCobro[orden[j]] <
                histCobro[orden[j + 1]]) {

                int auxiliar = orden[j];

                orden[j] = orden[j + 1];

                orden[j + 1] = auxiliar;
            }
        }
    }

    // Mostrar maximo 5 registros.

    int limite = nSalidas;

    if (limite > 5) {
        limite = 5;
    }

    for (int i = 0; i < limite; i++) {

        int posicion = orden[i];

        cout << endl;
        cout << "----------------------------------------" << endl;

        cout << "PUESTO " << i + 1 << endl;

        cout << "Placa: "
             << histPlaca[posicion] << endl;

        cout << "Piso: "
             << histPiso[posicion] << endl;

        cout << "Plaza: "
             << histPlaza[posicion] << endl;

        cout << "Cobro: Bs "
             << histCobro[posicion] << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "Registros mostrados: " << limite << endl;
    cout << "========================================" << endl;
}

 // ============================================
 // CIERRE DEL DIA
 // ============================================

void mostrarCierreDia() {

    cout << endl;
    cout << "========================================" << endl;
    cout << "             CIERRE DEL DIA" << endl;
    cout << "========================================" << endl;

    // Comprobar si existen salidas

    if (nSalidas == 0) {

        cout << "No hay salidas registradas." << endl;

        cout << "No se puede generar el cierre del dia."
             << endl;

        return;
    }

    // Variables acumuladoras

    int totalRecaudado = 0;

    int totalDuracion = 0;

    // Contar salidas por piso

    int salidasPorPiso[MAX_PISOS] = {};

    // Recorrer el historial

    for (int i = 0; i < nSalidas; i++) {

        totalRecaudado += histCobro[i];

        totalDuracion += histDuracion[i];

        int piso = histPiso[i];

        if (piso >= 1 && piso <= pisosActivos) {

            salidasPorPiso[piso - 1]++;
        }
    }

    // Calcular promedio de duracion

    double promedioDuracion =
        static_cast<double>(totalDuracion) / nSalidas;

    // Identificar piso con mas salidas

    int pisoMasSalidas = 1;

    int maxSalidasPiso = salidasPorPiso[0];

    for (int i = 1; i < pisosActivos; i++) {

        if (salidasPorPiso[i] > maxSalidasPiso) {

            maxSalidasPiso = salidasPorPiso[i];

            pisoMasSalidas = i + 1;
        }
    }

    // Mostrar resultados

    cout << endl;

    cout << "========================================" << endl;
    cout << "       RESUMEN GENERAL DEL DIA" << endl;
    cout << "========================================" << endl;

    cout << "Total recaudado: Bs "
         << totalRecaudado << endl;

    cout << "Cantidad de salidas: "
         << nSalidas << endl;

    cout << "Duracion promedio: ";

    cout << fixed << setprecision(2)
         << promedioDuracion << " minutos" << endl;

    // Restaurar formato numerico

    cout.unsetf(ios::fixed);

    cout.precision(6);

    cout << "Piso con mas salidas: "
         << pisoMasSalidas << endl;

    cout << "Cantidad de salidas en ese piso: "
         << maxSalidasPiso << endl;

    cout << endl;

    cout << "========================================" << endl;
    cout << "       CIERRE COMPLETADO" << endl;
    cout << "========================================" << endl;
}

 // ============================================
 // MENU PRINCIPAL
 // ============================================

int main() {

    cout << "========================================" << endl;
    cout << "              CAMPUSPARK" << endl;
    cout << "     SISTEMA DE ESTACIONAMIENTO UPSA" << endl;
    cout << "========================================" << endl;

    // Configurar estacionamiento

    if (!configurarEstacionamiento()) {

        cout << "No se pudo configurar el estacionamiento."
             << endl;

        return 1;
    }

    int opcion;
    bool continuar = true;

    do {

        cout << endl;
        cout << "========================================" << endl;
        cout << "             MENU PRINCIPAL" << endl;
        cout << "========================================" << endl;

        cout << "1. Visualizar mapa" << endl;

        cout << "2. Registrar ingreso de vehiculo" << endl;

        cout << "3. Registrar salida de vehiculo" << endl;

        cout << "4. Buscar vehiculo por placa" << endl;

        cout << "5. Administrar mantenimiento" << endl;

        cout << "6. Estado de ocupacion" << endl;

        cout << "7. Historial de salidas" << endl;

        cout << "8. Ranking de cobros" << endl;

        cout << "9. Cierre del dia" << endl;

        cout << "0. Terminar" << endl;

        cout << "========================================" << endl;

        if (!leerEnteroEnRango(
            "Seleccione una opcion (0-9): ",
            0, 9, opcion
        )) {
            break;
        }

        switch (opcion) {

            case 1:

                mostrarMapa();

                break;

            case 2:

                registrarIngreso();

                mostrarMapa();

                break;

            case 3:

                registrarSalida();

                mostrarMapa();

                break;

            case 4:

                buscarVehiculo();

                break;

            case 5:

                administrarMantenimiento();

                mostrarMapa();

                break;
            
            case 6:

                mostrarEstadoOcupacion();

                break;
            
            case 7:

                mostrarHistorialSalidas();

                break;

            case 8:
                mostrarRankingCobros();
                
                break;

            case 9:

                mostrarCierreDia();

                break;

            case 0:

                continuar = false;

                cout << endl;
                cout << "========================================" << endl;
                cout << "   GRACIAS POR UTILIZAR CAMPUSPARK" << endl;
                cout << "========================================" << endl;

                break;
        }

    } while (continuar);

    return 0;
}