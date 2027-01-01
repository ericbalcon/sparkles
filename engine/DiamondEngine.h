// diamondRain: moteur DSP original. Un seul code source pour le navigateur (WebAssembly) et le plugin (C++17).
//   entrée -> coupe-bas -> pré-délai -> diffusion -> réseau de 8 retards (FDN) -> queue
//   queue -> transposition (-12, +5, +7, +12, +19) -> réinjection (shimmer)
//   queue -> FFT -> pics spectraux -> motif -> lueurs (8 timbres, montée douce) -> voile (4 diffuseurs + 8 retards) = la pluie
//   Les lueurs n'ont pas d'attaque et ne sortent jamais en direct : on entend une reverb qui scintille, pas un second instrument.
// Aucune allocation ni verrou dans process(). L'objet est gros (~5 Mo) : le créer sur le tas.
#pragma once
#ifdef __wasm__
extern "C" { double js_sin(double); double js_cos(double); double js_pow(double, double); }
namespace dr { inline float msin(float x){return (float)js_sin(x);} inline float mcos(float x){return (float)js_cos(x);}
inline float mpow(float a,float b){return (float)js_pow(a,b);} inline float msqrt(float x){return __builtin_sqrtf(x);} inline float mfloor(float x){return __builtin_floorf(x);} }
#else
#include <cmath>
namespace dr { inline float msin(float x){return std::sin(x);} inline float mcos(float x){return std::cos(x);}
inline float mpow(float a,float b){return std::pow(a,b);} inline float msqrt(float x){return std::sqrt(x);} inline float mfloor(float x){return std::floor(x);} }
#endif

namespace dr
{
constexpr float kPi = 3.14159265358979f;
constexpr float kInfLength = 29.9f;      // Length en butée haute = queue infinie

struct Params
{
    float length = 5.0f;    // 0.3..30 s (RT60), butée = infini
    float tone = 0.6f;      // 0..1 sombre -> clair
    float size = 1.0f;      // 0.5..2
    float predelay = 10.0f; // 0..250 ms
    float shimmer = 0.25f;  // 0..1
    float rate = 14.0f;     // 0.5..200 gouttes/s
    float decay = 1.2f;     // 0.05..10 s
    float density = 0.4f;   // 0..1 : du pic le plus fort seul à tout le spectre
    float height = 0.5f;    // -2/3..1 : de -2 à +3 octaves
    float gravity = 0.0f;   // -1..1 : glissé avant de se poser sur la note
    float facets = 0.25f;   // 0..1 : richesse du timbre
    float rain = 0.6f;      // 0..1 niveau de la pluie
    float width = 1.0f;     // 0..1
    float mix = 0.25f;      // 0..1
    float freeze = 0.0f;    // 0/1
    float level = 0.0f;     // -24..+6 dB, niveau de l'effet
    float lowcut = 70.0f;   // 20..1000 Hz
    float drift = 0.15f;    // 0..1 : flottement de la queue
    float duck = 0.0f;      // 0..1 : l'effet s'efface quand on joue
    float space = 0;        // 0 Hall 1 Plate 2 Room 3 Spring 4 Bloom 5 Tape
    float glint = 0;        // 0 Glass 1 Bell 2 String 3 Air 4 Fragment 5 Water 6 Dust 7 Choir
    float pattern = 0;      // 0 Scatter 1 Pulse 2 Clusters 3 Climb 4 Fall
    float shift = 3;        // 0 -12  1 +5  2 +7  3 +12  4 +19 demi-tons
};
constexpr int kNumParams = 23;
enum Space { Hall, Plate, Room, Spring, Bloom, Tape, kSpaces };
enum Glint { Glass, Bell, String, Air, Fragment, Water, Dust, Choir, kGlints };
enum Pattern { Scatter, Pulse, Clusters, Climb, Fall, kPatterns };

// une reverb = des longueurs de retard, une diffusion d'entrée, un équilibre grave/aigu
struct SpaceDef { float ms[8]; float diffusion, hfMul, xover, gain; };
inline const SpaceDef& spaceDef(int i)
{
    static const SpaceDef d[kSpaces] = {
        { { 31.71f, 37.93f, 43.31f, 49.13f, 56.37f, 63.71f, 71.93f, 83.17f }, 1.00f, 1.00f, 3800, 1.0f },
        { { 11.31f, 13.73f, 17.11f, 19.37f, 23.29f, 27.71f, 31.13f, 36.97f }, 1.08f, 1.15f, 6500, 1.0f },
        { {  5.21f,  6.83f,  8.17f,  9.91f, 11.63f, 13.87f, 16.19f, 19.43f }, 0.60f, 0.70f, 3000, 1.0f },
        { { 33.10f, 34.90f, 41.30f, 43.70f, 52.10f, 55.30f, 61.70f, 66.10f }, 0.25f, 0.60f, 2200, 1.5f },
        { { 47.30f, 56.90f, 65.30f, 74.90f, 85.70f, 97.10f, 109.3f, 123.7f }, 1.05f, 0.90f, 3200, 1.0f },
        { { 93.70f, 97.10f, 141.1f, 146.9f, 187.3f, 194.9f, 214.7f, 221.3f }, 0.35f, 0.45f, 1800, 1.2f } };
    return d[i < 0 ? 0 : (i >= kSpaces ? kSpaces - 1 : i)];
}
// un timbre d'éclat = jusqu'à 5 partiels (rapport, niveau, durée relative), une attaque, un registre, du souffle, du vibrato
struct GlintDef { int parts; float ratio[5], amp[5], dec[5]; float decMul, atkMs, atkFrac, lo, hi, noise, noiseBw, vib, glide, gain; };
inline const GlintDef& glintDef(int i)
{
    static const GlintDef d[kGlints] = {
        { 3, { 1, 2.003f, 4.01f }, { 1, .5f, .3f }, { 1, .6f, .4f }, 1, 60, .25f, 220, 11000, 0, 0, 0, 0, 1.0f },
        { 5, { 1, .5f, 1.5f, 2.0f, 3.0f }, { 1, .9f, .5f, .7f, .5f }, { 1, 1.5f, .8f, .7f, .5f }, 1.5f, 70, .2f, 160, 3500, 0, 0, 0, 0, .8f },
        { 5, { 1, 2.002f, 3.006f, 4.014f, 5.03f }, { 1, 1.1f, .9f, .7f, .55f }, { 1, .7f, .5f, .4f, .3f }, .8f, 50, .2f, 82, 2600, 0, 0, 0, 0, .9f },
        { 3, { 1, 1.006f, 2.0f }, { 1, .8f, .35f }, { 1, 1, .8f }, 1.3f, 20, .45f, 110, 5000, .85f, 90, 0, 0, 1.8f },
        { 1, { 1 }, { 1 }, { 1 }, 1, 0, 0, 60, 12000, 0, 0, 0, 0, 1.0f },
        { 2, { 1, 2.01f }, { 1, .25f }, { 1, .5f }, .35f, 50, .3f, 260, 2400, 0, 0, 0, -.12f, .9f },
        { 2, { 1, 1.63f }, { 1, .7f }, { 1, .7f }, .12f, 30, .3f, 900, 9000, 1, 2600, 0, 0, 1.5f },
        { 5, { 1, 2, 3, 4, 5 }, { 1, 1, 1, 1, 1 }, { 1, 1, .95f, .9f, .85f }, 1.6f, 60, .5f, 110, 700, .12f, 14, .16f, 0, 1.1f } };
    return d[i < 0 ? 0 : (i >= kGlints ? kGlints - 1 : i)];
}

inline int iround(float x){ return (int)(x + 0.5f); }

template <int N> struct Line    // retard circulaire, N puissance de 2
{
    float b[N]; int w = 0;
    void clear(){ for (int i = 0; i < N; ++i) b[i] = 0; w = 0; }
    void push(float x){ b[w] = x; w = (w + 1) & (N - 1); }
    float at(int d) const { return b[(w - 1 - d) & (N - 1)]; }
    float read(float d) const   // interpolation d'Hermite ; exacte si d est entier
    {
        int i = (int)d; float f = d - (float)i;
        if (f < 1e-6f) return at(i);
        float ym = at(i - 1 < 0 ? 0 : i - 1), y0 = at(i), y1 = at(i + 1), y2 = at(i + 2);
        float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2 * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
        return ((c3 * f + c2) * f + c1) * f + y0;
    }
};

inline float clampf(float x, float a, float b){ return x < a ? a : (x > b ? b : x); }
inline float absf(float x){ return x < 0 ? -x : x; }

struct DropEvent { float freq, amp, pan, decay; };

class Engine
{
public:
    static constexpr int kLines = 8, kBlock = 32, kDrops = 144, kMaxActive = 128, kMaxFFT = 16384, kPeaks = 96, kEvents = 64;

