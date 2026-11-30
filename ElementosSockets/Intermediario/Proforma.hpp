#ifndef Proforma_hpp
#define Proforma_hpp

#include <string>
#include <vector>

// Lo que pide el cliente, que producto y cuantas unidades
struct SolicitudItem {
   std::string categoria;
   std::string descripcion;
   int cantidad;
};

struct LineaProforma {
   std::string bodega;
   std::string categoria;
   std::string descripcion;
   int cantidad;
   double precioUnitario;

   double Subtotal() const { return cantidad * precioUnitario; }
};

class Proforma {
   public:
      Proforma() : total( 0.0 ), codigoError( 422 ) {}

      void AgregarLinea( const LineaProforma & l ) {
         lineas.push_back( l );
         total += l.Subtotal();
      }
      // 'codigo' es el codigo HTTP que corresponde al error. Si hay varios errores se responde
      // con el mas grave: 503 (bodega o isla desconectada) > 409 (stock insuficiente)
      // > 404 (producto o categoria inexistente) > 422 (cualquier otro)
      void AgregarError( const std::string & e, int codigo = 422 ) {
         errores.push_back( e );
         if ( Gravedad( codigo ) > Gravedad( codigoError ) ) codigoError = codigo;
      }
      int CodigoError() const { return codigoError; }

      bool EsValida() const { return errores.empty(); }
      double Total() const { return total; }
      const std::vector<LineaProforma> & Lineas() const { return lineas; }
      const std::vector<std::string> & Errores() const { return errores; }

   private:
      std::vector<LineaProforma> lineas;
      std::vector<std::string> errores;
      double total;
      int codigoError;

      static int Gravedad( int codigo ) {
         switch ( codigo ) {
            case 503: return 4;
            case 409: return 3;
            case 404: return 2;
            default:  return 1;
         }
      }
};

#endif