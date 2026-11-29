# Hands-on 4 · OpenGL/raylib · 3D Transformations & Cinematic

Integrantes: Solo yo jaja, Nancy Yamileth Gonzalez Yañez

```
Transformaciones/   transformaciones.cpp · compile.sh · lectures/ (3 infografías)
Cinematica/         cinematica.cpp       · compile.sh · lectures/ (3 infografías)
```

## Compilar y ejecutar
```bash
cd Transformaciones && ./compile.sh transformaciones.cpp && ./raylib_app
cd ../Cinematica    && ./compile.sh cinematica.cpp       && ./raylib_app
```
(macOS con `brew install raylib`; Linux con raylib instalado y `pkg-config`.)

## Controles
| Tecla | Acción |
|---|---|
| 1 / 2 / 3 | Cambia de escena (Transf.: traslación, rotación, escalamiento · Cinem.: lineal+easing, oscilatorio, orbital) |
| ESPACIO / R | Pausa / reinicia |
| , / . | Más lento / más rápido |
| ← → ↑ ↓, W/S, ratón (arrastrar + rueda) | Cámara orbital |
