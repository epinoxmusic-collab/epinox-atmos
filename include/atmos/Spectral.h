// EPINOX ATMOS - SPECTRAL MORPH ENGINE: STFT com janela de Hann (sobreposicao de 75%) e reconstrucao por overlap-add.
// Muda de verdade o conteudo espectral (nao e um filtro comum): inclinacao, enfase harmonica, borrao temporal, freeze,
// espalhamento em frequencia, deslocamento de bins, densidade, deslocamento de formantes e isolamento tonal/ruido.
// A fase de saida e sintetizada como num phase vocoder (acumula a frequencia instantanea de cada bin), o que permite
// freeze e deslocamento sem "chiado". O caminho espectral fica em paralelo com o som seco (MORPH = mistura).
#pragma once

#include <array>
#include <cmath>
#include <atomic>
#include <complex>
#include <vector>

#include "Dsp.h"
#include "Fft.h"

namespace atmos {

struct SpectralControls {
    float morph = 0.0f;      // 0 = som original, 1 = so o espectro transformado
    float tone = 0.5f;       // inclinacao espectral (0 escuro, 0.5 neutro, 1 claro)
    float emphasis = 0.0f;   // enfase dos picos harmonicos
    float blur = 0.0f;       // borrao no tempo
    bool freeze = false;
    float smear = 0.0f;      // espalhamento em frequencia
    float shift = 0.0f;      // semitons (-12..12)
    float density = 0.5f;    // < 0.5 tira bins fracos, > 0.5 adiciona chao de ruido
    float formant = 0.0f;    // semitons de deslocamento do envelope espectral
    float isolate = 0.0f;    // -1 = so ruido, 0 = tudo, +1 = so harmonicos
};

class SpectralMorph {
public:
    static constexpr int kMaxN = 4096;

    void prepare(float sampleRate) {
        sr = sampleRate;
        for (auto& c : ch) {
            c.in.assign(kMaxN, 0.0f);
            c.out.assign(kMaxN * 2, 0.0f);
            c.prevPhase.assign(kMaxN / 2 + 1, 0.0f);
            c.synthPhase.assign(kMaxN / 2 + 1, 0.0f);
            c.mag.assign(kMaxN / 2 + 1, 0.0f);
            c.freq.assign(kMaxN / 2 + 1, 0.0f);
            c.blurMag.assign(kMaxN / 2 + 1, 0.0f);
            c.frozenMag.assign(kMaxN / 2 + 1, 0.0f);
        }
        buf.assign(kMaxN, {0.0f, 0.0f});
        tmpMag.assign(kMaxN / 2 + 1, 0.0f);
        tmpFreq.assign(kMaxN / 2 + 1, 0.0f);
        env.assign(kMaxN / 2 + 1, 0.0f);
        window.assign(kMaxN, 0.0f);
        for (auto& b : bandsOut) b.store(0.0f);
        N = 0;
        setSize(2048);
    }
    // tamanho da FFT pela qualidade: ECO 1024, HIGH 2048, ULTRA 4096 (hop = N/4)
    void setSize(int n) {
        n = clampv(n, 256, kMaxN);
        if (n == N) return;
        N = n;
        hop = N / 4;
        fft.prepare(N);
        for (int i = 0; i < N; ++i) window[size_t(i)] = 0.5f - 0.5f * std::cos(kTwoPiF * float(i) / float(N));
        reset();
    }
    // keepInput: mantem o atraso do som direto (SPECTRAL ALIGN), para nao abrir um buraco ao ligar/desligar
    void reset(bool keepInput = false) {
        for (auto& c : ch) {
            if (!keepInput) std::fill(c.in.begin(), c.in.end(), 0.0f);
            std::fill(c.out.begin(), c.out.end(), 0.0f);
            std::fill(c.prevPhase.begin(), c.prevPhase.end(), 0.0f);
            std::fill(c.synthPhase.begin(), c.synthPhase.end(), 0.0f);
            std::fill(c.blurMag.begin(), c.blurMag.end(), 0.0f);
            std::fill(c.frozenMag.begin(), c.frozenMag.end(), 0.0f);
            if (!keepInput) c.inPos = 0;
            c.outPos = c.inPos;
            c.hopCount = 0;
            c.wasFrozen = false;
        }
        rng.setSeed(77);
    }
    int latency() const { return N; }
    int size() const { return N; }

