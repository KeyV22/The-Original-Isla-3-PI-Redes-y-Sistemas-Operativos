#include <iostream>
#include <filesystem>
#include <string>
#include "almacenamiento.hpp"

struct ProductoReal {
    const char* categoria;
    const char* nombre;
    int precio; // colones
};

const ProductoReal CATALOGO[] = {
    // Alimentos y bebidas (15)
    {"Alimentos y bebidas", "4leches", 1500},
    {"Alimentos y bebidas", "frijolesVencidos", 1300},
    {"Alimentos y bebidas", "azucar salada", 1100},
    {"Alimentos y bebidas", "Yodo", 3800},
    {"Alimentos y bebidas", "leche de 5 vacas", 1050},
    {"Alimentos y bebidas", "huevos de gallo", 3200},
    {"Alimentos y bebidas", "pan de vivo", 1800},
    {"Alimentos y bebidas", "banano limonense", 900},
    {"Alimentos y bebidas", "la manzana pecadora", 300},
    {"Alimentos y bebidas", "naranja color naranja", 250},
    {"Alimentos y bebidas", "atun Viejo", 1250},
    {"Alimentos y bebidas", "manteca de los chicharrones de ayer", 6500},
    {"Alimentos y bebidas", "pasta para foraneos", 950},
    {"Alimentos y bebidas", "jugo de naranja Agria", 1700},
    {"Alimentos y bebidas", "galletas suli", 1400},
    // Salud y belleza (12)
    {"Salud y belleza", "shampoo Con Instrucciones", 3500},
    {"Salud y belleza", "acondicionador sin instrucciones", 3600},
    {"Salud y belleza", "jabon de pies", 1900},
    {"Salud y belleza", "pasta Colgante", 1600},
    {"Salud y belleza", "cepillo para muelas", 1200},
    {"Salud y belleza", "Rexona jamas te abandona", 2400},
    {"Salud y belleza", "pacholi", 25000},
    {"Salud y belleza", "protector solar caro", 9800},
    {"Salud y belleza", "crema para codo seco", 5500},
    {"Salud y belleza", "papel higienico Triple hoja", 3900},
    {"Salud y belleza", "alcohol en gel para el covid", 2100},
    {"Salud y belleza", "toallas secas", 1750},
    // Hogar (12)
    {"Hogar", "jabonzote", 4800},
    {"Hogar", "suavizante suave como el amor de mama", 3300},
    {"Hogar", "cloro olor a casa de abuelita", 1500},
    {"Hogar", "escoba para poner detras de la puerta", 3000},
    {"Hogar", "trapeador defectuoso", 3500},
    {"Hogar", "bolsas de basura de mala calidad", 2200},
    {"Hogar", "bob esponja", 1100},
    {"Hogar", "lavaplatos sabe mas", 1900},
    {"Hogar", "sarten CUIDADO se le pega el huevo", 12500},
    {"Hogar", "olla para atolitos", 18000},
    {"Hogar", "vaso de carton", 1300},
    {"Hogar", "toalla de bano de las que no secan", 7500},
    // Electronica (11)
    {"Electronica", "pantalla plana full HD", 85000},
    {"Electronica", "teclado sin teclas", 12000},
    {"Electronica", "mouse 0 ergonomico", 7500},
    {"Electronica", "audifonos con 5 cables", 15000},
    {"Electronica", "cargador sin USB", 6500},
    {"Electronica", "cable HDMI para proyectarse", 5000},
    {"Electronica", "baterias AAAAA", 3200},
    {"Electronica", "bombillo LED del ICE", 2800},
    {"Electronica", "parlante bluetooth para que empareje", 22000},
    {"Electronica", "memoria USB sin espacio", 6000},
    {"Electronica", "router sin wifi", 28000},
};
const int NUM_PRODUCTOS = sizeof(CATALOGO) / sizeof(CATALOGO[0]); // 50

int main() {
    Almacenamiento almacen;
    if (!almacen.crear_archivo("bodegas.data")) return 1;

    const char* bodegas[] = {"Bodega-1", "Bodega-2"};

    for (int b = 0; b < 2; b++) {
        if (!almacen.crear_bodega(bodegas[b])) {
            std::cout << "Error creando " << bodegas[b] << "\n";
            return 1;
        }
        for (int i = 0; i < NUM_PRODUCTOS; i++) {
            // cantidades distintas por bodega para que no sean iguales
            int cantidad = (b == 0) ? 10 + (i * 7) % 90 : 5 + (i * 11) % 80;
            bool ok = almacen.insertar_producto(bodegas[b],CATALOGO[i].categoria,CATALOGO[i].nombre,std::to_string(cantidad),std::to_string(CATALOGO[i].precio));
            if (!ok) std::cout << "Fallo insertando " << CATALOGO[i].nombre<< " en " << bodegas[b] << "\n";
        }
    }

    // Verificar total de productos
    size_t total = 0;
    for (auto& nombre : almacen.listar_bodegas()) {
        size_t n = almacen.listar_productos(nombre).size();
        std::cout << nombre << ": " << n << " productos\n";
        total += n;
    }
    std::cout << "Total: " << total << " productos\n";

    // Verificar restriccion de 256 bytes/bloque
    almacen.cerrar_archivo();
    auto tam = std::filesystem::file_size("bodegas.data");
    std::cout << "Tamano archivo: " << tam << " bytes = " << tam / TAM_BLOQUE<< " bloques de " << TAM_BLOQUE << " bytes, residuo = " << tam % TAM_BLOQUE << "\n";
    std::cout << "sizeof(Bloque) = " << sizeof(Bloque) << "\n";

    // Verificar persistencia: reabrir y mostrar algunos productos reales
    almacen.abrir_archivo("bodegas.data");
    auto prods = almacen.listar_productos("Bodega-1");
    std::cout << "\nTras reabrir, Bodega-1 tiene " << prods.size() << " productos. Primeros 5:\n";
    for (size_t i = 0; i < 5 && i < prods.size(); i++)
        std::cout << "  " << prods[i].producto << " (" << prods[i].categoria<< ") cant=" << prods[i].cantidad << " precio=" << prods[i].precio << "\n";

    // Probar extraer
    /*almacen.extraer_producto("Bodega-1", "arroz");
    std::cout << "\nTras extraer 'arroz', Bodega-1 tiene "<< almacen.listar_productos("Bodega-1").size() << " productos\n";*/

    almacen.cerrar_archivo();
    return 0;
}