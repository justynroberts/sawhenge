// Sawhenge DSP blocks: saw swarm, filter models, envelope, delay, reverb. JUCE-free.
#pragma once
#include "Params.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace sawhenge {

constexpr float kPi = 3.14159265358979f;
constexpr int kMaxMain = 1024;
constexpr int kMaxSaws = 2048;          // main + low octave + high octave
constexpr int kSawBuf = kMaxSaws + 8;   // padded so the 4-wide loop can overrun safely

inline float fastTanh(float x)
{
    x = std::max(-3.0f, std::min(3.0f, x));
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float softLimit(float x)
{
    const float a = std::fabs(x);
    if (a <= 0.75f) return x;
    const float y = 0.75f + 0.25f * fastTanh((a - 0.75f) * 4.0f);
    return x < 0 ? -y : y;
}

inline uint32_t hash32(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
inline float hash01(uint32_t x) { return (float) (hash32(x) >> 8) * (1.0f / 16777216.0f); }

struct Rng {
    uint32_t s = 0x12345678u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bipolar() { return next() * 2.0f - 1.0f; }
};

// ------------------------------------------------------------------ swarm layout
// Where every saw sits: detune position, octave, stereo gains. Shared by all voices and by the UI.
struct SwarmTable {
    alignas(16) float pos[kSawBuf];   // detune position, -1..1
    alignas(16) float oct[kSawBuf];   // frequency multiple of the layer
    alignas(16) float gL[kSawBuf];
    alignas(16) float gR[kSawBuf];
    float weight[kSawBuf];            // pre-pan weight, for drawing
    int nMain = 0, nLow = 0, nHigh = 0, total = 0, total4 = 0;

    SwarmTable() { clear(); }
    void clear()
    {
        for (int i = 0; i < kSawBuf; ++i) { pos[i] = 0; oct[i] = 1; gL[i] = gR[i] = 0; weight[i] = 0; }
    }

    void fill(int start, int cnt, float octMul, float level, int shape, float focus, float width, uint32_t seed)
    {
        double sumW2 = 0;
        for (int j = 0; j < cnt; ++j) {
            const int i = start + j;
            const float u = cnt > 1 ? (2.0f * (float) j / (float) (cnt - 1) - 1.0f) : 0.0f;
            const float h1 = hash01(seed + (uint32_t) j * 3u), h2 = hash01(seed + (uint32_t) j * 3u + 1u),
                        h3 = hash01(seed + (uint32_t) j * 3u + 2u);
            float p = 0;
            if (cnt > 1) {
                if (shape == 0)      p = (u < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(u), 1.55f) * (1.0f + 0.04f * (h1 - 0.5f));
                else if (shape == 1) p = u + (cnt > 2 ? (h1 - 0.5f) * 0.6f / (float) (cnt - 1) : 0.0f);
                else                 p = (h1 + h2 + h3) * (2.0f / 3.0f) - 1.0f;
            }
            p = std::max(-1.0f, std::min(1.0f, p));
            pos[i] = p;
            oct[i] = octMul;
            const float w = std::exp(-6.0f * focus * p * p);
            weight[i] = w;
            sumW2 += (double) w * w;
        }
        const float norm = cnt > 0 ? level / (float) std::sqrt(sumW2) : 0.0f;
        for (int j = 0; j < cnt; ++j) {
            const int i = start + j;
            float pan = 0;
            if (cnt > 1) pan = ((j & 1) ? 1.0f : -1.0f) * width * (0.35f + 0.65f * hash01(seed + 7919u + (uint32_t) j));
            gL[i] = weight[i] * norm * std::sqrt(0.5f * (1.0f - pan));
            gR[i] = weight[i] * norm * std::sqrt(0.5f * (1.0f + pan));
            weight[i] *= level;
        }
    }

    void layout(int n, int shape, float focus, float width, float low, float high)
    {
        n = std::max(1, std::min(kMaxMain, n));
        nMain = n;
        nLow = low > 0.0005f ? std::max(1, n / 2) : 0;
        nHigh = high > 0.0005f ? std::max(1, n / 2) : 0;
        const int oldTotal4 = total4;
        total = nMain + nLow + nHigh;
        total4 = (total + 3) & ~3;
        fill(0, nMain, 1.0f, 1.0f, shape, focus, width, 1000u);
        fill(nMain, nLow, 0.5f, low, shape, focus, width, 500000u);
        fill(nMain + nLow, nHigh, 2.0f, high, shape, focus, width, 900000u);
        for (int i = total; i < std::max(total4, oldTotal4); ++i) { pos[i] = 0; oct[i] = 1; gL[i] = gR[i] = 0; weight[i] = 0; }
    }
};

// Eco halves the stack above 16 saws. Level is normalised, so it gets thinner, not quieter.
inline int effectiveCount(int count, bool eco) { return (eco && count > 16) ? std::max(16, count / 2) : count; }

inline float detuneScale(float detune) // detune 0..1 -> fractional frequency offset at pos = 1
{
    const float cents = 120.0f * detune * detune;
    return std::pow(2.0f, cents / 1200.0f) - 1.0f;
}

// ------------------------------------------------------------------ saw kernel
// Band-limited (polyBLEP) saws. The phase is a 32-bit integer read as a signed value, so it is the saw
// itself and wraps for free. edge is half of 1 / increment: it scales the distance to the step.
inline uint32_t phaseFromUnit(float p) { return (uint32_t) ((double) p * 4294967296.0) + 0x80000000u; }

#if defined(__GNUC__) || defined(__clang__)
typedef float v4f __attribute__((vector_size(16), may_alias, aligned(4)));
typedef int32_t v4i __attribute__((vector_size(16), may_alias, aligned(4)));
typedef uint32_t v4u __attribute__((vector_size(16), may_alias, aligned(4)));
inline v4f splat(float x) { return v4f { x, x, x, x }; }

// 4 * W saws stay in registers for the whole control tick, so memory is only touched at its ends.
template <int W>
inline void renderSawGroup(uint32_t* phase, const uint32_t* inc, const float* edge, const float* gL, const float* gR,
                           v4f* aL, v4f* aR, int ns)
{
    const v4f zero = splat(0.0f), one = splat(1.0f), scale = splat(1.0f / 2147483648.0f);
    const int32_t top = (int32_t) 0x80000000u;
    const v4i sign = { top, top, top, top };
    v4u p[W], d[W];
    v4f e[W], l[W], r[W];
    for (int k = 0; k < W; ++k) {
        p[k] = *(const v4u*) (phase + 4 * k); d[k] = *(const v4u*) (inc + 4 * k);
        e[k] = *(const v4f*) (edge + 4 * k); l[k] = *(const v4f*) (gL + 4 * k); r[k] = *(const v4f*) (gR + 4 * k);
    }
    for (int n = 0; n < ns; ++n) {
        v4f sl = aL[n], sr = aR[n];
        for (int k = 0; k < W; ++k) {
            p[k] += d[k];
            const v4f x = __builtin_convertvector((v4i) p[k], v4f) * scale;
            const v4f mag = (v4f) ((v4i) x & ~sign);
            v4f c = one - (one - mag) * e[k];
            c = (c > zero) ? c : zero;
            const v4f fix = c * c;
            const v4f s = x - (v4f) ((v4i) fix | ((v4i) x & sign));
            sl += s * l[k];
            sr += s * r[k];
        }
        aL[n] = sl; aR[n] = sr;
    }
    for (int k = 0; k < W; ++k) *(v4u*) (phase + 4 * k) = p[k];
}

// ns is at most 16, one control tick
inline void renderSaws(uint32_t* phase, const uint32_t* inc, const float* edge, const float* gL, const float* gR,
                       int total4, float* outL, float* outR, int ns)
{
#if defined(__aarch64__)
    constexpr int W = 4; // 32 vector registers
#else
    constexpr int W = 2; // 16
#endif
    v4f aL[16], aR[16];
    for (int n = 0; n < ns; ++n) aL[n] = aR[n] = splat(0.0f);
    int i = 0;
    for (; i + 4 * W <= total4; i += 4 * W) renderSawGroup<W>(phase + i, inc + i, edge + i, gL + i, gR + i, aL, aR, ns);
    for (; i < total4; i += 4) renderSawGroup<1>(phase + i, inc + i, edge + i, gL + i, gR + i, aL, aR, ns);
    for (int n = 0; n < ns; ++n) {
        outL[n] = aL[n][0] + aL[n][1] + aL[n][2] + aL[n][3];
        outR[n] = aR[n][0] + aR[n][1] + aR[n][2] + aR[n][3];
    }
}

inline void computeIncs(uint32_t* inc, float* edge, const float* dr, const float* pos, const float* oct,
                        float base, float dScale, int total4)
{
    const v4f one = splat(1.0f), half = splat(0.5f), vb = splat(base), vd = splat(dScale), full = splat(4294967296.0f);
    for (int i = 0; i < total4; i += 4) {
        const v4f x = vb * *(const v4f*) (oct + i) * (one + *(const v4f*) (pos + i) * vd + *(const v4f*) (dr + i));
        *(v4i*) (inc + i) = __builtin_convertvector(x * full, v4i); // x stays under one half, so this fits
        *(v4f*) (edge + i) = half / x;
    }
}
#else
inline void renderSaws(uint32_t* phase, const uint32_t* inc, const float* edge, const float* gL, const float* gR,
                       int total4, float* outL, float* outR, int ns)
{
    for (int n = 0; n < ns; ++n) {
        float aL = 0, aR = 0;
        for (int i = 0; i < total4; ++i) {
            phase[i] += inc[i];
            const float x = (float) (int32_t) phase[i] * (1.0f / 2147483648.0f);
            const float c = std::max(0.0f, 1.0f - (1.0f - std::fabs(x)) * edge[i]);
            const float s = x < 0 ? x + c * c : x - c * c;
            aL += s * gL[i]; aR += s * gR[i];
        }
        outL[n] = aL; outR[n] = aR;
    }
}
inline void computeIncs(uint32_t* inc, float* edge, const float* dr, const float* pos, const float* oct,
                        float base, float dScale, int total4)
{
    for (int i = 0; i < total4; ++i) {
        const float x = base * oct[i] * (1.0f + pos[i] * dScale + dr[i]);
        inc[i] = (uint32_t) (x * 4294967296.0f); edge[i] = 0.5f / x;
    }
}
#endif

// ------------------------------------------------------------------ filters
// Five models behind one interface. Ladder, State and Scream run twice per sample for stability
// and tuning near the top; Comb and Vowel run once.
struct Filter {
    struct Ch {
        float s[4] = { 0, 0, 0, 0 };
        float ic1 = 0, ic2 = 0, xPrev = 0;
        float f1[3] = { 0, 0, 0 }, f2[3] = { 0, 0, 0 };
        float damp = 0;
        std::vector<float> buf;
        int w = 0;
    } ch[2];

    int type = fOff;
    bool twice = true; // two passes per sample; Eco runs one
    float sr = 48000;
    float g = 0, G = 0, k = 0, kden = 1, drv = 1, post = 1;
    float mix[5] = { 0, 0, 0, 0, 1 };
    float a1 = 0, a2 = 0, a3 = 0, mLp = 1, mBp = 0, mHp = 0;
    float va1[3] = {}, va2[3] = {}, va3[3] = {}, vk[3] = {}, vgain[3] = {};
    float combDelay = 100, combFb = 0, combDamp = 1;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        const int len = (int) (sr / 16.0f) + 8;
        for (auto& c : ch) { c.buf.assign((size_t) len, 0.0f); }
        reset();
    }

    void reset()
    {
        for (auto& c : ch) {
            for (auto& x : c.s) x = 0;
            c.ic1 = c.ic2 = c.xPrev = c.damp = 0;
            for (int i = 0; i < 3; ++i) c.f1[i] = c.f2[i] = 0;
            std::fill(c.buf.begin(), c.buf.end(), 0.0f);
            c.w = 0;
        }
    }

    void set(int newType, float fc, float res, float drive, float morph, bool twoPass = true)
    {
        if (newType != type) { type = newType; reset(); }
        twice = twoPass;
        res = std::max(0.0f, std::min(1.0f, res));
        morph = std::max(0.0f, std::min(1.0f, morph));
        fc = std::max(16.0f, std::min(std::min(20000.0f, 0.45f * sr), fc));
        const float sr2 = twice ? sr * 2.0f : sr;
        switch (type) {
            case fLadder: {
                g = std::tan(kPi * fc / sr2);
                G = g / (1.0f + g);
                k = 4.1f * res;
                kden = 1.0f / (1.0f + k * G * G * G * G);
                drv = 0.5f * (1.0f + 9.0f * drive * drive);
                post = (1.0f + 0.35f * k) / std::pow(drv, 0.7f);
                // pole mixes: LP24, LP12, BP12, HP24
                static const float sets[4][5] = { { 0, 0, 0, 0, 1 }, { 0, 0, 1, 0, 0 }, { 0, 0, 4, -8, 4 }, { 1, -4, 6, -4, 1 } };
                const float x = morph * 3.0f;
                const int i0 = std::min(2, (int) x);
                const float f = x - (float) i0;
                for (int j = 0; j < 5; ++j) mix[j] = sets[i0][j] * (1.0f - f) + sets[i0 + 1][j] * f;
                break;
            }
            case fState:
            case fScream: {
                g = std::tan(kPi * fc / sr2);
                k = type == fState ? 2.0f - 1.96f * res : 2.0f - 2.35f * res;
                a1 = 1.0f / (1.0f + g * (g + k));
                a2 = g * a1;
                a3 = g * a2;
                drv = type == fState ? 0.6f * (1.0f + 7.0f * drive * drive) : 0.8f * (1.0f + 11.0f * drive * drive);
                post = 1.0f / std::pow(drv, 0.75f);
                const float bpNorm = std::sqrt(std::max(0.05f, k));
                if (type == fState) { // LP, BP, HP, notch
                    const float x = morph * 3.0f;
                    const int seg = std::min(2, (int) x);
                    const float f = x - (float) seg;
                    static const float m[4][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 1, 0, 1 } };
                    mLp = m[seg][0] * (1 - f) + m[seg + 1][0] * f;
                    mBp = (m[seg][1] * (1 - f) + m[seg + 1][1] * f) * bpNorm;
                    mHp = m[seg][2] * (1 - f) + m[seg + 1][2] * f;
                } else {              // LP, BP, HP
                    const float x = morph * 2.0f;
                    const int seg = std::min(1, (int) x);
                    const float f = x - (float) seg;
                    static const float m[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
                    mLp = m[seg][0] * (1 - f) + m[seg + 1][0] * f;
                    mBp = (m[seg][1] * (1 - f) + m[seg + 1][1] * f) * bpNorm;
                    mHp = m[seg][2] * (1 - f) + m[seg + 1][2] * f;
                }
                break;
            }
            case fComb: {
                combDelay = std::max(2.0f, std::min((float) ch[0].buf.size() - 4.0f, sr / fc));
                combFb = 0.985f * res;
                combDamp = 1.0f - 0.92f * morph;
                drv = 1.0f + 5.0f * drive * drive;
                post = (1.0f - 0.55f * res) / std::pow(drv, 0.6f);
                break;
            }
            case fVowel: {
                // A E I O U, three formants each
                static const float F[5][3] = { { 800, 1150, 2900 }, { 400, 1900, 2600 }, { 280, 2250, 2950 },
                                               { 450, 800, 2830 }, { 325, 700, 2700 } };
                const float x = morph * 4.0f;
                const int i0 = std::min(3, (int) x);
                const float f = x - (float) i0;
                const float shift = std::max(0.35f, std::min(3.0f, fc / 1000.0f));
                const float q = 3.0f + 22.0f * res;
                static const float amp[3] = { 1.0f, 0.55f, 0.3f };
                for (int j = 0; j < 3; ++j) {
                    const float ff = std::min(0.45f * sr, (F[i0][j] * (1 - f) + F[i0 + 1][j] * f) * shift);
                    const float gg = std::tan(kPi * ff / sr);
                    vk[j] = 1.0f / q;
                    va1[j] = 1.0f / (1.0f + gg * (gg + vk[j]));
                    va2[j] = gg * va1[j];
                    va3[j] = gg * va2[j];
                    vgain[j] = amp[j] * (1.0f + 0.08f * q);
                }
                drv = 1.0f + 5.0f * drive * drive;
                post = 1.6f / std::pow(drv, 0.6f);
                break;
            }
            default: break;
        }
    }

    inline float ladderCore(Ch& c, float x)
    {
        const float sig = (G * G * G * c.s[0] + G * G * c.s[1] + G * c.s[2] + c.s[3]) * (1.0f - G);
        const float u = fastTanh((x * drv - k * sig) * kden);
        float y[4];
        float in = u;
        for (int i = 0; i < 4; ++i) {
            const float v = (in - c.s[i]) * G;
            y[i] = v + c.s[i];
            c.s[i] = y[i] + v;
            in = y[i];
        }
        return (mix[0] * u + mix[1] * y[0] + mix[2] * y[1] + mix[3] * y[2] + mix[4] * y[3]) * post;
    }

    inline float svfCore(Ch& c, float x)
    {
        if (type == fScream) x = fastTanh(x * drv + 0.18f) - 0.178f;
        else                 x = fastTanh(x * drv);
        const float v3 = x - c.ic2;
        const float v1 = a1 * c.ic1 + a2 * v3;
        const float v2 = c.ic2 + a2 * c.ic1 + a3 * v3;
        c.ic1 = 2.0f * v1 - c.ic1;
        c.ic2 = 2.0f * v2 - c.ic2;
        if (type == fScream) { c.ic1 = 3.0f * fastTanh(c.ic1 * (1.0f / 3.0f)); c.ic2 = 3.0f * fastTanh(c.ic2 * (1.0f / 3.0f)); }
        const float hp = x - k * v1 - v2;
        return (mLp * v2 + mBp * v1 + mHp * hp) * post;
    }

    // One control tick of both channels, in place. Same arithmetic as tick(), left and right side by side.
    void process(float* l, float* r, int n)
    {
#if defined(__GNUC__) || defined(__clang__)
        auto pair = [](float a, float b) { return v4f { a, b, 0.0f, 0.0f }; };
        auto vtanh = [](v4f x) {
            const v4f hi = splat(3.0f), lo = splat(-3.0f);
            x = (x > hi) ? hi : x; x = (x < lo) ? lo : x;
            const v4f x2 = x * x;
            return x * (splat(27.0f) + x2) / (splat(27.0f) + splat(9.0f) * x2);
        };
        const v4f half = splat(0.5f), vPost = splat(post), vDrv = splat(drv);
        if (type == fLadder) {
            v4f s0 = pair(ch[0].s[0], ch[1].s[0]), s1 = pair(ch[0].s[1], ch[1].s[1]), s2 = pair(ch[0].s[2], ch[1].s[2]), s3 = pair(ch[0].s[3], ch[1].s[3]);
            v4f prev = pair(ch[0].xPrev, ch[1].xPrev);
            const v4f vG = splat(G), g3 = splat(G * G * G), g2 = splat(G * G), rest = splat(1.0f - G), vk4 = splat(k), den = splat(kden);
            const v4f m0 = splat(mix[0]), m1 = splat(mix[1]), m2 = splat(mix[2]), m3 = splat(mix[3]), m4 = splat(mix[4]);
            auto core = [&](v4f x) {
                const v4f sig = (g3 * s0 + g2 * s1 + vG * s2 + s3) * rest;
                const v4f u = vtanh((x * vDrv - vk4 * sig) * den);
                v4f v = (u - s0) * vG; const v4f y0 = v + s0; s0 = y0 + v;
                v = (y0 - s1) * vG; const v4f y1 = v + s1; s1 = y1 + v;
                v = (y1 - s2) * vG; const v4f y2 = v + s2; s2 = y2 + v;
                v = (y2 - s3) * vG; const v4f y3 = v + s3; s3 = y3 + v;
                return (m0 * u + m1 * y0 + m2 * y1 + m3 * y2 + m4 * y3) * vPost;
            };
            for (int i = 0; i < n; ++i) {
                const v4f x = pair(l[i], r[i]);
                v4f y;
                if (twice) { const v4f a = core(half * (x + prev)); prev = x; y = half * (a + core(x)); }
                else y = core(x);
                l[i] = y[0]; r[i] = y[1];
            }
            for (int c = 0; c < 2; ++c) { ch[c].s[0] = s0[c]; ch[c].s[1] = s1[c]; ch[c].s[2] = s2[c]; ch[c].s[3] = s3[c]; ch[c].xPrev = prev[c]; }
            return;
        }
        if (type == fState || type == fScream) {
            const bool scream = type == fScream;
            v4f i1 = pair(ch[0].ic1, ch[1].ic1), i2 = pair(ch[0].ic2, ch[1].ic2), prev = pair(ch[0].xPrev, ch[1].xPrev);
            const v4f A1 = splat(a1), A2 = splat(a2), A3 = splat(a3), K = splat(k), two = splat(2.0f), three = splat(3.0f), third = splat(1.0f / 3.0f);
            const v4f L = splat(mLp), B = splat(mBp), H = splat(mHp);
            auto core = [&](v4f x) {
                x = scream ? vtanh(x * vDrv + splat(0.18f)) - splat(0.178f) : vtanh(x * vDrv);
                const v4f v3 = x - i2, v1 = A1 * i1 + A2 * v3, v2 = i2 + A2 * i1 + A3 * v3;
                i1 = two * v1 - i1; i2 = two * v2 - i2;
                if (scream) { i1 = three * vtanh(i1 * third); i2 = three * vtanh(i2 * third); }
                return (L * v2 + B * v1 + H * (x - K * v1 - v2)) * vPost;
            };
            for (int i = 0; i < n; ++i) {
                const v4f x = pair(l[i], r[i]);
                v4f y;
                if (twice) { const v4f a = core(half * (x + prev)); prev = x; y = half * (a + core(x)); }
                else y = core(x);
                l[i] = y[0]; r[i] = y[1];
            }
            for (int c = 0; c < 2; ++c) { ch[c].ic1 = i1[c]; ch[c].ic2 = i2[c]; ch[c].xPrev = prev[c]; }
            return;
        }
#endif
        for (int i = 0; i < n; ++i) { l[i] = tick(l[i], 0); r[i] = tick(r[i], 1); }
    }

    inline float tick(float x, int chan)
    {
        Ch& c = ch[chan];
        switch (type) {
            case fLadder: {
                if (!twice) return ladderCore(c, x);
                const float xm = 0.5f * (x + c.xPrev);
                c.xPrev = x;
                const float y0 = ladderCore(c, xm);
                return 0.5f * (y0 + ladderCore(c, x));
            }
            case fState:
            case fScream: {
                if (!twice) return svfCore(c, x);
                const float xm = 0.5f * (x + c.xPrev);
                c.xPrev = x;
                const float y0 = svfCore(c, xm);
                return 0.5f * (y0 + svfCore(c, x));
            }
            case fComb: {
                const int n = (int) c.buf.size();
                float rp = (float) c.w - combDelay;
                if (rp < 0) rp += (float) n;
                if (rp >= (float) n) rp -= (float) n; // a tiny negative rounds up to exactly n
                const int i0 = (int) rp;
                const float fr = rp - (float) i0;
                const float d = c.buf[(size_t) i0] * (1.0f - fr) + c.buf[(size_t) (i0 + 1 < n ? i0 + 1 : 0)] * fr;
                c.damp += combDamp * (d - c.damp);
                const float y = fastTanh(x * drv * 0.5f + combFb * c.damp) * 2.0f;
                c.buf[(size_t) c.w] = y * 0.5f;
                if (++c.w == n) c.w = 0;
                return y * post;
            }
            case fVowel: {
                x = fastTanh(x * drv * 0.5f) * 2.0f;
                float out = 0;
                for (int j = 0; j < 3; ++j) {
                    const float v3 = x - c.f2[j];
                    const float v1 = va1[j] * c.f1[j] + va2[j] * v3;
                    const float v2 = c.f2[j] + va2[j] * c.f1[j] + va3[j] * v3;
                    c.f1[j] = 2.0f * v1 - c.f1[j];
                    c.f2[j] = 2.0f * v2 - c.f2[j];
                    out += vgain[j] * vk[j] * v1;
                }
                return out * post;
            }
            default: return x;
        }
    }
};

// ------------------------------------------------------------------ envelope
struct Env {
    int stage = 0; // 0 idle, 1 attack, 2 decay/sustain, 3 release
    float v = 0;
    void gate(bool on) { if (on) stage = 1; else if (stage != 0) stage = 3; }
    bool idle() const { return stage == 0; }
    // step = samples covered by this call
    inline float tick(float a, float d, float s, float r, float sr, float step)
    {
        switch (stage) {
            case 1: v += (1.0f - std::exp(-step / (a * sr))) * (1.3f - v); if (v >= 1.0f) { v = 1.0f; stage = 2; } break;
            case 2: v += (1.0f - std::exp(-step / (d * sr * 0.35f))) * (s - v); break;
            case 3: v += (1.0f - std::exp(-step / (r * sr * 0.35f))) * (0.0f - v); if (v < 0.0002f) { v = 0; stage = 0; } break;
            default: break;
        }
        return v;
    }
};

// The envelope's per-sample steps, worked out once per control tick instead of once per sample.
struct EnvSteps {
    float a, d, s, r;
    EnvSteps(float att, float dec, float sus, float rel, float sr)
        : a(1.0f - std::exp(-1.0f / (att * sr))), d(1.0f - std::exp(-1.0f / (dec * sr * 0.35f))), s(sus), r(1.0f - std::exp(-1.0f / (rel * sr * 0.35f))) {}
};
inline float envTick(Env& e, const EnvSteps& c)
{
    switch (e.stage) {
        case 1: e.v += c.a * (1.3f - e.v); if (e.v >= 1.0f) { e.v = 1.0f; e.stage = 2; } break;
        case 2: e.v += c.d * (c.s - e.v); break;
        case 3: e.v += c.r * (0.0f - e.v); if (e.v < 0.0002f) { e.v = 0; e.stage = 0; } break;
        default: break;
    }
    return e.v;
}

// ------------------------------------------------------------------ delay
struct PingDelay {
    std::vector<float> bl, br;
    int w = 0;
    float lpL = 0, lpR = 0, cur = 12000;
    float sr = 48000;
    void prepare(float sampleRate)
    {
        sr = sampleRate; bl.assign((size_t) (sr * 4.1f), 0.0f); br = bl; w = 0; lpL = lpR = 0;
        cur = std::min(cur, (float) bl.size() - 8.0f); // it glides, so a longer delay from a higher rate would still be in here
    }
    void reset() { std::fill(bl.begin(), bl.end(), 0.0f); std::fill(br.begin(), br.end(), 0.0f); lpL = lpR = 0; }
    inline float read(const std::vector<float>& b, float d) const
    {
        const int n = (int) b.size();
        float rp = (float) w - d;
        if (rp < 0) rp += (float) n;
        if (rp >= (float) n) rp -= (float) n; // a tiny negative rounds up to exactly n
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        return b[(size_t) i0] * (1 - f) + b[(size_t) (i0 + 1 < n ? i0 + 1 : 0)] * f;
    }
    inline void process(float& l, float& r, float seconds, float fb, float mix)
    {
        const float target = std::max(64.0f, std::min((float) bl.size() - 8.0f, seconds * sr));
        cur += (target - cur) * 0.0004f;
        const float dl = read(bl, cur), dr = read(br, cur);
        lpL += 0.45f * (dl - lpL);
        lpR += 0.45f * (dr - lpR);
        bl[(size_t) w] = 0.7f * (l + r) * 0.5f * 1.4f + fb * lpR;
        br[(size_t) w] = fb * lpL;
        if (++w == (int) bl.size()) w = 0;
        l += mix * dl;
        r += mix * dr;
    }
};

// ------------------------------------------------------------------ hyper
// Four slowly moving taps per side, a unison thickener after the voices. Different from the saw
// count: this smears the whole signal, filters and all.
struct Hyper {
    std::vector<float> bl, br;
    int w = 0;
    float ph[4] = { 0.0f, 0.27f, 0.51f, 0.76f };
    float sr = 48000;
    void prepare(float sampleRate) { sr = sampleRate; bl.assign((size_t) (sr * 0.05f) + 8, 0.0f); br = bl; w = 0; }
    void reset() { std::fill(bl.begin(), bl.end(), 0.0f); std::fill(br.begin(), br.end(), 0.0f); }
    inline float tap(const std::vector<float>& b, float d) const
    {
        const int n = (int) b.size();
        float rp = (float) w - d;
        if (rp < 0) rp += (float) n;
        if (rp >= (float) n) rp -= (float) n; // a tiny negative rounds up to exactly n
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        return b[(size_t) i0] * (1 - f) + b[(size_t) (i0 + 1 < n ? i0 + 1 : 0)] * f;
    }
    inline void process(float& l, float& r, float amount, float detune)
    {
        static const float rate[4] = { 0.31f, 0.47f, 0.62f, 0.83f };
        static const float baseMs[4] = { 7.0f, 11.0f, 15.0f, 19.0f };
        bl[(size_t) w] = l; br[(size_t) w] = r;
        const float depth = (0.15f + 2.6f * detune * detune) * 0.001f * sr;
        float t[4];
        for (int k = 0; k < 4; ++k) {
            ph[k] += rate[k] * (0.6f + detune) / sr;
            if (ph[k] >= 1.0f) ph[k] -= 1.0f;
            const float tri = 4.0f * std::fabs(ph[k] - 0.5f) - 1.0f;
            const float d = baseMs[k] * 0.001f * sr + depth * (tri * (1.5f - 0.5f * tri * tri)); // rounded triangle
            t[k] = tap((k & 1) ? br : bl, d);
        }
        if (++w == (int) bl.size()) w = 0;
        const float dry = 1.0f - 0.3f * amount, wet = amount * 0.5f;
        l = l * dry + wet * (t[0] + t[2] + 0.4f * t[1]);
        r = r * dry + wet * (t[1] + t[3] + 0.4f * t[0]);
    }
};

// ------------------------------------------------------------------ compressor
// One control. More means a lower threshold and more make-up, so it gets denser, not quieter.
struct Compressor {
    float env = 0, sr = 48000, up = 0, down = 0;
    float slope = 0, thrLin = 1, makeup = 1;
    void prepare(float sampleRate)
    {
        sr = sampleRate; env = 0;
        up = 1.0f - std::exp(-1.0f / (0.004f * sr));
        down = 1.0f - std::exp(-1.0f / (0.14f * sr));
    }
    void set(float amount) // once per control tick
    {
        const float thr = -4.0f - 24.0f * amount, ratio = 1.5f + 4.5f * amount;
        slope = 1.0f - 1.0f / ratio;
        thrLin = std::pow(10.0f, thr / 20.0f);
        makeup = std::pow(10.0f, -thr * slope * 0.55f / 20.0f);
    }
    inline void process(float& l, float& r)
    {
        const float peak = std::max(std::fabs(l), std::fabs(r));
        env += (peak > env ? up : down) * (peak - env);
        const float g = env > thrLin ? makeup * std::pow(env / thrLin, -slope) : makeup;
        l *= g; r *= g;
    }
};

// ------------------------------------------------------------------ reverb (8-line FDN)
struct Reverb {
    static constexpr int N = 8;
    std::vector<float> line[N], ap[4], pre[2];
    int lw[N] = {}, apw[4] = {}, prew = 0;
    float lp[N] = {};
    float dly[N] = {}, gd[N] = {};
    float cachedSize = -1;
    float sr = 48000;
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (auto& l : line) l.assign((size_t) (sr * 0.16f) + 8, 0.0f);
        static const float apMs[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
        for (int i = 0; i < 4; ++i) ap[i].assign((size_t) (apMs[i] * 0.001f * sr) + 2, 0.0f);
        for (auto& p : pre) p.assign((size_t) (0.025f * sr) + 2, 0.0f);
        for (int& i : lw) i = 0; // the write positions must not outlive a longer buffer
        for (int& i : apw) i = 0;
        prew = 0;
        reset();
    }
    void reset()
    {
        for (auto& l : line) std::fill(l.begin(), l.end(), 0.0f);
        for (auto& a : ap) std::fill(a.begin(), a.end(), 0.0f);
        for (auto& p : pre) std::fill(p.begin(), p.end(), 0.0f);
        for (auto& x : lp) x = 0;
        cachedSize = -1;
    }
    inline float allpass(int i, float x)
    {
        auto& b = ap[i];
        const float d = b[(size_t) apw[i]];
        const float y = d - 0.6f * x;
        b[(size_t) apw[i]] = x + 0.6f * y;
        if (++apw[i] == (int) b.size()) apw[i] = 0;
        return y;
    }
    inline void process(float& l, float& r, float size, float damp, float mix)
    {
        static const float ms[N] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
        if (std::fabs(size - cachedSize) > 0.0005f) {
            cachedSize = size;
            const float scale = 0.55f + 1.4f * size;
            const float rt60 = 0.5f + 11.0f * size * size;
            for (int i = 0; i < N; ++i) {
                dly[i] = std::min((float) line[i].size() - 4.0f, ms[i] * 0.001f * sr * scale);
                gd[i] = std::pow(10.0f, -3.0f * (dly[i] / sr) / rt60);
            }
        }
        const float dampC = 1.0f - 0.85f * damp;
        // predelay + diffusion
        float inL = pre[0][(size_t) prew], inR = pre[1][(size_t) prew];
        pre[0][(size_t) prew] = l; pre[1][(size_t) prew] = r;
        if (++prew == (int) pre[0].size()) prew = 0;
        inL = allpass(1, allpass(0, inL));
        inR = allpass(3, allpass(2, inR));
        float out[N];
        float sum = 0;
        for (int i = 0; i < N; ++i) {
            const int n = (int) line[i].size();
            const float d = dly[i];
            float rp = (float) lw[i] - d;
            if (rp < 0) rp += (float) n;
            if (rp >= (float) n) rp -= (float) n; // a tiny negative rounds up to exactly n
            const int i0 = (int) rp;
            const float f = rp - (float) i0;
            const float v = line[i][(size_t) i0] * (1 - f) + line[i][(size_t) (i0 + 1 < n ? i0 + 1 : 0)] * f;
            lp[i] += dampC * (v - lp[i]);
            out[i] = lp[i] * gd[i];
            sum += out[i];
        }
        sum *= 2.0f / (float) N;
        float wl = 0, wr = 0;
        for (int i = 0; i < N; ++i) {
            const float fbk = out[i] - sum;
            line[i][(size_t) lw[i]] = fbk + ((i & 1) ? inR : inL) * 0.5f;
            if (++lw[i] == (int) line[i].size()) lw[i] = 0;
            if (i & 1) wr += out[i]; else wl += out[i];
        }
        l += mix * wl * 0.6f;
        r += mix * wr * 0.6f;
    }
};

} // namespace sawhenge
