#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <thread>
#include <iomanip>
#include <random>
#include <climits>
#include <cmath>

using namespace std;

struct Archivo {
    int id;
    long long tamañoKB;
    long long bloquesNecesarios;

    int bloqueIndice = -1;

    vector<int> bloques;

    vector<int> siguienteBloque;

    vector<int> tablaIndice;

    long long accesos = 0;
};

bool leerNumero(long long &numero, string mensaje) {
    while (true) {
        cout << mensaje;

        if (!(cin >> numero)) {
            if (cin.eof()) {
                cout << "\nNo se recibieron datos. Cerrando programa." << endl;
                return false;
            }

            cout << "Entrada invalida. Intente nuevamente." << endl;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        else if (numero <= 0) {
            cout << "Ingrese un numero positivo." << endl;
        }
        else {
            return true;
        }
    }
}

Archivo crearArchivo(int id, long long tamañoMinimoKB, long long tamañoMaximoKB, long long tamañoBloqueKB, int mecanismo, mt19937_64 &generador){
    Archivo nuevo;

    nuevo.id = id;

    uniform_int_distribution<long long> distribucion(tamañoMinimoKB, tamañoMaximoKB);

    nuevo.tamañoKB = distribucion(generador);

    if (mecanismo == 2) {

        long double capacidadBloqueBytes =
            static_cast<long double>(tamañoBloqueKB) * 1024.0L;

        long double capacidadDatosBytes =
            capacidadBloqueBytes - 4.0L;

        long double tamañoArchivoBytes =
            static_cast<long double>(nuevo.tamañoKB) * 1024.0L;

        long double bloques =
            ceil(tamañoArchivoBytes / capacidadDatosBytes);

        if (bloques > static_cast<long double>(LLONG_MAX)) {
            nuevo.bloquesNecesarios = LLONG_MAX;
        }
        else {
            nuevo.bloquesNecesarios = static_cast<long long>(bloques);
        }
    }
    else {

        nuevo.bloquesNecesarios =
            (nuevo.tamañoKB - 1) / tamañoBloqueKB + 1;
    }

    return nuevo;
}

int contarBloquesLibres(const vector<int> &disco);

bool asignarBloques(vector<int> &disco, Archivo &archivo, int mecanismo, long long tamañoBloqueKB) {
    long long necesarios = archivo.bloquesNecesarios;

    if (necesarios <= 0) {
        return false;
    }

    // En asignacion indexada, el bloque indice guarda direcciones de 4 bytes.
    if (mecanismo == 3) {
        long double capacidadIndice =
            static_cast<long double>(tamañoBloqueKB) * 256.0L;

        if (static_cast<long double>(necesarios) > capacidadIndice) {
            return false;
        }
    }

    // Asignacion contigua: buscar primero un tramo libre completo.
    if (mecanismo == 1) {
        long long inicio = -1;
        long long consecutivos = 0;

        for (size_t i = 0; i < disco.size(); i++) {
            if (disco[i] == -1) {
                consecutivos++;

                if (consecutivos == necesarios) {
                    inicio = static_cast<long long>(i) - necesarios + 1;
                    break;
                }
            } else {
                consecutivos = 0;
            }
        }

        if (inicio == -1) {
            return false;
        }

        // Solo se modifica el disco despues de encontrar todo el espacio.
        for (long long i = 0; i < necesarios; i++) {
            int posicion = static_cast<int>(inicio + i);
            disco[posicion] = archivo.id;
            archivo.bloques.push_back(posicion);
        }

        return true;
    }

    // Para enlazada e indexada, primero reunir todos los bloques necesarios.
    int libres = contarBloquesLibres(disco);
    long long bloquesAReservar = necesarios;

    if (mecanismo == 3) {
        bloquesAReservar++; // Un bloque adicional para la tabla de indices.
    }

    if (static_cast<long long>(libres) < bloquesAReservar) {
        return false;
    }

    vector<int> posicionesLibres;
    posicionesLibres.reserve(static_cast<size_t>(bloquesAReservar));

    for (size_t i = 0; i < disco.size() &&
         static_cast<long long>(posicionesLibres.size()) < bloquesAReservar; i++) {
        if (disco[i] == -1) {
            posicionesLibres.push_back(static_cast<int>(i));
        }
    }

    // Comprobacion preventiva: no dejar bloques ocupados si algo no calza.
    if (static_cast<long long>(posicionesLibres.size()) != bloquesAReservar) {
        return false;
    }

    size_t inicioDatos = 0;

    if (mecanismo == 3) {
        archivo.bloqueIndice = posicionesLibres[0];
        inicioDatos = 1;
    }

    // Confirmar la reserva una vez reunidos todos los bloques.
    for (int posicion : posicionesLibres) {
        disco[posicion] = archivo.id;
    }

    for (size_t i = inicioDatos; i < posicionesLibres.size(); i++) {
        archivo.bloques.push_back(posicionesLibres[i]);
    }

    if (mecanismo == 2) {
        for (size_t i = 0; i < archivo.bloques.size(); i++) {
            if (i + 1 < archivo.bloques.size()) {
                archivo.siguienteBloque.push_back(archivo.bloques[i + 1]);
            } else {
                archivo.siguienteBloque.push_back(-1);
            }
        }
    }

    if (mecanismo == 3) {
        archivo.tablaIndice = archivo.bloques;
    }

    return true;
}

int contarBloquesLibres(const vector<int> &disco) {

    int libres = 0;

    for (int bloque : disco) {
        if (bloque == -1) {
            libres++;
        }
    }

    return libres;
}

int mayorEspacioContiguo(const vector<int> &disco) {

    int mayor = 0;
    int actual = 0;

    for (int bloque : disco) {

        if (bloque == -1) {
            actual++;

            if (actual > mayor) {
                mayor = actual;
            }
        }
        else {
            actual = 0;
        }
    }

    return mayor;
}

double calcularFragmentacionExterna(const vector<int> &disco) {

    int libres = contarBloquesLibres(disco);

    if (libres == 0) {
        return 0.0;
    }

    int mayor = mayorEspacioContiguo(disco);

    return (static_cast<double>(libres - mayor) / libres) * 100.0;
}

void eliminarArchivoAleatorio(vector<int> &disco, vector<Archivo> &archivos, int &archivosEliminados){
    if (archivos.empty()) {
        cout << "\nNo hay archivos disponibles para eliminar." << endl;
        return;
    }

    size_t indice = rand() % archivos.size();

    Archivo eliminado = archivos[indice];

    for (int bloque : eliminado.bloques) {
        disco[bloque] = -1;
    }

    if (eliminado.bloqueIndice != -1) {
        disco[eliminado.bloqueIndice] = -1;
    }

    cout << "\nArchivo eliminado: " << eliminado.id << endl;
    cout << "Bloques liberados correctamente." << endl;

    archivos.erase(archivos.begin() + indice);

    archivosEliminados++;
}

void accederArchivoAleatorio(vector<Archivo> &archivos, long long &totalAccesos, long long &cantidadOperacionesAcceso, int mecanismo){
    if (archivos.empty()) {
        cout << "\nNo hay archivos disponibles para acceder." << endl;
        return;
    }

    size_t indice = rand() % archivos.size();

    Archivo &seleccionado = archivos[indice];

    size_t posicion = rand() % seleccionado.bloques.size();

    int bloqueFisico = -1;

    long long accesosOperacion = 0;

    if (mecanismo == 1) {

        bloqueFisico = seleccionado.bloques[posicion];

        accesosOperacion = 1;
    }

    else if (mecanismo == 2) {

        bloqueFisico = seleccionado.bloques[0];

        for (size_t i = 0; i <= posicion; i++) {

            accesosOperacion++;

            if (i < posicion) {
                bloqueFisico = seleccionado.siguienteBloque[i];
            }
        }
    }

    else {

        bloqueFisico = seleccionado.tablaIndice[posicion];

        accesosOperacion = 2;
    }

    seleccionado.accesos += accesosOperacion;

    totalAccesos += accesosOperacion;

    cantidadOperacionesAcceso++;

    cout << "\nAcceso a archivo: " << seleccionado.id << endl;
    cout << "Posicion logica: " << posicion << endl;
    cout << "Bloque fisico: " << bloqueFisico << endl;

    cout << "Accesos realizados en esta operacion: " << accesosOperacion << endl;

    cout << "Total de accesos al archivo: " << seleccionado.accesos << endl;
}

int main() {

    long long tamañoDiscoMB;
    long long tamañoBloqueKB;
    long long tamañoMinimoKB;
    long long tamañoMaximoKB;

    int mecanismo;

    srand(time(nullptr));

    mt19937_64 generador(time(nullptr));

    cout << "====================================" << endl;
    cout << "     SIMULADOR DE DISCO - TAREA 3" << endl;
    cout << "====================================" << endl;

    if (!leerNumero(tamañoDiscoMB, "\nIngrese el tamaño del disco (MB): ")) {
        return 1;
    }

    if (tamañoDiscoMB > LLONG_MAX / 1024) {
        cout << "\nError: El tamaño del disco es demasiado grande." << endl;
        return 1;
    }

    if (!leerNumero(tamañoBloqueKB, "Ingrese el tamaño de cada bloque (KB): ")) {
        return 1;
    }

    cout << "\nSeleccione el mecanismo de asignacion:" << endl;
    cout << "1. Contigua" << endl;
    cout << "2. Enlazada" << endl;
    cout << "3. Indexada" << endl;

    long long opcion;

    if (!leerNumero(opcion, "Opcion: ")) {
        return 1;
    }

    while (opcion < 1 || opcion > 3) {

        cout << "Error. Seleccione una opcion entre 1 y 3." << endl;

        if (!leerNumero(opcion, "Opcion: ")) {
            return 1;
        }
    }

    mecanismo = static_cast<int>(opcion);

    if (!leerNumero(tamañoMinimoKB, "\nIngrese el tamaño minimo de los archivos (KB): ")) {
        return 1;
    }

    if (!leerNumero(tamañoMaximoKB,"Ingrese el tamaño maximo de los archivos (KB): ")) {
        return 1;
    }

    while (tamañoMaximoKB < tamañoMinimoKB) {

        cout << "Error. El maximo debe ser mayor o igual al minimo." << endl;

        if (!leerNumero(tamañoMaximoKB,"Ingrese el tamaño maximo de los archivos (KB): ")) {
            return 1;
        }
    }

    long long capacidadDiscoKB = tamañoDiscoMB * 1024;

    long long cantidadBloques = capacidadDiscoKB / tamañoBloqueKB;

    long long espacioRestanteKB = capacidadDiscoKB % tamañoBloqueKB;

    if (cantidadBloques <= 0) {
        cout << "\nError: El disco no tiene espacio suficiente para un bloque." << endl;
        return 1;
    }

    if (cantidadBloques > INT_MAX) {
        cout << "\nError: La cantidad de bloques es demasiado grande." << endl;
        return 1;
    }

    vector<int> disco(static_cast<size_t>(cantidadBloques), -1);

    vector<Archivo> archivos;

    int archivosCreados = 0;
    int archivosEliminados = 0;

    long long totalAccesos = 0;
    long long cantidadOperacionesAcceso = 0;

    int siguienteId = 1;

    cout << "\n====================================" << endl;
    cout << "       CONFIGURACION DEL DISCO" << endl;
    cout << "====================================" << endl;

    cout << "Tamaño del disco: " << tamañoDiscoMB << " MB" << endl;
    cout << "Tamaño de bloque: " << tamañoBloqueKB << " KB" << endl;
    cout << "Cantidad de bloques: " << cantidadBloques << endl;

    cout << "Mecanismo seleccionado: ";

    if (mecanismo == 1) {
        cout << "Contigua" << endl;
    }
    else if (mecanismo == 2) {
        cout << "Enlazada" << endl;
    }
    else {
        cout << "Indexada" << endl;
    }

    cout << "Tamaño minimo de archivo: " << tamañoMinimoKB << " KB" << endl;

    cout << "Tamaño maximo de archivo: " << tamañoMaximoKB << " KB" << endl;

    cout << "\n====================================" << endl;
    cout << "         ESTADO DEL DISCO" << endl;
    cout << "====================================" << endl;

    cout << "Bloques libres: " << cantidadBloques << endl;
    cout << "Bloques ocupados: 0" << endl;

    cout << "Espacio restante sin bloques: "
         << espacioRestanteKB << " KB" << endl;

    cout << "\nRepresentacion de los primeros bloques:" << endl;

    int limite = (cantidadBloques < 20)
        ? static_cast<int>(cantidadBloques)
        : 20;

    for (int i = 0; i < limite; i++) {
        cout << "[" << i << ": Libre] ";
    }

    cout << endl;

    cout << "\n====================================" << endl;
    cout << "       INICIO DE LA SIMULACION" << endl;
    cout << "====================================" << endl;

    auto inicio = chrono::steady_clock::now();

    auto proximaCreacion = inicio + chrono::seconds(2);

    auto proximoMantenimiento = inicio + chrono::seconds(30);

    bool simulacionActiva = true;

    while (simulacionActiva) {

        auto siguienteEvento = proximaCreacion;

        if (proximoMantenimiento < siguienteEvento) {
            siguienteEvento = proximoMantenimiento;
        }

        this_thread::sleep_until(siguienteEvento);

        if (chrono::steady_clock::now() >= proximaCreacion) {

            Archivo nuevo = crearArchivo(siguienteId, tamañoMinimoKB, tamañoMaximoKB, tamañoBloqueKB, mecanismo, generador);

            cout << "\nIntentando crear archivo " << nuevo.id << endl;

            cout << "Tamaño del archivo: " << nuevo.tamañoKB << " KB" << endl;

            cout << "Bloques necesarios: " << nuevo.bloquesNecesarios << endl;

            if (asignarBloques(disco, nuevo, mecanismo, tamañoBloqueKB)) {

                cout << "Archivo creado correctamente." << endl;

                cout << "Bloques asignados: ";

                for (int bloque : nuevo.bloques) {
                    cout << bloque << " ";
                }

                if (mecanismo == 2) {

                    cout << "\nCadena de bloques: ";

                    cout << nuevo.bloques[0];

                    for (int siguiente : nuevo.siguienteBloque) {
                        if (siguiente == -1) {
                        cout << " -> FIN";
                        }
                        else {
                            cout << " -> " << siguiente;
                        }
                    }
                }

                if (mecanismo == 3) {

                    cout << "\nBloque indice: " << nuevo.bloqueIndice << endl;

                    cout << "Tabla de indices: ";

                    for (int bloque : nuevo.tablaIndice) {
                        cout << bloque << " ";
                    }
                }

                cout << endl;

                archivos.push_back(nuevo);

                archivosCreados++;

                siguienteId++;

                proximaCreacion += chrono::seconds(2);

            }
            else {

                cout << "No se pudo crear el archivo." << endl;

                if (mecanismo == 3) {

                    long double capacidadIndice =
                    static_cast<long double>(tamañoBloqueKB) * 256.0L;

                    if (static_cast<long double>(nuevo.bloquesNecesarios) > capacidadIndice) {

                    cout << "Causa: el archivo necesita mas direcciones " << "de las que caben en el bloque indice." << endl;

                    cout << "Direcciones disponibles: " << capacidadIndice << endl;

                        simulacionActiva = false;
                    }
                }

                int libres = contarBloquesLibres(disco);

                int mayor = mayorEspacioContiguo(disco);

                if (simulacionActiva && mecanismo == 1 && libres >= nuevo.bloquesNecesarios && mayor < nuevo.bloquesNecesarios) {

                    cout << "Causa: fragmentacion externa." << endl;

                    cout << "Bloques libres totales: " << libres << endl;

                    cout << "Mayor espacio contiguo: " << mayor << endl;
                }
                else if (simulacionActiva) {

                    cout << "Causa: espacio insuficiente en el disco." << endl;
                }

                simulacionActiva = false;
            }
        }

        if (simulacionActiva &&
            chrono::steady_clock::now() >= proximoMantenimiento) {

            cout << "\n====================================" << endl;
            cout << "       MANTENIMIENTO DEL DISCO" << endl;
            cout << "====================================" << endl;

            eliminarArchivoAleatorio(disco, archivos, archivosEliminados);

            accederArchivoAleatorio(archivos, totalAccesos, cantidadOperacionesAcceso, mecanismo);

            cout << "\nFragmentacion externa actual: " << calcularFragmentacionExterna(disco) << "%" << endl;

            proximoMantenimiento += chrono::seconds(5);
        }
    }

    int bloquesLibres = contarBloquesLibres(disco);

    int bloquesOcupados = static_cast<int>(disco.size()) - bloquesLibres;

    double utilizacion = (static_cast<double>(bloquesOcupados) / static_cast<double>(disco.size())) * 100.0;

    double fragmentacion = calcularFragmentacionExterna(disco);

    double promedioAccesos = 0.0;

    if (cantidadOperacionesAcceso > 0) {
        promedioAccesos = static_cast<double>(totalAccesos) / cantidadOperacionesAcceso;
    }

    cout << "\n====================================" << endl;
    cout << "       ESTADISTICAS FINALES" << endl;
    cout << "====================================" << endl;

    cout << fixed << setprecision(2);

    cout << "Utilizacion del disco: " << utilizacion << "%" << endl;

    cout << "Archivos creados: " << archivosCreados << endl;

    cout << "Archivos eliminados: " << archivosEliminados << endl;

    cout << "Archivos que permanecen en el disco: " << archivos.size() << endl;

    cout << "Bloques ocupados: " << bloquesOcupados << endl;

    cout << "Bloques libres: " << bloquesLibres << endl;

    cout << "Fragmentacion externa: " << fragmentacion << "%" << endl;

    cout << "Total de accesos a bloques: " << totalAccesos << endl;

    cout << "Operaciones de acceso realizadas: " << cantidadOperacionesAcceso << endl;

    cout << "Promedio de accesos por operacion: " << promedioAccesos << endl;

    cout << "\n====================================" << endl;
    cout << "       FIN DE LA SIMULACION" << endl;
    cout << "====================================" << endl;

    return 0;
}