#include <algorithm>
#include <cstdio>
#include <exception>
#include <iostream>
#include "Inventario.hpp"
#include "Texto.hpp"
#include <mutex>

Inventario::Inventario( Almacenamiento & almacen ) : almacen( almacen ) {}

std::vector<Producto> Inventario::LeerTodoSinBloqueo() const {
   std::vector<Producto> resultado;

   for ( const std::string & bodega : almacen.listar_bodegas() ) {
      for ( const ProductoTexto & t : almacen.listar_productos( bodega ) ) {
         try {
            int cantidad = std::stoi( t.cantidad );
            double precio = std::stod( t.precio );
            resultado.push_back( Producto( bodega, t.categoria, t.producto, cantidad, precio ) );
         } catch ( const std::exception & ) {
            std::cerr << "Registro invalido: bodega " << bodega << ", producto " << t.producto << "\n";
         }
      }
   }
   return resultado;
}

std::vector<std::string> Inventario::ListarCategorias() const {
   std::vector<Producto> todos;
   {
      std::lock_guard<std::mutex> lock( mtx );
      todos = LeerTodoSinBloqueo();
   }
   std::vector<std::string> categorias;
   for ( const Producto & p : todos ) {
      bool existe = false;
      for ( const std::string & c : categorias ) {
         if ( IgualesSinMayusculas( c, p.Categoria() ) ) {
            existe = true;
            break;
         }
      }
      if ( !existe ) categorias.push_back( p.Categoria() );
   }
   return categorias;
}

std::vector<Producto> Inventario::ListarProductos( const std::string & categoria ) const {
   std::vector<Producto> todos;
   {
      std::lock_guard<std::mutex> lock( mtx );
      todos = LeerTodoSinBloqueo();
   }

   // Un producto que esta en varias bodegas se muestra una sola vez:
   // stock = suma de todas las bodegas, columna bodega = "Bodega-1, Bodega-2"
   std::vector<Producto> resultado;
   for ( const Producto & p : todos ) {
      if ( !IgualesSinMayusculas( p.Categoria(), categoria ) ) continue;
      bool unido = false;
      for ( Producto & r : resultado ) {
         if ( !IgualesSinMayusculas( r.Descripcion(), p.Descripcion() ) ) continue;
         r = Producto( r.Bodega() + ", " + p.Bodega(), r.Categoria(), r.Descripcion(),
                       r.Cantidad() + p.Cantidad(), r.Precio() );
         unido = true;
         break;
      }
      if ( !unido ) resultado.push_back( p );
   }
   return resultado;
}

Proforma Inventario::GenerarProforma( const std::vector<SolicitudItem> & items ) const {
   std::lock_guard<std::mutex> lock( mtx );
   std::vector<Producto> todos = LeerTodoSinBloqueo();
   std::vector<int> disponible;                       // stock que queda de cada fila de 'todos'
   for ( const Producto & p : todos ) disponible.push_back( p.Cantidad() );

   Proforma pf;

   for ( const SolicitudItem & it : items ) {
      if ( it.cantidad <= 0 ) {
         pf.AgregarError( "Cantidad invalida para '" + it.descripcion + "'" );
         continue;
      }

      // El mismo producto puede estar en varias bodegas: se juntan todas
      std::vector<size_t> filas;
      bool categoriaExiste = false;
      int total = 0;
      for ( size_t i = 0; i < todos.size(); i++ ) {
         if ( !IgualesSinMayusculas( todos[i].Categoria(), it.categoria ) ) continue;
         categoriaExiste = true;
         if ( IgualesSinMayusculas( todos[i].Descripcion(), it.descripcion ) ) {
            filas.push_back( i );
            total += disponible[i];
         }
      }

      if ( !categoriaExiste ) {
         pf.AgregarError( "La categoria '" + it.categoria + "' no existe" );
         continue;
      }
      if ( filas.empty() ) {
         pf.AgregarError( "El producto '" + it.descripcion + "' no existe en la categoria '"+ it.categoria + "'" );
         continue;
      }
      if ( it.cantidad > total ) {
         pf.AgregarError( "Stock insuficiente para '" + it.descripcion + "': solicitado "+ std::to_string( it.cantidad ) + ", disponible "+ std::to_string( total ) );
         continue;
      }

      // Se saca de las bodegas en orden hasta completar la cantidad
      int falta = it.cantidad;
      for ( size_t i : filas ) {
         if ( falta == 0 ) break;
         int saca = std::min( falta, disponible[i] );
         if ( saca == 0 ) continue;
         disponible[i] -= saca;
         falta -= saca;

         LineaProforma linea;
         linea.bodega = todos[i].Bodega();
         linea.categoria = todos[i].Categoria();
         linea.descripcion = todos[i].Descripcion();
         linea.cantidad = saca;
         linea.precioUnitario = todos[i].Precio();
         pf.AgregarLinea( linea );
      }
   }

   // Compra valida: escribir en cada bodega lo que le quedo
   if ( pf.EsValida() ) {
      for ( size_t i = 0; i < todos.size(); i++ ) {
         if ( disponible[i] == todos[i].Cantidad() ) continue;   // esta fila no se toco
         char precio[64];
         snprintf( precio, sizeof( precio ), "%.2f", todos[i].Precio() );
         almacen.extraer_producto( todos[i].Bodega(), todos[i].Descripcion() );
         almacen.insertar_producto( todos[i].Bodega(), todos[i].Categoria(), todos[i].Descripcion(),
                                    std::to_string( disponible[i] ), precio );
      }
   }
   return pf;
}