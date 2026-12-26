# Justo-L — YEGI Music
Alineador temporal de voces, VST3 de 64 bits.

## Obtener el VST3
**Sin instalar nada:** subí esta carpeta a un repositorio de GitHub (incluida `.github`), abrí **Actions → VST3 Windows** y al terminar descargá el artefacto `Justo-L-VST3`.

**En tu PC:** Visual Studio 2022 (C++), CMake y Git:

    cmake -B build -A x64
    cmake --build build --config Release

## Instalar
Copiá la carpeta `Justo-L.vst3` a `C:\Program Files\Common Files\VST3\`.

## FL Studio
1. Options → Manage plugins → Find installed plugins.
2. Cargá Justo-L en el canal de mixer de la **voz desfasada**.
3. En el canal de la voz principal, clic derecho sobre la flecha del canal desfasado → **Sidechain to this track**.
4. En Justo-L: engranaje del wrapper → Processing → entrada auxiliar → elegí la voz principal.
5. Reproducí una frase. Cuando el desfase se estabilice, pasá a **Manual**: conserva el valor y el render sale siempre igual.
