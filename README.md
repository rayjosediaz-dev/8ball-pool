# Panther Pool Engine 🎱

Motor independiente de billar 2D en C++17 para proyectos propios.

## Funciones de esta primera versión
- Movimiento de bolas con desaceleración
- Rebotes simples en las bandas
- Colisiones elásticas aproximadas entre bolas
- Predicción de trayectorias sin modificar el estado de la mesa
- Ejemplo ejecutable y pruebas automatizadas con GitHub Actions

## Compilar
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/pool_demo
```

## Integración
La biblioteca `panther_pool` expone las posiciones y trayectorias que una app propia puede dibujar. Usa unidades de metros y pasos de tiempo pequeños (por ejemplo 1/120 s).

## Limitaciones actuales
Es un modelo simplificado: no implementa troneras, giro, fricción avanzada, controles gráficos, Auto Aim ni Auto Play. No incluye inyección en aplicaciones de terceros. Las predicciones son para la mesa del simulador y no representan la física exacta de 8 Ball Pool.

## Próximos pasos
1. Troneras y detección de bolas embocadas.
2. Cálculo de tiros hacia agujeros para un simulador propio.
3. Visualizador 2D de trayectorias y menú interactivo.
4. Integración nativa en iOS/Android con una app propia.
