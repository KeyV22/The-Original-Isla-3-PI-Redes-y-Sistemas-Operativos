#include <iostream>
#include <string>
#include <vector>
#include "Administracion.hpp"
#include "Secundaria.hpp"

static const std::string RUTA_ADMIN = "/TicAmazon/admin";

struct NodoProductos {
   std::string nombre;
   std::string nodo;       // host:puerto
   std::string registro;   // ACTIVO / INACTIVO en el intermediario
   std::string agente;     // lo que reporta el agente de esa maquina
};

// Lee la tabla de GET /TicAmazon/admin
static bool ObtenerNodos( Cliente & cliente, const char * host, const char * servicio, std::vector<NodoProductos> & nodos ) {
   nodos.clear();
   try {
      std::string html = cliente.Get( host, servicio, RUTA_ADMIN );
      size_t pos = 0;
      std::string fila;
      while ( SiguienteEtiqueta( html, "TR", pos, fila ) ) {
         std::vector<std::string> celdas;
         size_t p = 0;
         std::string celda;
         while ( SiguienteEtiqueta( fila, "TD", p, celda ) ) celdas.push_back( DecodificarEntidades( celda ) );
         if ( celdas.size() < 4 ) continue;
         nodos.push_back( { celdas[0], celdas[1], celdas[2], celdas[3] } );
      }
      return true;
   } catch ( const std::exception & e ) {
      MostrarError( "No se pudo obtener la lista de servidores de productos del intermediario", e );
      return false;
   }
}

static std::string EstadoIntermediario( Cliente & cliente, const char * host, const char * puertoAgente ) {
   try {
      return cliente.Get( host, puertoAgente, "/agente/estado" );
   } catch ( const std::exception & ) {
      return "SIN AGENTE";
   }
}

// Muestra los nodos: [0] es el intermediario, del 1 en adelante los servidores de productos
static void MostrarNodos( Cliente & cliente, const char * host, const char * puertoAgente, const std::vector<NodoProductos> & nodos ) {
   std::cout << "\nNodos:\n";
   std::cout << "  [0] Intermediario (" << host << ") - agente: " << EstadoIntermediario( cliente, host, puertoAgente ) << "\n";
   for ( size_t i = 0; i < nodos.size(); i++ ) {
      std::cout << "  [" << ( i + 1 ) << "] " << nodos[i].nombre << " (" << nodos[i].nodo << ") - registro: "
                << nodos[i].registro << " - agente: " << nodos[i].agente << "\n";
   }
}

static void OrdenarNodo( Cliente & cliente, const char * host, const char * servicio, const char * puertoAgente, const std::string & accion ) {
   std::vector<NodoProductos> nodos;
   ObtenerNodos( cliente, host, servicio, nodos );
   MostrarNodos( cliente, host, puertoAgente, nodos );

   int idx;
   if ( !LeerEntero( "Elija el nodo: ", idx ) || idx < 0 || idx > (int)nodos.size() ) {
      std::cout << "Indice invalido.\n";
      return;
   }
   try {
      if ( idx == 0 ) {
         std::string r = cliente.Post( host, puertoAgente, "/agente/" + accion, "" );
         std::cout << "Intermediario: " << r << "\n";
      } else {
         std::string cuerpo = "nodo=" + UrlEncode( nodos[idx - 1].nodo ) + "&accion=" + accion;
         std::string r = cliente.Post( host, servicio, RUTA_ADMIN, cuerpo );
         std::cout << HtmlATexto( r );
      }
   } catch ( const std::exception & e ) {
      MostrarError( "No se pudo " + accion + " el nodo", e );
   }
}

static void VerBitacoraServidor( Cliente & cliente, const char * host, const char * servicio, const char * puertoAgente ) {
   std::vector<NodoProductos> nodos;
   if ( !ObtenerNodos( cliente, host, servicio, nodos ) ) return;
   if ( nodos.empty() ) {
      std::cout << "El intermediario no conoce servidores de productos.\n";
      return;
   }
   MostrarNodos( cliente, host, puertoAgente, nodos );
   int idx;
   if ( !LeerEntero( "Elija el servidor de productos: ", idx ) || idx < 1 || idx > (int)nodos.size() ) {
      std::cout << "Indice invalido.\n";
      return;
   }
   try {
      std::string html = cliente.Get( host, servicio, RUTA_ADMIN + "/bitacora?nodo=" + UrlEncode( nodos[idx - 1].nodo ) );
      size_t ini = html.find( "<PRE>" );
      size_t fin = html.find( "</PRE>" );
      std::cout << "\nBitacora de " << nodos[idx - 1].nombre << ":\n";
      if ( ini == std::string::npos || fin == std::string::npos ) std::cout << HtmlATexto( html );
      else std::cout << DecodificarEntidades( html.substr( ini + 5, fin - ini - 5 ) );
   } catch ( const std::exception & e ) {
      MostrarError( "No se pudo obtener la bitacora", e );
   }
}

void MenuAdministracion( Cliente & cliente, const char * host, const char * servicio, const char * puertoAgente ) {
   bool volver = false;
   while ( !volver ) {
      std::cout << "\nAdministracion de dispositivos\n"
                << "1. Ver dispositivos\n"
                << "2. Iniciar un dispositivo\n"
                << "3. Apagar un dispositivo\n"
                << "4. Reiniciar un dispositivo\n"
                << "5. Ver bitacora de un servidor de productos\n"
                << "6. Volver\n";
      int opcion;
      bool ok = LeerEntero( "Opcion: ", opcion );
      if ( !std::cin ) break;
      if ( !ok ) {
         std::cout << "Opcion invalida.\n";
         continue;
      }
      switch ( opcion ) {
         case 1: {
            std::vector<NodoProductos> nodos;
            ObtenerNodos( cliente, host, servicio, nodos );
            MostrarNodos( cliente, host, puertoAgente, nodos );
            break;
         }
         case 2: OrdenarNodo( cliente, host, servicio, puertoAgente, "iniciar" ); break;
         case 3: OrdenarNodo( cliente, host, servicio, puertoAgente, "apagar" ); break;
         case 4: OrdenarNodo( cliente, host, servicio, puertoAgente, "reiniciar" ); break;
         case 5: VerBitacoraServidor( cliente, host, servicio, puertoAgente ); break;
         case 6: volver = true; break;
         default: std::cout << "Opcion invalida.\n";
      }
   }
}
