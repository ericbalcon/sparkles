// diamondRain 2 : une reverb, et un shimmer. Aucune note n'est jouée : tout ce qui sort vient du son d'entrée, réfléchi.
// Le shimmer transpose la queue déjà diffuse, puis la renvoie dans le diffuseur : il monte avec elle, sans attaque propre.
//   entrée -> coupe-bas -> pré-délai -> premières réflexions (géométrie propre à l'espace)
//                                    -> diffuseur 16 voies, 4 étages -> réseau de 16 retards (Hadamard, 3 bandes) -> queue
// Aucune allocation ni verrou dans process(). L'objet est gros (~10 Mo) : le créer sur le tas.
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
constexpr float kInfLength = 29.9f;
struct Params
{
    float length = 2.4f;    // 0.2..30 s, durée de la queue au médium (RT60), butée = infini
    float tone = 0.6f;      // 0..1 : durée et ouverture des aigus
    float bass = 0.5f;      // 0..1 : durée du grave, 0,5x à 1,5x
    float size = 1.0f;      // 0.5..1.5
    float predelay = 0.0f;  // 0..250 ms, ajouté à celui de l'espace
    float distance = 0.5f;  // 0..1 : près (premières réflexions) -> loin (queue)
    float motion = 0.3f;    // 0..1 : mouvement très lent de la queue, au plus ~2 centièmes de demi-ton
    float width = 1.0f, mix = 0.25f, freeze = 0.0f, level = 0.0f, lowcut = 60.0f, duck = 0.0f;
    float shimmer = 0.0f;   // 0..1
    float pitch = 12.0f;    // -12..24 demi-tons
    float space = 3;        // 0 Studio 1 Chamber 2 Plate 3 Hall 4 Church 5 Cathedral
};
enum Space { Studio, Chamber, PlateR, HallR, Church, Cathedral, kSpaces };
struct SpaceDef { float lo, hi, diff, pre, early, late, xLo, xHi, hf, lf, open, gain; float tap[8]; };
inline const SpaceDef& spaceDef(int i)
{   // retards du réseau, diffuseur (ms), pré-délai, niveaux, coupures, durée relative aigu / grave, ouverture (Hz), réflexions (ms)
    static const SpaceDef d[kSpaces] = {
        {  9.1f,  31.0f,  14,  0, 1.00f, .80f, 220, 3600, .62f, .85f, 11000, 1, { 2.3f,  4.1f,  5.9f,  7.7f, 10.9f, 13.7f, 17.3f, 21.1f } },
        { 15.7f,  53.0f,  26,  2, .70f, .95f, 250, 5200, .80f, 1.0f, 14000, 1, { 4.3f,  6.1f,  8.9f, 12.1f, 15.1f, 19.9f, 24.7f, 31.3f } },
        { 12.3f,  47.0f,  11,  0, .00f, 1.0f, 300, 7500, .95f, .70f, 17000, 1, { 1, 1, 1, 1, 1, 1, 1, 1 } },
        { 31.7f,  97.0f,  58, 12, .55f, 1.0f, 200, 4200, .66f, 1.15f, 12500, 1, { 9.7f, 14.9f, 21.1f, 27.7f, 35.3f, 43.1f, 53.9f, 67.1f } },
        { 41.3f, 127.0f,  84, 18, .45f, 1.0f, 180, 3200, .52f, 1.0f,  8500, 1, { 15.1f, 23.3f, 31.9f, 43.7f, 57.1f, 69.7f, 83.9f, 101.3f } },
        { 53.9f, 167.0f, 140, 28, .22f, 1.0f, 160, 2600, .45f, 1.3f,  7200, 1, { 27.1f, 41.9f, 58.3f, 74.9f, 93.1f, 113.9f, 139.3f, 167.9f } } };
    return d[i < 0 ? 0 : (i >= kSpaces ? kSpaces - 1 : i)];
}
template <int N> struct Line
{
    float b[N]; int w = 0;
    void clear(){ for (int i = 0; i < N; ++i) b[i] = 0; w = 0; }
    void push(float x){ b[w] = x; w = (w + 1) & (N - 1); }
    float at(int d) const { return b[(w - 1 - d) & (N - 1)]; }
    float read(float d) const
    {
        int i = (int)d; float f = d - (float)i; if (f < 1e-6f) return at(i);
        float ym = at(i - 1 < 0 ? 0 : i - 1), y0 = at(i), y1 = at(i + 1), y2 = at(i + 2);
        float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2 * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
        return ((c3 * f + c2) * f + c1) * f + y0;
    }
};
inline float clampf(float x, float a, float b){ return x < a ? a : (x > b ? b : x); }
inline float absf(float x){ return x < 0 ? -x : x; }

