#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <cctype>
#include <filesystem>

using namespace std;

// ============================================================
// CAMPUSPARK - SISTEMA DE ESTACIONAMIENTO UPSA
// Version final: fechas, cierre por dia, respaldo y archivo del historial.
// ============================================================

const int MAX_PISOS = 4;
const int MAX_PLAZAS = 10;
const int MAX_HISTORIAL = 500;
const string ARCHIVO_DATOS = "campuspark_datos.txt";
const string ARCHIVO_RESPALDO = "campuspark_datos.bak";
// Minutos desde el 01/01/2000 hasta el final de 2099.
const int MAX_MINUTOS = 36525 * 1440 - 1;

bool convertirFechaADia(const string &fecha, int &dia);
bool leerFecha(const string &mensaje, int &dia);
string minutosAFechaHora(int minutos);

// Estado de las plazas:
// 0 = Libre, 1 = Ocupada, 2 = Mantenimiento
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
// 4. GUARDAR Y CARGAR DATOS EN UN ARCHIVO
// El archivo se crea en la misma carpeta desde donde se ejecuta
// el programa. Nombre: campuspark_datos.txt
// ============================================================

bool guardarDatos() {
    if (pisosActivos < 2 || pisosActivos > MAX_PISOS ||
        plazasActivas < 3 || plazasActivas > MAX_PLAZAS) {
        return false;
    }

    const string temporal = ARCHIVO_DATOS + ".tmp";
    ofstream archivo(temporal, ios::trunc);
    if (!archivo) {
        return false;
    }

    archivo << "CAMPUSPARK_V2\n";
    archivo << pisosActivos << ' ' << plazasActivas << '\n';
    archivo << nSalidas << ' ' << nActivos << '\n';

    for (int i = 0; i < pisosActivos; i++) {
        for (int j = 0; j < plazasActivas; j++) {
            string placa = (estado[i][j] == 1) ? placaActiva[i][j] : "-";
            int entrada = (estado[i][j] == 1) ? entradaMin[i][j] : 0;
            archivo << estado[i][j] << ' ' << placa << ' ' << entrada << '\n';
        }
    }

    for (int i = 0; i < nSalidas; i++) {
        archivo << histPlaca[i] << ' '
                << histPiso[i] << ' '
                << histPlaza[i] << ' '
                << histEntrada[i] << ' '
                << histSalida[i] << ' '
                << histDuracion[i] << ' '
                << histCobro[i] << '\n';
    }

    archivo.close();
    if (archivo.fail()) {
        return false;
    }

    // Primero se termina el temporal. El archivo anterior queda como respaldo.
    error_code error;
    bool hayAnterior = filesystem::exists(ARCHIVO_DATOS, error);
    if (error) return false;
    if (hayAnterior) {
        filesystem::remove(ARCHIVO_RESPALDO, error);
        if (error) return false;
        filesystem::rename(ARCHIVO_DATOS, ARCHIVO_RESPALDO, error);
        if (error) return false;
    }
    filesystem::rename(temporal, ARCHIVO_DATOS, error);
    if (error) {
        if (hayAnterior) {
            error_code errorRestauracion;
            filesystem::rename(ARCHIVO_RESPALDO, ARCHIVO_DATOS, errorRestauracion);
        }
        return false;
    }
    return true;
}

void guardarDatosConAviso() {
    if (!guardarDatos()) {
        cout << "Aviso: no se pudieron guardar los datos en "
             << ARCHIVO_DATOS << "." << endl;
    }
}

bool existeArchivoDatos() {
    ifstream archivo(ARCHIVO_DATOS);
    if (archivo.good()) return true;
    ifstream respaldo(ARCHIVO_RESPALDO);
    return respaldo.good();
}

