# SuperSidechain

Plugin VST3 de ducking / gate tempo-sincronizado (estilo Kickstart 2) para Windows y Ableton Live.

## Controles
- **Rate**: división del compás (1/1 a 1/16T).
- **Depth**: cuánto baja el volumen en cada pulso.
- **Shape**: forma de la curva (bajo = gate duro, alto = pump suave).
- **Attack / Release**: suavizado de bajada y recuperación.
- **Offset**: desplaza el pulso dentro del ciclo.
- **Mix**: mezcla seca/procesada.
- **Output** (fader): ganancia de salida (-24 a +6 dB).
- **Presets**: Kick Pump, Trance Gate, Soft Duck, Wobble 1/8T, Hard Chop.

## Requisitos (Windows)
- Visual Studio 2022 con la carga de trabajo "Desarrollo de escritorio con C++"
- CMake 3.22 o superior
- Git

## Compilar
```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
La primera compilación descarga JUCE automáticamente.

El VST3 queda en:
`build/SuperSidechain_artefacts/Release/VST3/SuperSidechain.vst3`

Copia la carpeta `SuperSidechain.vst3` en `C:\Program Files\Common Files\VST3\`.
En Ableton: Preferencias > Plug-ins > Rescan.

## Notas
- Usa el tempo y la posición del host de Ableton; si no hay host, usa el BPM "Fallback".
- JUCE se distribuye bajo GPLv3 o licencia comercial. Para vender el plugin revisa la licencia de JUCE.
