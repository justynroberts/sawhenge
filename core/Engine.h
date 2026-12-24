// Sawhenge engine: voices, modulation, effects. JUCE-free.
#pragma once
#include "Dsp.h"
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#if defined(__APPLE__)
#include <fenv.h>
#elif defined(__SSE__)
#include <xmmintrin.h>
#endif

namespace sawhenge {

constexpr int kMaxVoices = 16;
constexpr int kTick = 16; // control rate in samples
constexpr int kSeg = 256; // voices render this many samples at a time, in parallel when it pays
constexpr int kMaxChunks = kSeg / kTick + 2;

inline void flushDenormals()
{
#if defined(__APPLE__) && defined(__x86_64__)
    fesetenv(FE_DFL_DISABLE_SSE_DENORMS_ENV);
#elif defined(__APPLE__)
    fesetenv(FE_DFL_DISABLE_DENORMS_ENV);
#elif defined(__SSE__)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
}

struct Voice {
    bool active = false, held = false, sustained = false;
    int note = -1;
    float vel = 0;
    uint64_t age = 0;
    float curNote = 60, targetNote = 60;
    alignas(16) float phase[kSawBuf];
    alignas(16) float inc[kSawBuf];
    alignas(16) float invInc[kSawBuf];
    alignas(16) float dr[kSawBuf];
    int driftCursor = 0;
    Rng rng;
    Env amp, flt;
    Filter f1, f2;
    float subPhase = 0, airL = 0, airR = 0;
    Voice() { for (int i = 0; i < kSawBuf; ++i) { phase[i] = 0; inc[i] = 0.01f; invInc[i] = 100; dr[i] = 0; } }
};

class Engine {
public:
    float target[kNumParams];   // written by the host layer before each render call
    float bpm = 138.0f;
    std::atomic<int> sounding { 0 }; // saws running right now, for the UI

    Engine() : voices(new Voice[kMaxVoices])
    {
        setDefaults(target);
        setDefaults(sm);
        for (int i = 0; i < kMaxVoices; ++i) voices[i].rng.s = 0x9e3779b9u * (uint32_t) (i + 1);
        vbuf.assign((size_t) (kMaxVoices * 2 * kSeg), 0.0f);
    }

    ~Engine()
    {
        { std::lock_guard<std::mutex> lk(poolMutex); quit = true; ++generation; }
        poolCv.notify_all();
        for (auto& t : workers) t.join();
    }
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    int workerCount() const { return (int) workers.size(); }

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (int i = 0; i < kMaxVoices; ++i) { voices[i].f1.prepare(sr); voices[i].f2.prepare(sr); }
        delay.prepare(sr);
        reverb.prepare(sr);
        hyper.prepare(sr);
        comp.prepare(sr);
        for (int i = 0; i < kNumParams; ++i) sm[i] = target[i];
        layoutKey[0] = -1;
        tickPos = 0;
        if (workers.empty()) {
            const int want = std::max(0, std::min(7, (int) std::thread::hardware_concurrency() - 1));
            for (int i = 0; i < want; ++i) workers.emplace_back([this, i] { workerLoop(i); });
        }
    }

    void reset()
    {
        for (int i = 0; i < kMaxVoices; ++i) { voices[i].active = false; voices[i].amp = Env(); voices[i].flt = Env(); }
        stackN = 0;
        delay.reset();
        reverb.reset();
        hyper.reset();
    }

