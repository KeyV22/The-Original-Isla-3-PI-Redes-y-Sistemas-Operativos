#pragma once
#include <cstdint>
#include <cstring>

const int TAM_BLOQUE = 256;

const int32_t TIPO_DIRECTORIO = 1;
const int32_t TIPO_DATOS = 2;

const int TOTAL_BLOQUES = 4096;
const int BLOQUE_MAPA = 1;                  // el mapa ocupa los bloques 1 y 2
const int BLOQUES_MAPA = 2;
const int BITS_POR_BLOQUE = TAM_BLOQUE * 8; // 2048
const int BLOQUE_RAIZ = 3;                  // el numero de nuestra isla

const int MAX_ENTRADAS_DIR = 10;
const int TAM_NOMBRE_BODEGA = 20;
const int TAM_TEXTO_DATOS = 244;

#pragma pack(push, 1)

// Bloque 0 bloque de control
struct BloqueControl {
    int32_t num_bloques_totales;
    int32_t primer_bloque_directorio;
    int32_t cantidad_bodegas;
    char relleno[244];
};

// Encabezado comun a directorio, datos y libre
struct EncabezadoComun {
    int32_t tipo_bloque;
    int32_t bloque_siguiente;
    int32_t cantidad_usada; // entradas validas o bytes usados 
};

struct EntradaDirectorio {
    char nombre_bodega[TAM_NOMBRE_BODEGA];
    int32_t bloque_inodo;
};

// Bloque 1 directorio
struct BloqueDirectorio {
    EncabezadoComun encabezado;
    EntradaDirectorio entradas[MAX_ENTRADAS_DIR];
    char relleno[4];
};

// Bloque 2 datos de una bodega
struct BloqueDatos {
    EncabezadoComun encabezado;
    char texto[TAM_TEXTO_DATOS];
};

const int PUNTEROS_INODO = 128;   // el valor 0 significa "no hay mas"

struct BloqueInodo {
    uint16_t punteros[PUNTEROS_INODO];
};

// Un bloque generico
// leer/escribir sin importar de que tipo sean.
union Bloque {
    BloqueControl control;
    BloqueDirectorio directorio;
    BloqueDatos datos;
    BloqueInodo inodo;
    char raw[TAM_BLOQUE];

    Bloque() { std::memset(raw, 0, TAM_BLOQUE); }
};

#pragma pack(pop)

static_assert(sizeof(BloqueControl) == TAM_BLOQUE, "BloqueControl debe medir 256 bytes");
static_assert(sizeof(BloqueDirectorio) == TAM_BLOQUE, "BloqueDirectorio debe medir 256 bytes");
static_assert(sizeof(BloqueDatos) == TAM_BLOQUE, "BloqueDatos debe medir 256 bytes");
static_assert(sizeof(BloqueInodo) == TAM_BLOQUE, "BloqueInodo debe medir 256 bytes");