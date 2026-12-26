# TG12412 Tone Control EQ

## Compilar en Windows (64 bits)
1. Instala Visual Studio 2022 Community ("Desarrollo para el escritorio con C++"), CMake y Git.
2. En esta carpeta ejecuta (la primera vez descarga JUCE 8.0.4):

       cmake -B build -A x64
       cmake --build build --config Release --target TG12412_VST3

3. Copia `build\TG12412_artefacts\Release\VST3\TG12412 Tone Control EQ.vst3` (la carpeta completa)
   a `C:\Program Files\Common Files\VST3\`.

## Sin instalar nada: GitHub Actions
Sube el contenido a un repositorio (incluida la carpeta oculta `.github`). En la pestaña Actions,
al terminar "Compilar VST3 Windows", descarga el archivo TG12412-VST3-Windows y cópialo a la ruta anterior.

## Cargarlo
- FL Studio: Options > Manage plugins > Find installed plugins.
- Cubase: Studio > VST Plug-in Manager > volver a escanear.
- Audition: Efectos > Administrador de complementos de audio > Buscar complementos.

## Uso
- Perillas: ganancia (doble clic = 0 dB).
- Puntos centrales: arrastrar cambia frecuencia y ganancia; rueda del ratón cambia Q.
- Puntos de los extremos: corte de graves y de agudos; SLOPE define su pendiente.
- Analog: Q proporcional y saturación suave. Digital: Q constante y sin saturación.
- Presets propios: %APPDATA%\TG12412\Presets
- En macOS el proyecto también genera AU (sin probar).

## Pruebas
`cmake -B build -DTG_TESTS=ON` y compilar el objetivo `plugin_test`.
`tests/dsp_test.cpp` se compila solo, con cualquier compilador C++17.
