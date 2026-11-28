#pragma once
#include <string>
#include <vector>
#include "almacenamiento.hpp"

// El contenido de una bodega (Bodega-N.txt): agregar / leer / quitar
class Archivo {
public:
    Archivo(Almacenamiento& fs, const std::string& nombre) : fs(fs), nombre(nombre) {}

    bool agregar(const std::string& categoria, const std::string& producto, const std::string& cantidad, const std::string& precio) {
        return fs.insertar_producto(nombre, categoria, producto, cantidad, precio);
    }
    std::vector<ProductoTexto> leer()                       { return fs.listar_productos(nombre); }
    bool quitar(const std::string& producto)                { return fs.extraer_producto(nombre, producto); }

private:
    Almacenamiento& fs;
    std::string nombre;
};