    // ---------------------------------------------------------------- MIDI
    void noteOn(int note, float vel)
    {
        const int mode = (int) target[pMode];
        if (mode != 0) {
            const bool hadNotes = stackN > 0 && voices[0].active && voices[0].held;
            pushStack(note);
            Voice& v = voices[0];
            const bool fresh = !v.active;
            if (fresh) startVoice(v, note, vel, true);
            v.targetNote = (float) note;
            v.note = note; v.held = true; v.sustained = false; v.vel = vel; v.age = ++clock;
            if (fresh || target[pGlide] < 0.001f) v.curNote = (float) note;
            if (mode == 1 || !hadNotes) { v.amp.gate(true); v.flt.gate(true); }
            lastNote = (float) note;
            return;
        }
        const int limit = std::max(1, std::min(kMaxVoices, (int) target[pVoices]));
        Voice* pick = nullptr;
        for (int i = 0; i < limit; ++i) if (!voices[i].active) { pick = &voices[i]; break; }
        bool fresh = true;
        if (!pick) { // steal: released voices first, then the oldest
            fresh = false;
            for (int i = 0; i < limit; ++i) {
                Voice& c = voices[i];
                if (!pick) { pick = &c; continue; }
                const bool cRel = !c.held, pRel = !pick->held;
                if ((cRel && !pRel) || (cRel == pRel && c.age < pick->age)) pick = &c;
            }
        }
        startVoice(*pick, note, vel, fresh);
        pick->curNote = (target[pGlide] > 0.001f && lastNote >= 0) ? lastNote : (float) note;
        pick->targetNote = (float) note;
        pick->amp.gate(true); pick->flt.gate(true);
        lastNote = (float) note;
    }

    void noteOff(int note)
    {
        if ((int) target[pMode] != 0) {
            popStack(note);
            Voice& v = voices[0];
            if (stackN > 0) { v.targetNote = (float) stack[stackN - 1]; v.note = stack[stackN - 1]; if ((int) target[pMode] == 1) { v.amp.gate(true); v.flt.gate(true); } }
            else if (pedal) v.sustained = true;
            else release(v);
            return;
        }
        for (int i = 0; i < kMaxVoices; ++i) {
            Voice& v = voices[i];
            if (v.active && v.held && v.note == note) { if (pedal) v.sustained = true; else release(v); }
        }
    }

    void setPedal(bool down)
    {
        pedal = down;
        if (!down) for (int i = 0; i < kMaxVoices; ++i) if (voices[i].sustained) release(voices[i]);
    }
    void setBend(float b) { bend = b; }     // -1..1
    void setWheel(float w) { wheel = w; }   // 0..1
    void allNotesOff() { stackN = 0; for (int i = 0; i < kMaxVoices; ++i) if (voices[i].active) release(voices[i]); }

    // ---------------------------------------------------------------- audio
    void render(float* outL, float* outR, int n)
    {
        int done = 0;
        while (done < n) {
            const int seg = std::min(n - done, kSeg);
            renderSegment(outL + done, outR + done, seg);
            done += seg;
        }
    }

    const SwarmTable& table() const { return tab; }

private:
    std::unique_ptr<Voice[]> voices;
    SwarmTable tab;
    PingDelay delay;
    Reverb reverb;
    Hyper hyper;
    Compressor comp;
    float sr = 48000;
    float sm[kNumParams];
    float layoutKey[6] = { -1, 0, 0, 0, 0, 0 };
    int tickPos = 0;
    uint64_t clock = 0;
    float bend = 0, wheel = 0, lastNote = -1;
    bool pedal = false;
    int stack[32] = {}, stackN = 0;
    float lfoPhase = 0, lfoVal = 0, lfoHold = 0;
    float dScale = 0;
    Rng rng;

    struct Globals { float sm[kNumParams]; float lfo; float dScale; };
    Globals globals[kMaxChunks];
    int chunkPos[kMaxChunks] = {}, chunkLen[kMaxChunks] = {}, nChunks = 0;
    std::vector<float> vbuf; // per voice: left then right, kSeg each
    int jobVoice[kMaxVoices] = {};

    // worker pool: voices are independent, so each one is a job
    std::vector<std::thread> workers;
    std::mutex poolMutex;
    std::condition_variable poolCv;
    uint64_t generation = 0;
    bool quit = false;
    std::atomic<int> nextJob { 1 << 20 }, jobCount { 0 }, remaining { 0 }, activeWorkers { 0 };