    // processa no lugar: out = seco * (1 - morph) + espectral * morph (o espectral chega N amostras depois).
    // align: o seco tambem chega N amostras depois (fica alinhado com o espectral; o plugin declara a latencia).
    void process(float* l, float* r, int n, const SpectralControls& c, bool align = false) {
        float* io[2] = {l, r};
        for (int k = 0; k < 2; ++k) {
            auto& s = ch[size_t(k)];
            for (int i = 0; i < n; ++i) {
                const float in = io[k][i];
                const float x = align ? s.in[size_t(s.inPos)] : in;   // o anel guarda as ultimas N amostras
                s.in[size_t(s.inPos)] = in;
                s.inPos = (s.inPos + 1) % N;
                const float wet = s.out[size_t(s.outPos)];
                s.out[size_t(s.outPos)] = 0.0f;
                s.outPos = (s.outPos + 1) % N;
                io[k][i] = x * (1.0f - c.morph) + wet * c.morph;
                if (++s.hopCount >= hop) {
                    s.hopCount = 0;
                    frame(s, c, k);
                }
            }
        }
    }

    // so o atraso de N amostras (SPECTRAL ALIGN com o SPECTRAL desligado: a latencia nao muda)
    void delayOnly(float* l, float* r, int n) {
        float* io[2] = {l, r};
        for (int k = 0; k < 2; ++k) {
            auto& s = ch[size_t(k)];
            for (int i = 0; i < n; ++i) {
                const float d = s.in[size_t(s.inPos)];
                s.in[size_t(s.inPos)] = io[k][i];
                s.inPos = (s.inPos + 1) % N;
                io[k][i] = d;
            }
            s.outPos = s.inPos;
            s.hopCount = 0;
        }
    }

    // 64 bandas (log) para o grafico do painel; escrito no audio, lido pela interface
    std::array<std::atomic<float>, 64> bandsOut{};

private:
    struct Chan {
        std::vector<float> in, out, prevPhase, synthPhase, mag, freq, blurMag, frozenMag;
        int inPos = 0, outPos = 0, hopCount = 0;
        bool wasFrozen = false;
    };
    std::array<Chan, 2> ch;
    std::vector<std::complex<float>> buf;
    std::vector<float> tmpMag, tmpFreq, env, window;
    Fft fft;
    Rng rng{77};
    int N = 0, hop = 0;
    float sr = 48000.0f;

