#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <cctype>

using namespace std;

// ============================================================
// CAMPUSPARK - SISTEMA DE ESTACIONAMIENTO UPSA
// Version corregida: validaciones, salida al dia siguiente,
// reintento de plaza, cierre con vehiculos activos y persistencia.
// ============================================================

const int MAX_PISOS = 4;
const int MAX_PLAZAS = 10;
const int MAX_HISTORIAL = 500;
const string ARCHIVO_DATOS = "campuspark_datos.txt";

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

    ofstream archivo(ARCHIVO_DATOS, ios::trunc);
    if (!archivo) {
        return false;
    }

    archivo << "CAMPUSPARK_V1\n";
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

    return archivo.good();
}

void guardarDatosConAviso() {
    if (!guardarDatos()) {
        cout << "Aviso: no se pudieron guardar los datos en "
             << ARCHIVO_DATOS << "." << endl;
    }
}

bool existeArchivoDatos() {
    ifstream archivo(ARCHIVO_DATOS);
    return archivo.good();
}

bool cargarDatosGuardados() {
    ifstream archivo(ARCHIVO_DATOS);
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

    if (firma != "CAMPUSPARK_V1" ||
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
                    entradaLeida < 0 || entradaLeida > 1439) {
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
            entrada < 0 || entrada > 1439 ||
            salida < 0 || salida > 1439 ||
            duracion < 1 || duracion > 1439 ||
            cobro < 0) {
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
        cout << "Error: se alcanzo la capacidad maxima del historial." << endl;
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
    entradaMin[i][j] = minutosEntrada;
    nActivos++;

    cout << endl;
    cout << "========================================" << endl;
    cout << "       INGRESO REGISTRADO" << endl;
    cout << "========================================" << endl;
    cout << "Placa: " << placa << endl;
    cout << "Piso: " << piso << endl;
    cout << "Plaza: " << plaza << endl;
    cout << "Hora de ingreso: " << hora << endl;
    cout << "Vehiculos activos: " << nActivos << endl;

    guardarDatosConAviso();
}

// ============================================================
// 11. REGISTRAR SALIDA
// Admite que el vehiculo salga despues de medianoche.
// Si la hora de salida es menor que la de entrada, se considera
// que la salida ocurre al dia siguiente.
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

    while (true) {
        cout << "Ingrese la hora de salida (HH:MM): ";
        if (!getline(cin, horaSalida)) {
            return;
        }

        if (!convertirHoraAMinutos(horaSalida, salidaMinutos)) {
            cout << "Error: hora invalida. Use HH:MM entre 00:00 y 23:59." << endl;
            continue;
        }

        if (salidaMinutos == entradaMin[fila][columna]) {
            cout << "Error: la hora de salida no puede ser igual a la entrada." << endl;
            continue;
        }

        break;
    }

    int entrada = entradaMin[fila][columna];
    int duracion = salidaMinutos - entrada;

    // Si la hora de salida es menor, se asume que fue al dia siguiente.
    if (duracion < 0) {
        duracion += 1440;
    }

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
    cout << "Hora de entrada: " << minutosAHora(entrada) << endl;
    cout << "Hora de salida: " << minutosAHora(salidaMinutos) << endl;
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
    cout << "Hora de ingreso: " << minutosAHora(entradaMin[fila][columna]) << endl;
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
                     << " | Entrada: " << minutosAHora(entradaMin[i][j])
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
// Muestra el resumen y advierte si quedan vehiculos activos.
// No borra los registros ni expulsa los vehiculos activos.
// ============================================================

void mostrarCierreDia() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "             CIERRE DEL DIA" << endl;
    cout << "========================================" << endl;

    if (nSalidas == 0) {
        cout << "No hay salidas registradas." << endl;
        cout << "No se puede generar el resumen de recaudacion." << endl;

        if (nActivos > 0) {
            cout << endl;
            mostrarVehiculosActivos();
        }

        return;
    }

    int totalRecaudado = 0;
    int totalDuracion = 0;
    int salidasPorPiso[MAX_PISOS] = {};

    for (int i = 0; i < nSalidas; i++) {
        totalRecaudado += histCobro[i];
        totalDuracion += histDuracion[i];

        int piso = histPiso[i];
        if (piso >= 1 && piso <= pisosActivos) {
            salidasPorPiso[piso - 1]++;
        }
    }

    double promedioDuracion = static_cast<double>(totalDuracion) / nSalidas;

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
    cout << "Cantidad de salidas: " << nSalidas << endl;
    cout << fixed << setprecision(2);
    cout << "Duracion promedio: " << promedioDuracion << " minutos" << endl;
    cout.unsetf(ios::fixed);
    cout.precision(6);
    cout << "Piso con mas salidas: " << pisoMasSalidas << endl;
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
            if (cargarDatosGuardados()) {
                sistemaCargado = true;
                cout << endl;
                cout << "Datos cargados correctamente." << endl;
                cout << "Pisos activos: " << pisosActivos << endl;
                cout << "Plazas por piso: " << plazasActivas << endl;
                cout << "Vehiculos activos: " << nActivos << endl;
                cout << "Salidas registradas: " << nSalidas << endl;
            } else {
                cout << "Aviso: el archivo de datos no es valido o esta danado." << endl;
                cout << "Se iniciara una configuracion nueva." << endl;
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

    // Guardado final por seguridad.
    if (pisosActivos >= 2 && plazasActivas >= 3) {
        guardarDatosConAviso();
    }

    return 0;
}