    void pushStack(int n) { popStack(n); if (stackN < 32) stack[stackN++] = n; }
    void popStack(int n)
    {
        int j = 0;
        for (int i = 0; i < stackN; ++i) if (stack[i] != n) stack[j++] = stack[i];
        stackN = j;
    }
    void release(Voice& v) { v.held = false; v.sustained = false; v.amp.gate(false); v.flt.gate(false); }

    void startVoice(Voice& v, int note, float vel, bool fresh)
    {
        v.note = note; v.vel = vel; v.held = true; v.sustained = false; v.age = ++clock;
        if (fresh) {
            const float scatter = target[pPhase];
            for (int i = 0; i < kSawBuf; ++i) { v.phase[i] = v.rng.next() * scatter * 0.999f; v.dr[i] = 0; }
            v.f1.reset(); v.f2.reset();
            v.amp = Env(); v.flt = Env();
            v.subPhase = 0; v.airL = v.airR = 0;
        }
        v.active = true;
    }

    void controlTick()
    {
        for (int i = 0; i < kNumParams; ++i) {
            if (def(i).kind == kFloat) sm[i] += 0.3f * (target[i] - sm[i]);
            else sm[i] = target[i];
        }
        // LFO
        lfoPhase += sm[pLfoRate] * (float) kTick / sr;
        bool wrapped = false;
        if (lfoPhase >= 1.0f) { lfoPhase -= 1.0f; wrapped = true; }
        switch ((int) sm[pLfoShape]) {
            case 0: lfoVal = std::sin(2.0f * kPi * lfoPhase); break;
            case 1: lfoVal = 4.0f * std::fabs(lfoPhase - 0.5f) - 1.0f; break;
            case 2: lfoVal = 1.0f - 2.0f * lfoPhase; break;
            default: if (wrapped) lfoHold = rng.bipolar(); lfoVal += 0.2f * (lfoHold - lfoVal); break;
        }
        const float det = std::max(0.0f, std::min(1.0f, sm[pDetune] + lfoVal * sm[pLfoDetune] * 0.35f));
        dScale = detuneScale(det);
    }

    void checkLayout()
    {
        const bool eco = target[pEco] > 0.5f;
        const float key[6] = { (float) effectiveCount((int) sm[pCount], eco), sm[pShape], sm[pFocus], sm[pWidth], sm[pLow], sm[pHigh] };
        bool dirty = false;
        for (int i = 0; i < 6; ++i) if (std::fabs(key[i] - layoutKey[i]) > 0.0002f) dirty = true;
        if (!dirty) return;
        for (int i = 0; i < 6; ++i) layoutKey[i] = key[i];
        tab.layout((int) key[0], (int) key[1], key[2], key[3], key[4], key[5]);
    }

    void renderVoiceSegment(Voice& v, int index)
    {
        float* l = vbuf.data() + (size_t) (index * 2 * kSeg);
        float* r = l + kSeg;
        for (int c = 0; c < nChunks; ++c) {
            if (v.active) renderVoice(v, globals[c], l + chunkPos[c], r + chunkPos[c], chunkLen[c]);
            else for (int i = 0; i < chunkLen[c]; ++i) { l[chunkPos[c] + i] = 0; r[chunkPos[c] + i] = 0; }
        }
    }

    void runJobs()
    {
        for (;;) {
            const int i = nextJob.fetch_add(1);
            if (i >= jobCount.load()) break;
            renderVoiceSegment(voices[jobVoice[i]], jobVoice[i]);
            remaining.fetch_sub(1);
        }
    }

    void workerLoop(int id)
    {
        flushDenormals();
        uint64_t seen = 0;
        for (;;) {
            {
                std::unique_lock<std::mutex> lk(poolMutex);
                poolCv.wait(lk, [&] { return quit || generation != seen; });
                if (quit) return;
                seen = generation;
            }
            if (id < activeWorkers.load()) runJobs();
        }
    }

