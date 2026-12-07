# Essential Tape (VST3 para FL Studio)

Efecto de frenado de cinta, tipo slow down. El audio baja de tono y se detiene como un disco o una cinta. Al soltar, vuelve al audio en vivo.

## Controles

- **FRENAR**: prende y apaga el frenado. Se puede automatizar en FL Studio.
- **TIEMPO**: cuánto tarda en frenar (50 ms a 5 s).
- **VEL. FINAL**: a qué velocidad llega al final. 0% se detiene del todo, 50% se queda a media velocidad.
- **CURVA**: 50% es un frenado lineal. Menos de 50% frena rápido al inicio. Más de 50% frena al final.

También se puede disparar con MIDI: mientras mantengas una nota apretada, el efecto frena. Al soltarla, vuelve.

## Cómo obtener el .vst3 (sin instalar nada)

1. Crea una cuenta gratis en https://github.com
2. Crea un repositorio nuevo (botón verde "New"), por ejemplo `EssentialTape`. Ponlo en privado o público, da igual.
3. En el repositorio, usa "Add file > Upload files" y sube **todo el contenido de esta carpeta**, incluida la carpeta oculta `.github`. Si tu explorador no muestra carpetas ocultas, actívalo antes de subir.
4. Entra a la pestaña **Actions**. La compilación arranca sola y tarda unos 10 minutos.
5. Cuando termine con check verde, abre esa ejecución y baja el archivo **Essential-Tape-VST3-Windows** de la sección *Artifacts*.
6. Descomprime el zip. Adentro está `Essential Tape.vst3`.

## Instalarlo en FL Studio

1. Copia `Essential Tape.vst3` (es una carpeta, cópala entera) a `C:\Program Files\Common Files\VST3`.
2. Abre FL Studio, ve a **Options > Manage plugins**, y pulsa **Find installed plugins**.
3. Busca **Essential Tape** en la lista de plugins, ponlo en un canal del mixer y listo.

## Pruebas del motor

El código de audio está en `Source/TapeStopEngine.h` y tiene pruebas automáticas en `tests/test_engine.cpp`. GitHub las corre en cada subida.
