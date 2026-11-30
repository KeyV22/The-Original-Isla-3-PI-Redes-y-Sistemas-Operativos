#ifndef Bitacora_hpp
#define Bitacora_hpp

#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <deque>

class Bitacora {
   public:
      static void Registrar( const std::string & mensaje ) {
         std::string linea = "[" + Ahora() + "] " + mensaje + "\n";

         std::lock_guard<std::mutex> lock( Mutex() );
         std::cout << linea << std::flush;
         std::ofstream archivo( ARCHIVO, std::ios::app );
         if ( archivo.is_open() ) {
            archivo << linea;
         }
      }

      // Ultimas 'cantidad' lineas de la bitacora (para consultarla en linea)
      static std::deque<std::string> Ultimas( size_t cantidad ) {
         std::deque<std::string> r;
         std::lock_guard<std::mutex> lock( Mutex() );
         std::ifstream archivo( ARCHIVO );
         std::string linea;
         while ( std::getline( archivo, linea ) ) {
            r.push_back( linea );
            if ( r.size() > cantidad ) r.pop_front();
         }
         return r;
      }

   private:
      static constexpr const char * ARCHIVO = "servidor.txt";

      static std::mutex & Mutex() {
         static std::mutex m;
         return m;
      }

      static std::string Ahora() {
         std::time_t t = std::time( nullptr );
         std::tm tmLocal;
         localtime_r( &t, &tmLocal );   // version segura para hilos
         char buf[32];
         std::strftime( buf, sizeof( buf ), "%Y-%m-%d %H:%M:%S", &tmLocal );
         return buf;
      }
};

#endif