    void renderSegment(float* outL, float* outR, int n)
    {
        checkLayout();
        nChunks = 0;
        int pos = 0;
        while (pos < n) {
            if (tickPos == 0) controlTick();
            const int ns = std::min(n - pos, kTick - tickPos);
            chunkPos[nChunks] = pos; chunkLen[nChunks] = ns;
            Globals& g = globals[nChunks];
            std::memcpy(g.sm, sm, sizeof(sm));
            g.lfo = lfoVal; g.dScale = dScale;
            ++nChunks;
            tickPos = (tickPos + ns) % kTick;
            pos += ns;
        }

        int jobs = 0;
        for (int i = 0; i < kMaxVoices; ++i) if (voices[i].active) jobVoice[jobs++] = i;
        sounding.store(jobs * tab.total, std::memory_order_relaxed);

        const int cores = std::max(1, std::min(8, (int) target[pThreads]));
        const int helpers = std::min({ cores - 1, (int) workers.size(), jobs - 1 });
        if (helpers > 0 && jobs * tab.total >= 1024) {
            // publish order matters: data first, the job index last
            nextJob.store(1 << 20);
            jobCount.store(jobs);
            remaining.store(jobs);
            activeWorkers.store(helpers);
            nextJob.store(0);
            { std::lock_guard<std::mutex> lk(poolMutex); ++generation; }
            poolCv.notify_all();
            runJobs();
            while (remaining.load() > 0) std::this_thread::yield();
            nextJob.store(1 << 20);
        } else {
            for (int j = 0; j < jobs; ++j) renderVoiceSegment(voices[jobVoice[j]], jobVoice[j]);
        }

        for (int i = 0; i < n; ++i) { outL[i] = 0; outR[i] = 0; }
        for (int j = 0; j < jobs; ++j) {
            const float* l = vbuf.data() + (size_t) (jobVoice[j] * 2 * kSeg);
            const float* r = l + kSeg;
            for (int i = 0; i < n; ++i) { outL[i] += l[i]; outR[i] += r[i]; }
        }

        static const float beats[6] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
        for (int c = 0; c < nChunks; ++c) {
            const float* p = globals[c].sm;
            const float dSec = beats[std::max(0, std::min(5, (int) p[pDlyTime]))] * 60.0f / std::max(40.0f, bpm);
            const float vol = std::pow(10.0f, p[pVolume] / 20.0f);
            const bool dOn = p[pDlyMix] > 0.0005f, rOn = p[pRevMix] > 0.0005f, hOn = p[pHyper] > 0.0005f, cOn = p[pComp] > 0.0005f;
            for (int i = chunkPos[c]; i < chunkPos[c] + chunkLen[c]; ++i) {
                float l = outL[i], r = outR[i];
                if (hOn) hyper.process(l, r, p[pHyper], p[pHyperDet]);
                if (cOn) comp.process(l, r, p[pComp]);
                if (dOn) delay.process(l, r, dSec, p[pDlyFb], p[pDlyMix]);
                if (rOn) reverb.process(l, r, p[pRevSize], p[pRevDamp], p[pRevMix]);
                outL[i] = softLimit(l * vol);
                outR[i] = softLimit(r * vol);
            }
        }
    }

