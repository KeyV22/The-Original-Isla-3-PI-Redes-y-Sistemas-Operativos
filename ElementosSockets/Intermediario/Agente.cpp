// Agente de administracion remota - TicAmazon
//
// Corre siempre en cada maquina y controla UN programa (el intermediario o el
// servidor de productos de esa maquina): lo inicia, lo apaga y lo reinicia cuando
// se lo piden por HTTP. Asi el cliente administrativo puede "iniciar" un nodo que
// esta apagado, cosa que el propio nodo no puede hacer.
//
// Uso:  ./agente <puerto> <programa> [argumentos del programa...]
// Ej.:  cd ServidorProductos && ./agente 7080 ./servidor 8443 bodegas.data prodA
//
// El programa se ejecuta en la carpeta desde donde se lanzo el agente y se inicia
// de una vez al arrancar el agente.
//
// Rutas (texto plano):
//   GET  /agente/estado     -> 200 "CORRIENDO (pid N)" o "DETENIDO"
//   POST /agente/iniciar    -> 200 / 409 si ya esta corriendo / 500 si no arranca
//   POST /agente/apagar     -> 200 / 409 si ya estaba detenido
//   POST /agente/reiniciar  -> 200 / 500 si no arranca

#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static std::mutex mtx;
static pid_t hijo = -1;                 // -1 = el programa no esta corriendo
static std::vector<std::string> comando;
static std::atomic<bool> salir( false );

static void Log( const std::string & texto ) {
   std::time_t t = std::time( nullptr );
   char buf[32];
   std::strftime( buf, sizeof( buf ), "%Y-%m-%d %H:%M:%S", std::localtime( &t ) );
   std::cout << "[" << buf << "] [agente] " << texto << std::endl;
}

// Revisa si el hijo ya termino (sin bloquear). Llamar con mtx tomado.
static void RevisarHijo() {
   if ( hijo <= 0 ) return;
   int estado = 0;
   if ( waitpid( hijo, &estado, WNOHANG ) == hijo ) {
      Log( "El programa termino (pid " + std::to_string( hijo ) + ", codigo "
           + std::to_string( WIFEXITED( estado ) ? WEXITSTATUS( estado ) : -1 ) + ")" );
      hijo = -1;
   }
}

// Inicia el programa. Llamar con mtx tomado. Devuelve false si no logra arrancar.
static bool Iniciar( std::string & detalle ) {
   pid_t pid = fork();
   if ( pid < 0 ) {
      detalle = "fork fallo";
      return false;
   }
   if ( pid == 0 ) {
      std::vector<char *> args;
      for ( std::string & a : comando ) args.push_back( &a[0] );
      args.push_back( nullptr );
      execvp( args[0], args.data() );
      _exit( 127 );   // exec fallo
   }
   hijo = pid;
   // Si el programa muere enseguida (puerto ocupado, archivo faltante, etc.) se reporta
   std::this_thread::sleep_for( std::chrono::milliseconds( 1500 ) );
   RevisarHijo();
   if ( hijo <= 0 ) {
      detalle = "El programa no pudo iniciar (termino enseguida)";
      return false;
   }
   detalle = "Iniciado (pid " + std::to_string( hijo ) + ")";
   Log( detalle );
   return true;
}

// Apaga el programa: SIGTERM, y si en 5 s no termina, SIGKILL. Llamar con mtx tomado.
static void Apagar() {
   if ( hijo <= 0 ) return;
   kill( hijo, SIGTERM );
   for ( int i = 0; i < 50; i++ ) {
      if ( waitpid( hijo, nullptr, WNOHANG ) == hijo ) {
         Log( "Programa apagado (pid " + std::to_string( hijo ) + ")" );
         hijo = -1;
         return;
      }
      std::this_thread::sleep_for( std::chrono::milliseconds( 100 ) );
   }
   kill( hijo, SIGKILL );
   waitpid( hijo, nullptr, 0 );
   Log( "Programa apagado a la fuerza (pid " + std::to_string( hijo ) + ")" );
   hijo = -1;
}

static std::string Estado() {
   if ( hijo > 0 ) return "CORRIENDO (pid " + std::to_string( hijo ) + ")";
   return "DETENIDO";
}

static std::string Frase( int codigo ) {
   switch ( codigo ) {
      case 200: return "OK";
      case 400: return "Bad Request";
      case 404: return "Not Found";
      case 405: return "Method Not Allowed";
      case 409: return "Conflict";
      default:  return "Internal Server Error";
   }
}