    void prepare(double sampleRate)
    {
        sr = (float)sampleRate;
        fftN = sr < 50000 ? 4096 : (sr < 100000 ? 8192 : 16384);
        hop = fftN / 4;
        for (int i = 0; i < fftN; ++i) window[i] = 0.5f - 0.5f * mcos(2 * kPi * i / fftN);
        for (int i = 0; i < fftN / 2; ++i) { twc[i] = mcos(2 * kPi * i / fftN); tws[i] = -msin(2 * kPi * i / fftN); }
        for (int i = 0, j = 0; i < fftN; ++i) { rev[i] = j; int m = fftN >> 1; while (m >= 1 && (j & m)) { j ^= m; m >>= 1; } j |= m; }
        reset();
    }

    void reset()
    {
        for (auto& l : line) l.clear();
        for (auto& c : diff) for (auto& a : c) a.clear();
        for (auto& p : pre) p.clear(); hist.clear(); space = iround(p.space); swap = 1; env = 0;
        for (auto& c : apX) for (auto& a : c) a = 0; apW = 0; burst = 0; arpF = 0;
        for (auto& p : pitch) p.clear();
        for (int i = 0; i < kLines; ++i) { lp[i] = 0; fb[i] = 0; lfo[i] = (float)i / kLines; len[i] = baseLen(i, p.size); }
        for (int c = 0; c < 2; ++c) { hp1[c] = hp2[c] = tl[c] = shim[c] = 0; shHp[c] = 0; hLp[c] = 0; }
        for (auto& d : drops) d.on = false;
        for (auto& c : vAp) for (auto& a : c) a.clear();
        for (auto& l : vLine) l.clear();
        for (auto& v : vLp) v = 0;
        for (int i = 0; i < kMaxFFT; ++i) ring[i] = 0;
        ringW = hopCount = 0; numPeaks = 0; peakMax = 0; nextDrop = 0; rainPow = 0; rainGain = 1; rainPk = 0; energy = 0; safety = 1; phase = 0;
        bloomTaps();
        seed = 20261231u; sDuck = 1; tailLevel = 0; activeDrops = 0; cLen = -1;     // même passage, même pluie : deux exports sont identiques
        snap = true;
    }

    void setParams(const Params& np){ p = np; }
    const Params& params() const { return p; }

    // événements pour l'interface : compteur total + anneau
    DropEvent events[kEvents]; volatile int eventCount = 0;
    float tailLevel = 0;            // niveau RMS de la queue, pour l'affichage
    int activeDrops = 0;

