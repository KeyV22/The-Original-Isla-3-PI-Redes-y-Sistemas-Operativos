#include "almacenamiento.hpp"

// Sentinela para "no hay bloque siguiente" / "no hay bloque de datos".
// Se usa -1 (en vez de 0xFFFFFFFF) porque los campos son int32_t con signo:
// así basta comprobar "< 0" para saber si es válido.
static const int32_t BLOQUE_INVALIDO = -1;

//Lectura y escritura de bloques
void Almacenamiento::leer_bloque(int32_t indice, Bloque& bloque) {
    archivo.seekg(static_cast<std::streamoff>(indice) * TAM_BLOQUE, std::ios::beg);
    archivo.read(bloque.raw, TAM_BLOQUE);
}
void Almacenamiento::escribir_bloque(int32_t indice, const Bloque& bloque) {
    archivo.seekp(static_cast<std::streamoff>(indice) * TAM_BLOQUE, std::ios::beg);
    archivo.write(bloque.raw, TAM_BLOQUE);
    archivo.flush();
}
BloqueControl Almacenamiento::leer_control() {
    Bloque b;
    leer_bloque(0, b);
    return b.control;
}
void Almacenamiento::escribir_control(const BloqueControl& control) {
    Bloque b;
    b.control = control;
    escribir_bloque(0, b);
}

void Almacenamiento::marcar_bloque(int32_t indice, bool ocupado) {
    int m = indice / BITS_POR_BLOQUE;
    int dentro = indice % BITS_POR_BLOQUE;
    Bloque mapa;
    leer_bloque(BLOQUE_MAPA + m, mapa);
    if (ocupado) mapa.raw[dentro / 8] |= (1 << (dentro % 8));
    else         mapa.raw[dentro / 8] &= ~(1 << (dentro % 8));
    escribir_bloque(BLOQUE_MAPA + m, mapa);
}

int32_t Almacenamiento::obtener_bloque_libre() {
    for (int m = 0; m < BLOQUES_MAPA; m++) {
        Bloque mapa;
        leer_bloque(BLOQUE_MAPA + m, mapa);
        for (int byte = 0; byte < TAM_BLOQUE; byte++) {
            unsigned char v = (unsigned char)mapa.raw[byte];
            if (v == 0xFF) continue;
            for (int bit = 0; bit < 8; bit++) {
                if (v & (1 << bit)) continue;
                int32_t indice = m * BITS_POR_BLOQUE + byte * 8 + bit;
                marcar_bloque(indice, true);
                Bloque vacio;                      // el bloque entregado queda en ceros
                escribir_bloque(indice, vacio);
                return indice;
            }
        }
    }
    return BLOQUE_INVALIDO;                        // archivo lleno
}

void Almacenamiento::liberar_bloque(int32_t indice) {
    marcar_bloque(indice, false);
}

std::vector<int32_t> Almacenamiento::leer_punteros(int32_t indice_inodo) {
    std::vector<int32_t> v;
    Bloque bi;
    leer_bloque(indice_inodo, bi);
    for (int i = 0; i < PUNTEROS_INODO && bi.inodo.punteros[i] != 0; i++) {
        v.push_back(bi.inodo.punteros[i]);
    }
    return v;
}

bool Almacenamiento::escribir_punteros(int32_t indice_inodo, const std::vector<int32_t>& v) {
    if (v.size() > (size_t)PUNTEROS_INODO) return false;
    Bloque bi;                                  // en ceros: el 0 marca el final
    for (size_t i = 0; i < v.size(); i++) bi.inodo.punteros[i] = (uint16_t)v[i];
    escribir_bloque(indice_inodo, bi);
    return true;
}



 
// Crear / abrir / cerrar archivo
bool Almacenamiento::crear_archivo(const std::string& ruta) {
    //Manejo de hilos con mutex
    std::lock_guard<std::mutex> lock(mtx);

    // std::ios::trunc crea el archivo si no existe, o lo vacía si existe
    archivo.open(ruta, std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);
    Bloque vacio;
    for (int i = 0; i < TOTAL_BLOQUES; i++) escribir_bloque(i, vacio);

    // Bloque 0 control
    BloqueControl control{};
    control.num_bloques_totales = TOTAL_BLOQUES;
    control.cantidad_bodegas = 0;
    escribir_control(control);

    // Bloques reservados: 0 control, 1-2 mapa de bits, 3 raiz
    for (int i = 0; i <= BLOQUE_RAIZ; i++) marcar_bloque(i, true);

    // Bloque 3: i-node de la raiz. Queda en ceros = sin bloques de directorio todavia
    return true;
}