    void frame(Chan& s, const SpectralControls& c, int chIndex) {
        const int B = N / 2;
        // analise: os ultimos N valores de entrada, em ordem
        for (int i = 0; i < N; ++i) buf[size_t(i)] = {s.in[size_t((s.inPos + i) % N)] * window[size_t(i)], 0.0f};
        fft.transform(buf.data(), false);
        const float expect = kTwoPiF * float(hop) / float(N);
        for (int b = 0; b <= B; ++b) {
            const auto v = buf[size_t(b)];
            const float m = std::abs(v), ph = std::arg(v);
            float d = ph - s.prevPhase[size_t(b)] - expect * float(b);
            d -= kTwoPiF * std::round(d / kTwoPiF);
            s.prevPhase[size_t(b)] = ph;
            s.mag[size_t(b)] = m;
            s.freq[size_t(b)] = float(b) + d / expect;   // frequencia instantanea em "bins"
        }
        // ---------------- transformacoes de magnitude
        // freeze: guarda o espectro no momento em que liga
        if (c.freeze && !s.wasFrozen) std::copy(s.mag.begin(), s.mag.begin() + B + 1, s.frozenMag.begin());
        s.wasFrozen = c.freeze;
        const std::vector<float>& srcMag = c.freeze ? s.frozenMag : s.mag;
        // borrao no tempo
        const float bl = clampv(c.blur, 0.0f, 0.98f);
        for (int b = 0; b <= B; ++b) s.blurMag[size_t(b)] = s.blurMag[size_t(b)] * bl + srcMag[size_t(b)] * (1.0f - bl);
        // deslocamento de bins (SPECTRAL SHIFT) com frequencia instantanea escalada
        const float ratio = std::exp2(clampv(c.shift, -24.0f, 24.0f) / 12.0f);
        std::fill(tmpMag.begin(), tmpMag.begin() + B + 1, 0.0f);
        for (int b = 0; b <= B; ++b) tmpFreq[size_t(b)] = float(b);
        for (int b = 0; b <= B; ++b) {
            const int t = int(std::lround(float(b) * ratio));
            if (t < 0 || t > B) continue;
            if (s.blurMag[size_t(b)] > tmpMag[size_t(t)]) {
                tmpMag[size_t(t)] = s.blurMag[size_t(b)];
                tmpFreq[size_t(t)] = (c.freeze ? float(b) : s.freq[size_t(b)]) * ratio;
            }
        }
        // envelope espectral (media movel larga) para FORMANT MORPH e isolamento
        const int ew = std::max(2, N / 128);
        {
            double acc = 0.0;   // double: a soma corrida em float podia derivar para ~0 ou negativo (inf/NaN no FORMANT)
            int cnt = 0;
            for (int b = 0; b <= std::min(B, ew); ++b) { acc += tmpMag[size_t(b)]; ++cnt; }
            for (int b = 0; b <= B; ++b) {
                env[size_t(b)] = float(std::max(0.0, acc) / double(std::max(1, cnt))) + 1.0e-7f;
                const int add = b + ew + 1, rem = b - ew;
                if (add <= B) { acc += tmpMag[size_t(add)]; ++cnt; }
                if (rem >= 0) { acc -= tmpMag[size_t(rem)]; --cnt; }
            }
        }
        const float fRatio = std::exp2(clampv(c.formant, -12.0f, 12.0f) / 12.0f);
        const float tiltDbPerOct = (c.tone - 0.5f) * 18.0f;
        const float smear = clampv(c.smear, 0.0f, 1.0f);
        float prev = 0.0f;
        double eIn = 0.0, eOut = 0.0;
        for (int b = 1; b < B; ++b) eIn += double(tmpMag[size_t(b)]) * tmpMag[size_t(b)];
        for (int b = 1; b < B; ++b) {
            float m = tmpMag[size_t(b)];
            // FORMANT MORPH: troca o envelope pelo envelope deslocado
            if (std::fabs(c.formant) > 0.01f) {
                const float srcB = clampv(float(b) / fRatio, 0.0f, float(B));
                const float e2 = env[size_t(int(srcB))];
                m *= clampv(e2 / env[size_t(b)], 0.0f, 16.0f);   // no maximo +24 dB por bin
            }
            // isolamento harmonico (pico local) x ruido
            const bool peak = tmpMag[size_t(b)] >= tmpMag[size_t(b - 1)] && tmpMag[size_t(b)] >= tmpMag[size_t(b + 1)] && tmpMag[size_t(b)] > env[size_t(b)] * 1.6f;
            if (c.isolate > 0.0f && !peak) m *= 1.0f - c.isolate;
            if (c.isolate < 0.0f && peak) m *= 1.0f + c.isolate;
            // enfase harmonica
            if (c.emphasis > 0.0f) m *= peak ? 1.0f + 2.0f * c.emphasis : 1.0f - 0.7f * c.emphasis;
            // densidade: tira bins fracos ou adiciona chao de ruido
            if (c.density < 0.5f) { if (m < env[size_t(b)] * (0.5f - c.density) * 4.0f) m *= 0.1f; }
            else m += env[size_t(b)] * (c.density - 0.5f) * 0.8f * rng.uni();
            // inclinacao (TONE) em dB por oitava em torno de 1 kHz
            const float hz = float(b) * sr / float(N);
            m *= dbToGain(clampv(tiltDbPerOct * std::log2(std::max(hz, 20.0f) / 1000.0f), -12.0f, 12.0f));
            // espalhamento em frequencia (suaviza com o vizinho)
            const float sm = m * (1.0f - smear) + (0.5f * (prev + m)) * smear;
            prev = m;
            // magnitude nunca negativa: std::polar com raio negativo da NaN na libc++ (Mac)
            tmpMag[size_t(b)] = std::isfinite(sm) ? std::max(0.0f, sm) : 0.0f;
            eOut += double(tmpMag[size_t(b)]) * tmpMag[size_t(b)];
        }
        // TONE/ENFASE/DENSIDADE mudam a cor, nao o volume: mantem a energia do quadro (no maximo +-12 dB)
        if (eOut > 1.0e-20 && eIn > 1.0e-20) {
            const float g = clampv(float(std::sqrt(eIn / eOut)), 0.25f, 4.0f);
            for (int b = 1; b < B; ++b) tmpMag[size_t(b)] *= g;
        }
        tmpMag[0] = 0.0f;
        tmpMag[size_t(B)] = 0.0f;
        // ---------------- sintese (fase acumulada)
        for (int b = 0; b <= B; ++b) {
            float& sp = s.synthPhase[size_t(b)];
            sp += expect * tmpFreq[size_t(b)];
            sp -= kTwoPiF * std::floor(sp / kTwoPiF);
            buf[size_t(b)] = std::polar(tmpMag[size_t(b)], sp);
            if (b > 0 && b < B) buf[size_t(N - b)] = std::conj(buf[size_t(b)]);
        }
        fft.transform(buf.data(), true);
        // overlap-add: janela de sintese de Hann; soma de Hann^2 com 75% de sobreposicao = 1.5
        const float norm = 1.0f / 1.5f;
        for (int i = 0; i < N; ++i) {
            const int idx = (s.outPos + i) % N;
            s.out[size_t(idx)] += buf[size_t(i)].real() * window[size_t(i)] * norm;
        }
        // bandas para a interface (so do canal esquerdo)
        if (chIndex == 0)
            for (int k = 0; k < 64; ++k) {
                const float hz = 30.0f * std::pow(600.0f, float(k) / 63.0f);
                const int b = clampv(int(hz * float(N) / sr), 1, B - 1);
                bandsOut[size_t(k)].store(tmpMag[size_t(b)] / float(N) * 4.0f, std::memory_order_relaxed);
            }
    }
};

}  // namespace atmos