bool cargarDatosGuardados(const string &nombreArchivo) {
    ifstream archivo(nombreArchivo);
    if (!archivo) {
        return false;
    }

    string firma;
    int pisosGuardados, plazasGuardadas;
    int salidasGuardadas, activosGuardados;

    if (!(archivo >> firma >> pisosGuardados >> plazasGuardadas
                  >> salidasGuardadas >> activosGuardados)) {
        return false;
    }

    if ((firma != "CAMPUSPARK_V1" && firma != "CAMPUSPARK_V2") ||
        pisosGuardados < 2 || pisosGuardados > MAX_PISOS ||
        plazasGuardadas < 3 || plazasGuardadas > MAX_PLAZAS ||
        salidasGuardadas < 0 || salidasGuardadas > MAX_HISTORIAL ||
        activosGuardados < 0 || activosGuardados > MAX_HISTORIAL ||
        salidasGuardadas + activosGuardados > MAX_HISTORIAL) {
        return false;
    }

    inicializarSistema();
    pisosActivos = pisosGuardados;
    plazasActivas = plazasGuardadas;

    int activosEncontrados = 0;

    for (int i = 0; i < pisosActivos; i++) {
        for (int j = 0; j < plazasActivas; j++) {
            int estadoLeido, entradaLeida;
            string placaLeida;

            if (!(archivo >> estadoLeido >> placaLeida >> entradaLeida)) {
                return false;
            }

            if (estadoLeido < 0 || estadoLeido > 2) {
                return false;
            }

            if (estadoLeido == 1) {
                placaLeida = normalizarPlaca(placaLeida);

                if (!validarPlaca(placaLeida) ||
                    entradaLeida < 0 || entradaLeida > (firma == "CAMPUSPARK_V1" ? 1439 : MAX_MINUTOS)) {
                    return false;
                }

                // Evitar placas activas duplicadas en el archivo.
                for (int x = 0; x <= i; x++) {
                    int limiteColumna = (x == i) ? j : plazasActivas;
                    for (int y = 0; y < limiteColumna; y++) {
                        if (estado[x][y] == 1 && placaActiva[x][y] == placaLeida) {
                            return false;
                        }
                    }
                }

                placaActiva[i][j] = placaLeida;
                entradaMin[i][j] = entradaLeida;
                activosEncontrados++;
            } else {
                if (placaLeida != "-" || entradaLeida != 0) {
                    return false;
                }
            }

            estado[i][j] = estadoLeido;
        }
    }

    if (activosEncontrados != activosGuardados) {
        return false;
    }

    for (int i = 0; i < salidasGuardadas; i++) {
        string placa;
        int piso, plaza, entrada, salida, duracion, cobro;

        if (!(archivo >> placa >> piso >> plaza >> entrada >> salida
                      >> duracion >> cobro)) {
            return false;
        }

        placa = normalizarPlaca(placa);

        if (!validarPlaca(placa) ||
            piso < 1 || piso > pisosActivos ||
            plaza < 1 || plaza > plazasActivas ||
            entrada < 0 || entrada > MAX_MINUTOS ||
            salida < 0 || salida > MAX_MINUTOS ||
            duracion < 1 || duracion > MAX_MINUTOS ||
            cobro < 0) {
            return false;
        }

        if (firma == "CAMPUSPARK_V1") {
            if (entrada > 1439 || salida > 1439 || duracion > 1439) return false;
            if (salida < entrada) salida += 1440;
        }
        if (salida <= entrada || salida - entrada != duracion ||
            cobro != 5 + ((duracion + 59) / 60 - 1) * 3) {
            return false;
        }

        histPlaca[i] = placa;
        histPiso[i] = piso;
        histPlaza[i] = plaza;
        histEntrada[i] = entrada;
        histSalida[i] = salida;
        histDuracion[i] = duracion;
        histCobro[i] = cobro;
    }

    string sobrante;
    if (archivo >> sobrante) return false;

    if (firma == "CAMPUSPARK_V1") {
        cout << "El archivo antiguo no guarda fechas." << endl;
        cout << "Indique la fecha base para sus entradas; revise el historial migrado." << endl;
        int diaBase;
        if (!leerFecha("Fecha base (AAAA-MM-DD): ", diaBase)) return false;
        for (int i = 0; i < pisosActivos; i++) {
            for (int j = 0; j < plazasActivas; j++) {
                if (estado[i][j] == 1) entradaMin[i][j] += diaBase * 1440;
            }
        }
        for (int i = 0; i < salidasGuardadas; i++) {
            if (histSalida[i] > MAX_MINUTOS - diaBase * 1440) return false;
            histEntrada[i] += diaBase * 1440;
            histSalida[i] += diaBase * 1440;
        }
    }

    nSalidas = salidasGuardadas;
    nActivos = activosGuardados;
    return true;
}

// ============================================================
// 5. CONFIGURAR ESTACIONAMIENTO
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
// 6. MOSTRAR MAPA DEL ESTACIONAMIENTO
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
// 7. BUSCAR PLACA ACTIVA
// ============================================================

bool placaYaActiva(const string &placa) {
    for (int i = 0; i < pisosActivos; i++) {
        for (int j = 0; j < plazasActivas; j++) {
            if (estado[i][j] == 1 && placaActiva[i][j] == placa) {
                return true;
            }
        }
    }

    return false;
}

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
// 8. VALIDAR Y CONVERTIR HORA A MINUTOS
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
    minutos %= 1440;
    if (minutos < 0) {
        minutos += 1440;
    }

    int horas = minutos / 60;
    int mins = minutos % 60;

    string textoHoras = (horas < 10 ? "0" : "") + to_string(horas);
    string textoMinutos = (mins < 10 ? "0" : "") + to_string(mins);

    return textoHoras + ":" + textoMinutos;
}

