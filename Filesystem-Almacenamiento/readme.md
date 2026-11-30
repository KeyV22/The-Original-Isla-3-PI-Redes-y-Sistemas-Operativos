# Sistema de almacenamiento por bloques - Bodegas

Programa en C++ que implementa un sistema de archivos propio (un solo
archivo dividido en bloques de 256 bytes) para guardar bodegas y sus
productos, e insertar/extraer productos sobre el.

## Archivos
- `bloques.hpp` - estructuras de los bloques (control, directorio, datos, i-node)
- `almacenamiento.hpp` / `almacenamiento.cpp` - crear el archivo, crear y borrar bodegas, insertar y extraer productos, listar categorias
- `filesystem.hpp`, `directorio.hpp`, `archivo.hpp` - las clases FileSystem, Directorio y Archivo
- `main.cpp` - programa de prueba: crea dos bodegas, inserta productos, las lista y extrae un producto
- `listar.cpp` - lista el contenido y extrae una categoria a un `.txt`

## Compilar

```
make
```

Esto genera el ejecutable `bodegas`.

## Ejecutar

```
./bodegas
```

o directamente:

```
make run
```

Al ejecutarse, el programa crea el archivo `bodegas.data`
en el mismo directorio, y ahi guarda toda la informacion.

## Limpiar

```
make clean
```

make
./listar                                     lista todo, agrupado por categoría
./listar Hogar                               lista solo esa categoría
./listar bodegas.data --extraer Hogar        copia la categoría a Hogar.txt, sin tocar bodegas.data
./listar bodegas.data --extraer Hogar --quitar   además la quita del archivo (pide confirmación y hace bodegas.data.bak antes)