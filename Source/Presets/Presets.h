#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
namespace jl {
struct Factory { const char* name; float range, sens, window, conf; int mode, quality; };
// rango % (= ms), sensibilidad %, ventana ms, confianza, modo (0 auto,1 manual,2 avanzado), calidad
inline const Factory factory[] = {
    {"Voces Perfectas", 50, 50, 500, .40f, 0, 0}, {"Doble Voz", 40, 55, 500, .45f, 0, 1},
    {"Coros", 60, 60, 800, .30f, 2, 1},           {"Rap Preciso", 25, 45, 350, .45f, 2, 2},
    {"Cumbia", 50, 50, 600, .35f, 2, 1},          {"Reggaetón", 35, 50, 500, .40f, 2, 1},
    {"Voces Naturales", 50, 50, 700, .45f, 0, 0}, {"Ajuste Fino", 10, 60, 500, .50f, 2, 2},
    {"Desfase Leve", 15, 50, 400, .45f, 2, 1},    {"Desfase Extremo", 100, 50, 900, .30f, 2, 1}};
inline juce::File userDir() {
    auto d = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                 .getChildFile("YEGI Music/Justo-L/Presets");
    d.createDirectory(); return d;
}
}
