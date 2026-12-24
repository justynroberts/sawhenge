// Sawhenge parameter table. JUCE-free: the plugin layer and the tests both read this.
#pragma once
#include <cmath>
#include <cstdint>

namespace sawhenge {

enum P : int {
    pCount, pDetune, pShape, pFocus, pWidth, pPhase, pDrift, pAir,
    pLow, pHigh, pSub, pNoise,
    pOct, pSemi, pFine, pGlide, pVoices, pMode, pBend,
    pF1Type, pF1Cut, pF1Res, pF1Drive, pF1Morph, pF1Key, pF1Env, pF1Lfo,
    pF2Type, pF2Cut, pF2Res, pF2Drive, pF2Morph, pF2Key, pF2Env, pF2Lfo,
    pRoute,
    pAmpA, pAmpD, pAmpS, pAmpR, pFltA, pFltD, pFltS, pFltR,
    pVelAmp, pVelCut, pWheelCut,
    pLfoRate, pLfoShape, pLfoDetune, pLfoPitch,
    pDlyMix, pDlyTime, pDlyFb, pRevMix, pRevSize, pRevDamp,
    pHyper, pHyperDet, pComp,
    pVolume,
    pEco, pThreads,
    kNumParams
};

enum Kind { kFloat, kInt, kChoice };
enum FilterType { fOff, fLadder, fState, fScream, fComb, fVowel, kNumFilterTypes };

struct ParamDef {
    const char* id;
    const char* name;
    float lo, hi, def;
    float skew;          // JUCE NormalisableRange skew, 1 = linear
    Kind kind;
    const char* unit;
    const char* choices; // '|' separated, kChoice only
};

inline const ParamDef& def(int p)
{
    static const ParamDef d[kNumParams] = {
        { "count",   "Saws",        1, 1024, 128,  0.35f, kInt,   "", nullptr },
        { "detune",  "Detune",      0, 1, 0.32f,   1, kFloat, "%", nullptr },
        { "shape",   "Spread",      0, 2, 0,       1, kChoice, "", "Classic|Even|Cloud" },
        { "focus",   "Focus",       0, 1, 0.25f,   1, kFloat, "%", nullptr },
        { "width",   "Width",       0, 1, 0.85f,   1, kFloat, "%", nullptr },
        { "phase",   "Scatter",     0, 1, 1,       1, kFloat, "%", nullptr },
        { "drift",   "Drift",       0, 1, 0.2f,    1, kFloat, "%", nullptr },
        { "air",     "Air",         0, 1, 0.5f,    1, kFloat, "%", nullptr },
        { "low",     "Low octave",  0, 1, 0,       1, kFloat, "%", nullptr },
        { "high",    "High octave", 0, 1, 0,       1, kFloat, "%", nullptr },
        { "sub",     "Sub sine",    0, 1, 0,       1, kFloat, "%", nullptr },
        { "noise",   "Noise",       0, 1, 0,       1, kFloat, "%", nullptr },
        { "oct",     "Octave",     -2, 2, 0,       1, kInt,   "", nullptr },
        { "semi",    "Semitone",  -12, 12, 0,      1, kInt,   "st", nullptr },
        { "fine",    "Fine",     -100, 100, 0,     1, kFloat, "ct", nullptr },
        { "glide",   "Glide",       0, 2, 0,       0.4f, kFloat, "s", nullptr },
        { "voices",  "Voices",      1, 16, 8,      1, kInt,   "", nullptr },
        { "mode",    "Play",        0, 2, 0,       1, kChoice, "", "Poly|Mono|Legato" },
        { "bend",    "Bend range",  0, 24, 2,      1, kInt,   "st", nullptr },

        { "f1type",  "Model",       0, 5, 1,       1, kChoice, "", "Off|Ladder|State|Scream|Comb|Vowel" },
        { "f1cut",   "Cutoff",     20, 20000, 9000, 0.25f, kFloat, "Hz", nullptr },
        { "f1res",   "Resonance",   0, 1, 0.15f,   1, kFloat, "%", nullptr },
        { "f1drive", "Drive",       0, 1, 0.1f,    1, kFloat, "%", nullptr },
        { "f1morph", "Morph",       0, 1, 0,       1, kFloat, "%", nullptr },
        { "f1key",   "Key track",   0, 1, 0.3f,    1, kFloat, "%", nullptr },
        { "f1env",   "Envelope",   -1, 1, 0,       1, kFloat, "%", nullptr },
        { "f1lfo",   "LFO",        -1, 1, 0,       1, kFloat, "%", nullptr },

        { "f2type",  "Model",       0, 5, 0,       1, kChoice, "", "Off|Ladder|State|Scream|Comb|Vowel" },
        { "f2cut",   "Cutoff",     20, 20000, 1200, 0.25f, kFloat, "Hz", nullptr },
        { "f2res",   "Resonance",   0, 1, 0.3f,    1, kFloat, "%", nullptr },
        { "f2drive", "Drive",       0, 1, 0,       1, kFloat, "%", nullptr },
        { "f2morph", "Morph",       0, 1, 0,       1, kFloat, "%", nullptr },
        { "f2key",   "Key track",   0, 1, 0,       1, kFloat, "%", nullptr },
        { "f2env",   "Envelope",   -1, 1, 0,       1, kFloat, "%", nullptr },
        { "f2lfo",   "LFO",        -1, 1, 0,       1, kFloat, "%", nullptr },

        { "route",   "Serial to parallel", 0, 1, 0, 1, kFloat, "%", nullptr },

        { "ampA",    "Attack",  0.001f, 10, 0.004f, 0.3f, kFloat, "s", nullptr },
        { "ampD",    "Decay",   0.001f, 10, 0.3f,   0.3f, kFloat, "s", nullptr },
        { "ampS",    "Sustain", 0, 1, 0.8f,         1, kFloat, "%", nullptr },
        { "ampR",    "Release", 0.001f, 15, 0.35f,  0.3f, kFloat, "s", nullptr },
        { "fltA",    "Attack",  0.001f, 10, 0.004f, 0.3f, kFloat, "s", nullptr },
        { "fltD",    "Decay",   0.001f, 10, 0.5f,   0.3f, kFloat, "s", nullptr },
        { "fltS",    "Sustain", 0, 1, 0.3f,         1, kFloat, "%", nullptr },
        { "fltR",    "Release", 0.001f, 15, 0.5f,   0.3f, kFloat, "s", nullptr },

        { "velAmp",  "Velocity to level",  0, 1, 0.5f, 1, kFloat, "%", nullptr },
        { "velCut",  "Velocity to cutoff", 0, 1, 0.2f, 1, kFloat, "%", nullptr },
        { "wheelCut","Wheel to cutoff",    0, 1, 0.5f, 1, kFloat, "%", nullptr },

        { "lfoRate", "Rate",     0.02f, 20, 0.3f,  0.4f, kFloat, "Hz", nullptr },
        { "lfoShape","Wave",        0, 3, 0,       1, kChoice, "", "Sine|Triangle|Ramp|Random" },
        { "lfoDet",  "To detune",   0, 1, 0,       1, kFloat, "%", nullptr },
        { "lfoPitch","To pitch",    0, 1, 0,       1, kFloat, "%", nullptr },

        { "dlyMix",  "Delay",       0, 1, 0,       1, kFloat, "%", nullptr },
        { "dlyTime", "Delay time",  0, 5, 2,       1, kChoice, "", "1/16|1/8|1/8 dotted|1/4|1/4 dotted|1/2" },
        { "dlyFb",   "Feedback",    0, 0.95f, 0.4f, 1, kFloat, "%", nullptr },
        { "revMix",  "Reverb",      0, 1, 0.2f,    1, kFloat, "%", nullptr },
        { "revSize", "Size",        0, 1, 0.6f,    1, kFloat, "%", nullptr },
        { "revDamp", "Damping",     0, 1, 0.4f,    1, kFloat, "%", nullptr },

        { "hyper",   "Hyper",       0, 1, 0,       1, kFloat, "%", nullptr },
        { "hyperDet","Hyper detune",0, 1, 0.4f,    1, kFloat, "%", nullptr },
        { "comp",    "Compress",    0, 1, 0,       1, kFloat, "%", nullptr },

        { "volume",  "Volume",    -24, 12, 0,      1, kFloat, "dB", nullptr },
        { "eco",     "Quality",     0, 1, 0,       1, kChoice, "", "Full|Eco" },
        { "threads", "CPU cores",   1, 8, 4,       1, kInt,   "", nullptr },
    };
    return d[p];
}

// Machine settings, not part of a sound: patches leave these alone.
inline bool isMachineParam(int p) { return p == pEco || p == pThreads; }

inline void setDefaults(float* v) { for (int i = 0; i < kNumParams; ++i) v[i] = def(i).def; }

} // namespace sawhenge
