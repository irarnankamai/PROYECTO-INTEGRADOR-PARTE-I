# PROYECTO INTEGRADOR
# Sistema de Visión Estéreo y Realidad Aumentada con ESP32-CAM

Este proyecto implementa un sistema de **visión estéreo en tiempo real** utilizando dos módulos **ESP32-CAM** como cámaras izquierda y derecha. El sistema permite:

- Captura de pares de imágenes para calibración.
- Calibración estéreo mediante tablero tipo Chessboard.
- Rectificación automática de imágenes.
- Generación del mapa de disparidad.
- Reconstrucción aproximada de profundidad 3D.
- Cálculo de distancia a un objeto ubicado en el centro de la escena.
- Superposición de un efecto de realidad aumentada (fuego dinámico).
- Interfaz gráfica desarrollada con OpenCV para controlar todo el sistema.


## Características principales del sistema

- Captura concurrente usando hilos (`std::thread`).
- Comunicación mediante streaming HTTP de dos ESP32-CAM.
- Calibración estéreo con OpenCV.
- Algoritmo StereoSGBM para estimación de disparidad.
- Filtrado WLS para mejorar la calidad del mapa de profundidad.
- Reconstrucción 3D utilizando la matriz `Q`.
- Medición de distancia en centímetros.
- Efecto de realidad aumentada adaptativo según la distancia detectada.
- Menú gráfico para ejecutar las distintas etapas del proyecto.

## Estructura del proyecto

PROYECTO68/
│
├── Makefile
├── menu.cpp
├── principal.cpp
├── calibrar.cpp
├── main.cpp
├── calibracion_stereo.yml
│
└── fotos/
    ├── imgL_0.png
    ├── imgR_0.png  


## Descripción de los módulos

### menu.cpp

Implementa una interfaz gráfica sencilla mediante OpenCV con tres botones:

- **SACAR FOTOS** → Ejecuta `principal.bin`.
- **CALIBRAR** → Ejecuta `calibrar.bin`.
- **SISTEMA** → Ejecuta `app.bin`.
-Esc salir

Permite controlar todo el proyecto desde una única ventana.

### principal.cpp

Se encarga de la adquisición del conjunto de imágenes para la calibración estéreo.

#### Funciones principales

- Conexión a dos ESP32-CAM.
- Captura simultánea usando hilos.
- Detección del tablero Chessboard (7×7 esquinas internas).
- Refinamiento de esquinas con `cornerSubPix()`.
- Visualización del tablero detectado.
- Almacenamiento sincronizado de pares de imágenes en la carpeta `fotos/`.

Archivos generados:

- `fotos/imgL_i.png`
- `fotos/imgR_i.png`

### calibrar.cpp

Realiza el proceso completo de calibración estéreo utilizando las imágenes almacenadas.

#### Etapas:

1. Lectura de las imágenes.
2. Detección del patrón Chessboard.
3. Calibración individual de ambas cámaras.
4. Calibración estéreo.
5. Rectificación estéreo.
6. Generación de mapas de rectificación.
7. Almacenamiento de parámetros en archivo YAML.

Archivo generado:

- `calibracion_stereo.yml`

Este archivo contiene:

- Matrices intrínsecas.
- Coeficientes de distorsión.
- Matrices de rotación y traslación.
- Matriz de reproyección 3D (`Q`).
- Mapas de rectificación (`mapLx`, `mapLy`, `mapRx`, `mapRy`).

### main.cpp

Es la aplicación principal del sistema de visión estéreo y realidad aumentada.

#### Flujo de procesamiento

1. Captura simultánea desde ambas ESP32-CAM.
2. Rectificación automática usando los mapas generados.
3. Conversión a escala de grises.
4. Mejora de contraste mediante CLAHE.
5. Filtrado Gaussiano.
6. Cálculo del mapa de disparidad mediante StereoSGBM.
7. Filtrado WLS para reducción de ruido.
8. Reconstrucción de coordenadas 3D.
9. Cálculo de distancia en el punto central.
10. Suavizado temporal mediante promedio móvil.
11. Generación del efecto de fuego de realidad aumentada.
12. Visualización del sistema completo.

#### Visualización final

La interfaz muestra:

- Cámara izquierda con realidad aumentada.
- Cámara derecha rectificada.
- Mapa de disparidad filtrado.
- Distancia calculada.
- FPS del sistema.

## Flujo general del sistema

menu.cpp
    │
    ├────────► principal.cpp ───────► fotos/imgL_i.png
    │                               fotos/imgR_i.png
    │
    ├────────► calibrar.cpp ───────► calibracion_stereo.yml
    │
    └────────► main.cpp
                    │
                    ├── Carga calibración
                    ├── Captura estéreo
                    ├── Rectificación
                    ├── Mapa de disparidad
                    ├── Reconstrucción 3D
                    ├── Cálculo de distancia
                    ├── Realidad aumentada
                    └── Visualización final


## Requisitos

### Hardware

- 2 camaras ESP32-CAM.
- Tablero de calibración Chessboard (8×8 cuadros, 7×7 esquinas internas).
- Red WiFi local.
- Computador con Linux y OpenCV instalado.

### Software

- Ubuntu Linux.
- g++.
- OpenCV 4.x.
- pkg-config.
- pthread.
## Compilación

Compilar todo el proyecto:

```bash
make
```
Se generarán los ejecutables:

- `principal.bin`
- `calibrar.bin`
- `app.bin`
- `menu.bin`

## Ejecución

### Abrir el menú principal

```bash
./menu.bin
```

### Capturar imágenes para calibración

```bash
./principal.bin
```

Presionar:
- **S** → Guardar un nuevo par de imágenes.
- **ESC** → Salir.

### Ejecutar la calibración estéreo

```bash
./calibrar.bin
```

Se generará automáticamente:

```
calibracion_stereo.yml
```

### Ejecutar el sistema final

```bash
./app.bin
```

La aplicación mostrará:
- Cámara izquierda.
- Cámara derecha.
- Mapa de disparidad.
- Distancia estimada.
- FPS.
- Efecto de realidad aumentada.

## Compilación mediante Makefile

| Comando | Función |
|----------|----------|
| `make` | Compila todo el proyecto |
| `make principal` | Compila captura de imágenes |
| `make calibrar` | Compila calibración estéreo |
| `make app` | Compila aplicación principal |
| `make menu` | Compila interfaz gráfica |
| `make clean` | Elimina los ejecutables |

## Tecnologías utilizadas

- C++
- OpenCV 4
- OpenCV ximgproc
- ESP32-CAM
- StereoSGBM
- Filtro WLS
- Programación concurrente (`std::thread`)
- Realidad aumentada

## Autor

-IRAR NANKAMAI
-NOE AYAVACA
