// EPINOX ATMOS - ATMOS ENGINE: os modos de criacao sonora.
// Cada modo muda o processamento de verdade (nao e so um nome): camadas extras de intervalo/oitava,
// inclinacao espectral e presenca, shimmer, respiracao, sustentacao forcada, troca entre camadas,
// caracter do movimento, escala dos envelopes e o que os 6 macros e o EVOLUTION fazem.
#pragma once

namespace atmos {

enum Mode : int { mAtmos = 0, mDark, mEthereal, mDrone, mCinematic, mOrganic, mEvolving, mGranular };

struct ModeProfile {
    // som
    float tiltDb;          // inclinacao (+ = mais brilho), shelf em 1.2 kHz
    float lowCutHz;        // corte de graves do modo (presenca controlada)
    float presenceDb;      // pico em 2.8 kHz (negativo = deixa espaco para lead/vocal)
    float airDb;           // shelf em 9 kHz
    float lowMidDb;        // pico em 300 Hz (corpo escuro)
    float dissonance;      // nivel do oscilador de intervalo dissonante (SYNTH)
    float dissInterval;    // semitons do intervalo
    float octaveUp, octaveDown;   // niveis de dobra de oitava (SYNTH)
    float shimmer;         // shimmer (+12 no reverb)
    float breath;          // respiracao (AM lenta e irregular)
    float breathRate;      // Hz
    bool forceSustain;     // DRONE: sustentacao continua
    float minRelease;      // release minimo (s)
    float attackScale, releaseScale;
    float layerMorph;      // EVOLVING: troca continua A<->C e B<->D
    float morphRate;       // Hz
    float driftScale;      // escala da microafinacao do INFINITE MOTION
    float irregular;       // movimento irregular (ORGANIC)
    float motionScale;     // escala geral do movimento
    float widthAdd;        // abertura estereo extra
    float reverbDecayScale, reverbSizeAdd;
    float swell;           // CINEMATIC: crescimento lento depois do ataque (0..1)
    // o que o EVOLUTION faz por padrao neste modo (alem da matriz)
    float evoCutoffOct, evoHarmonic, evoLevelDb, evoNoiseDb, evoWidth, evoReverb, evoShimmer, evoDiss, evoMorph;
    // pesos dos macros (multiplicam o efeito basico de cada macro)
    float wDepth, wEvolution, wEmotion, wDensity, wMotion, wSpace;
    // v0.2 (GRANULAR): densidade dos graos, aleatoriedade extra, nuvem de particulas minima
    float grainDensityMul, grainRandAdd, particleMixAdd;
};

inline const ModeProfile& modeProfile(int m) {
    static const ModeProfile k[8] = {
        // ATMOS: fundo suave, presenca controlada, profundidade estereo, evolucao continua
        {-1.0f, 110.0f, -2.5f, 1.0f, 0.0f,  0.0f, 0.0f,   0.0f, 0.0f,  0.10f, 0.15f, 0.07f, false, 0.0f, 1.0f, 1.0f,
         0.0f, 0.0f, 1.0f, 0.15f, 1.0f, 0.15f, 1.0f, 0.0f, 0.0f,
         1.6f, 0.25f, 2.0f, 2.0f, 0.15f, 0.10f, 0.0f, 0.0f, 0.0f,  1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,  1.0f, 0.0f, 0.0f},
        // DARK ATMOS: harmonicos escuros, corpo grave-medio, tritono controlado, modulacao lenta
        {-5.0f, 45.0f, -3.5f, -4.0f, 2.5f,  0.18f, 6.0f,   0.0f, 0.35f,  0.0f, 0.10f, 0.05f, false, 0.0f, 1.2f, 1.3f,
         0.0f, 0.0f, 0.8f, 0.25f, 0.7f, 0.05f, 1.4f, 0.1f, 0.0f,
         1.0f, 0.15f, 1.5f, 4.0f, 0.10f, 0.15f, 0.0f, 0.25f, 0.0f,  1.2f, 1.0f, 0.8f, 1.2f, 0.7f, 1.0f,  1.0f, 0.0f, 0.0f},
        // ETHEREAL: brilho delicado, shimmer, ataques lentos, caudas longas, movimento estereo
        {2.0f, 160.0f, -1.0f, 4.0f, -1.5f,  0.0f, 0.0f,   0.22f, 0.0f,  0.55f, 0.08f, 0.09f, false, 0.0f, 1.8f, 1.8f,
         0.0f, 0.0f, 0.6f, 0.1f, 1.3f, 0.35f, 1.8f, 0.15f, 0.0f,
         2.0f, 0.35f, 1.5f, 0.0f, 0.25f, 0.15f, 0.30f, 0.0f, 0.0f,  0.8f, 1.0f, 1.3f, 0.8f, 1.2f, 1.3f,  1.0f, 0.0f, 0.0f},
        // DRONE: sustentacao continua, microvariacoes de afinacao, modulacao continua, hipnotico
        {-1.5f, 35.0f, -2.0f, 0.0f, 1.0f,  0.06f, 7.0f,   0.0f, 0.45f,  0.0f, 0.0f, 0.05f, true, 4.0f, 1.0f, 1.0f,
         0.0f, 0.0f, 2.6f, 0.2f, 1.3f, 0.10f, 1.2f, 0.0f, 0.0f,
         1.2f, 0.45f, 1.0f, 1.0f, 0.10f, 0.05f, 0.0f, 0.06f, 0.0f,  1.0f, 1.2f, 1.0f, 1.0f, 1.4f, 0.9f,  1.0f, 0.0f, 0.0f},
        // CINEMATIC: camadas de oitava, crescimento progressivo, grandes espacos, movimentos dramaticos
        {0.0f, 40.0f, -1.5f, 2.0f, 1.5f,  0.04f, 5.0f,   0.28f, 0.40f,  0.20f, 0.0f, 0.05f, false, 0.0f, 1.5f, 1.6f,
         0.0f, 0.0f, 1.0f, 0.15f, 1.0f, 0.30f, 1.7f, 0.25f, 0.65f,
         2.4f, 0.45f, 4.5f, 1.5f, 0.30f, 0.20f, 0.10f, 0.05f, 0.0f,  1.2f, 1.3f, 1.1f, 1.2f, 0.9f, 1.3f,  1.0f, 0.0f, 0.0f},
        // ORGANIC: vento, respiracao, movimento irregular, modulacao aleatoria suavizada
        {0.5f, 90.0f, -2.0f, 2.5f, 0.0f,  0.0f, 0.0f,   0.0f, 0.0f,  0.05f, 0.55f, 0.18f, false, 0.0f, 1.2f, 1.2f,
         0.0f, 0.0f, 1.4f, 0.85f, 1.4f, 0.20f, 1.0f, 0.0f, 0.0f,
         1.4f, 0.20f, 2.5f, 4.0f, 0.20f, 0.10f, 0.0f, 0.0f, 0.0f,  1.0f, 1.0f, 1.0f, 1.3f, 1.4f, 1.0f,  1.0f, 0.0f, 0.0f},
        // EVOLVING: troca continua entre camadas, envelopes longos, transformacao espectral
        {0.0f, 80.0f, -2.0f, 1.5f, 0.0f,  0.03f, 7.0f,   0.10f, 0.15f,  0.15f, 0.0f, 0.06f, false, 0.0f, 1.3f, 1.4f,
         0.85f, 0.031f, 1.2f, 0.35f, 1.2f, 0.20f, 1.3f, 0.05f, 0.0f,
         2.0f, 0.50f, 1.5f, 2.0f, 0.25f, 0.10f, 0.10f, 0.05f, 0.9f,  1.0f, 1.6f, 1.0f, 1.0f, 1.2f, 1.0f,  1.0f, 0.0f, 0.0f},
        // GRANULAR: particulas e nuvens; graos mais densos e aleatorios, nuvem de particulas sempre presente,
        // DENSITY e MOTION pesam mais (densidade/varredura), shimmer leve e caudas longas
        {0.5f, 70.0f, -2.0f, 2.0f, 0.0f,  0.0f, 0.0f,   0.0f, 0.0f,  0.18f, 0.0f, 0.05f, false, 0.0f, 1.2f, 1.4f,
         0.0f, 0.0f, 0.8f, 0.45f, 1.3f, 0.30f, 1.3f, 0.15f, 0.0f,
         1.5f, 0.30f, 1.5f, 2.0f, 0.25f, 0.15f, 0.10f, 0.0f, 0.0f,  1.0f, 1.2f, 1.0f, 1.6f, 1.5f, 1.1f,  1.6f, 0.25f, 0.22f},
    };
    return k[m < 0 ? 0 : (m > 7 ? 7 : m)];
}

}  // namespace atmos
