# PochyBeatzv – Bachata Guitar (v0.1)

## Compilar (Windows 10/11)
1. Instala Visual Studio 2022 ("Desarrollo para el escritorio con C++"), CMake y Git.
2. En esta carpeta: `cmake -B build -A x64` y luego `cmake --build build --config Release` (descarga JUCE 8.0.4).
3. Copia la carpeta `.vst3` de `build/BachataGuitar_artefacts/Release/VST3` a `C:\Program Files\Common Files\VST3`.
4. FL Studio: Options > Manage plugins > Find installed plugins.

Sin Visual Studio: sube el proyecto a GitHub, abre Actions > "VST3 Windows" y descarga el resultado.
Revisa la licencia de JUCE antes de vender el plugin.

## Muestras reales
`Samples/<Categoría>/<pluck|mute>_<notaMIDI>_<velMax>_<rr>.wav`, p. ej. `Samples/Quinto/pluck_64_100_1.wav`.
Categorías: Quinto, Agudas, Finas, Gruesas, Romántica, Tradicional, Moderna, En vivo, Triste, Alegre, Estéreo, Ambientales, Acústicas, Melódicas.
Carga la carpeta con el botón "Muestras". Se usa la muestra más cercana (±6 semitonos), por capa de velocidad y round robin; si no hay, suena el modelo sintetizado.
Máximo 30 s por archivo. Se cargan en memoria.

## Uso
C0 = cuerda abierta, C#0 = apagada. CC64 y el botón Sustain sostienen las notas.

## Estado
330 presets (30 bases x 11 variaciones de parámetros) sobre síntesis de cuerda. No hay grabaciones reales incluidas.