    void renderVoice(Voice& v, const Globals& g, float* outL, float* outR, int ns)
    {
        const float* sm = g.sm;
        const float lfoVal = g.lfo, dScale = g.dScale;
        const bool twoPass = sm[pEco] < 0.5f;
        const float step = (float) ns;
        // pitch
        const float glide = sm[pGlide];
        v.curNote += (v.targetNote - v.curNote) * (glide > 0.001f ? 1.0f - std::exp(-step / (glide * sr * 0.3f)) : 1.0f);
        const float lp2 = sm[pLfoPitch];
        const float n = v.curNote + 12.0f * sm[pOct] + sm[pSemi] + sm[pFine] * 0.01f + bend * sm[pBend] + lfoVal * lp2 * lp2;
        const float freq = 440.0f * std::pow(2.0f, (n - 69.0f) / 12.0f);
        const float base = std::min(0.2f, freq / sr);

        // drift: a few saws wander each tick
        const int total = std::max(1, tab.total);
        const float dAmt = sm[pDrift] * 0.0022f;
        const int upd = std::max(4, total / 48);
        for (int k = 0; k < upd; ++k) {
            v.driftCursor = (v.driftCursor + 1) % total;
            float& d = v.dr[v.driftCursor];
            d = d * 0.7f + v.rng.bipolar() * dAmt * 0.6f;
        }

        computeIncs(v.inc, v.invInc, v.dr, tab.pos, tab.oct, base, dScale, tab.total4);
        float bl[kTick], br[kTick];
        renderSaws(v.phase, v.inc, v.invInc, tab.gL, tab.gR, tab.total4, bl, br, ns);

        // air: high-pass tracking the note, takes the rumble out of the beating
        const float air = sm[pAir];
        const float airC = 1.0f - std::exp(-2.0f * kPi * std::min(0.2f, base * 0.85f));
        const float sub = sm[pSub] * 0.75f, noise = sm[pNoise] * 0.45f;
        const float subInc = base * 0.5f;
        for (int i = 0; i < ns; ++i) {
            v.airL += airC * (bl[i] - v.airL);
            v.airR += airC * (br[i] - v.airR);
            bl[i] -= air * v.airL;
            br[i] -= air * v.airR;
            if (sub > 0.0f) {
                v.subPhase += subInc; if (v.subPhase >= 1.0f) v.subPhase -= 1.0f;
                const float s = std::sin(2.0f * kPi * v.subPhase) * sub;
                bl[i] += s; br[i] += s;
            }
            if (noise > 0.0f) { bl[i] += v.rng.bipolar() * noise; br[i] += v.rng.bipolar() * noise; }
        }

        // filters
        const float fe = v.flt.tick(sm[pFltA], sm[pFltD], sm[pFltS], sm[pFltR], sr, step);
        const float common = v.vel * sm[pVelCut] * 3.0f + wheel * sm[pWheelCut] * 5.0f;
        const float keyOct = (n - 60.0f) / 12.0f;
        const int t1 = (int) sm[pF1Type], t2 = (int) sm[pF2Type];
        if (t1 != fOff) {
            const float o = keyOct * sm[pF1Key] + fe * sm[pF1Env] * 8.0f + lfoVal * sm[pF1Lfo] * 4.0f + common;
            v.f1.set(t1, sm[pF1Cut] * std::pow(2.0f, o), sm[pF1Res], sm[pF1Drive], sm[pF1Morph], twoPass);
        }
        if (t2 != fOff) {
            const float o = keyOct * sm[pF2Key] + fe * sm[pF2Env] * 8.0f + lfoVal * sm[pF2Lfo] * 4.0f + common;
            v.f2.set(t2, sm[pF2Cut] * std::pow(2.0f, o), sm[pF2Res], sm[pF2Drive], sm[pF2Morph], twoPass);
        }
        const float route = (t1 != fOff && t2 != fOff) ? sm[pRoute] : 0.0f;
        const float velGain = (1.0f - sm[pVelAmp] + sm[pVelAmp] * v.vel) * 0.42f;
        const float aA = sm[pAmpA], aD = sm[pAmpD], aS = sm[pAmpS], aR = sm[pAmpR];
        for (int i = 0; i < ns; ++i) {
            float l = bl[i], r = br[i];
            float yl = l, yr = r;
            if (t1 != fOff) { yl = v.f1.tick(l, 0); yr = v.f1.tick(r, 1); }
            if (t2 != fOff) {
                const float il = yl + route * (l - yl), ir = yr + route * (r - yr);
                const float zl = v.f2.tick(il, 0), zr = v.f2.tick(ir, 1);
                yl = zl + route * yl;
                yr = zr + route * yr;
            }
            const float e = v.amp.tick(aA, aD, aS, aR, sr, 1.0f) * velGain;
            outL[i] = yl * e;
            outR[i] = yr * e;
        }
        if (v.amp.idle()) { v.active = false; v.held = false; }
    }
};

} // namespace sawhenge