    void process(const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        while (n > 0)
        {
            int m = n < kBlock ? n : kBlock;
            block(inL, inR, outL, outR, m);
            inL += m; inR += m; outL += m; outR += m; n -= m;
        }
    }

private:
    struct Osc { float re, im, cr, ci, amp, dec, ratio; };
    struct Drop { bool on, dying, grain; float vib, vibPh, nMix, nCo, nLp, nGain, gPos, gStep, gLen, gAge; float f, glide, glideDec, atk, atkInc, gl, gr, env, dieGain; int parts; Osc o[5]; };

    float baseLen(int i, float size) const
    {
        return mfloor(spaceDef(space).ms[i] * 0.001f * sr * size + 0.5f);
    }
    float rnd(){ seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) * (1.0f / 16777216.0f); }
    static float softClip(float x)   // transparent jusqu'à 0,8 puis arrondi vers 1
    {
        float a = absf(x); if (a <= 0.8f) return x;
        float t = (a - 0.8f) * 5.0f; float y = 0.8f + 0.2f * (t / (1 + t));
        return x < 0 ? -y : y;
    }

    void block(const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        // ---- réglages dérivés, une fois par bloc de 32
        // changement de reverb : fondu, réseau vidé, fondu
        const float oSwap = swap;
        if (iround(p.space) != space) { swap -= n / (0.012f * sr); if (swap <= 0) { swap = 0; if (oSwap <= 0) changeSpace(); } }
        else swap = clampf(swap + n / (0.012f * sr), 0, 1);
        const SpaceDef& sp = spaceDef(space);
        const bool tape = space == Tape, spring = space == Spring, bloom = space == Bloom;
        const bool inf = p.length >= kInfLength;
        const bool frz = p.freeze > 0.5f;
        const float rt = inf ? 1.0e6f : p.length;
        const float hfRatio = clampf((0.08f + 0.9f * p.tone * p.tone) * sp.hfMul, 0.03f, 1.0f);
        const float rtHf = inf ? 200.0f * hfRatio : rt * hfRatio;
        float meanG = 0;
        for (int i = 0; i < kLines; ++i)
        {
            float T = baseLen(i, p.size) / sr;
            if (p.length != cLen || p.tone != cTone || p.size != cSize) { gLo[i] = mpow(10.0f, -3 * T / rt); gHi[i] = mpow(10.0f, -3 * T / rtHf); }
            meanG += gLo[i];
        }
        cLen = p.length; cTone = p.tone; cSize = p.size;
        meanG = clampf(meanG / kLines, 0, 0.985f);
        const float norm = msqrt(1 - meanG * meanG);          // puissance constante quel que soit Length
        const float k = snap ? 1.0f : 0.06f;                  // lissage par bloc (~10 ms)
        auto sm = [k](float& s, float t){ s += (t - s) * k; };
        const float oMix = sMix, oIn = sIn, oShim = sShim, oRain = sRain, oWidth = sWidth;
        sm(sMix, p.mix); sm(sIn, frz ? 0.0f : mpow(norm, 0.75f)); sm(sShim, frz ? 0.0f : 0.92f * p.shimmer * norm);
        sm(sRain, 1.0f * p.rain * p.rain * rainGain); sm(sWidth, p.width); const float oLev = sLev; sm(sLev, mpow(10.0f, p.level / 20)); sm(sFrz, frz ? 1.0f : 0.0f);
        const float lpA = 1 - mpow(2.718282f, -2 * kPi * sp.xover / sr);
        const float hpA = 1 - mpow(2.718282f, -2 * kPi * clampf(p.lowcut, 10, 2000) / sr);
        const float shA = 1 - mpow(2.718282f, -2 * kPi * 200 / sr);
        const float toneA = 1 - mpow(2.718282f, -2 * kPi * clampf((spring ? 900 : (tape ? 700 : 900)) * mpow(spring || tape ? 6.0f : 24.0f, p.tone), 200, sr * 0.45f) / sr);
        const float inv = 1.0f / n;
        const float lenK = snap ? 1.0f : 1 - mpow(2.718282f, -1.0f / (0.15f * sr));
        const float preT = p.predelay * 0.001f * sr;
        if (snap) sPre = preT;
        const float modAmp = 0.0012f * p.drift * sr * (1 - sFrz) * (tape ? 2.2f : 1.0f);
        static const float semis[5] = { -12, 5, 7, 12, 19 };
        const float ratio = mpow(2.0f, semis[(int)clampf(p.shift + 0.5f, 0, 4)] / 12), slope = absf(ratio - 1);
        const float win = 0.085f * sr;                         // fenêtre du transpositeur
        float mod[kLines], modStep[kLines];
        for (int i = 0; i < kLines; ++i)
        {
            float a = modAmp * (1 + msin(2 * kPi * lfo[i]));
            lfo[i] += (tape ? 0.55f + 0.61f * i : 0.31f + 0.083f * i) * n / sr; lfo[i] -= mfloor(lfo[i]);
            float b = modAmp * (1 + msin(2 * kPi * lfo[i]));
            mod[i] = a; modStep[i] = (b - a) * inv;
            if (absf(len[i] - baseLen(i, p.size)) < 0.02f) len[i] = baseLen(i, p.size);
        }
        // sécurité : la boucle ne peut pas s'emballer (queue infinie, shimmer à fond)
        const float lim = 0.03f;
        safety = energy > lim ? clampf(msqrt(lim / energy), 0.70f, 1.0f) : 1.0f;

        float wetL[kBlock], wetR[kBlock], rL[kBlock], rR[kBlock];
        float e = 0, eOut = 0;
        for (int s = 0; s < n; ++s)
        {
            const float t = (s + 1) * inv;
            float x[2] = { inL[s], inR[s] };
            const float gi = oIn + (sIn - oIn) * t, gs = oShim + (sShim - oShim) * t;
            sPre += (preT - sPre) * lenK;
            for (int c = 0; c < 2; ++c)
            {
                hp1[c] += hpA * (x[c] - hp1[c]); float v = x[c] - hp1[c];
                hp2[c] += hpA * (v - hp2[c]); v -= hp2[c];
                pre[c].push(v);
                if (bloom)      // montée lente : 20 prises de plus en plus fortes, l'attaque disparaît
                {
                    float a = 0; for (int q = 0; q < kTaps; ++q) a += pre[c].at((int)(sPre + bT[c][q])) * bG[c][q];
                    v = a * gi + shim[c] * gs;
                }
                else v = pre[c].read(sPre) * gi + shim[c] * gs;
                if (spring) v = disperse(c, v);
                static const float dm[2][4] = { { 4.77f, 3.59f, 12.73f, 9.31f }, { 5.13f, 3.89f, 11.97f, 9.83f } };
                for (int d = 0; d < 4; ++d)
                {
                    const float g = (d < 2 ? 0.72f : 0.6f) * sp.diffusion; int D = (int)(dm[c][d] * 0.001f * sr);
                    float z = diff[c][d].at(D - 1), w = v - g * z; diff[c][d].push(w); v = z + g * w;
                }
                x[c] = v;
            }
            // réseau : matrice de Householder (sans perte), amortissement grave/aigu par ligne
            float o[kLines], sum = 0;
            for (int i = 0; i < kLines; ++i)
            {
                len[i] += (baseLenC(i) - len[i]) * lenK;
                float y = line[i].read(len[i] - 1 + mod[i] + modStep[i] * s);
                lp[i] += lpA * (y - lp[i]);
                float g = gLo[i] + (1 - gLo[i]) * sFrz, h = gHi[i] + (1 - gHi[i]) * sFrz;
                y = (h * y + (g - h) * lp[i]) * safety;
                if (tape) { float q = y * 2.4f; y = q / msqrt(1 + 0.35f * q * q) * (1 / 2.4f); }
                o[i] = y; sum += y; e += y * y;
            }
            sum *= 2.0f / kLines;
            for (int i = 0; i < kLines; ++i) line[i].push(o[i] - sum + (i & 1 ? x[1] : x[0]) * ((i >> 1) & 1 ? -0.5f : 0.5f));
            float l = (o[0] - o[2] + o[4] - o[6] + 0.5f * (o[1] - o[5])) * 0.5f;
            float r = (o[1] - o[3] + o[5] - o[7] + 0.5f * (o[2] - o[6])) * 0.5f;
            { const float sg = sp.gain * (oSwap + (swap - oSwap) * t); l *= sg; r *= sg; }
            if (spring) apW = (apW + 1) & (kApLen - 1);
            wetL[s] = l; wetR[s] = r; eOut += l * l + r * r;

            // transposition +1 octave : deux têtes de lecture en fondu croisé
            pitch[0].push(l); pitch[1].push(r);
            phase += slope / win; if (phase >= 1) phase -= 1;
            float ph2 = phase + 0.5f; if (ph2 >= 1) ph2 -= 1;
            float w1 = 4 * phase * (1 - phase), w2 = 4 * ph2 * (1 - ph2);   // fenêtres paraboliques, ~constantes en puissance
            w1 = w1 * (2 - w1) ; w2 = w2 * (2 - w2); float wn = 1.0f / msqrt(w1 * w1 + w2 * w2 + 1e-9f); 
            float d1 = (ratio > 1 ? 1 - phase : phase) * win + 2, d2 = (ratio > 1 ? 1 - ph2 : ph2) * win + 2;
            for (int c = 0; c < 2; ++c)
            {
                float v = (pitch[c].read(d1) * w1 + pitch[c].read(d2) * w2) * wn;
                shHp[c] += (ratio > 1 ? shA : 0.15f * shA) * (v - shHp[c]); shim[c] = v - shHp[c];
            }
            { const float m = (l + r) * 0.5f; hLp[0] += toneA * (m - hLp[0]); hLp[1] += toneA * (hLp[0] - hLp[1]); hist.push(hLp[1]); }   // Tone agit aussi sur Fragment
            ring[ringW] = (l + r) * 0.5f; ringW = (ringW + 1) & (kMaxFFT - 1);
            if (++hopCount >= hop) { hopCount = 0; analyse(); }
        }
        energy += (e * inv / kLines - energy) * clampf(n / (0.05f * sr), 0, 1);
        tailLevel += (msqrt(eOut * inv * 0.5f) - tailLevel) * 0.02f;

        rainBlock(rL, rR, n);
        // duck : l'effet s'efface sous le jeu et revient dans les silences
        float pk = 0; for (int s = 0; s < n; ++s) { float a = absf(inL[s]) + absf(inR[s]); if (a > pk) pk = a; }
        env += (pk - env) * clampf(n / ((pk > env ? 0.004f : 0.22f) * sr), 0, 1);
        const float rainAtk = 1 - mpow(2.718282f, -1.0f / (0.0007f * sr)), rainRel = mpow(2.718282f, -1.0f / (0.12f * sr));
        const float oDuck = sDuck; sDuck = 1 / (1 + p.duck * p.duck * env * 9);

        for (int s = 0; s < n; ++s)
        {
            const float t = (s + 1) * inv;
            const float mix = oMix + (sMix - oMix) * t, rg = oRain + (sRain - oRain) * t, wd = oWidth + (sWidth - oWidth) * t;
            tl[0] += toneA * (wetL[s] - tl[0]); tl[1] += toneA * (wetR[s] - tl[1]);
            // limiteur de crête du bus de pluie : même plafond qu'une saturation, mais sans ses harmoniques
            const float gl = rL[s] * rg, gr = rR[s] * rg, pk2 = absf(gl) > absf(gr) ? absf(gl) : absf(gr);
            rainPk = pk2 > rainPk ? rainPk + (pk2 - rainPk) * rainAtk : rainPk * rainRel;
            const float tg = rainPk > 0.2f ? tame(rainPk) / rainPk : 1.0f;
            float l = tl[0] * 1.5f + tame2(gl * tg), r = tl[1] * 1.5f + tame2(gr * tg);
            float mid = 0.5f * (l + r), side = 0.5f * (l - r) * wd;
            const float lv = (oLev + (sLev - oLev) * t) * (oDuck + (sDuck - oDuck) * t); l = softClip((mid + side) * lv); r = softClip((mid - side) * lv);
            // mix à puissance presque constante : sec plein jusqu'à 50 %, puis il s'efface
            float dry = mix < 0.5f ? 1.0f : 2 * (1 - mix), wet = mix < 0.5f ? 2 * mix : 1.0f;
            outL[s] = inL[s] * dry + l * wet; outR[s] = inR[s] * dry + r * wet;
        }
        snap = false;
    }