// Las fechas se convierten contando los dias desde el anio 2000.
// Se mantienen los arreglos y los enteros usados en el proyecto.
bool esBisiesto(int anio) {
    return anio % 400 == 0 || (anio % 4 == 0 && anio % 100 != 0);
}

int diasDelMes(int mes, int anio) {
    int dias[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mes == 2 && esBisiesto(anio)) return 29;
    return dias[mes - 1];
}

bool convertirFechaADia(const string &fecha, int &dia) {
    if (fecha.size() != 10 || fecha[4] != '-' || fecha[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && !isdigit(static_cast<unsigned char>(fecha[i]))) {
            return false;
        }
    }
    int anio = stoi(fecha.substr(0, 4));
    int mes = stoi(fecha.substr(5, 2));
    int fechaDia = stoi(fecha.substr(8, 2));
    if (anio < 2000 || anio > 2099 || mes < 1 || mes > 12) return false;
    if (fechaDia < 1 || fechaDia > diasDelMes(mes, anio)) return false;
    dia = fechaDia - 1;
    for (int a = 2000; a < anio; a++) dia += esBisiesto(a) ? 366 : 365;
    for (int m = 1; m < mes; m++) dia += diasDelMes(m, anio);
    return true;
}

bool leerFecha(const string &mensaje, int &dia) {
    string fecha;
    while (true) {
        cout << mensaje;
        if (!getline(cin, fecha)) return false;
        if (convertirFechaADia(fecha, dia)) return true;
        cout << "Error: use una fecha valida AAAA-MM-DD entre 2000 y 2099." << endl;
    }
}

string minutosAFechaHora(int minutos) {
    int dia = minutos / 1440;
    int anio = 2000;
    while (dia >= (esBisiesto(anio) ? 366 : 365)) {
        dia -= esBisiesto(anio) ? 366 : 365;
        anio++;
    }
    int mes = 1;
    while (dia >= diasDelMes(mes, anio)) {
        dia -= diasDelMes(mes, anio);
        mes++;
    }
    ostringstream texto;
    texto << anio << '-' << setfill('0') << setw(2) << mes << '-'
          << setw(2) << dia + 1 << ' ' << minutosAHora(minutos);
    return texto.str();
}

// ============================================================
// 9. CALCULAR COBRO
// Primera hora o fraccion: Bs 5.
// Cada hora adicional iniciada: Bs 3.
// ============================================================

int calcularCobro(int duracionMin) {
    int horasCobradas = (duracionMin + 59) / 60;

    if (horasCobradas <= 0) {
        return 0;
    }

    return 5 + (horasCobradas - 1) * 3;
}

// ============================================================
// 10. REGISTRAR INGRESO
// ============================================================

void registrarIngreso() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "        REGISTRAR INGRESO" << endl;
    cout << "========================================" << endl;

    if (nSalidas + nActivos >= MAX_HISTORIAL) {
        cout << "Error: historial lleno. Use la opcion 10 para archivarlo." << endl;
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

        if (placaYaActiva(placa)) {
            cout << "Error: esta placa ya esta estacionada." << endl;
            continue;
        }

        break;
    }

    int piso, plaza;
    int i, j;

    // Si la plaza esta ocupada o en mantenimiento, se vuelve a
    // solicitar piso y plaza sin cancelar todo el ingreso.
    while (true) {
        if (!leerEnteroEnRango("Ingrese el piso: ", 1, pisosActivos, piso)) {
            return;
        }

        if (!leerEnteroEnRango("Ingrese la plaza: ", 1, plazasActivas, plaza)) {
            return;
        }

        i = piso - 1;
        j = plaza - 1;

        if (estado[i][j] == 1) {
            cout << "Error: la plaza esta ocupada. Seleccione otra plaza." << endl;
            continue;
        }

        if (estado[i][j] == 2) {
            cout << "Error: la plaza esta en mantenimiento. Seleccione otra plaza." << endl;
            continue;
        }

        break;
    }

    int diaEntrada;
    if (!leerFecha("Fecha de ingreso (AAAA-MM-DD): ", diaEntrada)) return;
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

        cout << "Error: hora invalida. Use HH:MM entre 00:00 y 23:59." << endl;
    }

    estado[i][j] = 1;
    placaActiva[i][j] = placa;
    entradaMin[i][j] = diaEntrada * 1440 + minutosEntrada;
    nActivos++;

    cout << endl;
    cout << "========================================" << endl;
    cout << "       INGRESO REGISTRADO" << endl;
    cout << "========================================" << endl;
    cout << "Placa: " << placa << endl;
    cout << "Piso: " << piso << endl;
    cout << "Plaza: " << plaza << endl;
    cout << "Ingreso: " << minutosAFechaHora(entradaMin[i][j]) << endl;
    cout << "Vehiculos activos: " << nActivos << endl;

    guardarDatosConAviso();
}

