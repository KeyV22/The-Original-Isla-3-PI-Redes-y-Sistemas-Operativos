#include <exception>
#include <cstdlib>
#include "ServicioProductosDistribuido.hpp"
#include "Socket.hpp"
#include "Bitacora.hpp"
#include "HttpCliente.hpp"

// Puerto donde escucha el agente de administracion en cada maquina
static const int PUERTO_AGENTE = 7080;

// Request HTTP simple (sin SSL) al agente de una maquina. false si no se pudo contactar.
static bool PedirAgente( const std::string & host, const std::string & metodo, const std::string & accion, int & codigo, std::string & texto ) {
   try {
      Socket s( 's', false );
      s.SetReadTimeout( 10 );   // iniciar/reiniciar tarda unos segundos
      s.Connect( host.c_str(), PUERTO_AGENTE );
      std::string req = metodo + " /agente/" + accion + " HTTP/1.1\r\nHost: " + host + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
      s.Write( req.data(), req.size() );
      std::string resp;
      char buf[1024];
      while ( resp.size() < 65536 ) {
         size_t n = 0;
         try {
            n = s.Read( buf, sizeof( buf ) );
         } catch ( const std::exception & ) {
            break;
         }
         if ( n == 0 ) break;
         resp.append( buf, n );
      }
      size_t fin = resp.find( "\r\n\r\n" );
      size_t sp = resp.find( ' ' );
      if ( fin == std::string::npos || sp == std::string::npos ) return false;
      codigo = std::atoi( resp.c_str() + sp + 1 );
      texto = resp.substr( fin + 4 );
      return codigo > 0;
   } catch ( const std::exception & ) {
      return false;
   }
}

// Busca un servidor de productos por "host:puerto"
static bool BuscarNodo( const std::vector<InfoServidor> & todos, const std::string & nodo, InfoServidor & encontrado ) {
   for ( const InfoServidor & s : todos ) {
      if ( s.host + ":" + std::to_string( s.puerto ) == nodo ) {
         encontrado = s;
         return true;
      }
   }
   return false;
}

RespuestaServicio ServicioProductosDistribuido::ListarNodos() const {
   std::vector<std::pair<InfoServidor, std::string>> nodos;
   for ( const InfoServidor & s : registro.Todos() ) {
      int codigo = 0;
      std::string texto;
      if ( !PedirAgente( s.host, "GET", "estado", codigo, texto ) || codigo != 200 ) texto = "SIN AGENTE";
      nodos.push_back( std::make_pair( s, texto ) );
   }
   return Construir( 200, PaginasHtml::PaginaNodos( nodos ) );
}

RespuestaServicio ServicioProductosDistribuido::AdministrarNodo( const std::string & nodo, const std::string & accion ) const {
   if ( accion != "estado" && accion != "iniciar" && accion != "apagar" && accion != "reiniciar" ) {
      return Error( 400, "Accion invalida: '" + accion + "' (use estado, iniciar, apagar o reiniciar)" );
   }
   InfoServidor s;
   if ( !BuscarNodo( registro.Todos(), nodo, s ) ) {
      return Error( 404, "No hay un servidor de productos conocido en '" + nodo + "'" );
   }
   int codigo = 0;
   std::string texto;
   if ( !PedirAgente( s.host, accion == "estado" ? "GET" : "POST", accion, codigo, texto ) ) {
      return Error( 503, "No se pudo contactar al agente de " + s.nombre + " (" + s.host + ":" + std::to_string( PUERTO_AGENTE ) + ")" );
   }
   if ( accion != "estado" ) {
      Bitacora::Registrar( "ADMIN", "Orden '" + accion + "' a " + s.nombre + " (" + nodo + ") -> " + std::to_string( codigo ) + " " + texto, s.nombre );
   }
   return Construir( codigo, PaginasHtml::PaginaMensaje( "TicAmazon - Administracion de " + s.nombre, texto ) );
}

// Trae la bitacora de un servidor de productos (GET /TicAmazon/bitacora en ese servidor)
RespuestaServicio ServicioProductosDistribuido::BitacoraNodo( const std::string & nodo ) const {
   InfoServidor s;
   if ( !BuscarNodo( registro.Todos(), nodo, s ) ) {
      return Error( 404, "No hay un servidor de productos conocido en '" + nodo + "'" );
   }
   RespuestaHttp r = HttpCliente::Enviar( s.host, s.puerto, "GET", "/TicAmazon/bitacora" );
   if ( !r.ok ) {
      return Error( 503, "No se pudo contactar al servidor de productos " + s.nombre + " (" + nodo + ")" );
   }
   return Construir( r.codigo, r.cuerpo );
}