bool Almacenamiento::abrir_archivo(const std::string& ruta) {
    //Manejo de hilos
    std::lock_guard<std::mutex> lock(mtx);
    archivo.open(ruta, std::ios::in | std::ios::out | std::ios::binary);
    return archivo.is_open();
}

void Almacenamiento::cerrar_archivo() {
    //Manejo de hilos
    std::lock_guard<std::mutex> lock(mtx);
    if (archivo.is_open()) archivo.close();
}

// Antes seguia un cadena de bloques de directorio ahora lee los punteros de la raiz y recorre cada bloque de directorio
bool Almacenamiento::buscar_entrada_bodega(const std::string& nombre_bodega, int32_t& bloque_dir_out, int& pos_entrada_out, int32_t& bloque_inodo_out) {
    for (int32_t indice : leer_punteros(BLOQUE_RAIZ)) {
        Bloque b;
        leer_bloque(indice, b);
        for (int i = 0; i < ENTRADAS_POR_BLOQUE; i++) {
            const EntradaDirectorio& e = b.directorio.entradas[i];
            if (e.nombre_bodega[0] == '\0') continue;
            // el nombre puede no terminar en '\0' si ocupa los 30 caracteres
            size_t len = strnlen(e.nombre_bodega, TAM_NOMBRE_BODEGA);
            if (len == nombre_bodega.size() &&
                std::memcmp(e.nombre_bodega, nombre_bodega.data(), len) == 0) {
                bloque_dir_out = indice;
                pos_entrada_out = i;
                bloque_inodo_out = e.bloque_inodo;
                return true;
            }
        }
    }
    return false;
}

//Primero busca un espacio libre en los bloques de directorio que ya existen. 
// Si todos están llenos, o no hay ninguno, pide un bloque nuevo y lo anota en la raíz. 
// Después crea el i-node y el primer bloque de datos de la bodega, y escribe la entrada
bool Almacenamiento::crear_bodega(const std::string& nombre_bodega) {
    std::lock_guard<std::mutex> lock(mtx);

    if (nombre_bodega.empty() || nombre_bodega.size() >= (size_t)TAM_NOMBRE_BODEGA) {
        return false; // no cabe en el campo fijo
    }

    int32_t bloque_dir_existente; int pos_existente; int32_t datos_existente;
    if (buscar_entrada_bodega(nombre_bodega, bloque_dir_existente, pos_existente, datos_existente)) {
        return false; // ya existe: no puede haber dos nombres iguales
    }

    // Buscar una entrada libre en los bloques de directorio que ya existen
    std::vector<int32_t> dirs = leer_punteros(BLOQUE_RAIZ);
    int32_t indice = BLOQUE_INVALIDO;
    int pos_libre = -1;
    Bloque b;
    for (int32_t d : dirs) {
        leer_bloque(d, b);
        for (int i = 0; i < ENTRADAS_POR_BLOQUE; i++) {
            if (b.directorio.entradas[i].nombre_bodega[0] == '\0') { pos_libre = i; break; }
        }
        if (pos_libre != -1) { indice = d; break; }
    }

    // Todos llenos (o no hay ninguno): pedir otro bloque de directorio y anotarlo en la raiz
    if (pos_libre == -1) {
        indice = obtener_bloque_libre();
        if (indice == BLOQUE_INVALIDO) return false;
        dirs.push_back(indice);
        if (!escribir_punteros(BLOQUE_RAIZ, dirs)) {
            liberar_bloque(indice);
            return false;
        }
        b = Bloque();
        pos_libre = 0;
    }

    // Reservar el i-node de la bodega y su primer bloque de datos, vacio
    int32_t bloque_inodo = obtener_bloque_libre();
    int32_t bloque_datos = obtener_bloque_libre();
    if (bloque_inodo == BLOQUE_INVALIDO || bloque_datos == BLOQUE_INVALIDO) {
        if (bloque_inodo != BLOQUE_INVALIDO) liberar_bloque(bloque_inodo);
        if (bloque_datos != BLOQUE_INVALIDO) liberar_bloque(bloque_datos);
        return false;
    }
    Bloque datos;
    datos.datos.encabezado.tipo_bloque = TIPO_DATOS;
    datos.datos.encabezado.bloque_siguiente = BLOQUE_INVALIDO;
    datos.datos.encabezado.cantidad_usada = 0;
    escribir_bloque(bloque_datos, datos);
    escribir_punteros(bloque_inodo, std::vector<int32_t>{bloque_datos});

    // Escribir la entrada en el bloque de directorio
    EntradaDirectorio& e = b.directorio.entradas[pos_libre];
    std::memset(e.nombre_bodega, 0, TAM_NOMBRE_BODEGA);
    std::memcpy(e.nombre_bodega, nombre_bodega.data(), nombre_bodega.size());
    e.bloque_inodo = (uint16_t)bloque_inodo;
    escribir_bloque(indice, b);

    BloqueControl control = leer_control();
    control.cantidad_bodegas++;
    escribir_control(control);

    return true;
}