    float baseLenC(int i){ if (cBaseSize != p.size || cBaseSr != sr || cBaseSpace != space) { for (int j = 0; j < kLines; ++j) cBase[j] = baseLen(j, p.size); cBaseSize = p.size; cBaseSr = sr; cBaseSpace = space; } return cBase[i]; }

    static float tame(float x)          // arrondit les attaques des éclats au-dessus de 0,2 (plafond 0,5)
    {
        const float a = absf(x); if (a <= 0.2f) return x;
        const float t = (a - 0.2f) / 0.3f, y = 0.2f + 0.3f * t / (1 + t); return x < 0 ? -y : y;
    }
    static float tame2(float x)         // filet : ne touche que ce que le limiteur n'a pas eu le temps de retenir
    {
        const float a = absf(x); if (a <= 0.45f) return x;
        const float t = (a - 0.45f) / 0.1f, y = 0.45f + 0.1f * t / (1 + t); return x < 0 ? -y : y;
    }
    void changeSpace()
    {
        const int used = (int)(0.5f * sr) + 64;                 // seule la partie lue est vidée : bref, sans allocation
        for (auto& l : line) { for (int i = 0; i < used; ++i) l.b[(l.w - 1 - i) & (kLineLen - 1)] = 0; }
        for (auto& c : diff) for (auto& a : c) a.clear();
        for (auto& c : apX) for (auto& a : c) a = 0;
        space = iround(p.space); cLen = -1;
        for (int i = 0; i < kLines; ++i) { lp[i] = 0; len[i] = baseLen(i, p.size); }
        shim[0] = shim[1] = shHp[0] = shHp[1] = 0; energy = 0;
        bloomTaps();
    }
    void bloomTaps()
    {
        unsigned q = 99; auto u = [&q]{ q = q * 1664525u + 1013904223u; return (float)(q >> 8) / 16777216.0f; };
        for (int c = 0; c < 2; ++c)
        {
            float e = 0;
            for (int i = 0; i < kTaps; ++i) { float x = (i + 0.2f + 0.7f * u()) / kTaps; bT[c][i] = x * 0.75f * sr; bG[c][i] = x * x * (1.15f - x) * (u() < 0.5f ? -1.0f : 1.0f); e += bG[c][i] * bG[c][i]; }
            for (int i = 0; i < kTaps; ++i) bG[c][i] /= msqrt(e);
        }
    }
    float disperse(int c, float v)      // cascade de passe-tout étirés : le "tchiou" du ressort
    {
        const int k = clampf(mfloor(sr / 9000), 1, kApLen - 1);
        for (int j = 0; j < kAp; ++j)
        {
            float* b = apX[c] + j * kApLen; const float z = b[(apW - k) & (kApLen - 1)], w = v - 0.62f * z;
            b[apW] = w; v = z + 0.62f * w;
        }
        return v;
    }

