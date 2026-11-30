# Etapa 4 PROYECTO DE PI REDES Y OPER

## Autores
- Jose Linarte C4L627
- Keilyn Vega C4K849

Cada programa se ejecuta a través de su **agente** (`agente`), que se compila junto con él. El agente es el que inicia el programa, y permite apagarlo, iniciarlo y reiniciarlo desde el cliente administrativo. Escucha en el puerto 7080.

## Compilación del servidor
```bash
cd ServidorProductos
make clean && make
```
Genera `servidor` y `agente`. En la carpeta tiene que estar el certificado `ci0123.pem`.

Ejecutar:
```bash
./agente 7080 ./servidor [puerto] [archivo] [nombre]
```
Ejemplo:
```bash
./agente 7080 ./servidor 8443 bodegas.data prodA
```
| Argumento | Qué es | Por defecto |
|---|---|---|---|
| `puerto` | puerto HTTPS del servidor | 8080 |
| `archivo` | sistema de archivos con las bodegas (si no existe, se crea con datos de ejemplo) | `bodegas.data` |
| `nombre` | nombre con el que se registra en el intermediario | `productos-<puerto>` |

Los argumentos van en orden: para poner uno hay que poner también los anteriores. Por ejemplo, para poner `nombre` hay que poner `puerto` y `archivo`.

- Escucha solo en la red privada (172.16.123.x). Si la máquina no tiene esa red (pruebas en una sola PC), escucha en todas las interfaces.
- Para probar en una sola PC, pasar `127.255.255.255` como broadcast:
  `./agente 7080 ./servidor 8443 bodegas.data prodA 127.255.255.255`
- La bitácora queda en `servidor.txt`.

## Compilacion del intermediario
```bash
cd Intermediario
make clean && make
```
Genera `intermediario` y `agente`.

Ejecutar (el puerto 80 necesita `sudo`):
```bash
sudo ./agente 7080 ./intermediario 80
```
Ejemplo:
```bash
sudo ./agente 7080 ./intermediario 8080
```
| Argumento | Qué es | Por defecto |
|---|---|---|---|
| `80` | puerto HTTP donde atiende a los clientes | 8080 |

El puerto va de primero.

Puertos que usa:
- **HTTP 80:** clientes, en la IP pública. En la IP privada, solo para el registro de servidores de productos.
- **UDP 7071:** descubrimiento de servidores de productos.
- **TCP y UDP 9090:** protocolo mancomunado entre islas.

Al arrancar revisa que no haya otro intermediario en la isla; si lo hay, no inicia.

## Compilacion del cliente
```bash
cd ClienteServidor
make clean && make
```
Ejecutar:
```bash
./cliente <ip_publica_intermediario> <puerto> [puerto_agente]
```
Ejemplo:
```bash
./cliente 10.1.35.20 80
```
Menú:
1. Listar categorías
2. Ver productos de una categoría
3. Comprar (carrito y factura proforma)
4. Servidores de productos registrados
5. Tabla de rutas
6. Bitácora de eventos
7. Administrar nodos: ver nodos, iniciar, apagar y reiniciar el intermediario o los servidores de productos, y ver la bitácora de un servidor de productos
8. Salir

Si una compra falla, el cliente muestra el código: **404** (el producto o la categoría no existe), **409** (no hay suficiente inventario) o **503** (una bodega o isla está desconectada).

## Para entrar a las paginas web
Desde un navegador en la red pública, con la IP pública del intermediario (si se corre en otro puerto, agregar `:puerto` después de la IP):

| Página | Dirección |
|---|---|
| Categorías | `http://<ip_intermediario>/TicAmazon/list.php` |
| Productos de una categoría | `http://<ip_intermediario>/TicAmazon/list.php?category=<categoria>` (o dando clic en la categoría) |
| Servidores de productos | `http://<ip_intermediario>/TicAmazon/servidores` |
| Tabla de rutas | `http://<ip_intermediario>/TicAmazon/rutas` |
| Bitácora | `http://<ip_intermediario>/TicAmazon/bitacora` (filtro opcional: `?tipo=ERROR`, `?tipo=ADMIN`, etc.) |
| Administración de nodos | `http://<ip_intermediario>/TicAmazon/admin` |

Por la red privada, el intermediario solo acepta registros de servidores de productos; el resto de páginas responde `403`.

Los servidores de productos solo son accesibles desde la red privada y usan HTTPS con un certificado propio, así que el navegador muestra una advertencia que hay que aceptar:
`https://<ip_servidor_productos>:<puerto>/TicAmazon/list.php`

El estado de cada agente se puede ver en `http://<ip_maquina>:7080/agente/estado`.