class Reverb
{
public:
    static constexpr int kN = 16, kStages = 4, kBlock = 32;
    void prepare(double rate){ sr = (float)rate; reset(); }
    void setParams(const Params& q){ p = q; }
    float tailLevel = 0;
    void reset()
    {
        for (auto& l : line) l.clear(); for (auto& s : dif) for (auto& l : s) l.clear(); for (auto& l : pre) l.clear();
        for (int i = 0; i < kN; ++i) { zl[i] = zh[i] = 0; lfo[i] = (float)((i * 7) % kN) / kN; }
        for (int c = 0; c < 2; ++c) h1[c] = h2[c] = t1[c] = t2[c] = 0;
        for (auto& b : sh) b.clear(); for (int i = 0; i < kG; ++i) { gp[i] = (float)i / kG; gd[i] = 0; }
        for (int c = 0; c < 2; ++c) for (auto& z : sz[c]) z = 0; shEnv = 0;
        env = 0; sDuck = 1; snap = true; swap = 1; space = (int)(p.space + 0.5f); layout();
    }
    void process(const float* iL, const float* iR, float* oL, float* oR, int n)
    { while (n > 0) { int m = n < kBlock ? n : kBlock; block(iL, iR, oL, oR, m); iL += m; iR += m; oL += m; oR += m; n -= m; } }
private:
    void layout()       // longueurs propres à l'espace : réparties au hasard (graine fixe) dans des cases égales, donc sans multiples entre elles
    {
        const SpaceDef& d = spaceDef(space); unsigned q = 7919u + 31u * space; auto u = [&q]{ q = q * 1664525u + 1013904223u; return (float)(q >> 8) / 16777216.0f; };
        int ord[kN]; for (int i = 0; i < kN; ++i) ord[i] = i; for (int i = kN - 1; i > 0; --i) { int j = (int)(u() * (i + 1)); int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
        for (int i = 0; i < kN; ++i) base[i] = d.lo * mpow(d.hi / d.lo, (ord[i] + 0.15f + 0.7f * u()) / kN);
        float T = d.diff * 0.53f;
        for (int s = 0; s < kStages; ++s, T *= 0.55f) for (int i = 0; i < kN; ++i) { dms[s][i] = T * (i + 0.1f + 0.8f * u()) / kN; sg[s][i] = u() < 0.5f ? -1.0f : 1.0f; }
        for (int s = 0; s < kStages; ++s) for (int i = kN - 1; i > 0; --i) { int j = (int)(u() * (i + 1)); float t = dms[s][i]; dms[s][i] = dms[s][j]; dms[s][j] = t; }
        for (int c = 0; c < 2; ++c) for (int t = 0; t < 8; ++t) { eT[c][t] = d.tap[t] * (0.93f + 0.14f * u()); eG[c][t] = (u() < 0.4f ? -1.0f : 1.0f) * mpow(1 + d.tap[t] / (d.tap[0] + 6), -0.9f); eX[c][t] = 0.15f + 0.5f * u(); }
        float e = 0; for (int t = 0; t < 8; ++t) e += eG[0][t] * eG[0][t]; for (auto& c : eG) for (auto& g : c) g /= msqrt(e);
        cLen = -1;
    }
    static void hadamard(float* x)
    { for (int h = 1; h < kN; h <<= 1) for (int i = 0; i < kN; i += h * 2) for (int j = i; j < i + h; ++j) { const float a = x[j], b = x[j + h]; x[j] = a + b; x[j + h] = a - b; } for (int i = 0; i < kN; ++i) x[i] *= 0.25f; }
    static float softClip(float x){ const float a = absf(x); if (a <= 0.9f) return x; const float t = (a - 0.9f) * 10, y = 0.9f + 0.1f * t / (1 + t); return x < 0 ? -y : y; }
    float co(float f) const { return 1 - mpow(2.718282f, -2 * kPi * clampf(f, 5, sr * 0.45f) / sr); }

    void block(const float* iL, const float* iR, float* oL, float* oR, int n)
    {
        const float inv = 1.0f / n, oSwap = swap;
        if ((int)(p.space + 0.5f) != space) { swap -= n / (0.015f * sr); if (swap <= 0) { swap = 0; if (oSwap <= 0) { space = (int)(p.space + 0.5f); for (auto& l : line) l.clear(); for (auto& s : dif) for (auto& l : s) l.clear(); for (int i = 0; i < kN; ++i) zl[i] = zh[i] = 0; layout(); } } }
        else swap = clampf(swap + n / (0.015f * sr), 0, 1);
        const SpaceDef& d = spaceDef(space); const bool inf = p.length >= kInfLength, frz = p.freeze > 0.5f;
        if (snap) sSize = p.size;
        if (cLen != p.length || cTone != p.tone || cBass != p.bass || absf(cSize - sSize) > 1e-4f)
        {
            const float rt = inf ? 1e6f : p.length, hf = inf ? 1.0f : clampf(d.hf * (0.25f + 1.25f * p.tone), 0.08f, 1.0f), lf = inf ? 1.0f : d.lf * (0.5f + p.bass); float m = 0;
            for (int i = 0; i < kN; ++i) { const float T = base[i] * sSize * 0.001f; gM[i] = mpow(10.0f, -3 * T / rt); gH[i] = mpow(10.0f, -3 * T / (rt * hf)); gL[i] = mpow(10.0f, -3 * T / (rt * lf)); m += gM[i]; }
            m = clampf(m / kN, 0, 0.985f); norm = mpow(1 - m * m, 0.42f); cLen = p.length; cTone = p.tone; cBass = p.bass; cSize = sSize;
        }
        sSize += (p.size - sSize) * (snap ? 1 : clampf(n / (0.4f * sr), 0, 1));
        const float k = snap ? 1.0f : 0.06f; auto sm = [k](float& s, float t){ const float o = s; s += (t - s) * k; return k >= 1 ? s : o; };
        const float eq = mcos(p.distance * kPi * 0.5f) * 1.414f, lq = msin(p.distance * kPi * 0.5f) * 1.414f;
        const float oMix = sm(sMix, p.mix), oIn = sm(sIn, frz ? 0.0f : norm), oW = sm(sW, p.width), oLev = sm(sLev, mpow(10.0f, p.level / 20) * d.gain * 1.0f), oE = sm(sE, frz ? 0.0f : d.early * eq), oLt = sm(sLt, d.late * lq), oF = sm(sF, frz ? 1.0f : 0.0f); (void)oF;
        const float oS = sm(sS, frz || p.shimmer <= 0 ? 0.0f : p.shimmer); const bool shOn = oS > 1e-5f || sS > 1e-5f; const float ratio = mpow(2.0f, p.pitch / 12), gl0 = 0.19f * sr, gInc = 1 / gl0, aSh = co(260), aSl = co(5200), aSe = co(3);
        const float aL = co(d.xLo), aH = co(d.xHi), aC = co(p.lowcut), aT = co(d.open * mpow(2.0f, 2.4f * (p.tone - 0.6f)));
        const float pt = (p.predelay + d.pre) * 0.001f * sr; if (snap) sPre = pt; const float pk = snap ? 1.0f : 1 - mpow(2.718282f, -1 / (0.15f * sr));
        float md[kN], ms[kN]; const float dep = 0.00030f * sr * p.motion * (1 - sF);
        for (int i = 0; i < kN; ++i) { const float a = dep * (1 + msin(2 * kPi * lfo[i])); lfo[i] += (0.11f + 0.047f * i) * n / sr; lfo[i] -= mfloor(lfo[i]); md[i] = a + base[i] * sSize * 0.001f * sr; ms[i] = (dep * (1 + msin(2 * kPi * lfo[i])) - a) * inv; }
        int dl[kStages][kN], et[2][8]; for (int s = 0; s < kStages; ++s) for (int i = 0; i < kN; ++i) dl[s][i] = (int)(dms[s][i] * 0.001f * sr);
        for (int c = 0; c < 2; ++c) for (int t = 0; t < 8; ++t) et[c][t] = (int)(eT[c][t] * 0.001f * sr);
        float pkIn = 0, pw = 0; for (int s = 0; s < n; ++s) { const float a = absf(iL[s]) + absf(iR[s]); if (a > pkIn) pkIn = a; }
        env += (pkIn - env) * clampf(n / ((pkIn > env ? 0.006f : 0.25f) * sr), 0, 1); const float oD = sDuck; sDuck = 1 / (1 + p.duck * p.duck * env * 9);
        for (int s = 0; s < n; ++s)
        {
            const float t = (s + 1) * inv; auto lp = [t](float a, float b){ return a + (b - a) * t; };
            const float in[2] = { iL[s], iR[s] }; float x[2]; sPre += (pt - sPre) * pk;
            for (int c = 0; c < 2; ++c) { h1[c] += aC * (in[c] - h1[c]); float v = in[c] - h1[c]; h2[c] += aC * (v - h2[c]); pre[c].push(v - h2[c]); x[c] = pre[c].read(sPre); }
            float e[2] = { 0, 0 };
            if (d.early > 0) for (int c = 0; c < 2; ++c) for (int q = 0; q < 8; ++q) { const int D = (int)sPre + et[c][q]; e[c] += eG[c][q] * ((1 - eX[c][q]) * pre[c].at(D) + eX[c][q] * pre[1 - c].at(D)); }
            float v[kN]; for (int i = 0; i < kN; ++i) v[i] = x[i & 1] * 0.5f;
            if (shOn)       // 4 grains de 190 ms qui se recouvrent, départs tirés au sort ; l'oreille n'entend que la queue, une octave plus haut
            {
                float y[2] = { 0, 0 };
                for (int g = 0; g < kG; ++g)
                {
                    gp[g] += gInc; if (gp[g] >= 1) { gp[g] -= 1; rng = rng * 1664525u + 1013904223u; gd[g] = 8 + (ratio > 1 ? (ratio - 1) * gl0 : 0) + (float)(rng >> 8) / 16777216.0f * 0.05f * sr; gw[g] = 1; }
                    const float D = gd[g] - (ratio - 1) * gp[g] * gl0, w = gw[g] * 0.5f * (1 - mcos(2 * kPi * gp[g]));
                    if (gw[g] > 0) { y[0] += w * sh[g & 1].read(D); y[1] += w * sh[1 - (g & 1)].read(D); }
                }
                const float a = absf(y[0]) + absf(y[1]); shEnv += aSe * (a - shEnv); const float lim = shEnv > 0.35f ? 0.35f / shEnv : 1.0f;
                for (int c = 0; c < 2; ++c) { float* z = sz[c]; z[0] += aSh * (y[c] - z[0]); float u = y[c] - z[0]; z[1] += aSl * (u - z[1]); z[2] += aSl * (z[1] - z[2]); y[c] = z[2] * lim * lp(oS, sS) * 0.8f; }
                for (int i = 0; i < kN; ++i) v[i] += y[i & 1] * 0.5f;
            }
            for (int q = 0; q < kStages; ++q) { for (int i = 0; i < kN; ++i) { dif[q][i].push(v[i] * sg[q][i]); v[i] = dif[q][i].at(dl[q][i]); } hadamard(v); }
            const float gi = lp(oIn, sIn), f = sF; float o[kN];
            for (int i = 0; i < kN; ++i)
            {
                const float y = line[i].read(md[i] + ms[i] * s - 1); zl[i] += aL * (y - zl[i]); zh[i] += aH * (y - zh[i]);
                const float w = gL[i] * zl[i] + gM[i] * (zh[i] - zl[i]) + gH[i] * (y - zh[i]); o[i] = w + (y - w) * f;
            }
            float l = 0, r = 0; for (int i = 0; i < kN; i += 2) { const float g = (i >> 1) & 1 ? -1.0f : 1.0f; l += g * o[i]; r += g * o[i + 1]; }
            sh[0].push(l * 0.55f); sh[1].push(r * 0.55f);
            hadamard(o); for (int i = 0; i < kN; ++i) line[i].push(o[i] + v[i] * gi);
            const float sw = lp(oSwap, swap), ge = lp(oE, sE) * 0.5f, gl = lp(oLt, sLt) * 0.55f; l = (l * gl + e[0] * ge) * sw; r = (r * gl + e[1] * ge) * sw;
            t1[0] += aT * (l - t1[0]); t2[0] += aT * (t1[0] - t2[0]); t1[1] += aT * (r - t1[1]); t2[1] += aT * (t1[1] - t2[1]); l = t2[0]; r = t2[1]; pw += l * l + r * r;
            const float mid = 0.5f * (l + r), sd = 0.5f * (l - r) * lp(oW, sW), g = lp(oLev, sLev) * lp(oD, sDuck); l = softClip((mid + sd) * g); r = softClip((mid - sd) * g);
            const float m = lp(oMix, sMix), dry = m < 0.5f ? 1.0f : 2 * (1 - m), wet = m < 0.5f ? 2 * m : 1.0f;
            oL[s] = in[0] * dry + l * wet; oR[s] = in[1] * dry + r * wet;
        }
        tailLevel += (msqrt(pw * inv * 0.5f) - tailLevel) * 0.02f; snap = false;
    }
    Params p; float sr = 48000; bool snap = true; int space = 3;
    static constexpr int kG = 4; Line<65536> sh[2]; float gp[kG], gd[kG], gw[kG] = { 0, 0, 0, 0 }, sz[2][3], shEnv = 0, sS = 0; unsigned rng = 12345u;
    Line<65536> line[kN]; Line<32768> dif[kStages][kN]; Line<131072> pre[2];
    float base[kN], dms[kStages][kN], sg[kStages][kN], eT[2][8], eG[2][8], eX[2][8], gL[kN], gM[kN], gH[kN], zl[kN], zh[kN], lfo[kN], h1[2], h2[2], t1[2], t2[2];
    float cLen = -1, cTone = -1, cBass = -1, cSize = -1, norm = 1, sSize = 1, sMix = 0, sIn = 0, sW = 1, sLev = 1, sE = 0, sLt = 0, sF = 0, sPre = 0, env = 0, sDuck = 1, swap = 1;
};
} // namespace dr