    // ---- le voile : la pluie traverse sa propre reverb, séparée du réseau principal (sinon elle se nourrirait d'elle-même)
    void veil(float* L, float* R, int n)
    {
        static const float am[2][4] = { { 7.13f, 16.71f, 29.37f, 47.91f }, { 8.27f, 14.93f, 31.79f, 44.53f } };
        static const float vm[kLines] = { 29.77f, 34.61f, 39.43f, 45.19f, 51.07f, 56.83f, 62.39f, 69.31f };
        const float T60 = clampf(p.length, 0.9f, 12.0f), hf = clampf(0.25f + 0.6f * p.tone, 0.2f, 0.85f);
        if (T60 != vT || hf != vH || sr != vS)
        {
            vT = T60; vH = hf; vS = sr;
            for (int i = 0; i < kLines; ++i) { vLen[i] = (int)(vm[i] * 0.001f * sr); vLo[i] = mpow(10.0f, -3 * vm[i] * 0.001f / T60); vHi[i] = mpow(10.0f, -3 * vm[i] * 0.001f / (T60 * hf)); }
            for (int c = 0; c < 2; ++c) for (int d = 0; d < 4; ++d) vApD[c][d] = (int)(am[c][d] * 0.001f * sr);
            vIn = msqrt(1 - vLo[4] * vLo[4]); vA = 1 - mpow(2.718282f, -2 * kPi * 4500 / sr);
        }
        for (int s = 0; s < n; ++s)
        {
            float x[2] = { L[s], R[s] };
            for (int c = 0; c < 2; ++c)
            {
                float v = x[c];
                for (int d = 0; d < 4; ++d) { const float z = vAp[c][d].at(vApD[c][d] - 1), w = v - 0.68f * z; vAp[c][d].push(w); v = z + 0.68f * w; }
                x[c] = v * vIn;
            }
            float o[kLines], sum = 0;
            for (int i = 0; i < kLines; ++i)
            {
                const float y = vLine[i].at(vLen[i] - 1); vLp[i] += vA * (y - vLp[i]);
                o[i] = vHi[i] * y + (vLo[i] - vHi[i]) * vLp[i]; sum += o[i];
            }
            sum *= 2.0f / kLines;
            for (int i = 0; i < kLines; ++i) vLine[i].push(o[i] - sum + (i & 1 ? x[1] : x[0]) * ((i >> 1) & 1 ? -0.5f : 0.5f));
            L[s] = (o[0] - o[2] + o[4] - o[6]) * 0.7f; R[s] = (o[1] - o[3] + o[5] - o[7]) * 0.7f;
        }
    }

