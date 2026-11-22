#ifndef UnicoIntermediario_hpp
#define UnicoIntermediario_hpp

#include <string>
#include "Socket.hpp"

// Solo puede haber un intermediario por isla. Antes de arrancar se manda
// BUSCAR_INTERMEDIARIO al broadcast de la isla (puerto 7071, el mismo con el que los
// servidores de productos buscan al intermediario) y se espera respuesta 2 segundos.
// Si contesta alguien que no es esta maquina, ya hay un intermediario: devuelve true
// y deja en 'otro' su IP.
inline bool HayOtroIntermediario( const std::string & broadcast, const std::string & miIp, std::string & otro, int puertoIntermediario = 7071 ) {
   try {
      Socket s( 'd', false );
      s.HabilitarBroadcast();
      s.SetReadTimeout( 2 );
      s.SendTo( "BUSCAR_INTERMEDIARIO", broadcast, puertoIntermediario );
      char buf[256];
      while ( true ) {
         std::string ip;
         int puerto = 0;
         long n = s.RecvFrom( buf, sizeof( buf ) - 1, ip, puerto );
         if ( n <= 0 ) break;   // timeout: nadie mas contesto
         std::string msg( buf, n );
         if ( msg.compare( 0, 14, "INTERMEDIARIO|" ) == 0 && ip != miIp ) {
            otro = ip;
            return true;
         }
      }
   } catch ( const std::exception & ) {
      // sin red: no se puede comprobar, se deja arrancar
   }
   return false;
}

#endif
