#pragma once
#include <string>
#include "almacenamiento.hpp"
#include "directorio.hpp"
#include "archivo.hpp"

// El archivo completo: open / close, y desde aqui se llega al directorio y a cada bodega
class FileSystem {
public:
    bool open(const std::string& ruta)                      { return fs.abrir_archivo(ruta); }
    bool crear(const std::string& ruta)                     { return fs.crear_archivo(ruta); }
    void close()                                            { fs.cerrar_archivo(); }

    Directorio directorio()                                 { return Directorio(fs); }
    Archivo archivo(const std::string& nombre)              { return Archivo(fs, nombre); }

    // Para el servidor y los programas que ya usan Almacenamiento directamente
    Almacenamiento& almacenamiento()                        { return fs; }

private:
    Almacenamiento fs;
};