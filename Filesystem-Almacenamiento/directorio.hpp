#pragma once
#include <map>
#include <string>
#include <vector>
#include "almacenamiento.hpp"

// Las bodegas del archivo: listar / agregar / borrar
class Directorio {
public:
    explicit Directorio(Almacenamiento& fs) : fs(fs) {}

    std::vector<std::string> listar()                       { return fs.listar_bodegas(); }
    bool agregar(const std::string& nombre)                 { return fs.crear_bodega(nombre); }
    bool borrar(const std::string& nombre)                  { return fs.borrar_bodega(nombre); }

    // categoria -> bodegas que la tienen
    std::map<std::string, std::vector<std::string>> categorias() { return fs.categorias(); }

private:
    Almacenamiento& fs;
};