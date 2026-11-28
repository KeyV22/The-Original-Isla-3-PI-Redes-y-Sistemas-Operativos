#pragma once
#include <cstdint>
#include <cstring>

const int TAM_BLOQUE = 256;


const int TOTAL_BLOQUES = 4096;
const int BLOQUE_MAPA = 1;                  // el mapa ocupa los bloques 1 y 2
const int BLOQUES_MAPA = 2;
const int BITS_POR_BLOQUE = TAM_BLOQUE * 8; // 2048
const int BLOQUE_RAIZ = 3;                  // el numero de nuestra isla


const int PUNTEROS_INODO = 128;   // el valor 0 significa "no hay mas"

// Directorio: entradas de 32 bytes (nombre de 30 + i-node de 2) = 8 por bloque
const int ENTRADAS_POR_BLOQUE = 8;
const int TAM_NOMBRE_BODEGA = 30;

#pragma pack(push, 1)

struct BloqueControl {
    int32_t num_bloques_totales;
    int32_t cantidad_bodegas;
    char relleno[248];
};


struct EntradaDirectorio {
    char nombre_bodega[TAM_NOMBRE_BODEGA];
    uint16_t bloque_inodo;
};

// Bloque de directorio: solo entradas (nombre, i-node), sin encabezado
struct BloqueDirectorio {
    EntradaDirectorio entradas[ENTRADAS_POR_BLOQUE];
};

// Bloque de datos: texto puro, sin encabezado. El contenido de una bodega es la union
// de sus bloques en orden; termina en el primer byte 0.
struct BloqueDatos {
    char texto[TAM_BLOQUE];
};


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