// ---------------------------------------------------------------------
// Registros de producto (texto delimitado por ':' dentro del bloque)
// ---------------------------------------------------------------------

std::string Almacenamiento::armar_registro(const std::string& bodega, const std::string& categoria,const std::string& producto, const std::string& cantidad,const std::string& precio) {
    return bodega + ":" + categoria + ":" + producto + ":" + cantidad + ":" + precio;
}

ProductoTexto Almacenamiento::parsear_registro(const std::string& registro) {
    ProductoTexto p;
    std::string* campos[5] = {&p.bodega, &p.categoria, &p.producto, &p.cantidad, &p.precio};
    size_t inicio = 0;
    for (int i = 0; i < 5; i++) {
        size_t fin = (i < 4) ? registro.find(':', inicio) : registro.size();
        if (fin == std::string::npos) fin = registro.size();
        *campos[i] = registro.substr(inicio, fin - inicio);
        inicio = fin + 1;
    }
    return p;
}

// Insertar / extraer productos

bool Almacenamiento::insertar_producto(const std::string& nombre_bodega, const std::string& categoria,const std::string& producto, const std::string& cantidad,const std::string& precio) {
    std::lock_guard<std::mutex> lock(mtx);
    int32_t bloque_dir; int pos_entrada; int32_t bloque_inodo;
    if (!buscar_entrada_bodega(nombre_bodega, bloque_dir, pos_entrada, bloque_inodo)) {
        return false; // la bodega no existe
    }

    std::string registro = armar_registro(nombre_bodega, categoria, producto, cantidad, precio) + "\n";
    if (registro.size() > (size_t)TAM_TEXTO_DATOS) {
        return false; // un solo registro no puede exceder el bloque
    }

    // El ultimo bloque de datos es el ultimo puntero del i-node
    std::vector<int32_t> punteros = leer_punteros(bloque_inodo);
    if (punteros.empty()) return false;
    int32_t indice = punteros.back();

    Bloque b;
    leer_bloque(indice, b);

    int espacio_libre = TAM_TEXTO_DATOS - b.datos.encabezado.cantidad_usada;
    if ((int)registro.size() <= espacio_libre) {
        std::memcpy(b.datos.texto + b.datos.encabezado.cantidad_usada, registro.data(), registro.size());
        b.datos.encabezado.cantidad_usada += (int32_t)registro.size();
        escribir_bloque(indice, b);
        return true;
    }

    // No cabe: pedir un bloque nuevo y anotarlo en el i-node
    int32_t nuevo = obtener_bloque_libre();
    Bloque nuevo_bloque;
    nuevo_bloque.datos.encabezado.tipo_bloque = TIPO_DATOS;
    nuevo_bloque.datos.encabezado.bloque_siguiente = BLOQUE_INVALIDO;
    nuevo_bloque.datos.encabezado.cantidad_usada = (int32_t)registro.size();
    std::memset(nuevo_bloque.datos.texto, 0, TAM_TEXTO_DATOS);
    std::memcpy(nuevo_bloque.datos.texto, registro.data(), registro.size());
    escribir_bloque(nuevo, nuevo_bloque);

    punteros.push_back(nuevo);
    if (!escribir_punteros(bloque_inodo, punteros)) {
        liberar_bloque(nuevo);
        return false;                    // esto si la bodega ya uso sus 128 bloques
    }
    return true;
}