    // ---- la pluie
    void rainBlock(float* L, float* R, int n)
    {
        for (int s = 0; s < n; ++s) L[s] = R[s] = 0;
        nextDrop -= n / sr;
        int guard = 0;
        while (nextDrop <= 0 && guard++ < 8) { spawn(); nextDrop += interval(); }
        if (nextDrop < 0) nextDrop = 0;

        int active = 0; float weakest = 1e9f; int wi = -1;
        for (int i = 0; i < kDrops; ++i)
        {
            Drop& d = drops[i]; if (!d.on) continue;
            if (!d.dying) { ++active; float a = d.o[0].amp * d.env; if (a < weakest && d.atk >= 1) { weakest = a; wi = i; } }
            const float dgs = d.dying ? 1.0f / (0.02f * sr) : 0;
            if (d.grain)                                                  // fragment de la queue, relu à une autre vitesse
            {
                float dg = d.dieGain;
                for (int s = 0; s < n; ++s)
                {
                    const float u = d.gAge / d.gLen; if (u >= 1) { d.on = false; break; }
                    const float w = 4 * u * (1 - u); dg -= dgs; if (dg < 0) dg = 0;
                    const float v = hist.read(clampf(d.gPos + (n - 1 - s), 1, kHist - 8.0f)) * w * w * d.o[0].amp * dg;
                    L[s] += v * d.gl; R[s] += v * d.gr; d.gAge += 1; d.gPos += d.gStep;
                }
                d.env = 1; d.atk = 1; if (d.dying) { d.dieGain = dg; if (dg <= 0) d.on = false; }
                continue;
            }
            float bend = d.glide; d.glide *= d.glideDec;
            if (d.vib > 0) { d.vibPh += 5.3f * n / sr; d.vibPh -= mfloor(d.vibPh); bend += d.vib * msin(2 * kPi * d.vibPh) * d.atk * (1 / 12.0f); }
            const float f = d.f * mpow(2.0f, bend);
            float nz[kBlock];
            if (d.nMix > 0) for (int s = 0; s < n; ++s) { d.nLp += d.nCo * (rnd() * 2 - 1 - d.nLp); nz[s] = 1 - d.nMix + d.nMix * d.nLp * d.nGain; }
            float peak = 0;
            for (int q = 0; q < d.parts; ++q)
            {
                Osc& o = d.o[q]; const float w = 2 * kPi * f * o.ratio / sr;
                if (d.vib > 0 || d.glide > 0.0005f || d.glide < -0.0005f || d.env == 0) { o.cr = mcos(w); o.ci = msin(w); }
                float re = o.re, im = o.im, a = o.amp, at = d.atk, dg = d.dieGain;
                for (int s = 0; s < n; ++s)
                {
                    float nr = re * o.cr - im * o.ci; im = re * o.ci + im * o.cr; re = nr;
                    if (at >= 1) a *= o.dec; at += d.atkInc; if (at > 1) at = 1;
                    dg -= dgs; if (dg < 0) dg = 0;
                    float v = im * a * (at * at * (3 - 2 * at)) * dg; if (d.nMix > 0) v *= nz[s];
                    L[s] += v * d.gl; R[s] += v * d.gr;
                }
                float mag = 1.5f - 0.5f * (re * re + im * im);         // garde l'oscillateur à l'amplitude 1
                o.re = re * mag; o.im = im * mag; o.amp = a; if (a > peak) peak = a;
            }
            d.env = 1; d.atk = clampf(d.atk + d.atkInc * n, 0, 1);
            if (d.dying) { d.dieGain -= n / (0.02f * sr); if (d.dieGain <= 0) d.on = false; }
            if (peak < 2e-5f) d.on = false;
        }
        activeDrops = active;
        // limiteur lent du bus de pluie : une averse à fond reste musicale au lieu de saturer
        float pw = 0; for (int s = 0; s < n; ++s) pw += L[s] * L[s] + R[s] * R[s];
        rainPow += (pw / (2 * n) - rainPow) * clampf(n / (0.12f * sr), 0, 1);
        const float lvl = msqrt(rainPow); rainGain = lvl > 0.16f ? mpow(0.16f / lvl, 0.85f) : 1.0f;
        if (active > kMaxActive && wi >= 0) drops[wi].dying = true;
        veil(L, R, n);
    }

    float interval()
    {
        const float r = clampf(p.rate, 0.1f, 400); const int pat = iround(p.pattern);
        if (pat == Scatter) { const float u = rnd(); return (0.25f + 1.5f * u * u * u + 0.75f * rnd()) / r; }
        if (pat == Clusters)                                              // rafales de 4 à 11, puis silence
        {
            if (burst > 0) { --burst; return (0.6f + 0.8f * rnd()) / (r * (iround(p.glint) == Fragment ? 3 : 7)); }
            burst = 3 + (int)(rnd() * 8); return (burst + 1) * (0.7f + 0.5f * rnd()) / r;
        }
        return 1 / r;                                                     // Pulse, Climb, Fall : régulier
    }

