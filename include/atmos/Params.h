// EPINOX ATMOS - tabela unica de parametros (nucleo, sem JUCE).
// O plugin cria os parametros da DAW a partir desta tabela; o motor le os valores por indice; os presets usam os IDs.
// Os IDs sao estaveis: nunca renomear nem reaproveitar um ID (projetos salvos dependem deles).
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>

#include "Granular.h"
#include "Sample.h"
#include "Wavetable.h"

namespace atmos {

enum class PType : uint8_t { Float, Int, Bool, Choice };

struct ParamSpec {
    const char* id;
    const char* name;
    PType type;
    float min, max, def;
    float skewCentre;        // Float: valor no meio do knob (0 = linear)
    const char* unit;        // "s", "Hz", "dB", "%", "ct", "st", "ms", ""
    const char* choices;     // Choice: opcoes separadas por '|'
};

// ------------------------------------------------------------------ listas de opcoes
inline constexpr const char* kModes = "ATMOS|DARK ATMOS|ETHEREAL|DRONE|CINEMATIC|ORGANIC|EVOLVING|GRANULAR";
inline constexpr int kNumModes = 8;
// ordem na interface (a do mockup): GRANULAR entre DRONE e CINEMATIC; o indice do parametro nao muda
inline constexpr int kModeDisplayOrder[kNumModes] = {0, 1, 2, 3, 7, 4, 5, 6};
inline constexpr const char* kEngines = "SYNTH|NOISE|WAVETABLE|GRANULAR|SAMPLE";
inline constexpr int kNumEngines = 5;
inline constexpr const char* kWaves = "Sine|Triangle|Saw|Square|Pulse|Super Saw|Harmonic Wave|Spectral Wave|Noise Wave";
inline constexpr int kNumWaves = 9;
inline constexpr const char* kFilterTypes = "Off|Low Pass 12|Low Pass 24|High Pass 12|High Pass 24|Band Pass|Notch|Ladder|Formant|Resonator";
inline constexpr const char* kNoiseTypes =
    "White|Pink|Brown|Blue|Violet|Cosmic Noise|Stellar Wind|Deep Space|Organic Air|Metallic Noise|Industrial Texture|"
    "Breathing Noise|Oceanic Texture|Electrical Atmos|Alien Noise|Analog Dust";
inline constexpr int kNumNoiseTypes = 16;
inline constexpr const char* kCurves = "Linear|Exponential";
inline constexpr const char* kLfoShapes = "Sine|Triangle|Square|Saw Up|Saw Down|Random|Smooth Random|Sample & Hold|Slow Drift";
inline constexpr const char* kLfoDivs = "1/16|1/8T|1/8|1/4T|1/4|1/2|1 Bar|2 Bars|4 Bars|8 Bars|16 Bars|32 Bars";
inline constexpr const char* kEvoBars = "1 Bar|2 Bars|4 Bars|8 Bars|16 Bars|32 Bars|64 Bars";
inline constexpr const char* kEvoCurves = "Linear|Exponential|Logarithmic|S-Curve|Random Smooth|Custom Curve";
inline constexpr const char* kEvoPlay = "One Shot|Loop|Ping Pong|Random";
inline constexpr const char* kEvoTrig = "Continuous|Per Note|Transport Sync";
inline constexpr const char* kMotionBars = "1 Bar|2 Bars|4 Bars|8 Bars|16 Bars|32 Bars";
inline constexpr const char* kModSources =
    "ENV 1|ENV 2|LFO 1|LFO 2|Evolution|Motion|Random Smooth|Velocity|Aftertouch|Mod Wheel|Key Tracking|"
    "Macro Depth|Macro Evolution|Macro Emotion|Macro Density|Macro Motion|Macro Space|Particle Engine|Tension|"
    "Note Pressure|Slide (CC74)";
inline constexpr int kNumModSources = 21;
inline constexpr const char* kModDests =
    "Layer Volume|Layer A Volume|Layer B Volume|Layer C Volume|Layer D Volume|Layer Pan|Oscillator Pitch|Filter Cutoff|"
    "Resonance|Harmonic Content|Noise Amount|Layer Crossfade|Stereo Width|Drive|Chorus Mix|Delay Mix|Delay Feedback|"
    "Reverb Mix|Evolution Amount|Motion Amount|Global Cutoff|Wavetable Position|Grain Size|Grain Density|Grain Position|Particle Mix|Spectral Morph|Tension Amount";
inline constexpr int kNumModDests = 28;
inline constexpr const char* kDriveTypes = "Analog|Tube|Tape|Soft Clip|Harmonic Drive";
inline constexpr const char* kDelayTypes = "Stereo|Ping Pong|Analog|Tape|Diffuse Delay|Reverse Delay";
inline constexpr const char* kDelayDivs = "1/32|1/16|1/16D|1/8T|1/8|1/8D|1/4T|1/4|1/4D|1/2|1/2D|1 Bar";
inline constexpr const char* kReverbTypes = "Dark Space|Warm Hall|Cosmic Space|Cinematic|Shimmer|Infinite";
inline constexpr const char* kVoiceModes = "POLY|MONO|LEGATO";
inline constexpr const char* kTensionModes = "Subtle Tension|Dark Tension|Rising Tension|Cinematic Tension|Harmonic Pressure|Suspended Atmosphere|Emotional Tension";
inline constexpr const char* kTensionRise = "1 Bar|2 Bars|4 Bars|8 Bars|16 Bars|32 Bars";
inline constexpr const char* kRoots = "C|C#|D|D#|E|F|F#|G|G#|A|A#|B";
inline constexpr const char* kScales = "Chromatic|Major|Minor|Harmonic Minor|Dorian|Phrygian|Lydian|Pentatonic";
inline constexpr const char* kIntervals = "Off|Octave|Fifth|Triad|Sus2|Sus4|Seventh|Ninth";
inline constexpr const char* kDuckModes = "BPM|MIDI (canal 16)|Sidechain";
inline constexpr const char* kDuckRates = "1/16|1/8|1/4|1/2|1 Bar";
inline constexpr const char* kDuckBands = "Full|Lows|Low-Mids";
inline constexpr const char* kLayerLfoDests = "Pitch|Cutoff|Level|Pan|Harmonic|WT Position|Grain Position";
inline constexpr const char* kQuality = "ECO|HIGH|ULTRA";

// ------------------------------------------------------------------ indices
namespace P {
enum : int {
    mode = 0,
    mDepth, mEvolution, mEmotion, mDensity, mMotion, mSpace,
    e1A, e1D, e1S, e1R, e1Curve,
    e2A, e2D, e2S, e2R, e2Curve, e2Loop,
    l1Shape, l1Sync, l1Rate, l1Div, l1Depth, l1Phase, l1Fade, l1Delay, l1Smooth, l1Retrig, l1Bipolar,
    l2Shape, l2Sync, l2Rate, l2Div, l2Depth, l2Phase, l2Fade, l2Delay, l2Smooth, l2Retrig, l2Bipolar,
    evoOn, evoTime, evoSync, evoBars, evoCurve, evoAmount, evoPlay, evoTrig,
    moAmount, moSpeed, moComplex, moSeed, moSync, moBars,
    mx1On, mx1Src, mx1Dst, mx1Amt,
    mx2On, mx2Src, mx2Dst, mx2Amt,
    mx3On, mx3Src, mx3Dst, mx3Amt,
    mx4On, mx4Src, mx4Dst, mx4Amt,
    mx5On, mx5Src, mx5Dst, mx5Amt,
    mx6On, mx6Src, mx6Dst, mx6Amt,
    mx7On, mx7Src, mx7Dst, mx7Amt,
    mx8On, mx8Src, mx8Dst, mx8Amt,
    drOn, drType, drAmount, drTone, drMix,
    chOn, chRate, chDepth, chFb, chStereo, chMix,
    dlOn, dlType, dlSync, dlDiv, dlTime, dlFb, dlLowCut, dlHighCut, dlMod, dlMix,
    rvOn, rvType, rvSize, rvDecay, rvPreDelay, rvDamp, rvDiff, rvLowCut, rvHighCut, rvMix,
    gfType, gfCutoff, gfReso,
    vMode, vHold, vGlide, vBend, vLimit, vQuality,
    stWidth, stLowMono, stLowFreq,
    msVolume, msTune, msProtect,
    // v0.2: PARTICLE ENGINE
    ptOn, ptMode, ptGrain, ptSpread, ptMix, ptDensity, ptPitch, ptPitchRand, ptPosRand, ptReverse, ptFreeze, ptFeedback,
    // v0.3: SPECTRAL MORPH, TENSION, TONALITY
    spOn, spMorph, spTone, spEmph, spBlur, spFreeze, spSmear, spShift, spDensity, spFormant, spIsolate,
    tnOn, tnMode, tnAmount, tnIntensity, tnDissonance, tnRise, tnDrift, tnResolution, tnMovement,
    toOn, toRoot, toScale, toIntervals, toOctaves, toDetune, toAtonal, toKeyTrack,
    // v0.4: MIX FIT + DUCKING, LFO por voz
    mfOn, mfBackground, mfLowClean, mfPresence, mfDistance, mfAir, mfDuck, mfDuckMode, mfDuckRate, mfAttack, mfRelease, mfDuckBand,
    l1Voice, l2Voice,
    // v1.1: MORPH A/B, MPE, alinhamento do SPECTRAL
    abMorphOn, abMorph, mpeOn, mpeRange, spAlign,
    numGlobal
};
}  // namespace P

// parametros de cada camada (A, B, C, D): indice = layerBase(l) + L::x
namespace L {
enum : int {
    on = 0, solo, mute, engine, wave, level, pan, oct, semi, fine, width, unison, detune, drift, harmonic, phase, randPhase,
    fType, cutoff, reso, fDrive, keyTrack, fEnv, fVel, send, keyLo, keyHi, velLo, velHi, envScale,
    nType, nColor, nDensity, nMove, nReso, nRandom, nTexture,
    // v0.2: WAVETABLE, SAMPLE, GRANULAR
    wtTable, wtPos, wtDrift, wtStereo,
    smpSrc, smpRoot, smpTrack, smpStart, smpEnd, smpLoop, smpXfade, smpRev,
    grSize, grDensity, grPos, grScan, grPitch, grSpread, grPosRand, grPitchRand, grReverse, grEnv, grFreeze,
    // v0.4: LFO da camada
    lfShape, lfRate, lfDepth, lfDest,
    count
};
}  // namespace L

inline constexpr int kNumLayers = 4;
inline constexpr int kMatrixSlots = 8;
inline constexpr int layerBase(int layer) { return P::numGlobal + layer * L::count; }
inline constexpr int kNumParams = P::numGlobal + kNumLayers * L::count;

// ------------------------------------------------------------------ tabela global
#define F(id, nm, mn, mx, df, sk, un) ParamSpec{id, nm, PType::Float, mn, mx, df, sk, un, ""}
#define I(id, nm, mn, mx, df, un) ParamSpec{id, nm, PType::Int, mn, mx, df, 0.0f, un, ""}
#define B(id, nm, df) ParamSpec{id, nm, PType::Bool, 0.0f, 1.0f, df, 0.0f, "", ""}
#define C(id, nm, ch, n, df) ParamSpec{id, nm, PType::Choice, 0.0f, float(n - 1), df, 0.0f, "", ch}

inline constexpr std::array<ParamSpec, P::numGlobal> kGlobalSpecs{{
    C("mode", "Atmos Engine", kModes, kNumModes, 0),
    F("m_depth", "Depth", 0, 1, 0.5f, 0, "%"), F("m_evolution", "Evolution", 0, 1, 0.5f, 0, "%"),
    F("m_emotion", "Emotion", 0, 1, 0.5f, 0, "%"), F("m_density", "Density", 0, 1, 0.5f, 0, "%"),
    F("m_motion", "Motion", 0, 1, 0.5f, 0, "%"), F("m_space", "Space", 0, 1, 0.5f, 0, "%"),
    F("e1_a", "Env 1 Attack", 0, 60, 0.6f, 2.0f, "s"), F("e1_d", "Env 1 Decay", 0.001f, 60, 1.5f, 3.0f, "s"),
    F("e1_s", "Env 1 Sustain", 0, 1, 0.8f, 0, "%"), F("e1_r", "Env 1 Release", 0.001f, 120, 3.0f, 4.0f, "s"),
    C("e1_curve", "Env 1 Curve", kCurves, 2, 1),
    F("e2_a", "Env 2 Attack", 0, 60, 2.0f, 2.0f, "s"), F("e2_d", "Env 2 Decay", 0.001f, 60, 4.0f, 3.0f, "s"),
    F("e2_s", "Env 2 Sustain", 0, 1, 0.5f, 0, "%"), F("e2_r", "Env 2 Release", 0.001f, 120, 4.0f, 4.0f, "s"),
    C("e2_curve", "Env 2 Curve", kCurves, 2, 1), B("e2_loop", "Env 2 Loop", 0),
    C("l1_shape", "LFO 1 Shape", kLfoShapes, 9, 0), B("l1_sync", "LFO 1 Sync", 0),
    F("l1_rate", "LFO 1 Rate", 0.001f, 30, 0.2f, 0.3f, "Hz"), C("l1_div", "LFO 1 Division", kLfoDivs, 12, 6),
    F("l1_depth", "LFO 1 Depth", 0, 1, 0.5f, 0, "%"), F("l1_phase", "LFO 1 Phase", 0, 1, 0, 0, "%"),
    F("l1_fade", "LFO 1 Fade In", 0, 30, 0, 4.0f, "s"), F("l1_delay", "LFO 1 Delay", 0, 30, 0, 4.0f, "s"),
    F("l1_smooth", "LFO 1 Smooth", 0, 1, 0, 0, "%"), B("l1_retrig", "LFO 1 Retrigger", 0), B("l1_bipolar", "LFO 1 Bipolar", 1),
    C("l2_shape", "LFO 2 Shape", kLfoShapes, 9, 8), B("l2_sync", "LFO 2 Sync", 0),
    F("l2_rate", "LFO 2 Rate", 0.001f, 30, 0.05f, 0.3f, "Hz"), C("l2_div", "LFO 2 Division", kLfoDivs, 12, 8),
    F("l2_depth", "LFO 2 Depth", 0, 1, 0.5f, 0, "%"), F("l2_phase", "LFO 2 Phase", 0, 1, 0, 0, "%"),
    F("l2_fade", "LFO 2 Fade In", 0, 30, 0, 4.0f, "s"), F("l2_delay", "LFO 2 Delay", 0, 30, 0, 4.0f, "s"),
    F("l2_smooth", "LFO 2 Smooth", 0, 1, 0, 0, "%"), B("l2_retrig", "LFO 2 Retrigger", 0), B("l2_bipolar", "LFO 2 Bipolar", 1),
    B("evo_on", "Evolution On", 0), F("evo_time", "Evolution Time", 0.1f, 300, 12.0f, 20.0f, "s"),
    B("evo_sync", "Evolution Sync", 0), C("evo_bars", "Evolution Bars", kEvoBars, 7, 3),
    C("evo_curve", "Evolution Curve", kEvoCurves, 6, 3), F("evo_amount", "Evolution Amount", 0, 1, 0.68f, 0, "%"),
    C("evo_play", "Evolution Play", kEvoPlay, 4, 1), C("evo_trig", "Evolution Trigger", kEvoTrig, 3, 0),
    F("mo_amount", "Motion Amount", 0, 1, 0.35f, 0, "%"), F("mo_speed", "Motion Speed", 0.005f, 2, 0.08f, 0.15f, "Hz"),
    I("mo_complex", "Motion Complexity", 1, 4, 2, ""), I("mo_seed", "Motion Seed", 0, 9999, 1977, ""),
    B("mo_sync", "Motion Sync", 0), C("mo_bars", "Motion Bars", kMotionBars, 6, 2),
    B("mx1_on", "Mod 1 On", 0), C("mx1_src", "Mod 1 Source", kModSources, kNumModSources, 2), C("mx1_dst", "Mod 1 Destination", kModDests, kNumModDests, 7), F("mx1_amt", "Mod 1 Amount", -1, 1, 0, 0, "%"),
    B("mx2_on", "Mod 2 On", 0), C("mx2_src", "Mod 2 Source", kModSources, kNumModSources, 1), C("mx2_dst", "Mod 2 Destination", kModDests, kNumModDests, 18), F("mx2_amt", "Mod 2 Amount", -1, 1, 0, 0, "%"),
    B("mx3_on", "Mod 3 On", 0), C("mx3_src", "Mod 3 Source", kModSources, kNumModSources, 5), C("mx3_dst", "Mod 3 Destination", kModDests, kNumModDests, 9), F("mx3_amt", "Mod 3 Amount", -1, 1, 0, 0, "%"),
    B("mx4_on", "Mod 4 On", 0), C("mx4_src", "Mod 4 Source", kModSources, kNumModSources, 3), C("mx4_dst", "Mod 4 Destination", kModDests, kNumModDests, 5), F("mx4_amt", "Mod 4 Amount", -1, 1, 0, 0, "%"),
    B("mx5_on", "Mod 5 On", 0), C("mx5_src", "Mod 5 Source", kModSources, kNumModSources, 7), C("mx5_dst", "Mod 5 Destination", kModDests, kNumModDests, 7), F("mx5_amt", "Mod 5 Amount", -1, 1, 0, 0, "%"),
    B("mx6_on", "Mod 6 On", 0), C("mx6_src", "Mod 6 Source", kModSources, kNumModSources, 9), C("mx6_dst", "Mod 6 Destination", kModDests, kNumModDests, 9), F("mx6_amt", "Mod 6 Amount", -1, 1, 0, 0, "%"),
    B("mx7_on", "Mod 7 On", 0), C("mx7_src", "Mod 7 Source", kModSources, kNumModSources, 8), C("mx7_dst", "Mod 7 Destination", kModDests, kNumModDests, 7), F("mx7_amt", "Mod 7 Amount", -1, 1, 0, 0, "%"),
    B("mx8_on", "Mod 8 On", 0), C("mx8_src", "Mod 8 Source", kModSources, kNumModSources, 6), C("mx8_dst", "Mod 8 Destination", kModDests, kNumModDests, 5), F("mx8_amt", "Mod 8 Amount", -1, 1, 0, 0, "%"),
    B("dr_on", "Drive On", 0), C("dr_type", "Drive Type", kDriveTypes, 5, 0), F("dr_amount", "Drive", 0, 1, 0.18f, 0, "%"),
    F("dr_tone", "Drive Tone", 0, 1, 0.5f, 0, "%"), F("dr_mix", "Drive Mix", 0, 1, 1.0f, 0, "%"),
    B("ch_on", "Chorus On", 0), F("ch_rate", "Chorus Rate", 0.02f, 5, 0.35f, 0.6f, "Hz"), F("ch_depth", "Chorus Depth", 0, 1, 0.5f, 0, "%"),
    F("ch_fb", "Chorus Feedback", 0, 0.9f, 0.15f, 0, "%"), F("ch_stereo", "Chorus Stereo", 0, 1, 0.8f, 0, "%"),
    F("ch_mix", "Chorus", 0, 1, 0.36f, 0, "%"),
    B("dl_on", "Delay On", 0), C("dl_type", "Delay Type", kDelayTypes, 6, 1), B("dl_sync", "Delay Sync", 1),
    C("dl_div", "Delay Division", kDelayDivs, 12, 8), F("dl_time", "Delay Time", 10, 2000, 450, 400, "ms"),
    F("dl_fb", "Delay Feedback", 0, 0.95f, 0.45f, 0, "%"), F("dl_lowcut", "Delay Low Cut", 20, 2000, 150, 200, "Hz"),
    F("dl_highcut", "Delay High Cut", 1000, 20000, 7000, 5000, "Hz"), F("dl_mod", "Delay Modulation", 0, 1, 0.2f, 0, "%"),
    F("dl_mix", "Delay", 0, 1, 0.28f, 0, "%"),
    B("rv_on", "Reverb On", 0), C("rv_type", "Reverb Type", kReverbTypes, 6, 2), F("rv_size", "Reverb Size", 0, 1, 0.75f, 0, "%"),
    F("rv_decay", "Reverb Decay", 0.3f, 60, 8.0f, 6.0f, "s"), F("rv_predelay", "Reverb Pre-Delay", 0, 250, 20, 40, "ms"),
    F("rv_damp", "Reverb Damping", 0, 1, 0.45f, 0, "%"), F("rv_diff", "Reverb Diffusion", 0, 1, 0.8f, 0, "%"),
    F("rv_lowcut", "Reverb Low Cut", 20, 1000, 120, 150, "Hz"), F("rv_highcut", "Reverb High Cut", 1000, 20000, 9000, 5000, "Hz"),
    F("rv_mix", "Reverb", 0, 1, 0.64f, 0, "%"),
    C("gf_type", "Global Filter", kFilterTypes, 10, 0), F("gf_cutoff", "Global Cutoff", 20, 20000, 20000, 800, "Hz"),
    F("gf_reso", "Global Resonance", 0, 1, 0.1f, 0, "%"),
    C("v_mode", "Voice Mode", kVoiceModes, 3, 0), B("v_hold", "Drone Hold", 0), F("v_glide", "Glide", 0, 5, 0, 0.4f, "s"),
    I("v_bend", "Pitch Bend Range", 0, 24, 2, "st"), I("v_limit", "Voice Limit", 1, 16, 12, ""), C("v_quality", "Quality", kQuality, 3, 1),
    F("st_width", "Stereo Width", 0, 2, 1.0f, 0, "%"), B("st_lowmono", "Low Frequency Mono", 1),
    F("st_lowfreq", "Low Mono Frequency", 40, 300, 120, 120, "Hz"),
    F("ms_volume", "Master Volume", -60, 6, -6.0f, -12.0f, "dB"), F("ms_tune", "Master Tune", -100, 100, 0, 0, "ct"),
    B("ms_protect", "Output Protection", 1),
    B("pt_on", "Particle On", 0), C("pt_mode", "Particle Mode", kParticleModes, 8, 0),
    F("pt_grain", "Particle Grain", 5, 2000, 280, 250, "ms"), F("pt_spread", "Particle Spread", 0, 1, 0.72f, 0, "%"),
    F("pt_mix", "Particle Mix", 0, 1, 0.46f, 0, "%"), F("pt_density", "Particle Density", 0, 1, 0.5f, 0, "%"),
    F("pt_pitch", "Particle Pitch", -24, 24, 0, 0, "st"), F("pt_pitchrand", "Particle Pitch Random", 0, 1, 0, 0, "%"),
    F("pt_posrand", "Particle Position Random", 0, 1, 0.5f, 0, "%"), F("pt_reverse", "Particle Reverse", 0, 1, 0, 0, "%"),
    B("pt_freeze", "Particle Freeze", 0), F("pt_feedback", "Particle Feedback", 0, 0.7f, 0, 0, "%"),
    B("sp_on", "Spectral On", 0), F("sp_morph", "Spectral Morph", 0, 1, 0.56f, 0, "%"), F("sp_tone", "Spectral Tone", 0, 1, 0.5f, 0, "%"),
    F("sp_emph", "Harmonic Emphasis", 0, 1, 0, 0, "%"), F("sp_blur", "Spectral Blur", 0, 1, 0, 0, "%"), B("sp_freeze", "Spectral Freeze", 0),
    F("sp_smear", "Frequency Smear", 0, 1, 0, 0, "%"), F("sp_shift", "Spectral Shift", -12, 12, 0, 0, "st"),
    F("sp_density", "Spectral Density", 0, 1, 0.5f, 0, "%"), F("sp_formant", "Formant Morph", -12, 12, 0, 0, "st"),
    F("sp_isolate", "Harmonic Isolation", -1, 1, 0, 0, "%"),
    B("tn_on", "Tension On", 0), C("tn_mode", "Tension Mode", kTensionModes, 7, 2), F("tn_amount", "Tension", 0, 1, 0.5f, 0, "%"),
    F("tn_intensity", "Tension Intensity", 0, 1, 0.5f, 0, "%"), F("tn_dissonance", "Dissonance", 0, 1, 0.3f, 0, "%"),
    C("tn_rise", "Tension Rise", kTensionRise, 6, 3), F("tn_drift", "Harmonic Drift", 0, 1, 0.3f, 0, "%"),
    F("tn_resolution", "Resolution", 0, 1, 0.4f, 0, "%"), F("tn_movement", "Tension Movement", 0, 1, 0.3f, 0, "%"),
    B("to_on", "Tonality On", 0), C("to_root", "Root Note", kRoots, 12, 0), C("to_scale", "Scale", kScales, 8, 2),
    C("to_intervals", "Harmonic Intervals", kIntervals, 8, 0), I("to_octaves", "Octave Layers", 0, 2, 0, ""),
    F("to_detune", "Interval Detune", 0, 1, 0.2f, 0, "%"), B("to_atonal", "Atonal Mode", 0), F("to_keytrack", "Tonality Key Tracking", 0, 1, 1, 0, "%"),
    B("mf_on", "Mix Fit On", 0), F("mf_background", "Background", 0, 1, 0, 0, "%"), F("mf_lowclean", "Low Clean", 20, 500, 20, 120, "Hz"),
    F("mf_presence", "Presence", -1, 1, 0, 0, "%"), F("mf_distance", "Distance", 0, 1, 0, 0, "%"), F("mf_air", "Air", -1, 1, 0, 0, "%"),
    F("mf_duck", "Ducking", 0, 1, 0, 0, "%"), C("mf_duckmode", "Ducking Trigger", kDuckModes, 3, 0), C("mf_duckrate", "Ducking Rate", kDuckRates, 5, 2),
    F("mf_attack", "Ducking Attack", 0.1f, 100, 5, 10, "ms"), F("mf_release", "Ducking Release", 10, 1000, 220, 200, "ms"),
    C("mf_duckband", "Ducking Band", kDuckBands, 3, 0),
    B("l1_voice", "LFO 1 Per Voice", 0), B("l2_voice", "LFO 2 Per Voice", 0),
    B("ab_morph_on", "A/B Morph On", 0), F("ab_morph", "A/B Morph", 0, 1, 0, 0, "%"),
    B("mpe_on", "MPE", 0), I("mpe_range", "MPE Bend Range", 1, 96, 48, "st"), B("sp_align", "Spectral Align", 0),
}};

// tabela de uma camada (o ID real leva o prefixo "a_", "b_", "c_", "d_")
inline constexpr std::array<ParamSpec, L::count> kLayerSpecs{{
    B("on", "On", 1), B("solo", "Solo", 0), B("mute", "Mute", 0), C("engine", "Engine", kEngines, kNumEngines, 0),
    C("wave", "Wave", kWaves, kNumWaves, 2), F("level", "Volume", 0, 1, 0.8f, 0, "%"), F("pan", "Pan", -1, 1, 0, 0, ""),
    I("oct", "Octave", -3, 3, 0, ""), I("semi", "Semitone", -12, 12, 0, "st"), F("fine", "Fine Tune", -100, 100, 0, 0, "ct"),
    F("width", "Stereo Width", 0, 1, 0.6f, 0, "%"), I("unison", "Unison", 1, 7, 3, ""), F("detune", "Detune", 0, 1, 0.25f, 0, "%"),
    F("drift", "Analog Drift", 0, 1, 0.3f, 0, "%"), F("harmonic", "Harmonic Amount", 0, 1, 0.6f, 0, "%"),
    F("phase", "Phase", 0, 1, 0, 0, "%"), B("randphase", "Random Phase", 1),
    C("ftype", "Filter Type", kFilterTypes, 10, 1), F("cutoff", "Cutoff", 20, 20000, 2400, 800, "Hz"),
    F("reso", "Resonance", 0, 1, 0.15f, 0, "%"), F("fdrive", "Filter Drive", 0, 1, 0, 0, "%"),
    F("keytrack", "Key Tracking", 0, 1, 0.3f, 0, "%"), F("fenv", "Envelope Amount", -1, 1, 0.2f, 0, "%"),
    F("fvel", "Velocity Amount", 0, 1, 0.2f, 0, "%"), F("send", "FX Send", 0, 1, 1.0f, 0, "%"),
    I("keylo", "Key Low", 0, 127, 0, ""), I("keyhi", "Key High", 0, 127, 127, ""),
    I("vello", "Velocity Low", 1, 127, 1, ""), I("velhi", "Velocity High", 1, 127, 127, ""),
    F("envscale", "Envelope Time", 0.25f, 4, 1, 1, "x"),
    C("ntype", "Noise Type", kNoiseTypes, kNumNoiseTypes, 5), F("ncolor", "Noise Color", -1, 1, 0, 0, ""),
    F("ndensity", "Noise Density", 0, 1, 0.5f, 0, "%"), F("nmove", "Noise Movement", 0, 1, 0.4f, 0, "%"),
    F("nreso", "Noise Resonance", 0, 1, 0.3f, 0, "%"), F("nrandom", "Noise Randomness", 0, 1, 0.3f, 0, "%"),
    F("ntexture", "Noise Texture", 0, 1, 0.5f, 0, "%"),
    C("wt_table", "Wavetable", kWaveTables, 11, 0), F("wt_pos", "Wavetable Position", 0, 1, 0.3f, 0, "%"),
    F("wt_drift", "Wavetable Drift", 0, 1, 0.2f, 0, "%"), F("wt_stereo", "Stereo Morphing", 0, 1, 0.2f, 0, "%"),
    C("smp_src", "Sample Source", kSampleSources, 9, 1), I("smp_root", "Root Note", 0, 127, 60, ""), B("smp_track", "Pitch Tracking", 1),
    F("smp_start", "Start Position", 0, 1, 0, 0, "%"), F("smp_end", "End Position", 0, 1, 1, 0, "%"), B("smp_loop", "Loop", 1),
    F("smp_xfade", "Crossfade Loop", 0, 0.5f, 0.1f, 0, "%"), B("smp_rev", "Reverse", 0),
    F("gr_size", "Grain Size", 5, 2000, 150, 200, "ms"), F("gr_density", "Grain Density", 0.5f, 200, 24, 30, "Hz"),
    F("gr_pos", "Grain Position", 0, 1, 0.3f, 0, "%"), F("gr_scan", "Scan Speed", -2, 2, 0.1f, 0, "x"),
    F("gr_pitch", "Grain Pitch", -24, 24, 0, 0, "st"), F("gr_spread", "Stereo Randomization", 0, 1, 0.6f, 0, "%"),
    F("gr_posrand", "Position Randomization", 0, 1, 0.15f, 0, "%"), F("gr_pitchrand", "Pitch Randomization", 0, 1, 0, 0, "%"),
    F("gr_reverse", "Reverse Probability", 0, 1, 0, 0, "%"), C("gr_env", "Grain Envelope", kGrainEnvs, 4, 0), B("gr_freeze", "Freeze", 0),
    C("lf_shape", "Layer LFO Shape", kLfoShapes, 9, 0), F("lf_rate", "Layer LFO Rate", 0.01f, 20, 0.3f, 1.0f, "Hz"),
    F("lf_depth", "Layer LFO Depth", 0, 1, 0, 0, "%"), C("lf_dest", "Layer LFO Destination", kLayerLfoDests, 7, 1),
}};

#undef F
#undef I
#undef B
#undef C

inline constexpr char kLayerPrefix[kNumLayers] = {'a', 'b', 'c', 'd'};

// Especificacao do parametro de indice i (camadas: devolve a especificacao base; o ID completo vem de paramId()).
inline const ParamSpec& spec(int i) {
    if (i < P::numGlobal) return kGlobalSpecs[size_t(i)];
    return kLayerSpecs[size_t((i - P::numGlobal) % L::count)];
}

// ID completo (ex.: "a_cutoff"). Buffer local estatico por chamada: copie se precisar guardar.
struct ParamIdBuf { char s[32]; };
inline ParamIdBuf paramId(int i) {
    ParamIdBuf b{};
    if (i < P::numGlobal) {
        std::strncpy(b.s, kGlobalSpecs[size_t(i)].id, sizeof(b.s) - 1);
    } else {
        const int l = (i - P::numGlobal) / L::count;
        b.s[0] = kLayerPrefix[l];
        b.s[1] = '_';
        std::strncpy(b.s + 2, kLayerSpecs[size_t((i - P::numGlobal) % L::count)].id, sizeof(b.s) - 3);
    }
    return b;
}

inline int findParam(std::string_view id) {
    for (int i = 0; i < kNumParams; ++i)
        if (id == paramId(i).s) return i;
    return -1;
}

// Valores atuais (em unidades reais). O plugin copia daqui da DAW a cada bloco.
struct ParamValues {
    std::array<float, kNumParams> v{};
    ParamValues() { reset(); }
    void reset() {
        for (int i = 0; i < kNumParams; ++i) v[size_t(i)] = spec(i).def;
        // camadas B, C e D comecam desligadas (preset "Epinox Default": so a camada A)
        for (int l = 1; l < kNumLayers; ++l) v[size_t(layerBase(l) + L::on)] = 0.0f;
    }
    float operator[](int i) const { return v[size_t(i)]; }
    float& operator[](int i) { return v[size_t(i)]; }
    float lay(int layer, int p) const { return v[size_t(layerBase(layer) + p)]; }
    int ilay(int layer, int p) const { return int(std::lround(lay(layer, p))); }
    int i(int p) const { return int(std::lround(v[size_t(p)])); }
    bool b(int p) const { return v[size_t(p)] > 0.5f; }
};

inline float clampToSpec(int i, float x) {
    const auto& s = spec(i);
    if (!(x == x)) return s.def;
    if (x < s.min) x = s.min;
    if (x > s.max) x = s.max;
    if (s.type != PType::Float) x = std::round(x);
    return x;
}

// MORPH A/B: mistura dois conjuntos de valores. Float: linear (ou em escala log quando o knob e log, ex. corte),
// Int: arredondado, Choice/Bool: troca no meio. Os proprios controles do morph nao sao misturados.
inline float morphValue(int i, float a, float b, float t) {
    const auto& s = spec(i);
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    switch (s.type) {
        case PType::Float:
            if (s.skewCentre > 0.0f && s.min > 0.0f && s.max / s.min >= 10.0f && a > 0.0f && b > 0.0f)
                return std::exp(std::log(a) + (std::log(b) - std::log(a)) * t);
            return a + (b - a) * t;
        case PType::Int: return std::round(a + (b - a) * t);
        default: return t < 0.5f ? a : b;
    }
}
inline void morphParams(const ParamValues& a, const ParamValues& b, float t, ParamValues& out) {
    for (int i = 0; i < kNumParams; ++i) out[i] = morphValue(i, a[i], b[i], t);
    out[P::abMorphOn] = a[P::abMorphOn];
    out[P::abMorph] = a[P::abMorph];
}

}  // namespace atmos
