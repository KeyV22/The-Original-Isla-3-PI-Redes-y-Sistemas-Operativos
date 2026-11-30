#ifndef ServicioRedPrivada_hpp
#define ServicioRedPrivada_hpp

#include "ServicioProductos.hpp"

// Servicio que se atiende por la interfaz PRIVADA (172.16.123.x) del intermediario.
// Por ahi solo llegan los servidores de productos, y lo unico que pueden hacer es
// registrarse. Todo lo demas (lo que piden los clientes) responde 403.
class ServicioRedPrivada : public ServicioProductos {
   public:
      explicit ServicioRedPrivada( ServicioProductos & real ) : real( real ) {}

      RespuestaServicio RegistrarServidor( const std::string & nombre, const std::string & host, int puerto,const std::vector<std::string> & categorias ) const override {
         return real.RegistrarServidor( nombre, host, puerto, categorias );
      }

      RespuestaServicio ListarCategorias() const override { return Prohibido(); }
      RespuestaServicio ListarProductos( const std::string & ) const override { return Prohibido(); }
      RespuestaServicio GenerarProforma( const std::vector<SolicitudItem> & ) const override { return Prohibido(); }
      RespuestaServicio ListarServidores() const override { return Prohibido(); }
      RespuestaServicio ListarRutas() const override { return Prohibido(); }
      RespuestaServicio ListarBitacora( const std::string & ) const override { return Prohibido(); }
      RespuestaServicio ListarNodos() const override { return Prohibido(); }
      RespuestaServicio AdministrarNodo( const std::string &, const std::string & ) const override { return Prohibido(); }
      RespuestaServicio BitacoraNodo( const std::string & ) const override { return Prohibido(); }

   private:
      RespuestaServicio Prohibido() const {
         return Error( 403, "Por la red privada solo se aceptan registros de servidores de productos" );
      }

      ServicioProductos & real;
};

#endif
