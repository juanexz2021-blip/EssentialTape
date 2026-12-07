// Pruebas del motor de TapeStop. Compilar y correr:
//   g++ -std=c++17 -O1 -fsanitize=address,undefined -I../Source test_engine.cpp -o test_engine && ./test_engine

#include "TapeStopEngine.h"

#include <cstdio>
#include <random>
#include <vector>

using namespace tapestop;

static int failures = 0, checks = 0;

#define CHECK(cond, ...)                                  \
    do {                                                  \
        ++checks;                                         \
        if (! (cond)) {                                   \
            ++failures;                                   \
            std::printf ("FALLO: ");                      \
            std::printf (__VA_ARGS__);                    \
            std::printf ("\n");                           \
        }                                                 \
    } while (0)

static const double SR = 48000.0;

// rampa lineal: cada muestra distinta, asi se nota cualquier desfase
static float ramp (double n) { return (float) (0.01 + n * 5e-6); }

static std::vector<float> makeRamp (int n)
{
    std::vector<float> v ((size_t) n);
    for (int i = 0; i < n; ++i) v[(size_t) i] = ramp (i);
    return v;
}

// frenar entre engageAt y releaseAt (en muestras, multiplos del bloque)
static std::vector<float> run (Params p, const std::vector<float>& in, int engageAt, int releaseAt, int block = 500)
{
    Engine e;
    e.prepare (SR);

    std::vector<float> out (in.size());
    for (size_t start = 0; start < in.size(); start += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, in.size() - start);
        std::vector<float> tmp (in.begin() + (long) start, in.begin() + (long) start + n);
        float* ch[1] = { tmp.data() };

        Params q = p;
        q.stop = (int) start >= engageAt && (int) start < releaseAt;

        e.process (ch, 1, n, q);
        std::copy (tmp.begin(), tmp.end(), out.begin() + (long) start);
    }
    return out;
}

// compara el frenado contra la integral de la velocidad
static void checkStop (const char* name, float timeMs, float finalSpeed, float curve)
{
    const int n0 = 10000;
    const double T = (double) timeMs * 0.001 * SR;
    const int total = n0 + (int) (T * 1.6) + 2000;
    auto in = makeRamp (total);

    Params p; p.timeMs = timeMs; p.finalSpeed = finalSpeed; p.curve = curve;
    auto out = run (p, in, n0, total + 1);

    const double gamma = std::pow (2.0, ((double) curve - 0.5) * 4.0);
    double pos = 0.0, maxErr = 0.0;
    int compared = 0;

    for (int j = 0; n0 + j < total; ++j)
    {
        const double t = std::min (1.0, (j + 1) / T);
        const double speed = 1.0 + ((double) finalSpeed - 1.0) * std::pow (t, gamma);

        if (j > 100 && speed > 0.17)   // con volumen pleno
        {
            maxErr = std::max (maxErr, (double) std::abs (out[(size_t) (n0 + j)] - ramp ((double) n0 + pos)));
            ++compared;
        }
        pos += speed;
    }
    CHECK (compared > 1000, "%s: se compararon muy pocas muestras (%d)", name, compared);
    CHECK (maxErr < 1.5e-5, "%s: error de posicion %g", name, maxErr);
}

