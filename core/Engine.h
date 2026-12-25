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
#include <mach/mach_time.h>
#include <mach/thread_act.h>
#include <mach/thread_policy.h>
#include <pthread.h>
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

// The audio thread waits for the helper threads, so on a busy machine they must not queue behind ordinary work.
inline void raiseToAudioPriority()
{
#if defined(__APPLE__)
    mach_timebase_info_data_t tb;
    mach_timebase_info(&tb);
    const double ticksPerMs = 1.0e6 * (double) tb.denom / (double) tb.numer;
    thread_time_constraint_policy_data_t policy;
    policy.period = 0;
    policy.computation = (uint32_t) (1.0 * ticksPerMs);
    policy.constraint = (uint32_t) (3.0 * ticksPerMs);
    policy.preemptible = 1;
    if (thread_policy_set(pthread_mach_thread_np(pthread_self()), THREAD_TIME_CONSTRAINT_POLICY,
                          (thread_policy_t) &policy, THREAD_TIME_CONSTRAINT_POLICY_COUNT) != KERN_SUCCESS)
        pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
}

struct Voice {
    bool active = false, held = false, sustained = false;
    int note = -1;
    float vel = 0;
    uint64_t age = 0;
    float curNote = 60, targetNote = 60;
    alignas(16) uint32_t phase[kSawBuf];
    alignas(16) uint32_t inc[kSawBuf];
    alignas(16) float edge[kSawBuf];
    alignas(16) float dr[kSawBuf];
    int driftCursor = 0;
    Rng rng;
    Env amp, flt;
    Filter f1, f2;
    float subSin = 0, subCos = 1, airL = 0, airR = 0;
    Voice() { for (int i = 0; i < kSawBuf; ++i) { phase[i] = phaseFromUnit(0); inc[i] = 42949673u; edge[i] = 50; dr[i] = 0; } }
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
    int quiet = 0; // samples of silence so far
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
    // Segment number, job count and next job in one word. A worker claims a job by swapping the whole word,
    // so one that wakes late can never take a job using a count or index from another segment.
    std::atomic<uint64_t> ticket { 0 };
    std::atomic<int> remaining { 0 }, activeWorkers { 0 };
    uint32_t segment = 0;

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
            for (int i = 0; i < kSawBuf; ++i) { v.phase[i] = phaseFromUnit(v.rng.next() * scatter * 0.999f); v.dr[i] = 0; }
            v.f1.reset(); v.f2.reset();
            v.amp = Env(); v.flt = Env();
            v.subSin = 0; v.subCos = 1; v.airL = v.airR = 0;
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
        uint64_t t = ticket.load(std::memory_order_acquire);
        for (;;) {
            const int next = (int) (t & 0xffff), count = (int) ((t >> 16) & 0xffff);
            if (next >= count) return;
            if (!ticket.compare_exchange_weak(t, t + 1, std::memory_order_acq_rel, std::memory_order_acquire)) continue;
            renderVoiceSegment(voices[jobVoice[next]], jobVoice[next]);
            remaining.fetch_sub(1, std::memory_order_release);
            t = ticket.load(std::memory_order_acquire);
        }
    }

    void workerLoop(int id)
    {
        flushDenormals();
        raiseToAudioPriority();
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
            remaining.store(jobs, std::memory_order_relaxed);
            activeWorkers.store(helpers);
            ticket.store(((uint64_t) ++segment << 32) | ((uint64_t) jobs << 16), std::memory_order_release);
            { std::lock_guard<std::mutex> lk(poolMutex); ++generation; }
            poolCv.notify_all();
            runJobs();
            while (remaining.load(std::memory_order_acquire) > 0) std::this_thread::yield();
        } else {
            for (int j = 0; j < jobs; ++j) renderVoiceSegment(voices[jobVoice[j]], jobVoice[j]);
        }

        for (int i = 0; i < n; ++i) { outL[i] = 0; outR[i] = 0; }
        if (jobs > 0) quiet = 0;
        else if (quiet > (int) (sr * 5.0f)) return; // nothing playing and the tails have died away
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
            if (cOn) comp.set(p[pComp]);
            for (int i = chunkPos[c]; i < chunkPos[c] + chunkLen[c]; ++i) {
                float l = outL[i], r = outR[i];
                if (hOn) hyper.process(l, r, p[pHyper], p[pHyperDet]);
                if (cOn) comp.process(l, r);
                if (dOn) delay.process(l, r, dSec, p[pDlyFb], p[pDlyMix]);
                if (rOn) reverb.process(l, r, p[pRevSize], p[pRevDamp], p[pRevMix]);
                outL[i] = softLimit(l * vol);
                outR[i] = softLimit(r * vol);
                quiet = std::fabs(l) + std::fabs(r) > 1e-6f ? 0 : quiet + 1;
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

        computeIncs(v.inc, v.edge, v.dr, tab.pos, tab.oct, base, dScale, tab.total4);
        float bl[kTick], br[kTick];
        renderSaws(v.phase, v.inc, v.edge, tab.gL, tab.gR, tab.total4, bl, br, ns);

        // air: high-pass tracking the note, takes the rumble out of the beating
        const float air = sm[pAir];
        const float airC = 1.0f - std::exp(-2.0f * kPi * std::min(0.2f, base * 0.85f));
        const float sub = sm[pSub] * 0.75f, noise = sm[pNoise] * 0.45f;
        const float turnC = std::cos(kPi * base), turnS = std::sin(kPi * base); // the sub sine, an octave down
        for (int i = 0; i < ns; ++i) {
            v.airL += airC * (bl[i] - v.airL);
            v.airR += airC * (br[i] - v.airR);
            bl[i] -= air * v.airL;
            br[i] -= air * v.airR;
            if (sub > 0.0f) {
                const float sn = v.subSin * turnC + v.subCos * turnS;
                v.subCos = v.subCos * turnC - v.subSin * turnS;
                v.subSin = sn;
                const float s = sn * sub;
                bl[i] += s; br[i] += s;
            }
            if (noise > 0.0f) { bl[i] += v.rng.bipolar() * noise; br[i] += v.rng.bipolar() * noise; }
        }

        if (sub > 0.0f) { // keep the rotating pair at unit length
            const float fix = 1.5f - 0.5f * (v.subSin * v.subSin + v.subCos * v.subCos);
            v.subSin *= fix; v.subCos *= fix;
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
        const EnvSteps amp(sm[pAmpA], sm[pAmpD], sm[pAmpS], sm[pAmpR], sr);
        if (t2 != fOff) {
            float yl[kTick], yr[kTick]; // after filter 1
            for (int i = 0; i < ns; ++i) { yl[i] = bl[i]; yr[i] = br[i]; }
            if (t1 != fOff) v.f1.process(yl, yr, ns);
            for (int i = 0; i < ns; ++i) { bl[i] = yl[i] + route * (bl[i] - yl[i]); br[i] = yr[i] + route * (br[i] - yr[i]); }
            v.f2.process(bl, br, ns);
            for (int i = 0; i < ns; ++i) { bl[i] += route * yl[i]; br[i] += route * yr[i]; }
        } else if (t1 != fOff) v.f1.process(bl, br, ns);
        for (int i = 0; i < ns; ++i) {
            const float e = envTick(v.amp, amp) * velGain;
            outL[i] = bl[i] * e;
            outR[i] = br[i] * e;
        }
        if (v.amp.idle()) { v.active = false; v.held = false; }
    }
};

} // namespace sawhenge