// ============================================================
// 11. REGISTRAR SALIDA
// La fecha y hora permiten estancias de 24 horas o varios dias.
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

    string horaSalida;
    int salidaMinutos;
    int diaSalida;

    while (true) {
        if (!leerFecha("Fecha de salida (AAAA-MM-DD): ", diaSalida)) return;
        cout << "Ingrese la hora de salida (HH:MM): ";
        if (!getline(cin, horaSalida)) {
            return;
        }

        if (!convertirHoraAMinutos(horaSalida, salidaMinutos)) {
            cout << "Error: hora invalida. Use HH:MM entre 00:00 y 23:59." << endl;
            continue;
        }

        salidaMinutos += diaSalida * 1440;
        if (salidaMinutos <= entradaMin[fila][columna]) {
            cout << "Error: la salida debe ser posterior al ingreso." << endl;
            continue;
        }

        break;
    }

    int entrada = entradaMin[fila][columna];
    int duracion = salidaMinutos - entrada;

    int cobro = calcularCobro(duracion);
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
    cout << "Fecha y hora de entrada: " << minutosAFechaHora(entrada) << endl;
    cout << "Fecha y hora de salida: " << minutosAFechaHora(salidaMinutos) << endl;
    cout << "Duracion: " << duracion << " minutos" << endl;
    cout << "Cobro total: Bs " << cobro << endl;
    cout << "Vehiculos activos: " << nActivos << endl;
    cout << "Salidas registradas: " << nSalidas << endl;
    cout << "========================================" << endl;

    guardarDatosConAviso();
}

// ============================================================
// 12. BUSCAR VEHICULO POR PLACA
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
    cout << "Fecha y hora de ingreso: " << minutosAFechaHora(entradaMin[fila][columna]) << endl;
    cout << "Estado: OCUPADO" << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 13. ADMINISTRAR MANTENIMIENTO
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
        guardarDatosConAviso();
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
        guardarDatosConAviso();
    }
}

// ============================================================
// 14. ESTADO DE OCUPACION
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
// 15. MOSTRAR VEHICULOS QUE SIGUEN ACTIVOS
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
                     << " | Entrada: " << minutosAFechaHora(entradaMin[i][j])
                     << endl;
            }
        }
    }
}

// ============================================================
// 16. HISTORIAL DE SALIDAS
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
        cout << "Fecha y hora de entrada: " << minutosAFechaHora(histEntrada[i]) << endl;
        cout << "Fecha y hora de salida: " << minutosAFechaHora(histSalida[i]) << endl;
        cout << "Duracion: " << histDuracion[i] << " minutos" << endl;
        cout << "Cobro: Bs " << histCobro[i] << endl;
    }

    cout << endl;
    cout << "========================================" << endl;
    cout << "Total de salidas: " << nSalidas << endl;
    cout << "========================================" << endl;
}

// ============================================================
// 17. RANKING DE COBROS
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
// 18. CIERRE DEL DIA
// Consulta los cobros segun la fecha de salida, sin borrar registros.
// No borra los registros ni expulsa los vehiculos activos.
// ============================================================

