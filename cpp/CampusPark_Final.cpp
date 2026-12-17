#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>

using namespace std;

// ============================================================
// CAMPUSPARK - SISTEMA DE ESTACIONAMIENTO UPSA
// Una ejecucion corresponde a una jornada sin persistencia.
// ============================================================

const int MAX_PISOS = 4;
const int MAX_PLAZAS = 10;
const int MAX_HISTORIAL = 500;

// Estado de las plazas:
// 0 = Libre, 1 = Ocupada, 2 = Mantenimiento
// Solo las celdas ocupadas tienen placa y hora. Las demas guardan "" y 0.
int estado[MAX_PISOS][MAX_PLAZAS] = {};
string placaActiva[MAX_PISOS][MAX_PLAZAS] = {};
int entradaMin[MAX_PISOS][MAX_PLAZAS] = {};

// Historial de salidas
string histPlaca[MAX_HISTORIAL];
int histPiso[MAX_HISTORIAL] = {};
int histPlaza[MAX_HISTORIAL] = {};
int histEntrada[MAX_HISTORIAL] = {};
int histSalida[MAX_HISTORIAL] = {};
int histDuracion[MAX_HISTORIAL] = {};
int histCobro[MAX_HISTORIAL] = {};

// Variables de control
int pisosActivos = 0;
int plazasActivas = 0;
int nSalidas = 0;
int nActivos = 0;

// ============================================================
// 1. LIMPIAR ESPACIOS Y NORMALIZAR PLACAS
// ============================================================

string quitarEspaciosExteriores(const string &texto) {
    size_t inicio = 0;
    size_t fin = texto.size();

    while (inicio < fin && isspace(static_cast<unsigned char>(texto[inicio]))) {
        inicio++;
    }

    while (fin > inicio && isspace(static_cast<unsigned char>(texto[fin - 1]))) {
        fin--;
    }

    return texto.substr(inicio, fin - inicio);
}

string normalizarPlaca(string placa) {
    placa = quitarEspaciosExteriores(placa);

    for (char &caracter : placa) {
        caracter = static_cast<char>(toupper(static_cast<unsigned char>(caracter)));
    }

    return placa;
}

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

// ============================================================
// 2. LEER UN ENTERO DENTRO DE UN RANGO
// Se usa getline para evitar problemas con el buffer de entrada.
// ============================================================

bool leerEnteroEnRango(const string &mensaje, int minimo, int maximo, int &valor) {
    string linea;

    while (true) {
        cout << mensaje;

        if (!getline(cin, linea)) {
            return false;
        }

        stringstream entrada(linea);
        string sobrante;

        if (!(entrada >> valor) || (entrada >> sobrante)) {
            cout << "Error: debe ingresar un numero entero." << endl;
            continue;
        }

        if (valor < minimo || valor > maximo) {
            cout << "Error: ingrese un valor entre "
                 << minimo << " y " << maximo << "." << endl;
            continue;
        }

        return true;
    }
}

// ============================================================
// 3. INICIALIZAR ESTRUCTURAS
// ============================================================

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

// ============================================================
// 4. CONFIGURAR ESTACIONAMIENTO
// ============================================================

bool configurarEstacionamiento() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "     CONFIGURACION DEL ESTACIONAMIENTO" << endl;
    cout << "========================================" << endl;

    if (!leerEnteroEnRango("Ingrese la cantidad de pisos (2-4): ",
                           2, 4, pisosActivos)) {
        return false;
    }

    cout << endl;

    if (!leerEnteroEnRango("Ingrese las plazas por piso (3-10): ",
                           3, 10, plazasActivas)) {
        return false;
    }

    inicializarSistema();

    cout << endl;
    cout << "========================================" << endl;
    cout << "     ESTACIONAMIENTO CONFIGURADO" << endl;
    cout << "========================================" << endl;
    cout << "Pisos activos: " << pisosActivos << endl;
    cout << "Plazas por piso: " << plazasActivas << endl;
    cout << "Total de plazas: " << pisosActivos * plazasActivas << endl;
    cout << endl;
    cout << "Plazas libres: " << pisosActivos * plazasActivas << endl;
    cout << "Plazas ocupadas: 0" << endl;
    cout << "Plazas en mantenimiento: 0" << endl;

    return true;
}

