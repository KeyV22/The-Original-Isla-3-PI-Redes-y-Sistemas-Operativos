
#pragma once
#include <string>
#include <fstream>
#include <vector>
#include <mutex>
#include <iostream>
#include <sstream>
#include <cstring>
#include "bloques.hpp"
#include <map>

struct ProductoTexto {
    std::string bodega;
    std::string categoria;
    std::string producto;
    std::string cantidad;
    std::string precio;
};

class Almacenamiento {
public:
    // Crea el archivo desde cero bloque de control y un bloque de directorio vacio
    bool crear_archivo(const std::string& ruta);

    // Abre un archivo para trabajar con el
    bool abrir_archivo(const std::string& ruta);

    void cerrar_archivo();

    // Crea una bodega nueva le agrega su entrada en el directorioy le reserva su primer bloque de datos, vacio
    bool crear_bodega(const std::string& nombre_bodega);

    // Inserta un producto en la cadena de datos de una bodega
    bool insertar_producto(const std::string& nombre_bodega,const std::string& categoria,const std::string& producto,const std::string& cantidad,const std::string& precio);

    // Busca y elimina el primer producto que coincida con nombre_bodega mas producto
    bool extraer_producto(const std::string& nombre_bodega,const std::string& nombre_producto);

    // Borra una bodega: libera sus bloques y su i-node y quita su entrada del directorio
    bool borrar_bodega(const std::string& nombre_bodega);

    // Cada categoria con las bodegas que la tienen (lo que se le responde al intermediario)
    std::map<std::string, std::vector<std::string>> categorias();

    // Utilidades para ver el estado del archivo
    std::vector<std::string> listar_bodegas();
    std::vector<ProductoTexto> listar_productos(const std::string& nombre_bodega);

private:
    std::fstream archivo;
    std::mutex mtx;

    void leer_bloque(int32_t indice, Bloque& bloque);
    void escribir_bloque(int32_t indice, const Bloque& bloque);

    BloqueControl leer_control();
    void escribir_control(const BloqueControl& control);

    void marcar_bloque(int32_t indice, bool ocupado);

    // Devuelve el indice de un bloque disponible
    int32_t obtener_bloque_libre();

    // Marca un bloque como libre y lo mete al inicio de la lista de libres
    void liberar_bloque(int32_t indice);

    // Lee todos los punteros a bloques de datos de un i-node (directos + indirectos), en orden
    std::vector<int32_t> leer_punteros(int32_t indice_inodo);

    bool escribir_punteros(int32_t indice_inodo, const std::vector<int32_t>& punteros);

    // Busca la entrada de una bodega en el directorio
    bool buscar_entrada_bodega(const std::string& nombre_bodega,int32_t& bloque_dir_out,int& pos_entrada_out,int32_t& bloque_inodo_out);

    // Contenido de una bodega: la union de sus bloques hasta el primer byte 0
    std::string leer_contenido(const std::vector<int32_t>& punteros);

    // Reescribe el contenido completo: pide o libera bloques segun haga falta
    bool escribir_contenido(int32_t bloque_inodo, std::vector<int32_t>& punteros, const std::string& texto);

    // Una linea de producto: categoria:producto:cantidad:precio
    static std::string armar_registro(const std::string& categoria,const std::string& producto,const std::string& cantidad,const std::string& precio);

    static ProductoTexto parsear_registro(const std::string& registro, const std::string& bodega);

    // Cada bodega es un archivo: Bodega-1 se guarda como "Bodega-1.txt"
    static std::string nombre_archivo(const std::string& bodega);
};