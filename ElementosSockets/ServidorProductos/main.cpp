#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include "almacenamiento.hpp"
#include "Inventario.hpp"
#include "ServicioProductosLocal.hpp"
#include "ServicioProductos.hpp"
#include "Servidor.hpp"
#include "ClienteRegistro.hpp"
#include "Descubrimiento.hpp"
#include "Broadcasts.hpp"
#include <csignal>

// Valida el registro antes de insertarlo (los campos no pueden llevar ":" ni saltos de linea)
static bool Insertar( Almacenamiento & almacen, const std::string & bodega,const std::string & categoria, const std::string & producto,const std::string & cantidad, const std::string & precio ) {
   for ( const std::string * campo : { &bodega, &categoria, &producto, &cantidad, &precio } ) {
      if ( campo->find_first_of( ":\n" ) != std::string::npos ) {
         std::cerr << "Campo con ':' o salto de linea no permitido: " << *campo << "\n";
         return false;
      }
   }

   return almacen.insertar_producto( bodega, categoria, producto, cantidad, precio );
}

// Crea el archivo desde cero y lo siembra con dos bodegas de prueba
static bool CrearYSembrar( Almacenamiento & almacen, const std::string & ruta ) {
   if ( !almacen.crear_archivo( ruta ) ) {
      std::cerr << "No se pudo crear " << ruta << "\n";
      return false;
   }

   almacen.crear_bodega( "Bodega-1" );
   Insertar( almacen, "Bodega-1", "Alimentos y bebidas", "banano", "100", "10.00" );
   Insertar( almacen, "Bodega-1", "Alimentos y bebidas", "manzana", "10", "300.00" );
   Insertar( almacen, "Bodega-1", "Salud y belleza", "perfume", "33", "44.00" );

   almacen.crear_bodega( "Bodega-2" );
   Insertar( almacen, "Bodega-2", "Salud y belleza", "shampoo", "22", "11.00" );
   Insertar( almacen, "Bodega-2", "Alimentos y bebidas", "arroz", "50", "15.00" );
   Insertar( almacen, "Bodega-2", "Electronica", "pantalla", "5", "150.00" );

   std::cout << "Contenedor creado: " << ruta << " con 2 bodegas.\n";
   return true;
}

int main( int argc, char * argv[] ) {
   signal( SIGPIPE, SIG_IGN );
   
   int puerto = ( argc > 1 ) ? std::atoi( argv[1] ) : 8080;
   std::string ruta = ( argc > 2 ) ? argv[2] : "bodegas.data";

   Almacenamiento almacen;

   std::ifstream existe( ruta );
   bool yaExiste = existe.good();
   existe.close();

   bool abierto = yaExiste ? almacen.abrir_archivo( ruta ) : CrearYSembrar( almacen, ruta );
   if ( !abierto ) {
      std::cerr << "No se pudo preparar " << ruta << "\n";
      return 1;
   }
   Inventario inventario( almacen );
   ServicioProductosLocal servicio( inventario );

   const char * certificado = "ci0123.pem";
   std::ifstream pem( certificado );
   if ( !pem.good() ) {
      std::cerr << "No se encontro " << certificado << " en la carpeta actual\n";
      return 1;
   }
   pem.close();

   // Los clientes no deben llegar a los servidores de productos: se escucha solo en la
   // red privada (172.16.123.x). Sin esa interfaz (pruebas en una sola PC) se escucha en todas.
   std::string ipPrivada = MiIpPrivada();
   if ( ipPrivada.empty() ) {
      std::cout << "Aviso: no hay interfaz 172.16.123.x; se escucha en todas las interfaces (solo para pruebas)\n";
   }
   Servidor servidor( puerto, certificado, certificado, ipPrivada );
   if ( !servidor.Iniciar() ) {
      return 1;
   }

   std::string nombre = ( argc > 3 ) ? argv[3] : "productos-" + std::to_string( puerto );
   std::string broadcast = ( argc > 4 ) ? argv[4] : "";

   ClienteRegistro registro( inventario, nombre, puerto );
   Descubrimiento descubrimiento( registro, nombre, puerto, ResolverBroadcasts( broadcast ) );

   if ( argc > 5 ) {
      registro.FijarIntermediario( argv[5], ( argc > 6 ) ? std::atoi( argv[6] ) : 8080 );
   }
   registro.Iniciar( 10 );
   descubrimiento.Iniciar( 10 );

   servidor.Ejecutar( servicio );

   descubrimiento.Detener();
   registro.Detener();
   almacen.cerrar_archivo();
   std::cout << "Servidor cerrado.\n";
   return 0;
}