// ============================================================
// 5. MOSTRAR MAPA DEL ESTACIONAMIENTO
// ============================================================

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

        cout << endl << "Estado: ";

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
        cout << "Plazas en mantenimiento: " << mantenimiento << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "L = Libre | O = Ocupada | M = Mantenimiento" << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 6. BUSCAR PLACA ACTIVA
// ============================================================

bool buscarVehiculoActivo(const string &placa, int &fila, int &columna) {
    for (int i = 0; i < pisosActivos; i++) {
        for (int j = 0; j < plazasActivas; j++) {
            if (estado[i][j] == 1 && placaActiva[i][j] == placa) {
                fila = i;
                columna = j;
                return true;
            }
        }
    }

    return false;
}

// ============================================================
// 7. VALIDAR Y CONVERTIR HORA A MINUTOS
// ============================================================

bool convertirHoraAMinutos(const string &hora, int &minutos) {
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

    if (horas < 0 || horas > 23 || mins < 0 || mins > 59) {
        return false;
    }

    minutos = horas * 60 + mins;
    return true;
}

string minutosAHora(int minutos) {
    int horas = minutos / 60;
    int mins = minutos % 60;

    string textoHoras = (horas < 10 ? "0" : "") + to_string(horas);
    string textoMinutos = (mins < 10 ? "0" : "") + to_string(mins);

    return textoHoras + ":" + textoMinutos;
}

bool leerHora(const string &mensaje, int &minutos) {
    string texto;
    while (true) {
        cout << mensaje;
        if (!getline(cin, texto)) return false;
        if (convertirHoraAMinutos(texto, minutos)) return true;
        cout << "Error: hora invalida. Use HH:MM entre 00:00 y 23:59." << endl;
    }
}

// ============================================================
// 8. CALCULAR COBRO
// Primera hora o fraccion: Bs 5.
// Cada hora adicional iniciada: Bs 3.
// ============================================================

int calcularCobro(int duracionMin, int &horasCobradas) {
    horasCobradas = (duracionMin + 59) / 60;

    if (horasCobradas <= 0) {
        return 0;
    }

    return 5 + (horasCobradas - 1) * 3;
}

// ============================================================
// 9. REGISTRAR INGRESO
// ============================================================

void registrarIngreso() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "        REGISTRAR INGRESO" << endl;
    cout << "========================================" << endl;

    if (nSalidas + nActivos >= MAX_HISTORIAL) {
        cout << "Error: historial lleno. No se admiten mas ingresos." << endl;
        return;
    }

    bool hayPlazaLibre = false;
    for (int i = 0; i < pisosActivos; i++) {
        for (int j = 0; j < plazasActivas; j++) {
            if (estado[i][j] == 0) {
                hayPlazaLibre = true;
            }
        }
    }

    if (!hayPlazaLibre) {
        cout << "Error: no hay plazas libres disponibles." << endl;
        return;
    }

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

        int fila, columna;
        if (buscarVehiculoActivo(placa, fila, columna)) {
            cout << "Error: esta placa ya esta estacionada." << endl;
            return;
        }

        break;
    }

    int piso, plaza;
    int i, j;

    if (!leerEnteroEnRango("Ingrese el piso: ", 1, pisosActivos, piso)) return;
    if (!leerEnteroEnRango("Ingrese la plaza: ", 1, plazasActivas, plaza)) return;
    i = piso - 1;
    j = plaza - 1;
    if (estado[i][j] == 1) {
        cout << "Error: la plaza esta ocupada." << endl;
        return;
    }
    if (estado[i][j] == 2) {
        cout << "Error: la plaza esta en mantenimiento." << endl;
        return;
    }

    int minutosEntrada;
    if (!leerHora("Hora de ingreso (HH:MM): ", minutosEntrada)) return;

    estado[i][j] = 1;
    placaActiva[i][j] = placa;
    entradaMin[i][j] = minutosEntrada;
    nActivos++;

    cout << endl;
    cout << "========================================" << endl;
    cout << "       INGRESO REGISTRADO" << endl;
    cout << "========================================" << endl;
    cout << "Placa: " << placa << endl;
    cout << "Piso: " << piso << endl;
    cout << "Plaza: " << plaza << endl;
    cout << "Ingreso: " << minutosAHora(entradaMin[i][j]) << endl;
    cout << "Vehiculos activos: " << nActivos << endl;

}

