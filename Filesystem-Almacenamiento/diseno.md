# MODELO DE ALMACENAMIENTO - ARCHIVO DE BLOQUES CON I-NODES

## 1. Descripcion general
- Todo el almacenamiento es un unico archivo de **4096 bloques de 256 bytes** (1 MB), de tamaño fijo, numerados de 0 a 4095.
- Los punteros a bloques miden **2 bytes** (uint16). El valor 0 significa "no hay mas", porque el bloque 0 es el de control y nunca es destino de un puntero.
- Bloque 0: control. Bloques 1 y 2: **mapa de bits** (cada bit dice si un bloque esta libre u ocupado). Bloque 3: **i-node raiz**, cuyo numero es el de la isla/equipo.
- El i-node raiz apunta a los bloques de **directorio**. Cada entrada del directorio apunta al **i-node** de una bodega. Cada bodega es un archivo de texto `Bodega-N.txt` guardado en bloques de datos.
- Una bodega puede tener como maximo 128 bloques de datos (32 KB). No hay bloques indirectos.

## 2. Bloque de control (bloque 0)
| Campo | Bytes | Descripcion |
|---|---|---|
| num_bloques_totales | 4 | siempre 4096 |
| cantidad_bodegas | 4 | cuantas bodegas existen |
| relleno | 248 | sin usar |

## 3. Mapa de bits (bloques 1 y 2)
Cada bloque tiene 256 x 8 = 2048 bits, y entre los dos cubren los 4096 bloques. El bit i vale 1 si el bloque i esta ocupado. Al crear el archivo se marcan ocupados los bloques 0 a 3. Para pedir un bloque se busca el primer bit en 0, se pone en 1 y se entrega el bloque en ceros. Para liberarlo se pone el bit en 0.

## 4. I-node (256 bytes)
Una lista de 128 punteros de 2 bytes. Se lee hasta el primer 0. Hay dos usos:
- El bloque 3 (raiz): sus punteros llevan a bloques de directorio.
- El i-node de una bodega: sus punteros llevan a los bloques de datos de esa bodega, en orden.

## 5. Bloque de directorio (256 bytes)
8 entradas de 32 bytes, sin encabezado:
| Campo | Bytes | Descripcion |
|---|---|---|
| nombre | 30 | nombre del archivo, por ejemplo `Bodega-1.txt` (maximo 29 caracteres mas el 0 final) |
| bloque_inodo | 2 | bloque del i-node de esa bodega |

No puede haber dos entradas con el mismo nombre. Una entrada con el primer byte en 0 esta libre.

## 6. Bloque de datos (256 bytes)
Texto puro, sin encabezado. El contenido de la bodega es la union de sus bloques en el orden del i-node, hasta el primer byte 0. Una linea puede quedar partida entre dos bloques. Cada linea es un producto:

    categoria:producto:cantidad:precio

El nombre de la bodega no va en la linea: es el nombre del archivo.

## 7. Operaciones
- **Crear archivo:** se escriben 4096 bloques en cero, se llena el control y se marcan ocupados los bloques 0 a 3.
- **Crear bodega:** se busca una entrada libre en los bloques de directorio. Si todos estan llenos, se pide otro bloque y se anota en el i-node raiz. Se piden un bloque para el i-node y otro para el primer bloque de datos, y se escribe la entrada.
- **Insertar producto:** se lee el contenido completo, se agrega la linea al final y se reescribe, pidiendo bloques si hacen falta.
- **Extraer producto:** se lee el contenido, se quita la linea y se reescribe, devolviendo al mapa los bloques que sobren.
- **Borrar bodega:** se liberan sus bloques de datos y su i-node, se borra su entrada y, si el bloque de directorio queda vacio, tambien se libera.
- **Categorias:** se abre cada bodega, se juntan las categorias distintas y se anota en cuales bodegas esta cada una.

## 8. Clases
`FileSystem` (open / close), `Directorio` (listar / agregar / borrar) y `Archivo` (agregar / leer / quitar), construidas sobre `Almacenamiento`.

## 9. Ejemplo: dos bodegas recien creadas
- Bloque 0: control, num_bloques_totales = 4096, cantidad_bodegas = 2.
- Bloques 1 y 2: mapa de bits, con los bits de los bloques 0 a 8 en 1.
- Bloque 3 (i-node raiz): punteros = [4, 0, 0, ...]
- Bloque 4 (directorio): entrada 0 = "Bodega-1.txt" -> 5, entrada 1 = "Bodega-2.txt" -> 7, el resto vacias.
- Bloque 5 (i-node de Bodega-1.txt): punteros = [6, 0, 0, ...]
- Bloque 6 (datos de Bodega-1.txt): vacio, todo en ceros.
- Bloque 7 (i-node de Bodega-2.txt): punteros = [8, 0, 0, ...]
- Bloque 8 (datos de Bodega-2.txt): vacio, todo en ceros.

Al insertar productos en Bodega-1.txt, el texto se escribe en el bloque 6. Cuando se llena, se pide otro bloque libre (el 9, por ejemplo) y el i-node pasa a [6, 9, 0, ...]. La linea que no cupo en el bloque 6 sigue en el bloque 9.