    void spawn()
    {
        if (numPeaks == 0 || peakMax < 1e-5f) return;
        Drop* d = nullptr; for (auto& x : drops) if (!x.on) { d = &x; break; }
        if (!d) return;
        const int kind = (int)clampf(p.glint + 0.5f, 0, kGlints - 1), pat = iround(p.pattern);
        const GlintDef& G = glintDef(kind);
        float total = 0; for (int i = 0; i < numPeaks; ++i) total += peakW[i];
        float u = rnd() * total; int k = 0; while (k < numPeaks - 1 && (u -= peakW[k]) > 0) ++k;

        const float top = sr * 0.4f < G.hi ? sr * 0.4f : G.hi;
        float f = 0, oct = 0;
        if (pat == Climb || pat == Fall)
        {   // arpège : la prochaine note de l'accord, dans deux octaves autour de Height
            const float lo = clampf(260 * mpow(2.0f, p.height * 3 - 0.5f), G.lo, top / 4), hi = lo * 4; const bool up = pat == Climb;
            float best = 0, wrap = 0; int bk = 0, wk = 0;
            for (int i = 0; i < numPeaks; ++i)
            {
                float x = peakF[i]; while (x >= lo * 2) x *= 0.5f; while (x < lo) x *= 2;
                for (; x < hi; x *= 2)
                {
                    if (up ? (x > arpF * 1.03f && (best == 0 || x < best)) : (x < arpF * 0.97f && x > best)) { best = x; bk = i; }
                    if (wrap == 0 || (up ? x < wrap : x > wrap)) { wrap = x; wk = i; }
                }
            }
            if (best > 0) { f = best; k = bk; } else { f = wrap; k = wk; }
            arpF = f;
        }
        else
        {
            const float up = p.height * 3 + (rnd() - 0.5f) * (pat == Pulse ? 0.6f : 1.3f);   // nombre d'octaves, étalé autour de Height
            oct = mfloor(up + 0.5f); f = peakF[k] * mpow(2.0f, oct);
            while (f < G.lo) f *= 2;
            while (f > top) f *= 0.5f;
        }
        const float rel = peakA[k] / peakMax;
        const float dMul = clampf(p.decay * G.decMul, 0.004f, 20);
        const float overlap = clampf(p.rate * (dMul * 0.35f + 0.5f * (G.atkMs * 0.001f + G.atkFrac * dMul)), 0, (float)kMaxActive);
        float a = peakMax * mpow(rel, 0.55f) * mpow(700.0f / (f + 200), 0.22f) * (pat == Scatter || pat == Clusters ? 0.35f + 0.65f * rnd() : 0.8f + 0.2f * rnd());
        a *= 11.0f / msqrt(1 + 0.6f * overlap) * G.gain;
        const float dcy = clampf(dMul * (0.7f + 0.6f * rnd()) * mpow(1500.0f / (f + 300), 0.18f), 0.004f, 20);
        const float pan = (rnd() * 2 - 1) * 0.95f, ang = (pan + 1) * kPi * 0.25f;

        *d = Drop{}; d->on = true; d->f = f; d->env = 0; d->dieGain = 1;
        d->gl = mcos(ang) * 1.2f; d->gr = msin(ang) * 1.2f;
        if (kind == Fragment)
        {
            d->grain = true; const bool rev = p.gravity < 0 && rnd() < -p.gravity;
            float speed = f / peakF[k]; while (speed > 2.01f) speed *= 0.5f; while (speed < 0.49f) speed *= 2;   // une octave au plus : au-delà, voix de dessin animé et repliement
            f = peakF[k] * speed;
            d->gLen = clampf(dcy * 0.45f, 0.25f, 0.7f) * sr; if (d->gLen * (speed + 1) > kHist * 0.9f) d->gLen = kHist * 0.9f / (speed + 1);
            d->gStep = rev ? 1 + speed : 1 - speed;                       // variation du retard à chaque échantillon
            d->gPos = (rev || speed < 1 ? 8 : d->gLen * (speed - 1) + 8) + rnd() * 0.04f * sr;
            const float ov = clampf(p.rate * d->gLen / sr, 0, 64);
            d->o[0].amp = (4.2f + 1.0f * p.facets) / msqrt(1 + ov) * (0.6f + 0.4f * rnd()) * mpow(speed, 0.15f);
            d->atk = 1; d->parts = 0;
            a = clampf(peakMax * 6, 0, 1);
            emit(f, a, pan, d->gLen / sr); return;
        }
        d->glide = p.gravity * (0.5f + 0.5f * rnd()) * 0.75f + G.glide * (0.5f + 0.7f * rnd());   // gravity > 0 : tombe sur la note ; < 0 : y monte
        d->glideDec = mpow(2.718282f, -(float)kBlock / sr / (kind == Water ? clampf(dcy * 0.3f, 0.01f, 0.2f) : clampf(dcy * 0.12f, 0.015f, 0.18f)));
        d->atkInc = 1.0f / ((clampf(G.atkMs * 0.001f + G.atkFrac * dcy, 0.0001f, 4)) * sr);
        d->vib = G.vib; d->vibPh = rnd();
        if (G.noise > 0) { d->nMix = G.noise; const float bw = clampf(G.noiseBw, 1, sr * 0.2f); d->nCo = 1 - mpow(2.718282f, -2 * kPi * bw / sr); d->nGain = 1.7f / msqrt(d->nCo / (2 - d->nCo)) * 0.6f; }
        d->parts = 0;
        for (int q = 0; q < G.parts; ++q)
        {
            const float fq = f * G.ratio[q]; float qa = G.amp[q];
            if (q > 0) { if (p.facets < 0.01f || fq > sr * 0.42f) continue; qa *= p.facets; }
            if (kind == Choir)                                            // formants d'un "ah" : 650, 1080 et 2600 Hz
            {
                auto fm = [fq](float c, float w){ const float x = (fq - c) / w; return 1 / (1 + x * x); };
                qa = (q == 0 ? 0.55f : 0.3f + 1.4f * p.facets) * (0.25f / (q + 1) + fm(650, 140) + 0.7f * fm(1080, 160) + 0.35f * fm(2600, 300));
            }
            const float ph = q == 0 && kind != Air && kind != Choir ? 0 : rnd() * 2 * kPi;
            d->o[d->parts++] = Osc{ mcos(ph), msin(ph), 1, 0, a * qa, mpow(0.001f, 1.0f / (dcy * G.dec[q] * sr)), G.ratio[q] };
        }
        emit(f, a, pan, dcy);
    }
    void emit(float f, float a, float pan, float dcy)
    {
        events[eventCount & (kEvents - 1)] = DropEvent{ f, a * p.rain, pan, dcy };
        eventCount = eventCount + 1;
    }

