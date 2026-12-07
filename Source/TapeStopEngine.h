#pragma once

// TapeStop - motor de audio (sin dependencias de JUCE, para poder probarlo solo).
//
// Graba la entrada en un buffer circular. Al activar "Frenar", un cabezal de lectura
// empieza a avanzar cada vez mas lento (la velocidad baja de 1 a la "velocidad final"),
// asi el audio baja de tono y se frena como una cinta o un disco. Al soltar, vuelve al
// audio en vivo con un crossfade corto.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tapestop
{

struct Params
{
    bool  stop       = false;     // true = frenar
    float timeMs     = 1000.0f;   // cuanto tarda en frenar
    float finalSpeed = 0.0f;      // 0 = se detiene del todo, 0.5 = se queda a media velocidad
    float curve      = 0.5f;      // 0..1  (0.5 = lineal; menos = frena rapido al inicio; mas = frena al final)
};

class Engine
{
public:
    static constexpr int    kMaxChannels   = 2;
    static constexpr double kBufferSeconds = 20.0;   // maximo de atraso acumulado antes de saltar a vivo
    static constexpr double kReturnFadeMs  = 10.0;   // crossfade al volver a vivo
    static constexpr float  kMinTimeMs     = 20.0f;

    void prepare (double newSampleRate)
    {
        sr      = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        bufSize = (int64_t) std::ceil (sr * kBufferSeconds) + 16;

        for (auto& b : buf)
            b.assign ((size_t) bufSize, 0.0f);

        fadeSamples = std::max (1.0, kReturnFadeMs * 0.001 * sr);
        reset();
    }

    void reset()
    {
        for (auto& b : buf)
            std::fill (b.begin(), b.end(), 0.0f);

        writeAbs = 0;
        engaged  = false;
        fading   = false;
        t        = 0.0;
        rp       = 0.0;
        speed    = 1.0;
        tapeGain = 1.0;
        fadeF    = 1.0;
        fadeRp   = 0.0;
        fadeSpeed = 1.0;
        fadeGain  = 1.0;
    }

    // velocidad actual del cabezal (1 = normal). Util para mostrarla en la interfaz.
    double currentSpeed() const { return engaged ? speed : 1.0; }

    void process (float* const* io, int numCh, int numSamples, const Params& p)
    {
        if (bufSize == 0 || numSamples <= 0 || numCh <= 0)
            return;

        numCh = std::min (numCh, kMaxChannels);

        const double timeSamples = std::max ((double) kMinTimeMs, (double) p.timeMs) * 0.001 * sr;
        const double tStep       = 1.0 / timeSamples;
        const double finalSpeed  = std::min (1.0, std::max (0.0, (double) p.finalSpeed));
        const double gamma       = std::pow (2.0, ((double) std::min (1.0f, std::max (0.0f, p.curve)) - 0.5) * 4.0);
        const double maxLag      = (double) (bufSize - 8);

        for (int i = 0; i < numSamples; ++i)
        {
            // 1) grabar
            float dry[kMaxChannels] = { 0.0f, 0.0f };
            const size_t wIdx = (size_t) (writeAbs % bufSize);

            for (int c = 0; c < numCh; ++c)
            {
                dry[c]       = io[c][i];
                buf[c][wIdx] = dry[c];
            }

            // 2) cambios de estado
            if (p.stop && ! engaged)
            {
                engaged  = true;
                fading   = false;
                t        = 0.0;
                rp       = (double) writeAbs;
                speed    = 1.0;
                tapeGain = 1.0;
            }
            else if (! p.stop && engaged)
            {
                engaged   = false;
                fading    = true;
                fadeF     = 0.0;
                fadeRp    = rp;
                fadeSpeed = speed;
                fadeGain  = tapeGain;
            }

            // 3) salida
            if (engaged)
            {
                t = std::min (1.0, t + tStep);
                const double shape = std::pow (t, gamma);
                speed = 1.0 + (finalSpeed - 1.0) * shape;

                // cuando casi se detiene, bajar el volumen para no dejar un valor fijo (DC)
                const double g = std::min (1.0, speed / 0.15);
                tapeGain = g * g * (3.0 - 2.0 * g);

                if ((double) writeAbs - rp > maxLag)   // buffer agotado: saltar al punto mas viejo disponible
                    rp = (double) writeAbs - maxLag;

                for (int c = 0; c < numCh; ++c)
                    io[c][i] = (float) (readLinear (c, rp) * tapeGain);

                rp += speed;
            }
            else if (fading)
            {
                fadeF += 1.0 / fadeSamples;
                const double f = std::min (1.0, fadeF);

                for (int c = 0; c < numCh; ++c)
                    io[c][i] = (float) (readLinear (c, fadeRp) * fadeGain * (1.0 - f) + (double) dry[c] * f);

                fadeRp += fadeSpeed;

                if (fadeF >= 1.0)
                    fading = false;
            }
            // si no hay nada activo la salida queda igual que la entrada (bypass exacto)

            ++writeAbs;
        }
    }

private:
    double readLinear (int c, double pos) const
    {
        const double  fl = std::floor (pos);
        const int64_t i0 = (int64_t) fl;
        const double  fr = pos - fl;
        return (double) bufAt (c, i0) * (1.0 - fr) + (double) bufAt (c, i0 + 1) * fr;
    }

    float bufAt (int c, int64_t a) const
    {
        return a < 0 ? 0.0f : buf[c][(size_t) (a % bufSize)];
    }

    double  sr = 44100.0;
    int64_t bufSize = 0;
    std::vector<float> buf[kMaxChannels];

    int64_t writeAbs = 0;
    bool    engaged = false, fading = false;
    double  t = 0.0, rp = 0.0, speed = 1.0, tapeGain = 1.0;
    double  fadeF = 1.0, fadeRp = 0.0, fadeSpeed = 1.0, fadeGain = 1.0, fadeSamples = 480.0;
};

} // namespace tapestop
