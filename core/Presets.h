// Sawhenge factory patches. Anything a patch does not mention stays at its default (Params.h).
// After editing, run tools/calibrate.sh to regenerate PresetTrim.h so the patches stay level-matched.
#pragma once
#include "Params.h"
#include <utility>
#include <vector>

namespace sawhenge {

struct Patch {
    const char* name;
    const char* group;
    std::vector<std::pair<int, float>> v;
};

inline const std::vector<Patch>& factoryPatches()
{
    static const std::vector<Patch> p = {
        { "Init", "Start", {} },

        // ---- Leads
        { "Colossus", "Leads", { { pCount, 1024 }, { pHigh, 0.5f }, { pLow, 0.25f }, { pDetune, 0.36f }, { pFocus, 0.3f },
            { pF1Cut, 5200 }, { pF1Res, 0.18f }, { pF1Env, 0.25f }, { pF1Key, 0.5f }, { pFltD, 0.9f }, { pFltS, 0.45f },
            { pAmpR, 0.5f }, { pRevMix, 0.3f }, { pRevSize, 0.7f }, { pDlyMix, 0.22f } } },
        { "Solstice Lead", "Leads", { { pCount, 512 }, { pHigh, 0.7f }, { pDetune, 0.4f }, { pShape, 2 }, { pF1Cut, 7000 },
            { pF1Res, 0.1f }, { pF1Key, 0.6f }, { pAmpA, 0.02f }, { pAmpR, 0.9f }, { pRevMix, 0.5f }, { pRevSize, 0.85f },
            { pDlyMix, 0.25f }, { pDlyTime, 4 } } },
        { "Anjuna Air", "Leads", { { pCount, 96 }, { pHigh, 0.35f }, { pDetune, 0.3f }, { pAir, 0.8f }, { pF1Type, fState },
            { pF1Cut, 3800 }, { pF1Res, 0.3f }, { pF1Env, 0.3f }, { pF1Key, 0.7f }, { pFltD, 0.6f }, { pAmpR, 0.45f },
            { pRevMix, 0.35f }, { pDlyMix, 0.3f }, { pDlyTime, 2 }, { pDlyFb, 0.5f } } },
        { "Laser Unison", "Leads", { { pCount, 256 }, { pPhase, 0.0f }, { pDetune, 0.22f }, { pShape, 1 }, { pDrift, 0.0f },
            { pF1Cut, 9000 }, { pF1Env, 0.2f }, { pFltD, 0.25f }, { pFltS, 0.2f }, { pAmpD, 0.5f }, { pAmpS, 0.6f },
            { pRevMix, 0.25f }, { pDlyMix, 0.2f } } },
        { "Acid Scream", "Leads", { { pCount, 5 }, { pDetune, 0.12f }, { pMode, 2 }, { pGlide, 0.12f }, { pF1Type, fScream },
            { pF1Cut, 420 }, { pF1Res, 0.86f }, { pF1Drive, 0.55f }, { pF1Env, 0.55f }, { pF1Key, 0.4f }, { pFltD, 0.3f },
            { pFltS, 0.15f }, { pAmpS, 1.0f }, { pAmpR, 0.12f }, { pWidth, 0.3f }, { pRevMix, 0.12f }, { pDlyMix, 0.25f },
            { pDlyTime, 2 } } },
        { "Vowel Lead", "Leads", { { pCount, 64 }, { pDetune, 0.25f }, { pMode, 2 }, { pGlide, 0.08f }, { pF1Type, fVowel },
            { pF1Cut, 1000 }, { pF1Res, 0.45f }, { pF1Morph, 0.1f }, { pF1Lfo, 0.0f }, { pF2Type, fLadder }, { pF2Cut, 6000 },
            { pLfoRate, 0.25f }, { pRevMix, 0.3f }, { pDlyMix, 0.2f } } },
        { "Vacuum", "Leads", { { pCount, 24 }, { pDetune, 0.55f }, { pLow, 0.8f }, { pHigh, 0.3f }, { pShape, 0 },
            { pLfoRate, 5.5f }, { pLfoPitch, 0.35f }, { pGlide, 0.1f }, { pMode, 1 }, { pF1Type, fState }, { pF1Cut, 2600 },
            { pF1Res, 0.35f }, { pF1Drive, 0.4f }, { pF1Env, 0.2f }, { pRevMix, 0.2f } } },

        // ---- Plucks
        { "Trance Pluck", "Plucks", { { pCount, 128 }, { pHigh, 0.3f }, { pDetune, 0.3f }, { pF1Cut, 320 }, { pF1Res, 0.22f },
            { pF1Env, 0.62f }, { pF1Key, 0.5f }, { pFltD, 0.22f }, { pFltS, 0.05f }, { pFltR, 0.3f }, { pAmpD, 0.45f },
            { pAmpS, 0.0f }, { pAmpR, 0.4f }, { pRevMix, 0.35f }, { pDlyMix, 0.35f }, { pDlyTime, 2 }, { pDlyFb, 0.55f } } },
        { "Ladder Pluck", "Plucks", { { pCount, 32 }, { pDetune, 0.2f }, { pF1Cut, 180 }, { pF1Res, 0.55f }, { pF1Drive, 0.3f },
            { pF1Env, 0.7f }, { pFltD, 0.14f }, { pFltS, 0.0f }, { pAmpD, 0.3f }, { pAmpS, 0.0f }, { pAmpR, 0.25f },
            { pRevMix, 0.2f }, { pDlyMix, 0.25f }, { pDlyTime, 1 } } },
        { "Glass Pluck", "Plucks", { { pCount, 48 }, { pHigh, 0.6f }, { pDetune, 0.18f }, { pF1Type, fComb }, { pF1Cut, 880 },
            { pF1Res, 0.75f }, { pF1Morph, 0.35f }, { pF1Key, 1.0f }, { pF2Type, fState }, { pF2Cut, 500 }, { pF2Morph, 0.66f },
            { pAmpD, 0.5f }, { pAmpS, 0.0f }, { pAmpR, 0.6f }, { pRevMix, 0.45f }, { pRevSize, 0.75f } } },
        { "Short Stab", "Plucks", { { pCount, 200 }, { pLow, 0.4f }, { pDetune, 0.34f }, { pF1Cut, 2400 }, { pF1Env, 0.3f },
            { pFltD, 0.12f }, { pFltS, 0.1f }, { pAmpD, 0.16f }, { pAmpS, 0.0f }, { pAmpR, 0.14f }, { pRevMix, 0.3f },
            { pDlyMix, 0.3f }, { pDlyTime, 2 } } },
        { "Rave Stab", "Plucks", { { pCount, 9 }, { pDetune, 0.42f }, { pLow, 0.6f }, { pF1Type, fScream }, { pF1Cut, 1500 },
            { pF1Res, 0.4f }, { pF1Drive, 0.5f }, { pF1Env, 0.35f }, { pFltD, 0.2f }, { pAmpD, 0.3f }, { pAmpS, 0.3f },
            { pAmpR, 0.2f }, { pRevMix, 0.25f } } },

        // ---- Pads
        { "Wall Of Saws", "Pads", { { pCount, 1024 }, { pLow, 1.0f }, { pHigh, 1.0f }, { pDetune, 0.5f }, { pShape, 2 },
            { pFocus, 0.1f }, { pWidth, 1.0f }, { pF1Cut, 3000 }, { pF1Res, 0.1f }, { pF1Lfo, 0.15f }, { pLfoRate, 0.08f },
            { pAmpA, 1.2f }, { pAmpR, 2.5f }, { pAmpS, 1.0f }, { pRevMix, 0.5f }, { pRevSize, 0.9f } } },
        { "Slow Tide", "Pads", { { pCount, 300 }, { pLow, 0.5f }, { pDetune, 0.38f }, { pF1Type, fState }, { pF1Cut, 900 },
            { pF1Res, 0.4f }, { pF1Lfo, 0.4f }, { pLfoRate, 0.07f }, { pLfoShape, 1 }, { pAmpA, 1.8f }, { pAmpS, 1.0f },
            { pAmpR, 3.0f }, { pRevMix, 0.45f }, { pRevSize, 0.85f }, { pDlyMix, 0.2f }, { pDlyTime, 4 } } },
        { "Druid Choir", "Pads", { { pCount, 400 }, { pHigh, 0.4f }, { pDetune, 0.45f }, { pShape, 2 }, { pF1Type, fVowel },
            { pF1Cut, 1000 }, { pF1Res, 0.35f }, { pF1Morph, 0.0f }, { pF2Type, fVowel }, { pF2Cut, 1250 }, { pF2Res, 0.35f },
            { pF2Morph, 0.75f }, { pRoute, 1.0f }, { pAmpA, 0.9f }, { pAmpS, 1.0f }, { pAmpR, 2.2f }, { pRevMix, 0.55f },
            { pRevSize, 0.9f } } },
        { "Salisbury Dawn", "Pads", { { pCount, 700 }, { pHigh, 0.9f }, { pDetune, 0.3f }, { pLfoDetune, 0.6f }, { pLfoRate, 0.05f },
            { pAir, 1.0f }, { pF1Type, fState }, { pF1Cut, 1400 }, { pF1Morph, 0.5f }, { pF1Res, 0.2f }, { pF1Key, 0.8f },
            { pAmpA, 2.5f }, { pAmpS, 1.0f }, { pAmpR, 4.0f }, { pRevMix, 0.6f }, { pRevSize, 0.95f }, { pRevDamp, 0.2f } } },
        { "Notch Drift", "Pads", { { pCount, 160 }, { pLow, 0.6f }, { pDetune, 0.34f }, { pF1Type, fState }, { pF1Cut, 1100 },
            { pF1Morph, 1.0f }, { pF1Res, 0.55f }, { pF1Lfo, 0.5f }, { pLfoRate, 0.11f }, { pAmpA, 0.6f }, { pAmpS, 1.0f },
            { pAmpR, 1.8f }, { pRevMix, 0.4f } } },
        { "Heel Stone", "Pads", { { pCount, 512 }, { pDetune, 0.42f }, { pShape, 2 }, { pF1Type, fComb }, { pF1Cut, 330 },
            { pF1Res, 0.6f }, { pF1Morph, 0.5f }, { pF1Key, 1.0f }, { pF1Lfo, 0.04f }, { pLfoRate, 0.2f }, { pF2Type, fLadder },
            { pF2Cut, 4000 }, { pAmpA, 0.8f }, { pAmpS, 1.0f }, { pAmpR, 2.0f }, { pRevMix, 0.5f }, { pRevSize, 0.8f } } },

        // ---- Bass
        { "Drag Bass", "Bass", { { pCount, 12 }, { pOct, -2 }, { pDetune, 0.2f }, { pWidth, 0.25f }, { pSub, 0.6f },
            { pMode, 2 }, { pGlide, 0.35f }, { pF1Cut, 240 }, { pF1Res, 0.3f }, { pF1Drive, 0.45f }, { pF1Env, 0.3f },
            { pF1Key, 0.5f }, { pFltD, 0.35f }, { pFltS, 0.3f }, { pAmpS, 1.0f }, { pAmpR, 0.15f }, { pRevMix, 0.0f },
            { pAir, 0.0f } } },
        { "Reese Mass", "Bass", { { pCount, 40 }, { pOct, -2 }, { pDetune, 0.36f }, { pShape, 1 }, { pWidth, 0.6f },
            { pSub, 0.4f }, { pMode, 1 }, { pF1Type, fState }, { pF1Cut, 500 }, { pF1Res, 0.3f }, { pF1Drive, 0.5f },
            { pF1Lfo, 0.25f }, { pLfoRate, 0.15f }, { pAmpS, 1.0f }, { pAmpR, 0.2f }, { pRevMix, 0.05f }, { pAir, 0.0f } } },
        { "Rolling Bass", "Bass", { { pCount, 7 }, { pOct, -2 }, { pDetune, 0.14f }, { pWidth, 0.2f }, { pSub, 0.35f },
            { pMode, 1 }, { pF1Cut, 150 }, { pF1Res, 0.25f }, { pF1Drive, 0.3f }, { pF1Env, 0.45f }, { pFltD, 0.12f },
            { pFltS, 0.0f }, { pAmpD, 0.22f }, { pAmpS, 0.0f }, { pAmpR, 0.08f }, { pRevMix, 0.0f }, { pAir, 0.0f } } },
        { "Sub Saw", "Bass", { { pCount, 3 }, { pOct, -2 }, { pDetune, 0.1f }, { pWidth, 0.1f }, { pSub, 0.9f }, { pMode, 1 },
            { pF1Cut, 300 }, { pF1Res, 0.1f }, { pF1Key, 0.6f }, { pAmpS, 1.0f }, { pAmpR, 0.1f }, { pRevMix, 0.0f },
            { pAir, 0.0f } } },

        // ---- Chords
        { "Supersaw Seven", "Chords", { { pCount, 7 }, { pDetune, 0.4f }, { pShape, 0 }, { pFocus, 0.0f }, { pAir, 1.0f },
            { pF1Cut, 8000 }, { pF1Res, 0.05f }, { pAmpR, 0.4f }, { pRevMix, 0.25f } } },
        { "Hyper Nine", "Chords", { { pCount, 9 }, { pDetune, 0.38f }, { pSub, 0.3f }, { pF1Cut, 7000 }, { pF1Env, 0.15f },
            { pAmpR, 0.45f }, { pRevMix, 0.25f }, { pDlyMix, 0.15f } } },
        { "Trilithon Chord", "Chords", { { pCount, 640 }, { pLow, 0.5f }, { pHigh, 0.4f }, { pDetune, 0.33f }, { pF1Cut, 4200 },
            { pF1Res, 0.12f }, { pF1Env, 0.2f }, { pFltD, 1.2f }, { pAmpA, 0.01f }, { pAmpR, 0.7f }, { pRevMix, 0.4f },
            { pRevSize, 0.75f } } },
        { "Soft Polysynth", "Chords", { { pCount, 16 }, { pDetune, 0.2f }, { pF1Cut, 1400 }, { pF1Res, 0.2f }, { pF1Env, 0.25f },
            { pFltA, 0.05f }, { pFltD, 0.8f }, { pAmpA, 0.03f }, { pAmpR, 0.8f }, { pRevMix, 0.3f } } },
        { "Offbeat Organ Saw", "Chords", { { pCount, 80 }, { pHigh, 1.0f }, { pLow, 0.7f }, { pDetune, 0.16f }, { pShape, 1 },
            { pF1Type, fState }, { pF1Cut, 2000 }, { pF1Morph, 0.33f }, { pF1Res, 0.2f }, { pF1Key, 1.0f }, { pAmpD, 0.2f },
            { pAmpS, 0.4f }, { pAmpR, 0.15f }, { pRevMix, 0.25f }, { pDlyMix, 0.2f }, { pDlyTime, 1 } } },

        // ---- Textures
        { "Swarm Rise", "Textures", { { pCount, 1024 }, { pHigh, 0.8f }, { pDetune, 0.1f }, { pLfoDetune, 1.0f },
            { pLfoRate, 0.04f }, { pLfoShape, 2 }, { pShape, 1 }, { pF1Type, fState }, { pF1Cut, 800 }, { pF1Morph, 0.66f },
            { pF1Lfo, -0.3f }, { pAmpA, 3.0f }, { pAmpS, 1.0f }, { pAmpR, 3.0f }, { pRevMix, 0.5f } } },
        { "Jet Wash", "Textures", { { pCount, 300 }, { pNoise, 0.7f }, { pDetune, 0.7f }, { pShape, 2 }, { pF1Type, fComb },
            { pF1Cut, 500 }, { pF1Res, 0.85f }, { pF1Morph, 0.2f }, { pF1Lfo, 0.5f }, { pLfoRate, 0.09f }, { pAmpA, 1.0f },
            { pAmpS, 1.0f }, { pAmpR, 2.0f }, { pRevMix, 0.4f } } },
        { "Radio Vowels", "Textures", { { pCount, 20 }, { pDetune, 0.3f }, { pF1Type, fVowel }, { pF1Cut, 1100 },
            { pF1Res, 0.6f }, { pF1Morph, 0.5f }, { pF1Lfo, 0.12f }, { pLfoRate, 2.2f }, { pLfoShape, 3 }, { pF2Type, fScream },
            { pF2Cut, 900 }, { pF2Morph, 0.5f }, { pF2Res, 0.3f }, { pF2Drive, 0.4f }, { pRevMix, 0.3f }, { pDlyMix, 0.3f } } },
        { "Single Tooth", "Textures", { { pCount, 1 }, { pDrift, 0.0f }, { pAir, 0.0f }, { pF1Cut, 12000 }, { pF1Res, 0.0f },
            { pF1Drive, 0.0f }, { pRevMix, 0.0f } } },
    };
    return p;
}

} // namespace sawhenge