    void analyse()
    {
        const int N = fftN;
        for (int i = 0; i < N; ++i) { re[rev[i]] = ring[(ringW - N + i) & (kMaxFFT - 1)] * window[i]; }
        for (int i = 0; i < N; ++i) im[i] = 0;
        for (int size = 2; size <= N; size <<= 1)
        {
            const int h = size >> 1, st = N / size;
            for (int b = 0; b < N; b += size)
                for (int j = 0, t = 0; j < h; ++j, t += st)
                {
                    const int a = b + j, c = a + h;
                    float xr = re[c] * twc[t] - im[c] * tws[t], xi = re[c] * tws[t] + im[c] * twc[t];
                    re[c] = re[a] - xr; im[c] = im[a] - xi; re[a] += xr; im[a] += xi;
                }
        }
        const float bin = sr / N, scale = 4.0f / N;
        const int lo = (int)(90 / bin), hi = (int)(8000 / bin);
        float mx = 0;
        for (int i = lo - 2; i <= hi + 2; ++i) { mag[i] = msqrt(re[i] * re[i] + im[i] * im[i]) * scale; if (mag[i] > mx) mx = mag[i]; }
        // Density : au minimum seuls les pics les plus forts passent, au maximum presque tout le spectre
        const float floorA = mx * mpow(10.0f, -(4 + 52 * p.density) / 20);
        const int want = 1 + (int)(p.density * p.density * (kPeaks - 1) + 3 * p.density);
        int n = 0;
        for (int i = lo; i <= hi; ++i)
        {
            const float m = mag[i];
            if (m < floorA || m < 1e-5f || m <= mag[i - 1] || m < mag[i + 1] || m <= mag[i - 2] || m < mag[i + 2]) continue;
            // interpolation parabolique (magnitude^0,25 ~ logarithme pour une fenêtre de Hann)
            auto q = [](float v){ return msqrt(msqrt(v)); };
            float a = q(mag[i - 1]), b = q(m), c = q(mag[i + 1]), den = a - 2 * b + c;
            float off = den != 0 ? clampf(0.5f * (a - c) / den, -0.5f, 0.5f) : 0;
            int at = n;
            if (n < want) ++n; else { at = 0; for (int j = 1; j < n; ++j) if (peakA[j] < peakA[at]) at = j; if (peakA[at] >= m) continue; }
            peakA[at] = m; peakF[at] = (i + off) * bin;
        }
        const float gam = 1.3f - 1.1f * p.density;
        for (int i = 0; i < n; ++i) peakW[i] = mpow(peakA[i] / mx, gam);
        numPeaks = n; peakMax = mx;
    }

    Line<16384> vAp[2][4]; Line<16384> vLine[kLines]; float vLp[kLines], vLo[kLines], vHi[kLines], vIn = 1, vA = 1, vT = -1, vH = -1, vS = -1; int vLen[kLines], vApD[2][4];
    Params p; float sr = 48000; bool snap = true;
    static constexpr int kLineLen = 131072, kHist = 262144, kTaps = 56, kAp = 48, kApLen = 32;
    Line<kLineLen> line[kLines]; Line<262144> pre[2]; Line<kHist> hist;
    int space = 0, apW = 0, burst = 0, cBaseSpace = -1; float swap = 1, env = 0, sDuck = 1, arpF = 0;
    float bT[2][kTaps], bG[2][kTaps], apX[2][kAp * kApLen]; Line<32768> pitch[2]; Line<4096> diff[2][4];
    float len[kLines], lp[kLines], fb[kLines], lfo[kLines], gLo[kLines], gHi[kLines], cBase[kLines];
    float cBaseSize = -1, cBaseSr = -1, cLen = -1, cTone = -1, cSize = -1;
    float hLp[2], hp1[2], hp2[2], tl[2], shim[2], shHp[2];
    float sMix = 0, sIn = 0, sShim = 0, sRain = 0, sWidth = 1, sFrz = 0, sLev = 1, sPre = 0, phase = 0, energy = 0, safety = 1;
    unsigned seed = 20261231u;
    Drop drops[kDrops]; float nextDrop = 0, rainPow = 0, rainGain = 1, rainPk = 0;
    int fftN = 4096, hop = 1024, hopCount = 0, ringW = 0, numPeaks = 0; float peakMax = 0;
    float ring[kMaxFFT], window[kMaxFFT], re[kMaxFFT], im[kMaxFFT], mag[kMaxFFT / 2 + 8], twc[kMaxFFT / 2], tws[kMaxFFT / 2];
    int rev[kMaxFFT];
    float peakF[kPeaks], peakA[kPeaks], peakW[kPeaks];
};
} // namespace dr