// ============================================================
// 10. REGISTRAR SALIDA
// ============================================================

void registrarSalida() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "         REGISTRAR SALIDA" << endl;
    cout << "========================================" << endl;

    if (nActivos == 0) {
        cout << "No hay vehiculos estacionados." << endl;
        return;
    }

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

    int fila = -1;
    int columna = -1;

    if (!buscarVehiculoActivo(placa, fila, columna)) {
        cout << "Error: no existe un vehiculo activo con esa placa." << endl;
        return;
    }

    if (nSalidas >= MAX_HISTORIAL) {
        cout << "Error: historial completo." << endl;
        return;
    }

    // A las 23:59 no queda una hora posterior valida en esta jornada.
    if (entradaMin[fila][columna] == 1439) {
        cout << "No hay una hora posterior en el mismo dia. El vehiculo sigue activo." << endl;
        return;
    }

    int salidaMinutos;
    while (true) {
        if (!leerHora("Hora de salida (HH:MM): ", salidaMinutos)) return;
        if (salidaMinutos <= entradaMin[fila][columna]) {
            cout << "Error: la salida debe ser posterior al ingreso." << endl;
            continue;
        }

        break;
    }

    int entrada = entradaMin[fila][columna];
    int duracion = salidaMinutos - entrada;

    int horasCobradas;
    int cobro = calcularCobro(duracion, horasCobradas);
    int posicion = nSalidas;

    histPlaca[posicion] = placa;
    histPiso[posicion] = fila + 1;
    histPlaza[posicion] = columna + 1;
    histEntrada[posicion] = entrada;
    histSalida[posicion] = salidaMinutos;
    histDuracion[posicion] = duracion;
    histCobro[posicion] = cobro;

    nSalidas++;

    // Liberar la plaza.
    estado[fila][columna] = 0;
    placaActiva[fila][columna] = "";
    entradaMin[fila][columna] = 0;
    nActivos--;

    cout << endl;
    cout << "========================================" << endl;
    cout << "         SALIDA REGISTRADA" << endl;
    cout << "========================================" << endl;
    cout << "Placa: " << placa << endl;
    cout << "Piso: " << fila + 1 << endl;
    cout << "Plaza: " << columna + 1 << endl;
    cout << "Hora de entrada: " << minutosAHora(entrada) << endl;
    cout << "Hora de salida: " << minutosAHora(salidaMinutos) << endl;
    cout << "Duracion: " << duracion << " minutos" << endl;
    cout << "Horas cobradas: " << horasCobradas << endl;
    cout << "Cobro total: Bs " << cobro << endl;
    cout << "Vehiculos activos: " << nActivos << endl;
    cout << "Salidas registradas: " << nSalidas << endl;
    cout << "========================================" << endl;

}

// ============================================================
// 11. BUSCAR VEHICULO POR PLACA
// ============================================================

