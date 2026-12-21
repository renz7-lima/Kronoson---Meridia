# KRONOSON Meridia — Dynamic EQ VST3 (Windows x64)

Proyecto completo definitivo (**Fases 1 + 2 + 3 integradas**) listo para compilar en **GitHub Actions (Windows Release x64)** usando **C++20**, **CMake** y **JUCE 8.0.4**.

No necesitas mezclar ni sobrescribir carpetas de fases anteriores: este paquete incluye los **19 archivos completos** del plugin.

## Características principales (Fases 1 + 2 + 3)

- **8 bandas paramétricas dinámicas (64-bit IIR)**: Low/High Shelf, Bell, Notch, Low/High Pass (6/12/24/48 dB/oct), Tilt y All-Pass.
- **Fase Lineal opcional (FIR mastering)**: Convolución Overlap-Add sin asignaciones ni locks (kernel simétrico de 1025 muestras, PDC exacto de `1024 / osFactor`).
- **Oversampling IIR 64-bit** (`1× / 2× / 4×`) con compensación de latencia (PDC).
- **Dinámica avanzada**: Sidechain externo, Soft Clip opcional, Gain Match RMS por banda, Auto Gain K-weighted y escucha Delta.
- **Ruteo matricial y analizador FFT**: Stereo / Mid / Side / L / R por banda, analizador FFT multi-resolución (`1024 / 2048 / 4096`) con Freeze y superposición Mid/Side.
- **Zoom, Pan y Vista Expandida (estilo Pro-Q 4)**: Barra superior flotante, gráfico al ~85%, medidores de 22 LEDs y estado guardado en APVTS.
- **Flujo de trabajo**: Undo/Redo de 64 pasos, comparación A/B persistente en sesión, exportación/importación de curvas `.keq` (JSON), presets locales de usuario, **EQ Matching** con curvas `.kref` reutilizando el FFT existente, onboarding persistente y Auto-Bypass configurable por silencio (`SLEEP`).

## Compilación en GitHub Actions (Windows x64)

1. Descomprime `kronoson-meridia-vst3-completo.zip`.
2. Sube el contenido de la carpeta `kronoson-meridia-vst3/` a la raíz de tu repositorio en GitHub (asegúrate de incluir `.github/workflows/build-vst3.yml`).
3. Abre la pestaña **Actions** en GitHub y espera a que el workflow **Windows Release x64** termine en verde (puedes lanzarlo manualmente con *Run workflow* si no arranca solo).
4. Descarga el artefacto **Meridia-Windows-VST3**.
5. Copia `Meridia.vst3` a:
   ```
   C:\Program Files\Common Files\VST3\Meridia.vst3
   ```
6. Reescanea plugins en tu DAW.

## Atajos de teclado

| Atajo | Acción |
| --- | --- |
| `F11` / doble clic barra superior | Alternar Vista Expandida / Normal |
| `Ctrl + rueda` | Zoom horizontal (log-Hz centrado en cursor) |
| `Ctrl + Shift + rueda` | Cambiar rango vertical (`±12 / ±24 / ±36 dB`) |
| `Espacio + arrastre` / botón medio | Desplazar (pan) el espectro |
| `Ctrl + 0` / `Home` / doble clic vacío | Restablecer zoom y pan |
| `Ctrl + Z` / `Ctrl + Y` / `Ctrl + Shift + Z` | Deshacer / Rehacer (64 pasos) |
| `Flechas` / `Shift + Flechas` | Ajustar frecuencia/ganancia (fino / grueso) |
| `Ctrl + Arriba / Abajo` | Ajustar Q |
| `Ctrl + Izq / Der` | Cambiar banda seleccionada |
| `Ctrl + Clic nodo` / `Ctrl + R` | Restablecer ganancia a `0 dB` |

## Estructura del paquete (19 archivos)

- `CMakeLists.txt`
- `.github/workflows/build-vst3.yml`
- `.gitignore`
- `README.md`
- `CHANGELOG_FASE3.txt`
- `Source/` (14 archivos C++20 / Headers: `Parameters`, `LookAndFeel`, `DynamicEQ`, `Analyzer`, `PluginProcessor`, `EQCanvas`, `PluginEditor`)

Consulta `CHANGELOG_FASE3.txt` para el detalle técnico completo de la Fase 3.