void mostrarCierreDia() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "             CIERRE DEL DIA" << endl;
    cout << "========================================" << endl;

    int diaCierre;
    if (!leerFecha("Fecha del cierre (AAAA-MM-DD): ", diaCierre)) return;
    int salidasDelDia = 0;
    long long totalRecaudado = 0;
    long long totalDuracion = 0;
    int salidasPorPiso[MAX_PISOS] = {};

    for (int i = 0; i < nSalidas; i++) {
        if (histSalida[i] / 1440 != diaCierre) continue;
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
    cout << "Fecha consultada: " << minutosAFechaHora(diaCierre * 1440).substr(0, 10) << endl;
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

// Guarda el historial completo en otro archivo para liberar los 500 espacios.
// Los vehiculos activos se conservan en sus plazas.
void archivarHistorial() {
    if (nSalidas == 0) {
        cout << "No hay salidas para archivar." << endl;
        return;
    }
    cout << "El historial archivado ya no aparecera en el cierre ni en el ranking." << endl;
    int confirmar;
    if (!leerEnteroEnRango("Archivar todas las salidas? (1=si, 0=no): ", 0, 1, confirmar)
        || confirmar == 0) return;

    string nombre;
    int numero = 1;
    error_code error;
    do {
        nombre = "campuspark_historial_" + to_string(numero++) + ".txt";
        bool existe = filesystem::exists(nombre, error);
        if (error) {
            cout << "No se pudo preparar el archivo del historial." << endl;
            return;
        }
        if (!existe) break;
    } while (true);

    ofstream archivo(nombre);
    archivo << "Placa;Piso;Plaza;Entrada;Salida;Minutos;Cobro Bs\n";
    for (int i = 0; i < nSalidas; i++) {
        archivo << histPlaca[i] << ';' << histPiso[i] << ';' << histPlaza[i] << ';'
                << minutosAFechaHora(histEntrada[i]) << ';'
                << minutosAFechaHora(histSalida[i]) << ';'
                << histDuracion[i] << ';' << histCobro[i] << '\n';
    }
    archivo.close();
    if (archivo.fail()) {
        cout << "No se pudo archivar. El historial se conserva en el sistema." << endl;
        return;
    }
    int salidasAnteriores = nSalidas;
    nSalidas = 0;
    if (!guardarDatos()) {
        nSalidas = salidasAnteriores;
        cout << "No se pudo guardar. El historial sigue activo; la copia esta en " << nombre << endl;
        return;
    }
    cout << "Historial guardado en " << nombre << ". Vehiculos activos conservados: "
         << nActivos << endl;
}

// ============================================================
// 19. MENU PRINCIPAL
// ============================================================

int main() {
    cout << "========================================" << endl;
    cout << "              CAMPUSPARK" << endl;
    cout << "     SISTEMA DE ESTACIONAMIENTO UPSA" << endl;
    cout << "========================================" << endl;

    bool sistemaCargado = false;

    if (existeArchivoDatos()) {
        cout << endl;
        cout << "Se encontraron datos guardados de una ejecucion anterior." << endl;
        cout << "1. Continuar con los datos guardados" << endl;
        cout << "2. Iniciar un estacionamiento nuevo" << endl;

        int opcionDatos;
        if (!leerEnteroEnRango("Seleccione una opcion (1-2): ", 1, 2, opcionDatos)) {
            return 1;
        }

        if (opcionDatos == 1) {
            bool cargado = cargarDatosGuardados(ARCHIVO_DATOS);
            if (!cargado) {
                cout << "Intentando recuperar el respaldo..." << endl;
                cargado = cargarDatosGuardados(ARCHIVO_RESPALDO);
                if (cargado) {
                    error_code error;
                    filesystem::copy_file(ARCHIVO_RESPALDO, ARCHIVO_DATOS,
                                          filesystem::copy_options::overwrite_existing, error);
                    if (error) {
                        cout << "No se pudo restaurar el archivo. Se conservan los originales." << endl;
                        return 1;
                    }
                    cout << "Respaldo recuperado: puede faltar la ultima operacion." << endl;
                }
            }
            if (cargado) {
                sistemaCargado = true;
                cout << endl;
                cout << "Datos cargados correctamente." << endl;
                cout << "Pisos activos: " << pisosActivos << endl;
                cout << "Plazas por piso: " << plazasActivas << endl;
                cout << "Vehiculos activos: " << nActivos << endl;
                cout << "Salidas registradas: " << nSalidas << endl;
            } else {
                cout << "Aviso: el archivo de datos no es valido o esta danado." << endl;
                cout << "Se conservan los archivos para su revision. No se guardaran cambios." << endl;
                return 1;
            }
        } else {
            cout << "Se iniciara un estacionamiento nuevo." << endl;
        }
    }

    if (!sistemaCargado) {
        if (!configurarEstacionamiento()) {
            cout << "No se pudo configurar el estacionamiento." << endl;
            return 1;
        }
        guardarDatosConAviso();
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
        cout << "10. Archivar historial de salidas" << endl;
        cout << "0. Terminar" << endl;
        cout << "========================================" << endl;

        if (!leerEnteroEnRango("Seleccione una opcion (0-10): ", 0, 10, opcion)) {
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

            case 10:
                archivarHistorial();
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

    // Guardado final por seguridad.
    if (pisosActivos >= 2 && plazasActivas >= 3) {
        guardarDatosConAviso();
    }

    return 0;
}
