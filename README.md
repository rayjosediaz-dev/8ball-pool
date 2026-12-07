# Panther Pool Engine 🎱

Simulador de billar 2D independiente en C++17 y Objective-C++ para iOS.

## Funciones
- Conserva la API original de movimiento, predicción y disparos.
- Colisiones, fricción, rebotes de bandas, seis troneras y rotación lateral aproximada.
- Planificación de tiros: Auto Aim, Auto Pocket, Auto Power, Auto Spin y Auto Play (búsqueda por simulación).
- Panel UIKit negro/verde con mesa, bolas, seis troneras, trayectoria, menú flotante arrastrable/minimizable, interruptores y ajustes de líneas y potencia.
- Workflow GitHub Actions en Linux y macOS, con compilación de `libPantherPool.dylib` para iOS ARM64 y publicación del artefacto.

## Pruebas
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Integración iOS
Integra `ios/PantherPoolViewController.h` en tu propia aplicación y presenta `PantherPoolViewController` desde otro controlador. El workflow compila un archivo `.dylib` para iphoneos/ARM64. La aplicación anfitriona debe integrar y firmar correctamente la biblioteca. Los archivos compilados se descargan desde **Actions → workflow run → Artifacts**.

## Limitaciones
El motor es una aproximación 2D: no representa con precisión toda la rotación 3D ni implementa todas las reglas de 8-ball. Los planes de tiro no garantizan embocar. No accede a memoria ni interactúa con aplicaciones ajenas. El proyecto necesita una compilación de Xcode y pruebas de integración reales en iPhone antes de distribuir una app final.