bool Almacenamiento::extraer_producto(const std::string& nombre_bodega, const std::string& nombre_producto) {
    std::lock_guard<std::mutex> lock(mtx);

    int32_t bloque_dir; int pos_entrada; int32_t bloque_inodo;
    if (!buscar_entrada_bodega(nombre_bodega, bloque_dir, pos_entrada, bloque_inodo)) {
        return false;
    }

    std::vector<int32_t> punteros = leer_punteros(bloque_inodo);

    for (size_t k = 0; k < punteros.size(); k++) {
        int32_t indice = punteros[k];
        Bloque b;
        leer_bloque(indice, b);

        int32_t usado = b.datos.encabezado.cantidad_usada;
        int32_t pos = 0;
        while (pos < usado) {
            int32_t fin_linea = pos;
            while (fin_linea < usado && b.datos.texto[fin_linea] != '\n') fin_linea++;
            if (fin_linea >= usado) break;

            std::string registro(b.datos.texto + pos, fin_linea - pos);
            ProductoTexto p = parsear_registro(registro);

            if (p.producto == nombre_producto) {
                int32_t largo_linea = fin_linea - pos + 1; // incluye '\n'
                int32_t resto = usado - fin_linea - 1;
                std::memmove(b.datos.texto + pos, b.datos.texto + fin_linea + 1, resto);
                std::memset(b.datos.texto + pos + resto, 0, largo_linea);
                b.datos.encabezado.cantidad_usada -= largo_linea;

                // Si el bloque quedo vacio y no es el primero de la bodega,
                // se quita del i-node (compactando punteros) y se libera.
                if (b.datos.encabezado.cantidad_usada == 0 && k != 0) {
                    punteros.erase(punteros.begin() + k);
                    escribir_punteros(bloque_inodo, punteros);
                    liberar_bloque(indice);
                } else {
                    escribir_bloque(indice, b);
                }
                return true;
            }

            pos = fin_linea + 1;
        }
    }

    return false;
}

// ---------------------------------------------------------------------
// Consultas
// ---------------------------------------------------------------------

//Recorre los bloques de directorio de la raíz y junta los nombres
std::vector<std::string> Almacenamiento::listar_bodegas() {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<std::string> resultado;

    for (int32_t indice : leer_punteros(BLOQUE_RAIZ)) {
        Bloque b;
        leer_bloque(indice, b);
        for (int i = 0; i < ENTRADAS_POR_BLOQUE; i++) {
            const EntradaDirectorio& e = b.directorio.entradas[i];
            if (e.nombre_bodega[0] == '\0') continue;
            size_t len = strnlen(e.nombre_bodega, TAM_NOMBRE_BODEGA);
            resultado.emplace_back(e.nombre_bodega, len);
        }
    }
    return resultado;
}

std::vector<ProductoTexto> Almacenamiento::listar_productos(const std::string& nombre_bodega) {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<ProductoTexto> resultado;

    int32_t bloque_dir; int pos_entrada; int32_t bloque_inodo;
    if (!buscar_entrada_bodega(nombre_bodega, bloque_dir, pos_entrada, bloque_inodo)) {
        return resultado; // bodega inexistente -> lista vacia
    }

    std::vector<int32_t> punteros = leer_punteros(bloque_inodo);

    for (size_t k = 0; k < punteros.size(); k++) {
        Bloque b;
        leer_bloque(punteros[k], b);

        int32_t usado = b.datos.encabezado.cantidad_usada;
        int32_t pos = 0;
        while (pos < usado) {
            int32_t fin_linea = pos;
            while (fin_linea < usado && b.datos.texto[fin_linea] != '\n') fin_linea++;
            if (fin_linea >= usado) break;

            std::string registro(b.datos.texto + pos, fin_linea - pos);
            resultado.push_back(parsear_registro(registro));
            pos = fin_linea + 1;
        }
    }
    return resultado;
}