// Atiende una accion y devuelve el codigo HTTP; 'texto' es el cuerpo de la respuesta
static int Atender( const std::string & metodo, const std::string & ruta, std::string & texto ) {
   const std::string pref = "/agente/";
   if ( ruta.compare( 0, pref.size(), pref ) != 0 ) {
      texto = "Ruta no encontrada: " + ruta;
      return 404;
   }
   std::string accion = ruta.substr( pref.size() );
   if ( accion != "estado" && accion != "iniciar" && accion != "apagar" && accion != "reiniciar" ) {
      texto = "Ruta no encontrada: " + ruta;
      return 404;
   }
   if ( ( accion == "estado" && metodo != "GET" ) || ( accion != "estado" && metodo != "POST" ) ) {
      texto = "Metodo '" + metodo + "' no soportado en " + ruta;
      return 405;
   }

   std::lock_guard<std::mutex> lock( mtx );
   RevisarHijo();
   if ( accion == "estado" ) {
      texto = Estado();
      return 200;
   }
   if ( accion == "iniciar" ) {
      if ( hijo > 0 ) {
         texto = "Ya esta corriendo: " + Estado();
         return 409;
      }
      return Iniciar( texto ) ? 200 : 500;
   }
   if ( accion == "apagar" ) {
      if ( hijo <= 0 ) {
         texto = "Ya estaba detenido";
         return 409;
      }
      Apagar();
      texto = "Apagado";
      return 200;
   }
   // reiniciar
   Apagar();
   std::string detalle;
   bool ok = Iniciar( detalle );
   texto = ok ? "Reiniciado: " + detalle : detalle;
   return ok ? 200 : 500;
}

static void AtenderConexion( int fd ) {
   timeval tv{ 5, 0 };
   setsockopt( fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof( tv ) );

   // Lee los encabezados y, si hay, el cuerpo (se ignora, pero no se deja sin leer)
   std::string req;
   char buf[2048];
   size_t finCab = std::string::npos;
   while ( req.size() < 65536 ) {
      ssize_t n = recv( fd, buf, sizeof( buf ), 0 );
      if ( n <= 0 ) break;
      req.append( buf, n );
      if ( finCab == std::string::npos ) finCab = req.find( "\r\n\r\n" );
      if ( finCab != std::string::npos ) {
         size_t largo = 0;
         std::string cab = req.substr( 0, finCab );
         for ( char & c : cab ) c = (char)std::tolower( (unsigned char)c );
         size_t p = cab.find( "content-length:" );
         if ( p != std::string::npos ) largo = std::strtoul( cab.c_str() + p + 15, nullptr, 10 );
         if ( req.size() >= finCab + 4 + largo ) break;
      }
   }

   int codigo = 400;
   std::string texto = "Solicitud invalida";
   size_t sp1 = req.find( ' ' );
   size_t sp2 = ( sp1 == std::string::npos ) ? sp1 : req.find( ' ', sp1 + 1 );
   if ( finCab != std::string::npos && sp2 != std::string::npos ) {
      std::string metodo = req.substr( 0, sp1 );
      std::string ruta = req.substr( sp1 + 1, sp2 - sp1 - 1 );
      size_t q = ruta.find( '?' );
      if ( q != std::string::npos ) ruta.resize( q );
      codigo = Atender( metodo, ruta, texto );
      Log( metodo + " " + ruta + " -> " + std::to_string( codigo ) + " " + texto );
   }

   std::string resp = "HTTP/1.1 " + std::to_string( codigo ) + " " + Frase( codigo ) + "\r\n"
                      "Content-Type: text/plain; charset=utf-8\r\n"
                      "Content-Length: " + std::to_string( texto.size() ) + "\r\n"
                      "Connection: close\r\n\r\n" + texto;
   send( fd, resp.data(), resp.size(), MSG_NOSIGNAL );
   close( fd );
}

static void AlRecibirSenal( int ) { salir = true; }

int main( int argc, char * argv[] ) {
   if ( argc < 3 ) {
      std::cerr << "Uso: " << argv[0] << " <puerto> <programa> [argumentos...]\n";
      return 1;
   }
   int puerto = std::atoi( argv[1] );
   for ( int i = 2; i < argc; i++ ) comando.push_back( argv[i] );

   signal( SIGPIPE, SIG_IGN );
   signal( SIGINT, AlRecibirSenal );
   signal( SIGTERM, AlRecibirSenal );

   // SOCK_CLOEXEC: el programa que se inicia NO hereda los sockets del agente
   int escucha = socket( AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0 );
   int reuse = 1;
   setsockopt( escucha, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof( reuse ) );
   sockaddr_in dir{};
   dir.sin_family = AF_INET;
   dir.sin_addr.s_addr = htonl( INADDR_ANY );   // todas las interfaces
   dir.sin_port = htons( puerto );
   if ( bind( escucha, (sockaddr *)&dir, sizeof( dir ) ) < 0 || listen( escucha, 16 ) < 0 ) {
      std::cerr << "No se pudo escuchar en el puerto " << puerto << ": " << std::strerror( errno ) << "\n";
      return 1;
   }
   Log( "Escuchando en el puerto " + std::to_string( puerto ) + ", controla: " + comando[0] );

   {
      std::lock_guard<std::mutex> lock( mtx );
      std::string detalle;
      if ( !Iniciar( detalle ) ) Log( detalle );
   }

   // Revisa periodicamente si el programa termino solo; con Ctrl+C apaga el programa y sale
   std::thread( []() {
      while ( !salir ) {
         std::this_thread::sleep_for( std::chrono::milliseconds( 500 ) );
         std::lock_guard<std::mutex> lock( mtx );
         RevisarHijo();
      }
      std::lock_guard<std::mutex> lock( mtx );
      Apagar();
      Log( "Agente detenido" );
      std::_Exit( 0 );
   } ).detach();

   while ( true ) {
      int fd = accept4( escucha, nullptr, nullptr, SOCK_CLOEXEC );
      if ( fd < 0 ) continue;
      std::thread( AtenderConexion, fd ).detach();
   }
}
