# Documentación técnica
- Análisis: correlación cruzada normalizada (búsqueda gruesa diezmada + ajuste por muestra), en un hilo de baja prioridad. Sin IA ni red.
- Audio: retardo entero por muestra con fundido de 20 ms al cambiar. No cambia tono ni timbre.
- Latencia: igual al rango (1 a 100 ms), compensada por el host. En baja latencia es 0 y solo puede retrasar.
- Desfase positivo = retrasa la voz; negativo = la adelanta.
- LED Principal: suma la referencia a la salida (con su fader). LED Desfasada: silencia la voz alineada.
- Presets propios: `%APPDATA%\YEGI Music\Justo-L\Presets\*.justol`.
- Prueba del motor: `g++ -O2 -std=c++17 Tests/test.cpp -o test && ./test`

## Pruebas pendientes
Compilación en Windows, FL Studio, voces reales, 44.1 a 96 kHz en el DAW, mono/estéreo y varios buffers, consumo de CPU y RAM.