void buscarVehiculo() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "        BUSCAR VEHICULO" << endl;
    cout << "========================================" << endl;

    if (nActivos == 0) {
        cout << "No hay vehiculos estacionados." << endl;
        return;
    }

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

    int fila = -1;
    int columna = -1;

    if (!buscarVehiculoActivo(placa, fila, columna)) {
        cout << endl;
        cout << "Vehiculo no encontrado." << endl;
        cout << "No existe un vehiculo activo con la placa " << placa << "." << endl;
        return;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "       VEHICULO ENCONTRADO" << endl;
    cout << "========================================" << endl;
    cout << "Placa: " << placa << endl;
    cout << "Piso: " << fila + 1 << endl;
    cout << "Plaza: " << columna + 1 << endl;
    cout << "Hora de ingreso: " << minutosAHora(entradaMin[fila][columna]) << endl;
    cout << "Estado: OCUPADO" << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 12. ADMINISTRAR MANTENIMIENTO
// ============================================================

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
    if (!leerEnteroEnRango("Seleccione una opcion (0-2): ", 0, 2, opcion)) {
        return;
    }

    if (opcion == 0) {
        return;
    }

    int piso, plaza;
    if (!leerEnteroEnRango("Ingrese el piso: ", 1, pisosActivos, piso)) {
        return;
    }

    if (!leerEnteroEnRango("Ingrese la plaza: ", 1, plazasActivas, plaza)) {
        return;
    }

    int i = piso - 1;
    int j = plaza - 1;

    if (estado[i][j] == 1) {
        cout << endl;
        cout << "ERROR: No se puede modificar el mantenimiento." << endl;
        cout << "La plaza esta ocupada por un vehiculo." << endl;
        return;
    }

    if (opcion == 1) {
        if (estado[i][j] == 2) {
            cout << "La plaza ya esta en mantenimiento." << endl;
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
    } else if (opcion == 2) {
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

// ============================================================
// 13. ESTADO DE OCUPACION
// ============================================================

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

    for (int i = 0; i < pisosActivos; i++) {
        int ocupadasPiso = 0;

        for (int j = 0; j < plazasActivas; j++) {
            if (estado[i][j] == 0) {
                libres++;
            } else if (estado[i][j] == 1) {
                ocupadas++;
                ocupadasPiso++;
            } else if (estado[i][j] == 2) {
                mantenimiento++;
            }
        }

        cout << "Piso " << i + 1 << " - Vehiculos: " << ocupadasPiso << endl;

        if (ocupadasPiso > maxOcupadas) {
            maxOcupadas = ocupadasPiso;
            pisoMasOcupado = i + 1;
        }
    }

    int totalPlazas = pisosActivos * plazasActivas;
    int operativas = totalPlazas - mantenimiento;

    cout << endl;
    cout << "Plazas totales: " << totalPlazas << endl;
    cout << "Plazas libres: " << libres << endl;
    cout << "Plazas ocupadas: " << ocupadas << endl;
    cout << "Plazas en mantenimiento: " << mantenimiento << endl;
    cout << "Plazas operativas: " << operativas << endl;
    cout << endl;

    if (operativas > 0) {
        double porcentaje = (ocupadas * 100.0) / operativas;
        cout << fixed << setprecision(2);
        cout << "Porcentaje de ocupacion: " << porcentaje << "%" << endl;
        cout.unsetf(ios::fixed);
        cout.precision(6);
    } else {
        cout << "Porcentaje de ocupacion: N/A" << endl;
    }

    cout << "Piso mas ocupado: " << pisoMasOcupado << endl;
    cout << "Vehiculos en ese piso: " << maxOcupadas << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 14. MOSTRAR VEHICULOS QUE SIGUEN ACTIVOS
// ============================================================

void mostrarVehiculosActivos() {
    if (nActivos == 0) {
        cout << "No quedan vehiculos estacionados." << endl;
        return;
    }

    cout << "Vehiculos que permanecen estacionados: " << nActivos << endl;

    for (int i = 0; i < pisosActivos; i++) {
        for (int j = 0; j < plazasActivas; j++) {
            if (estado[i][j] == 1) {
                cout << "- Placa: " << placaActiva[i][j]
                     << " | Piso: " << i + 1
                     << " | Plaza: " << j + 1
                     << " | Entrada: " << minutosAHora(entradaMin[i][j])
                     << endl;
            }
        }
    }
}

// ============================================================
// 15. HISTORIAL DE SALIDAS
// ============================================================

void mostrarHistorialSalidas() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "        HISTORIAL DE SALIDAS" << endl;
    cout << "========================================" << endl;

    if (nSalidas == 0) {
        cout << "No hay salidas registradas." << endl;
        return;
    }

    for (int i = 0; i < nSalidas; i++) {
        cout << endl;
        cout << "----------------------------------------" << endl;
        cout << "SALIDA #" << i + 1 << endl;
        cout << "----------------------------------------" << endl;
        cout << "Placa: " << histPlaca[i] << endl;
        cout << "Piso: " << histPiso[i] << endl;
        cout << "Plaza: " << histPlaza[i] << endl;
        cout << "Hora de entrada: " << minutosAHora(histEntrada[i]) << endl;
        cout << "Hora de salida: " << minutosAHora(histSalida[i]) << endl;
        cout << "Duracion: " << histDuracion[i] << " minutos" << endl;
        cout << "Cobro: Bs " << histCobro[i] << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "Total de salidas: " << nSalidas << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 16. RANKING DE COBROS
// ============================================================

void mostrarRankingCobros() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "          RANKING DE COBROS" << endl;
    cout << "========================================" << endl;

    if (nSalidas == 0) {
        cout << "No hay salidas registradas." << endl;
        return;
    }

    int orden[MAX_HISTORIAL];

    for (int i = 0; i < nSalidas; i++) {
        orden[i] = i;
    }

    // Ordenar de mayor a menor cobro sin alterar el historial original.
    for (int i = 0; i < nSalidas - 1; i++) {
        for (int j = 0; j < nSalidas - i - 1; j++) {
            if (histCobro[orden[j]] < histCobro[orden[j + 1]]) {
                int auxiliar = orden[j];
                orden[j] = orden[j + 1];
                orden[j + 1] = auxiliar;
            }
        }
    }

    int limite = (nSalidas > 5) ? 5 : nSalidas;

    for (int i = 0; i < limite; i++) {
        int posicion = orden[i];

        cout << endl;
        cout << "----------------------------------------" << endl;
        cout << "PUESTO " << i + 1 << endl;
        cout << "Placa: " << histPlaca[posicion] << endl;
        cout << "Piso: " << histPiso[posicion] << endl;
        cout << "Plaza: " << histPlaza[posicion] << endl;
        cout << "Cobro: Bs " << histCobro[posicion] << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "Registros mostrados: " << limite << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 17. CIERRE DEL DIA
// El cierre consulta todas las salidas sin modificar el historial.
// No borra los registros ni expulsa los vehiculos activos.
// ============================================================

void mostrarCierreDia() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "             CIERRE DEL DIA" << endl;
    cout << "========================================" << endl;

    int salidasDelDia = 0;
    long long totalRecaudado = 0;
    long long totalDuracion = 0;
    int salidasPorPiso[MAX_PISOS] = {};

    for (int i = 0; i < nSalidas; i++) {
        salidasDelDia++;
        totalRecaudado += histCobro[i];
        totalDuracion += histDuracion[i];

        int piso = histPiso[i];
        if (piso >= 1 && piso <= pisosActivos) {
            salidasPorPiso[piso - 1]++;
        }
    }

    double promedioDuracion = salidasDelDia > 0 ? static_cast<double>(totalDuracion) / salidasDelDia : 0;

    int pisoMasSalidas = 1;
    int maxSalidasPiso = salidasPorPiso[0];

    for (int i = 1; i < pisosActivos; i++) {
        if (salidasPorPiso[i] > maxSalidasPiso) {
            maxSalidasPiso = salidasPorPiso[i];
            pisoMasSalidas = i + 1;
        }
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "       RESUMEN GENERAL DEL DIA" << endl;
    cout << "========================================" << endl;
    cout << "Total recaudado: Bs " << totalRecaudado << endl;
    cout << "Cantidad de salidas: " << salidasDelDia << endl;
    cout << fixed << setprecision(2);
    cout << "Duracion promedio: " << promedioDuracion << " minutos" << endl;
    cout.unsetf(ios::fixed);
    cout.precision(6);
    if (salidasDelDia > 0) cout << "Piso con mas salidas: " << pisoMasSalidas << endl;
    cout << "Cantidad de salidas en ese piso: " << maxSalidasPiso << endl;

    cout << endl;
    if (nActivos > 0) {
        cout << "ADVERTENCIA: el cierre se genera con vehiculos aun estacionados." << endl;
        mostrarVehiculosActivos();
    } else {
        cout << "No quedan vehiculos estacionados." << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "       CIERRE COMPLETADO" << endl;
    cout << "========================================" << endl;
}
// 18. MENU PRINCIPAL
// ============================================================

int main() {
    cout << "========================================" << endl;
    cout << "              CAMPUSPARK" << endl;
    cout << "     SISTEMA DE ESTACIONAMIENTO UPSA" << endl;
    cout << "========================================" << endl;

    if (!configurarEstacionamiento()) return 0;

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

        if (!leerEnteroEnRango("Seleccione una opcion (0-9): ", 0, 9, opcion)) {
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
