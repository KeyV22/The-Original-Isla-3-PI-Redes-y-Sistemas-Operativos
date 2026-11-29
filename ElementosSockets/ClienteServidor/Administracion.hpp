#ifndef ADMINISTRACION_HPP
#define ADMINISTRACION_HPP

#include "Cliente.hpp"

// Menu del cliente administrativo: ver los nodos y iniciarlos, apagarlos o reiniciarlos.
//  - El intermediario se controla hablando directo con su agente (host:puertoAgente),
//    porque si esta apagado no puede reenviar nada.
//  - Los servidores de productos estan en la red privada: las ordenes van por el
//    intermediario (POST /TicAmazon/admin), que las reenvia al agente de cada maquina.
void MenuAdministracion( Cliente & cliente, const char * host, const char * servicio, const char * puertoAgente );

#endif