int main()
{
    // ---- 1) sin frenar la senal pasa identica
    {
        auto in = makeRamp (60000);
        Params p;
        auto out = run (p, in, 1 << 30, 1 << 30);
        double maxErr = 0;
        for (size_t i = 0; i < in.size(); ++i) maxErr = std::max (maxErr, (double) std::abs (out[i] - in[i]));
        CHECK (maxErr == 0.0, "bypass no es identico (err %g)", maxErr);
    }

    // ---- 2) curvas de frenado
    checkStop ("lineal a cero (1 s)",        1000.0f, 0.0f, 0.5f);
    checkStop ("lineal a mitad de velocidad", 1000.0f, 0.5f, 0.5f);
    checkStop ("curva rapida al inicio",      800.0f, 0.0f, 0.0f);
    checkStop ("curva lenta al inicio",       800.0f, 0.0f, 1.0f);
    checkStop ("frenado corto",                50.0f, 0.2f, 0.5f);
    checkStop ("frenado largo (4 s)",        4000.0f, 0.0f, 0.7f);

    // ---- 3) se detiene del todo: silencio al final
    {
        const int n0 = 10000, total = 130000;
        auto in = makeRamp (total);
        Params p; p.timeMs = 1000.0f; p.finalSpeed = 0.0f;
        auto out = run (p, in, n0, total + 1);

        double maxAbs = 0;
        for (int j = 48000 + 10; j < 48000 + 40000; ++j)
            maxAbs = std::max (maxAbs, (double) std::abs (out[(size_t) (n0 + j)]));
        CHECK (maxAbs < 1e-6, "no queda en silencio al detenerse (%g)", maxAbs);
    }

    // ---- 4) al soltar vuelve a vivo sin saltos (desde silencio y desde mitad del frenado)
    for (int releaseAt : { 100000, 20000 })
    {
        const int n0 = 10000, total = 130000;
        auto in = makeRamp (total);
        Params p; p.timeMs = 1000.0f; p.finalSpeed = 0.0f;
        auto out = run (p, in, n0, releaseAt);

        double maxStep = 0, maxErr = 0;
        for (int n = releaseAt; n < releaseAt + 700; ++n)
            maxStep = std::max (maxStep, (double) std::abs (out[(size_t) n] - out[(size_t) n - 1]));
        for (int n = releaseAt + 700; n < releaseAt + 8000; ++n)
            maxErr = std::max (maxErr, (double) std::abs (out[(size_t) n] - in[(size_t) n]));

        CHECK (maxStep < 5e-3, "soltar en %d: salto de %g al volver a vivo", releaseAt, maxStep);
        CHECK (maxErr < 1e-6,  "soltar en %d: no vuelve a la senal en vivo (%g)", releaseAt, maxErr);
    }

    // ---- 5) estereo: canales independientes (R = -L debe seguir siendo -L)
    {
        Engine e; e.prepare (SR);
        std::vector<float> l = makeRamp (40000), r (l.size());
        for (size_t i = 0; i < l.size(); ++i) r[i] = -l[i];
        double maxDiff = 0;
        for (size_t start = 0; start < l.size(); start += 500)
        {
            float* ch[2] = { l.data() + start, r.data() + start };
            Params p; p.stop = start >= 5000; p.timeMs = 500.0f;
            e.process (ch, 2, 500, p);
            for (int i = 0; i < 500; ++i) maxDiff = std::max (maxDiff, (double) std::abs (ch[0][i] + ch[1][i]));
        }
        CHECK (maxDiff == 0.0, "estereo: canales no son simetricos (%g)", maxDiff);
    }

    // ---- 6) estres: ruido, parametros al azar, varias frecuencias de muestreo, mono y estereo
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        std::mt19937 rng (777);
        std::uniform_real_distribution<float> noise (-1.0f, 1.0f), u (0.0f, 1.0f);
        std::uniform_int_distribution<int> rblock (1, 2048), rbool (0, 1);

        Engine e; e.prepare (rate);
        bool finite = true, bounded = true;
        Params p;

        for (int iter = 0; iter < 3000; ++iter)
        {
            const int n = rblock (rng);
            const int chans = 1 + rbool (rng);
            std::vector<float> a ((size_t) n), b ((size_t) n);
            for (int i = 0; i < n; ++i) { a[(size_t) i] = noise (rng); b[(size_t) i] = noise (rng); }
            float* ch[2] = { a.data(), b.data() };

            if (u (rng) < 0.05f) p.stop = ! p.stop;
            if (u (rng) < 0.05f) p.timeMs = 1.0f + u (rng) * 6000.0f;
            if (u (rng) < 0.05f) p.finalSpeed = u (rng);
            if (u (rng) < 0.05f) p.curve = u (rng);

            e.process (ch, chans, n, p);

            for (int i = 0; i < n; ++i)
                for (int c = 0; c < chans; ++c)
                {
                    if (! std::isfinite (ch[c][i])) finite = false;
                    if (std::abs (ch[c][i]) > 1.0001f) bounded = false;
                }
        }
        CHECK (finite,  "estres %.0f Hz: salio NaN/inf", rate);
        CHECK (bounded, "estres %.0f Hz: la salida paso de 1.0", rate);
    }

    // ---- 7) mantener media velocidad mucho tiempo (se agota el buffer de 20 s) sin romperse
    {
        Engine e; e.prepare (SR);
        std::mt19937 rng (5);
        std::uniform_real_distribution<float> noise (-1.0f, 1.0f);
        Params p; p.stop = true; p.timeMs = 100.0f; p.finalSpeed = 0.95f;
        bool ok = true;
        for (int block = 0; block < 6000; ++block)   // ~64 s
        {
            std::vector<float> a (512);
            for (auto& v : a) v = noise (rng);
            float* ch[1] = { a.data() };
            e.process (ch, 1, 512, p);
            for (float v : a) if (! std::isfinite (v) || std::abs (v) > 1.0001f) ok = false;
        }
        CHECK (ok, "buffer agotado: salida invalida");
    }

    std::printf ("%d pruebas, %d fallos\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
