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
        { "Colossus", "Leads", {  { pHyper, 0.3f }, { pComp, 0.3f },{ pCount, 1024 }, { pHigh, 0.5f }, { pLow, 0.25f }, { pDetune, 0.36f }, { pFocus, 0.3f },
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
        { "Trance Pluck", "Plucks", {  { pComp, 0.3f },{ pCount, 128 }, { pHigh, 0.3f }, { pDetune, 0.3f }, { pF1Cut, 320 }, { pF1Res, 0.22f },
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
        { "Reese Mass", "Bass", {  { pHyper, 0.3f }, { pComp, 0.4f },{ pCount, 40 }, { pOct, -2 }, { pDetune, 0.36f }, { pShape, 1 }, { pWidth, 0.6f },
            { pSub, 0.4f }, { pMode, 1 }, { pF1Type, fState }, { pF1Cut, 500 }, { pF1Res, 0.3f }, { pF1Drive, 0.5f },
            { pF1Lfo, 0.25f }, { pLfoRate, 0.15f }, { pAmpS, 1.0f }, { pAmpR, 0.2f }, { pRevMix, 0.05f }, { pAir, 0.0f } } },
        { "Rolling Bass", "Bass", { { pCount, 7 }, { pOct, -2 }, { pDetune, 0.14f }, { pWidth, 0.2f }, { pSub, 0.35f },
            { pMode, 1 }, { pF1Cut, 150 }, { pF1Res, 0.25f }, { pF1Drive, 0.3f }, { pF1Env, 0.45f }, { pFltD, 0.12f },
            { pFltS, 0.0f }, { pAmpD, 0.22f }, { pAmpS, 0.0f }, { pAmpR, 0.08f }, { pRevMix, 0.0f }, { pAir, 0.0f } } },
        { "Sub Saw", "Bass", { { pCount, 3 }, { pOct, -2 }, { pDetune, 0.1f }, { pWidth, 0.1f }, { pSub, 0.9f }, { pMode, 1 },
            { pF1Cut, 300 }, { pF1Res, 0.1f }, { pF1Key, 0.6f }, { pAmpS, 1.0f }, { pAmpR, 0.1f }, { pRevMix, 0.0f },
            { pAir, 0.0f } } },

        // ---- Chords
        { "Supersaw Seven", "Chords", {  { pHyper, 0.5f }, { pHyperDet, 0.5f },{ pCount, 7 }, { pDetune, 0.4f }, { pShape, 0 }, { pFocus, 0.0f }, { pAir, 1.0f },
            { pF1Cut, 8000 }, { pF1Res, 0.05f }, { pAmpR, 0.4f }, { pRevMix, 0.25f } } },
        { "Hyper Nine", "Chords", { { pCount, 9 }, { pDetune, 0.38f }, { pSub, 0.3f }, { pF1Cut, 7000 }, { pF1Env, 0.15f },
            { pAmpR, 0.45f }, { pRevMix, 0.25f }, { pDlyMix, 0.15f } } },
        { "Trilithon Chord", "Chords", {  { pComp, 0.35f },{ pCount, 640 }, { pLow, 0.5f }, { pHigh, 0.4f }, { pDetune, 0.33f }, { pF1Cut, 4200 },
            { pF1Res, 0.12f }, { pF1Env, 0.2f }, { pFltD, 1.2f }, { pAmpA, 0.01f }, { pAmpR, 0.7f }, { pRevMix, 0.4f },
            { pRevSize, 0.75f } } },
        { "Soft Polysynth", "Chords", {  { pHyper, 0.45f }, { pHyperDet, 0.6f },{ pCount, 16 }, { pDetune, 0.2f }, { pF1Cut, 1400 }, { pF1Res, 0.2f }, { pF1Env, 0.25f },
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
        // ---- more leads
        { "Equinox", "Leads", { { pCount, 768 }, { pHigh, 0.6f }, { pDetune, 0.33f }, { pF1Cut, 6400 }, { pF1Res, 0.2f }, { pF1Key, 0.6f }, { pF1Env, 0.15f }, { pAmpR, 0.6f }, { pRevMix, 0.35f }, { pDlyMix, 0.28f }, { pDlyTime, 2 }, { pDlyFb, 0.5f } } },
        { "Midsummer", "Leads", { { pCount, 384 }, { pHigh, 0.8f }, { pLow, 0.2f }, { pDetune, 0.42f }, { pShape, 2 }, { pAir, 0.9f }, { pF1Type, fState }, { pF1Cut, 5200 }, { pF1Res, 0.25f }, { pF1Key, 0.7f }, { pAmpA, 0.012f }, { pAmpR, 0.7f }, { pRevMix, 0.4f }, { pRevSize, 0.8f }, { pDlyMix, 0.2f } } },
        { "Avebury", "Leads", { { pCount, 48 }, { pDetune, 0.28f }, { pHigh, 0.4f }, { pF1Cut, 4200 }, { pF1Res, 0.3f }, { pF1Env, 0.3f }, { pFltD, 0.4f }, { pF1Key, 0.8f }, { pAmpR, 0.4f }, { pRevMix, 0.3f }, { pDlyMix, 0.3f }, { pDlyTime, 2 } } },
        { "Flat Out", "Leads", {  { pHyper, 0.4f }, { pComp, 0.6f },{ pCount, 1024 }, { pHigh, 1.0f }, { pDetune, 0.48f }, { pFocus, 0.0f }, { pWidth, 1.0f }, { pF1Cut, 12000 }, { pF1Res, 0.0f }, { pF1Drive, 0.3f }, { pAmpR, 0.5f }, { pRevMix, 0.3f }, { pDlyMix, 0.2f } } },
        { "Thin Blade", "Leads", { { pCount, 3 }, { pDetune, 0.16f }, { pMode, 2 }, { pGlide, 0.06f }, { pF1Cut, 3000 }, { pF1Res, 0.35f }, { pF1Env, 0.35f }, { pFltD, 0.3f }, { pF1Key, 0.7f }, { pWidth, 0.5f }, { pRevMix, 0.25f }, { pDlyMix, 0.3f } } },
        { "Portamento Sun", "Leads", { { pCount, 160 }, { pDetune, 0.3f }, { pHigh, 0.5f }, { pMode, 2 }, { pGlide, 0.25f }, { pF1Cut, 5000 }, { pF1Res, 0.2f }, { pF1Key, 0.6f }, { pLfoRate, 5.0f }, { pLfoPitch, 0.25f }, { pRevMix, 0.35f }, { pDlyMix, 0.3f }, { pDlyTime, 4 } } },
        { "Sirens", "Leads", { { pCount, 64 }, { pDetune, 0.2f }, { pMode, 2 }, { pGlide, 0.5f }, { pF1Type, fState }, { pF1Cut, 1800 }, { pF1Morph, 0.33f }, { pF1Res, 0.5f }, { pF1Key, 1.0f }, { pF1Drive, 0.3f }, { pRevMix, 0.4f }, { pDlyMix, 0.35f } } },
        { "Hard Edge", "Leads", { { pCount, 128 }, { pPhase, 0.0f }, { pDetune, 0.3f }, { pF1Type, fScream }, { pF1Cut, 3800 }, { pF1Res, 0.35f }, { pF1Drive, 0.6f }, { pF1Env, 0.2f }, { pFltD, 0.2f }, { pAmpR, 0.3f }, { pRevMix, 0.2f }, { pDlyMix, 0.2f } } },
        { "Talking Lead", "Leads", { { pCount, 96 }, { pDetune, 0.26f }, { pMode, 2 }, { pGlide, 0.05f }, { pF1Type, fVowel }, { pF1Cut, 1100 }, { pF1Res, 0.5f }, { pF1Morph, 0.5f }, { pF1Lfo, 0.0f }, { pF1Env, 0.08f }, { pFltD, 0.4f }, { pRevMix, 0.3f }, { pDlyMix, 0.25f } } },
        { "Fifth Up", "Leads", { { pCount, 200 }, { pDetune, 0.3f }, { pHigh, 0.5f }, { pSemi, 7 }, { pLow, 0.9f }, { pF1Cut, 5600 }, { pF1Res, 0.15f }, { pAmpR, 0.5f }, { pRevMix, 0.35f }, { pDlyMix, 0.2f } } },
        { "Comb Lead", "Leads", { { pCount, 32 }, { pDetune, 0.22f }, { pF1Type, fComb }, { pF1Cut, 440 }, { pF1Key, 1.0f }, { pF1Res, 0.55f }, { pF1Morph, 0.3f }, { pF2Type, fLadder }, { pF2Cut, 5000 }, { pF2Env, 0.2f }, { pRevMix, 0.3f }, { pDlyMix, 0.25f } } },
        { "Whistle Stone", "Leads", { { pCount, 12 }, { pDetune, 0.1f }, { pMode, 2 }, { pGlide, 0.1f }, { pF1Cut, 1400 }, { pF1Res, 0.92f }, { pF1Key, 1.0f }, { pF1Drive, 0.2f }, { pLfoRate, 5.5f }, { pLfoPitch, 0.2f }, { pRevMix, 0.45f }, { pDlyMix, 0.3f } } },

        // ---- more plucks
        { "Henge Pluck", "Plucks", { { pCount, 512 }, { pHigh, 0.5f }, { pDetune, 0.34f }, { pF1Cut, 260 }, { pF1Res, 0.2f }, { pF1Env, 0.68f }, { pF1Key, 0.6f }, { pFltD, 0.28f }, { pFltS, 0.04f }, { pAmpD, 0.6f }, { pAmpS, 0.0f }, { pAmpR, 0.5f }, { pRevMix, 0.4f }, { pDlyMix, 0.35f }, { pDlyTime, 2 }, { pDlyFb, 0.55f } } },
        { "Dew", "Plucks", { { pCount, 24 }, { pHigh, 0.7f }, { pDetune, 0.16f }, { pF1Type, fState }, { pF1Cut, 700 }, { pF1Env, 0.5f }, { pF1Res, 0.3f }, { pFltD, 0.1f }, { pFltS, 0.0f }, { pAmpD, 0.25f }, { pAmpS, 0.0f }, { pAmpR, 0.3f }, { pRevMix, 0.45f }, { pDlyMix, 0.3f }, { pDlyTime, 1 } } },
        { "Bright Sixteenths", "Plucks", { { pCount, 96 }, { pDetune, 0.28f }, { pF1Cut, 900 }, { pF1Env, 0.5f }, { pF1Res, 0.15f }, { pFltD, 0.1f }, { pFltS, 0.1f }, { pAmpD, 0.14f }, { pAmpS, 0.0f }, { pAmpR, 0.12f }, { pRevMix, 0.25f }, { pDlyMix, 0.3f }, { pDlyTime, 2 }, { pDlyFb, 0.45f } } },
        { "Rubber Pluck", "Plucks", { { pCount, 8 }, { pDetune, 0.14f }, { pF1Cut, 200 }, { pF1Res, 0.7f }, { pF1Env, 0.6f }, { pFltD, 0.18f }, { pFltS, 0.0f }, { pF1Drive, 0.35f }, { pAmpD, 0.3f }, { pAmpS, 0.0f }, { pAmpR, 0.2f }, { pRevMix, 0.15f }, { pDlyMix, 0.2f } } },
        { "Scream Pluck", "Plucks", { { pCount, 16 }, { pDetune, 0.2f }, { pF1Type, fScream }, { pF1Cut, 300 }, { pF1Res, 0.75f }, { pF1Env, 0.6f }, { pFltD, 0.16f }, { pFltS, 0.0f }, { pF1Drive, 0.4f }, { pAmpD, 0.3f }, { pAmpS, 0.0f }, { pAmpR, 0.2f }, { pRevMix, 0.2f }, { pDlyMix, 0.25f } } },
        { "Vowel Pluck", "Plucks", { { pCount, 64 }, { pDetune, 0.24f }, { pF1Type, fVowel }, { pF1Cut, 700 }, { pF1Res, 0.45f }, { pF1Morph, 0.0f }, { pF1Env, 0.12f }, { pFltD, 0.2f }, { pFltS, 0.0f }, { pAmpD, 0.4f }, { pAmpS, 0.0f }, { pAmpR, 0.3f }, { pRevMix, 0.35f }, { pDlyMix, 0.25f } } },
        { "Kalimba Saw", "Plucks", { { pCount, 6 }, { pDetune, 0.08f }, { pHigh, 0.8f }, { pF1Type, fComb }, { pF1Cut, 440 }, { pF1Key, 1.0f }, { pF1Res, 0.9f }, { pF1Morph, 0.6f }, { pAmpD, 0.08f }, { pAmpS, 0.0f }, { pAmpR, 1.2f }, { pAmpA, 0.001f }, { pRevMix, 0.4f } } },
        { "Long Tail Pluck", "Plucks", { { pCount, 256 }, { pHigh, 0.4f }, { pLow, 0.3f }, { pDetune, 0.36f }, { pF1Cut, 400 }, { pF1Env, 0.55f }, { pFltD, 0.7f }, { pFltS, 0.0f }, { pFltR, 1.2f }, { pAmpD, 1.4f }, { pAmpS, 0.0f }, { pAmpR, 1.4f }, { pRevMix, 0.5f }, { pRevSize, 0.85f }, { pDlyMix, 0.3f }, { pDlyTime, 4 } } },
        { "Tick", "Plucks", { { pCount, 1024 }, { pPhase, 0.0f }, { pDetune, 0.6f }, { pF1Cut, 6000 }, { pAmpD, 0.05f }, { pAmpS, 0.0f }, { pAmpR, 0.05f }, { pRevMix, 0.4f }, { pDlyMix, 0.4f }, { pDlyTime, 2 }, { pDlyFb, 0.6f } } },
        { "Donk", "Plucks", { { pCount, 5 }, { pOct, -1 }, { pDetune, 0.1f }, { pF1Cut, 500 }, { pF1Res, 0.6f }, { pF1Env, 0.5f }, { pFltD, 0.08f }, { pFltS, 0.0f }, { pF1Drive, 0.5f }, { pAmpD, 0.2f }, { pAmpS, 0.0f }, { pAmpR, 0.1f }, { pRevMix, 0.1f } } },

        // ---- more pads
        { "Standing Stones", "Pads", { { pCount, 640 }, { pLow, 0.7f }, { pHigh, 0.3f }, { pDetune, 0.4f }, { pF1Cut, 1600 }, { pF1Res, 0.15f }, { pF1Env, 0.25f }, { pFltA, 2.0f }, { pFltD, 3.0f }, { pAmpA, 1.4f }, { pAmpS, 1.0f }, { pAmpR, 2.8f }, { pRevMix, 0.5f }, { pRevSize, 0.9f } } },
        { "Morning Mist", "Pads", { { pCount, 300 }, { pHigh, 0.6f }, { pNoise, 0.15f }, { pDetune, 0.46f }, { pShape, 2 }, { pF1Type, fState }, { pF1Cut, 2400 }, { pF1Morph, 0.33f }, { pF1Res, 0.15f }, { pF1Key, 0.6f }, { pAmpA, 2.0f }, { pAmpS, 1.0f }, { pAmpR, 3.5f }, { pRevMix, 0.6f }, { pRevSize, 0.95f } } },
        { "Warm Circle", "Pads", { { pCount, 96 }, { pLow, 0.5f }, { pSub, 0.2f }, { pDetune, 0.3f }, { pF1Cut, 700 }, { pF1Res, 0.2f }, { pF1Key, 0.4f }, { pF1Lfo, 0.1f }, { pLfoRate, 0.12f }, { pAmpA, 0.7f }, { pAmpS, 1.0f }, { pAmpR, 1.6f }, { pRevMix, 0.35f } } },
        { "Glass Sky", "Pads", { { pCount, 512 }, { pHigh, 1.0f }, { pDetune, 0.25f }, { pAir, 1.0f }, { pF1Type, fState }, { pF1Cut, 2000 }, { pF1Morph, 0.66f }, { pF1Res, 0.2f }, { pF1Key, 0.9f }, { pAmpA, 1.2f }, { pAmpS, 1.0f }, { pAmpR, 3.0f }, { pRevMix, 0.6f }, { pRevSize, 0.9f }, { pRevDamp, 0.15f } } },
        { "Breathing Wall", "Pads", { { pCount, 1024 }, { pLow, 0.6f }, { pHigh, 0.6f }, { pDetune, 0.25f }, { pLfoDetune, 0.8f }, { pLfoRate, 0.1f }, { pLfoShape, 1 }, { pF1Cut, 2600 }, { pF1Lfo, 0.2f }, { pAmpA, 1.0f }, { pAmpS, 1.0f }, { pAmpR, 2.4f }, { pRevMix, 0.45f } } },
        { "Vowel Tide", "Pads", { { pCount, 256 }, { pDetune, 0.4f }, { pF1Type, fVowel }, { pF1Cut, 900 }, { pF1Res, 0.3f }, { pF1Morph, 0.4f }, { pF1Lfo, 0.1f }, { pLfoRate, 0.09f }, { pF2Type, fLadder }, { pF2Cut, 3500 }, { pAmpA, 1.5f }, { pAmpS, 1.0f }, { pAmpR, 2.6f }, { pRevMix, 0.5f } } },
        { "Dark Barrow", "Pads", { { pCount, 200 }, { pOct, -1 }, { pLow, 0.8f }, { pDetune, 0.36f }, { pF1Cut, 380 }, { pF1Res, 0.3f }, { pF1Drive, 0.3f }, { pF1Lfo, 0.2f }, { pLfoRate, 0.06f }, { pAmpA, 1.6f }, { pAmpS, 1.0f }, { pAmpR, 3.0f }, { pRevMix, 0.45f }, { pRevDamp, 0.7f } } },
        { "Twin Filters", "Pads", { { pCount, 400 }, { pDetune, 0.4f }, { pF1Type, fState }, { pF1Cut, 600 }, { pF1Morph, 0.33f }, { pF1Res, 0.5f }, { pF1Lfo, 0.3f }, { pF2Type, fState }, { pF2Cut, 2400 }, { pF2Morph, 0.33f }, { pF2Res, 0.5f }, { pF2Lfo, -0.3f }, { pRoute, 1.0f }, { pLfoRate, 0.1f }, { pAmpA, 0.9f }, { pAmpS, 1.0f }, { pAmpR, 2.0f }, { pRevMix, 0.45f } } },
        { "Soft Dawn", "Pads", { { pCount, 48 }, { pDetune, 0.26f }, { pHigh, 0.3f }, { pF1Cut, 1100 }, { pF1Res, 0.1f }, { pF1Env, 0.2f }, { pFltA, 1.5f }, { pAmpA, 0.5f }, { pAmpS, 0.9f }, { pAmpR, 1.5f }, { pRevMix, 0.4f } } },
        { "Resonant Sweep", "Pads", { { pCount, 320 }, { pLow, 0.4f }, { pDetune, 0.38f }, { pF1Cut, 500 }, { pF1Res, 0.6f }, { pF1Lfo, 0.6f }, { pLfoRate, 0.05f }, { pLfoShape, 1 }, { pAmpA, 0.8f }, { pAmpS, 1.0f }, { pAmpR, 2.0f }, { pRevMix, 0.4f }, { pDlyMix, 0.2f } } },
        { "Frost", "Pads", { { pCount, 700 }, { pHigh, 0.9f }, { pDetune, 0.52f }, { pShape, 2 }, { pAir, 1.0f }, { pF1Type, fComb }, { pF1Cut, 660 }, { pF1Key, 1.0f }, { pF1Res, 0.4f }, { pF1Morph, 0.7f }, { pF2Type, fState }, { pF2Cut, 900 }, { pF2Morph, 0.66f }, { pAmpA, 1.8f }, { pAmpS, 1.0f }, { pAmpR, 3.2f }, { pRevMix, 0.6f }, { pRevSize, 0.95f } } },
        { "Organ Loft", "Pads", { { pCount, 60 }, { pLow, 1.0f }, { pHigh, 1.0f }, { pDetune, 0.1f }, { pShape, 1 }, { pDrift, 0.5f }, { pF1Cut, 3000 }, { pF1Res, 0.05f }, { pAmpA, 0.08f }, { pAmpS, 1.0f }, { pAmpR, 0.6f }, { pRevMix, 0.55f }, { pRevSize, 0.9f } } },

        // ---- more bass
        { "Heel Bass", "Bass", { { pCount, 24 }, { pOct, -2 }, { pDetune, 0.24f }, { pWidth, 0.35f }, { pSub, 0.5f }, { pMode, 1 }, { pF1Cut, 320 }, { pF1Res, 0.2f }, { pF1Drive, 0.4f }, { pF1Env, 0.35f }, { pFltD, 0.25f }, { pFltS, 0.2f }, { pAmpS, 0.9f }, { pAmpR, 0.12f }, { pRevMix, 0.0f }, { pAir, 0.0f } } },
        { "Acid Line", "Bass", { { pCount, 1 }, { pOct, -1 }, { pMode, 2 }, { pGlide, 0.08f }, { pDrift, 0.0f }, { pF1Cut, 260 }, { pF1Res, 0.8f }, { pF1Drive, 0.45f }, { pF1Env, 0.5f }, { pFltD, 0.2f }, { pFltS, 0.05f }, { pVelCut, 0.6f }, { pAmpS, 1.0f }, { pAmpR, 0.08f }, { pRevMix, 0.05f }, { pDlyMix, 0.2f }, { pAir, 0.0f }, { pWidth, 0.0f } } },
        { "Wide Reese", "Bass", { { pCount, 128 }, { pOct, -2 }, { pDetune, 0.42f }, { pShape, 1 }, { pWidth, 1.0f }, { pSub, 0.5f }, { pMode, 1 }, { pF1Cut, 700 }, { pF1Res, 0.2f }, { pF1Drive, 0.6f }, { pF2Type, fState }, { pF2Cut, 900 }, { pF2Morph, 1.0f }, { pF2Res, 0.4f }, { pF2Lfo, 0.4f }, { pLfoRate, 0.2f }, { pAmpS, 1.0f }, { pAmpR, 0.2f }, { pRevMix, 0.05f }, { pAir, 0.0f } } },
        { "Offbeat Bass", "Bass", { { pCount, 9 }, { pOct, -2 }, { pDetune, 0.16f }, { pWidth, 0.2f }, { pSub, 0.4f }, { pMode, 1 }, { pF1Cut, 200 }, { pF1Res, 0.2f }, { pF1Env, 0.4f }, { pFltD, 0.16f }, { pFltS, 0.1f }, { pF1Drive, 0.35f }, { pAmpD, 0.3f }, { pAmpS, 0.4f }, { pAmpR, 0.06f }, { pRevMix, 0.0f }, { pAir, 0.0f } } },
        { "Growl", "Bass", { { pCount, 16 }, { pOct, -2 }, { pDetune, 0.3f }, { pMode, 2 }, { pGlide, 0.1f }, { pF1Type, fVowel }, { pF1Cut, 700 }, { pF1Res, 0.5f }, { pF1Morph, 0.6f }, { pF1Lfo, 0.15f }, { pF1Drive, 0.6f }, { pLfoRate, 3.0f }, { pSub, 0.5f }, { pAmpS, 1.0f }, { pAmpR, 0.15f }, { pRevMix, 0.05f }, { pAir, 0.0f } } },
        { "Scream Bass", "Bass", { { pCount, 4 }, { pOct, -2 }, { pDetune, 0.14f }, { pMode, 2 }, { pGlide, 0.06f }, { pF1Type, fScream }, { pF1Cut, 180 }, { pF1Res, 0.7f }, { pF1Drive, 0.6f }, { pF1Env, 0.45f }, { pFltD, 0.25f }, { pFltS, 0.2f }, { pSub, 0.4f }, { pAmpS, 1.0f }, { pAmpR, 0.1f }, { pRevMix, 0.0f }, { pAir, 0.0f }, { pWidth, 0.2f } } },
        { "Deep Drag", "Bass", { { pCount, 6 }, { pOct, -2 }, { pDetune, 0.12f }, { pWidth, 0.15f }, { pSub, 0.9f }, { pMode, 2 }, { pGlide, 0.6f }, { pF1Cut, 140 }, { pF1Res, 0.15f }, { pF1Key, 0.6f }, { pF1Drive, 0.3f }, { pAmpS, 1.0f }, { pAmpR, 0.2f }, { pRevMix, 0.0f }, { pAir, 0.0f } } },
        { "Pluck Bass", "Bass", { { pCount, 12 }, { pOct, -2 }, { pDetune, 0.18f }, { pWidth, 0.3f }, { pSub, 0.3f }, { pF1Cut, 120 }, { pF1Res, 0.35f }, { pF1Env, 0.6f }, { pFltD, 0.14f }, { pFltS, 0.0f }, { pAmpD, 0.35f }, { pAmpS, 0.0f }, { pAmpR, 0.1f }, { pRevMix, 0.05f }, { pAir, 0.0f } } },
        { "Hollow Bass", "Bass", { { pCount, 20 }, { pOct, -2 }, { pDetune, 0.2f }, { pMode, 1 }, { pF1Type, fComb }, { pF1Cut, 110 }, { pF1Key, 1.0f }, { pF1Res, 0.5f }, { pF1Morph, 0.6f }, { pF2Type, fLadder }, { pF2Cut, 600 }, { pF2Drive, 0.3f }, { pSub, 0.5f }, { pAmpS, 1.0f }, { pAmpR, 0.12f }, { pRevMix, 0.0f }, { pAir, 0.0f } } },
        { "Thousand Saw Bass", "Bass", {  { pComp, 0.5f },{ pCount, 1024 }, { pOct, -2 }, { pDetune, 0.3f }, { pWidth, 0.7f }, { pSub, 0.4f }, { pMode, 1 }, { pF1Cut, 450 }, { pF1Res, 0.15f }, { pF1Drive, 0.4f }, { pF1Env, 0.2f }, { pAmpS, 1.0f }, { pAmpR, 0.15f }, { pRevMix, 0.05f }, { pAir, 0.0f } } },

        // ---- more chords
        { "Festival Chord", "Chords", {  { pHyper, 0.25f }, { pComp, 0.45f },{ pCount, 900 }, { pHigh, 0.6f }, { pLow, 0.4f }, { pDetune, 0.37f }, { pF1Cut, 5200 }, { pF1Res, 0.1f }, { pF1Env, 0.2f }, { pFltD, 0.8f }, { pAmpR, 0.6f }, { pRevMix, 0.4f }, { pDlyMix, 0.15f } } },
        { "Gated Feel", "Chords", { { pCount, 256 }, { pDetune, 0.32f }, { pF1Type, fState }, { pF1Cut, 1200 }, { pF1Res, 0.3f }, { pF1Lfo, 0.5f }, { pLfoRate, 4.6f }, { pLfoShape, 2 }, { pAmpR, 0.3f }, { pRevMix, 0.3f }, { pDlyMix, 0.2f } } },
        { "Soft Seven", "Chords", { { pCount, 7 }, { pDetune, 0.3f }, { pF1Cut, 2200 }, { pF1Res, 0.15f }, { pF1Env, 0.2f }, { pFltD, 0.6f }, { pAmpA, 0.01f }, { pAmpR, 0.6f }, { pRevMix, 0.3f } } },
        { "Stab Minor", "Chords", { { pCount, 400 }, { pLow, 0.5f }, { pDetune, 0.35f }, { pF1Cut, 3200 }, { pF1Env, 0.25f }, { pFltD, 0.15f }, { pFltS, 0.2f }, { pAmpD, 0.25f }, { pAmpS, 0.2f }, { pAmpR, 0.2f }, { pRevMix, 0.35f }, { pDlyMix, 0.25f }, { pDlyTime, 2 } } },
        { "Brass Henge", "Chords", { { pCount, 20 }, { pDetune, 0.18f }, { pLow, 0.4f }, { pF1Cut, 500 }, { pF1Res, 0.15f }, { pF1Env, 0.4f }, { pFltA, 0.08f }, { pFltD, 0.5f }, { pFltS, 0.5f }, { pAmpA, 0.03f }, { pAmpR, 0.3f }, { pRevMix, 0.25f } } },
        { "Wide Fifths", "Chords", { { pCount, 300 }, { pDetune, 0.3f }, { pHigh, 0.5f }, { pF1Cut, 4000 }, { pF1Res, 0.1f }, { pF1Key, 0.5f }, { pWidth, 1.0f }, { pAmpR, 0.8f }, { pRevMix, 0.4f }, { pRevSize, 0.8f } } },
        { "Phase Chord", "Chords", { { pCount, 128 }, { pDetune, 0.28f }, { pF1Type, fState }, { pF1Cut, 1000 }, { pF1Morph, 1.0f }, { pF1Res, 0.6f }, { pF1Lfo, 0.4f }, { pLfoRate, 0.25f }, { pF2Type, fLadder }, { pF2Cut, 6000 }, { pAmpR, 0.6f }, { pRevMix, 0.3f } } },
        { "Old Polysynth", "Chords", {  { pHyper, 0.6f }, { pHyperDet, 0.7f },{ pCount, 2 }, { pDetune, 0.22f }, { pDrift, 0.8f }, { pF1Cut, 1800 }, { pF1Res, 0.3f }, { pF1Env, 0.3f }, { pFltD, 0.7f }, { pAmpA, 0.01f }, { pAmpR, 0.7f }, { pRevMix, 0.25f }, { pAir, 0.0f } } },
        { "Uplift", "Chords", {  { pHyper, 0.35f }, { pComp, 0.25f },{ pCount, 512 }, { pHigh, 0.8f }, { pDetune, 0.34f }, { pAir, 0.9f }, { pF1Cut, 7000 }, { pF1Res, 0.08f }, { pF1Key, 0.6f }, { pAmpA, 0.006f }, { pAmpR, 0.9f }, { pRevMix, 0.45f }, { pRevSize, 0.8f }, { pDlyMix, 0.2f }, { pDlyTime, 4 } } },
        { "Muted Chords", "Chords", { { pCount, 64 }, { pDetune, 0.26f }, { pF1Cut, 600 }, { pF1Res, 0.25f }, { pF1Env, 0.3f }, { pFltD, 0.2f }, { pFltS, 0.1f }, { pWheelCut, 1.0f }, { pAmpD, 0.4f }, { pAmpS, 0.5f }, { pAmpR, 0.25f }, { pRevMix, 0.3f }, { pDlyMix, 0.2f } } },

        // ---- arps: short, even notes that sit well on sixteenths
        { "Rolling Sixteenths", "Arps", { { pCount, 64 }, { pDetune, 0.24f }, { pF1Cut, 700 }, { pF1Res, 0.25f }, { pF1Env, 0.45f }, { pFltD, 0.12f }, { pFltS, 0.15f }, { pF1Key, 0.6f }, { pAmpD, 0.16f }, { pAmpS, 0.3f }, { pAmpR, 0.1f }, { pVelCut, 0.5f }, { pRevMix, 0.25f }, { pDlyMix, 0.3f }, { pDlyTime, 2 }, { pDlyFb, 0.5f } } },
        { "Soaring Arp", "Arps", { { pCount, 256 }, { pHigh, 0.5f }, { pDetune, 0.3f }, { pF1Cut, 1400 }, { pF1Res, 0.2f }, { pF1Env, 0.4f }, { pFltD, 0.2f }, { pFltS, 0.2f }, { pF1Key, 0.8f }, { pAmpD, 0.25f }, { pAmpS, 0.4f }, { pAmpR, 0.2f }, { pVelCut, 0.5f }, { pRevMix, 0.35f }, { pDlyMix, 0.35f }, { pDlyTime, 2 }, { pDlyFb, 0.55f } } },
        { "Tight Arp", "Arps", { { pCount, 12 }, { pDetune, 0.14f }, { pF1Cut, 500 }, { pF1Res, 0.4f }, { pF1Env, 0.5f }, { pFltD, 0.08f }, { pFltS, 0.0f }, { pAmpD, 0.12f }, { pAmpS, 0.0f }, { pAmpR, 0.06f }, { pRevMix, 0.15f }, { pDlyMix, 0.25f }, { pDlyTime, 0 } } },
        { "Acid Arp", "Arps", { { pCount, 3 }, { pDetune, 0.1f }, { pF1Type, fScream }, { pF1Cut, 350 }, { pF1Res, 0.8f }, { pF1Env, 0.5f }, { pFltD, 0.1f }, { pFltS, 0.0f }, { pF1Drive, 0.4f }, { pVelCut, 0.7f }, { pAmpD, 0.2f }, { pAmpS, 0.2f }, { pAmpR, 0.06f }, { pRevMix, 0.15f }, { pDlyMix, 0.3f }, { pDlyTime, 2 } } },
        { "Glitter Arp", "Arps", { { pCount, 40 }, { pOct, 1 }, { pHigh, 0.6f }, { pDetune, 0.2f }, { pF1Type, fState }, { pF1Cut, 900 }, { pF1Morph, 0.33f }, { pF1Res, 0.4f }, { pF1Key, 1.0f }, { pAmpD, 0.14f }, { pAmpS, 0.0f }, { pAmpR, 0.2f }, { pRevMix, 0.5f }, { pDlyMix, 0.4f }, { pDlyTime, 2 }, { pDlyFb, 0.6f } } },
        { "Comb Arp", "Arps", { { pCount, 24 }, { pDetune, 0.2f }, { pF1Type, fComb }, { pF1Cut, 220 }, { pF1Key, 1.0f }, { pF1Res, 0.7f }, { pF1Morph, 0.4f }, { pAmpD, 0.2f }, { pAmpS, 0.0f }, { pAmpR, 0.25f }, { pRevMix, 0.3f }, { pDlyMix, 0.3f }, { pDlyTime, 2 } } },
        { "Wheel Arp", "Arps", { { pCount, 128 }, { pDetune, 0.28f }, { pF1Cut, 300 }, { pF1Res, 0.35f }, { pF1Env, 0.3f }, { pFltD, 0.14f }, { pFltS, 0.1f }, { pWheelCut, 1.0f }, { pAmpD, 0.2f }, { pAmpS, 0.3f }, { pAmpR, 0.1f }, { pRevMix, 0.3f }, { pDlyMix, 0.3f }, { pDlyTime, 2 } } },
        { "Big Arp", "Arps", {  { pComp, 0.4f },{ pCount, 1024 }, { pHigh, 0.6f }, { pLow, 0.3f }, { pDetune, 0.34f }, { pF1Cut, 1100 }, { pF1Res, 0.15f }, { pF1Env, 0.45f }, { pFltD, 0.2f }, { pFltS, 0.15f }, { pAmpD, 0.3f }, { pAmpS, 0.35f }, { pAmpR, 0.2f }, { pRevMix, 0.35f }, { pDlyMix, 0.3f }, { pDlyTime, 2 }, { pDlyFb, 0.5f } } },

        // ---- more textures
        { "Solstice Riser", "Textures", { { pCount, 1024 }, { pHigh, 1.0f }, { pLow, 0.5f }, { pNoise, 0.3f }, { pDetune, 0.2f }, { pLfoDetune, 1.0f }, { pLfoRate, 0.03f }, { pLfoShape, 2 }, { pF1Type, fState }, { pF1Cut, 500 }, { pF1Morph, 0.5f }, { pF1Res, 0.4f }, { pF1Lfo, -0.6f }, { pAmpA, 4.0f }, { pAmpS, 1.0f }, { pAmpR, 2.0f }, { pRevMix, 0.5f } } },
        { "Wind On The Plain", "Textures", { { pCount, 8 }, { pNoise, 1.0f }, { pDetune, 0.8f }, { pF1Type, fState }, { pF1Cut, 900 }, { pF1Morph, 0.33f }, { pF1Res, 0.7f }, { pF1Lfo, 0.4f }, { pLfoRate, 0.13f }, { pLfoShape, 3 }, { pAmpA, 1.5f }, { pAmpS, 1.0f }, { pAmpR, 3.0f }, { pRevMix, 0.5f } } },
        { "Swarm", "Textures", { { pCount, 1024 }, { pDetune, 1.0f }, { pShape, 2 }, { pDrift, 1.0f }, { pWidth, 1.0f }, { pF1Type, fState }, { pF1Cut, 1500 }, { pF1Morph, 0.33f }, { pF1Res, 0.3f }, { pF1Key, 1.0f }, { pAmpA, 0.5f }, { pAmpS, 1.0f }, { pAmpR, 1.5f }, { pRevMix, 0.4f } } },
        { "Metal Circle", "Textures", { { pCount, 100 }, { pDetune, 0.6f }, { pShape, 1 }, { pF1Type, fComb }, { pF1Cut, 1700 }, { pF1Res, 0.9f }, { pF1Morph, 0.1f }, { pF2Type, fComb }, { pF2Cut, 1130 }, { pF2Res, 0.9f }, { pF2Morph, 0.1f }, { pRoute, 1.0f }, { pAmpD, 0.6f }, { pAmpS, 0.2f }, { pAmpR, 1.5f }, { pRevMix, 0.45f } } },
        { "Sample And Hold", "Textures", { { pCount, 48 }, { pDetune, 0.24f }, { pF1Cut, 800 }, { pF1Res, 0.7f }, { pF1Lfo, 0.6f }, { pLfoRate, 9.0f }, { pLfoShape, 3 }, { pAmpS, 1.0f }, { pAmpR, 0.4f }, { pRevMix, 0.3f }, { pDlyMix, 0.3f } } },
        { "Detune Dive", "Textures", { { pCount, 512 }, { pDetune, 0.5f }, { pLfoDetune, 1.0f }, { pLfoRate, 0.5f }, { pLfoShape, 2 }, { pShape, 1 }, { pF1Cut, 4000 }, { pAmpS, 1.0f }, { pAmpR, 0.8f }, { pRevMix, 0.35f } } },
        { "Chanting", "Textures", { { pCount, 160 }, { pOct, -1 }, { pDetune, 0.36f }, { pF1Type, fVowel }, { pF1Cut, 800 }, { pF1Res, 0.55f }, { pF1Morph, 0.6f }, { pF1Lfo, 0.08f }, { pLfoRate, 0.3f }, { pLfoShape, 3 }, { pAmpA, 0.6f }, { pAmpS, 1.0f }, { pAmpR, 2.0f }, { pRevMix, 0.6f }, { pRevSize, 0.95f } } },
        { "Self Oscillator", "Textures", { { pCount, 1 }, { pNoise, 0.05f }, { pF1Cut, 600 }, { pF1Res, 1.0f }, { pF1Key, 1.0f }, { pF1Env, 0.15f }, { pFltD, 0.5f }, { pAmpS, 1.0f }, { pAmpR, 0.6f }, { pRevMix, 0.4f }, { pDlyMix, 0.3f } } },
    };
    return p;
}

} // namespace sawhenge
