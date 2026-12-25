// EPINOX ATMOS - WAVETABLE ENGINE: tabelas de ondas com quadros (morph pela POSITION) e "mipmaps" por quantidade de
// harmonicos (nada passa de Nyquist). 10 bancos proprios gerados por sintese aditiva (nada copiado) + importacao de WAV.
#pragma once

#include <array>
#include <complex>
#include <memory>
#include <string>
#include <vector>

#include "Dsp.h"
#include "Fft.h"

namespace atmos {

inline constexpr const char* kWaveTables = "Atmos|Dark|Cosmic|Organic|Metallic|Vocal|Cinematic|Ethereal|Evolving|Experimental|User Wavetable";
inline constexpr int kNumBuiltinTables = 10;

struct Wavetable {
    static constexpr int kSize = 2048;
    static constexpr int kMips = 10;   // 512, 256, ..., 1 harmonicos
    int frames = 0;
    std::vector<float> data;   // [frame][mip][kSize + 1]
    std::string name;

    static int harmonicsOfMip(int m) { return 512 >> m; }
    const float* table(int f, int m) const { return data.data() + (size_t(f) * kMips + size_t(m)) * (kSize + 1); }
    float* table(int f, int m) { return data.data() + (size_t(f) * kMips + size_t(m)) * (kSize + 1); }

    // spec[f][k] (k = 1..512): amplitude e fase de cada harmonico
    void buildFromSpectra(const std::vector<std::vector<std::complex<float>>>& spec) {
        frames = int(spec.size());
        data.assign(size_t(frames) * kMips * (kSize + 1), 0.0f);
        Fft fft;
        fft.prepare(kSize);
        std::vector<std::complex<float>> buf(static_cast<size_t>(kSize));
        for (int f = 0; f < frames; ++f) {
            float norm = 0.0f;
            for (int m = 0; m < kMips; ++m) {
                const int H = harmonicsOfMip(m);
                std::fill(buf.begin(), buf.end(), std::complex<float>(0, 0));
                for (int k = 1; k <= H && k < int(spec[size_t(f)].size()); ++k) {
                    // sinal real: X[k] e X[N-k] conjugados. Seno de amplitude a = (a / 2i) e^{i phi}
                    const auto c = spec[size_t(f)][size_t(k)];
                    const std::complex<float> v = c * std::complex<float>(0.0f, -0.5f);
                    buf[size_t(k)] = v;
                    buf[size_t(kSize - k)] = std::conj(v);
                }
                fft.transform(buf.data(), true);
                float* t = table(f, m);
                for (int i = 0; i < kSize; ++i) t[i] = buf[size_t(i)].real() * float(kSize);
                if (m == 0) {
                    for (int i = 0; i < kSize; ++i) norm = std::max(norm, std::fabs(t[i]));
                    if (norm < 1.0e-9f) norm = 1.0f;
                }
                for (int i = 0; i < kSize; ++i) t[i] *= 0.9f / norm;
                t[kSize] = t[0];
            }
        }
    }

    // a partir de quadros no tempo (importacao): cada quadro com kSize amostras
    void buildFromFrames(const std::vector<std::vector<float>>& tf) {
        Fft fft;
        fft.prepare(kSize);
        std::vector<std::vector<std::complex<float>>> spec;
        std::vector<std::complex<float>> buf(static_cast<size_t>(kSize));
        for (const auto& fr : tf) {
            for (int i = 0; i < kSize; ++i) buf[size_t(i)] = {i < int(fr.size()) ? fr[size_t(i)] : 0.0f, 0.0f};
            fft.transform(buf.data(), false);
            std::vector<std::complex<float>> s(513);
            // de volta para a convencao de buildFromSpectra (amplitude/fase de seno)
            for (int k = 1; k <= 512; ++k) s[size_t(k)] = buf[size_t(k)] / std::complex<float>(0.0f, -0.5f) / float(kSize);
            spec.push_back(std::move(s));
        }
        buildFromSpectra(spec);
    }

    // posicao 0..1 entre quadros; harmonicLimit 0..1 reduz os harmonicos (HARMONIC CONTROL)
    float read(float position, float phase, float hz, float sr, float harmonicLimit) const {
        if (frames <= 0) return 0.0f;
        float maxH = 0.45f * sr / std::max(hz, 1.0f);
        maxH = std::min(maxH, std::exp2(1.0f + 8.0f * clampv(harmonicLimit, 0.0f, 1.0f)));
        int m = 0;
        while (m < kMips - 1 && float(harmonicsOfMip(m)) > maxH) ++m;
        const float fpos = clampv(position, 0.0f, 1.0f) * float(std::max(0, frames - 1));
        const int f0 = std::min(int(fpos), std::max(0, frames - 2));
        const int f1 = std::min(f0 + 1, frames - 1);
        const float ff = fpos - float(f0);
        const float pos = phase * float(kSize);
        const int i = std::min(int(pos), kSize - 1);
        const float fi = pos - float(i);
        const float* a = table(f0, m);
        const float* b = table(f1, m);
        const float va = a[i] + fi * (a[i + 1] - a[i]);
        const float vb = b[i] + fi * (b[i + 1] - b[i]);
        return va + ff * (vb - va);
    }
};

// ------------------------------------------------------------------ bancos proprios (sintese aditiva)
inline std::vector<std::complex<float>> builtinFrame(int bank, float f, uint32_t seed) {
    std::vector<std::complex<float>> s(513);
    Rng rng(seed * 31u + uint32_t(bank) * 977u);
    for (int k = 1; k <= 512; ++k) {
        const float kf = float(k);
        float a = 0.0f, ph = 0.0f;
        const float rnd = rng.uni();
        switch (bank) {
            case 0:   // Atmos: quente, pente suave que anda
                a = std::pow(kf, -(2.3f - 1.1f * f)) * (0.65f + 0.35f * std::cos(kf * (0.4f + 1.6f * f)));
                ph = rnd * 6.283f * 0.3f;
                break;
            case 1:   // Dark: poucos harmonicos, impares fortes, abre devagar
                a = std::pow(kf, -(3.0f - 0.9f * f)) * (k % 2 ? 1.0f : 0.35f + 0.3f * f);
                break;
            case 2: {   // Cosmic: aglomerados de harmonicos que se deslocam
                const float c1 = 3.0f + 22.0f * f, c2 = 9.0f + 40.0f * f;
                a = 0.25f / kf + std::exp(-(kf - c1) * (kf - c1) / 6.0f) * 0.5f + std::exp(-(kf - c2) * (kf - c2) / 20.0f) * 0.35f;
                ph = rnd * 6.283f;
                break;
            }
            case 3:   // Organic: amplitudes irregulares (mais irregular com a posicao)
                a = std::pow(kf, -1.8f) * (1.0f - 0.8f * f + 1.6f * f * rnd);
                ph = rnd * 6.283f;
                break;
            case 4:   // Metallic: banda aguda que sobe, multiplos de 3 fortes
                a = (1.0f / kf) * (k % 3 == 0 ? 1.0f : 0.25f) + std::exp(-(kf - (10.0f + 30.0f * f)) * (kf - (10.0f + 30.0f * f)) / 12.0f) * 0.6f;
                ph = (k % 2) * 1.57f;
                break;
            case 5: {   // Vocal: formantes A-E-I-O-U (fundamental de referencia 130 Hz)
                static constexpr float V[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {350, 1950, 2700}, {450, 800, 2830}, {325, 700, 2530}};
                const float p = f * 4.0f;
                const int v0 = std::min(int(p), 3);
                const float vf = p - float(v0);
                const float hz = kf * 130.0f;
                float e = 0.0f;
                for (int j = 0; j < 3; ++j) {
                    const float fm = V[v0][j] + vf * (V[v0 + 1][j] - V[v0][j]);
                    const float bw = 80.0f + 40.0f * float(j);
                    e += std::exp(-(hz - fm) * (hz - fm) / (2.0f * bw * bw)) * (j == 0 ? 1.0f : (j == 1 ? 0.6f : 0.3f));
                }
                a = (0.08f / kf + e) / std::sqrt(kf);
                break;
            }
            case 6:   // Cinematic: serra com envelope espectral que cresce (cordas/metais sintetizados)
                a = (1.0f / kf) * std::exp(-kf / (4.0f + 60.0f * f * f));
                break;
            case 7:   // Ethereal: parciais em oitavas + brilho alto que aparece
                a = (k == 1 ? 1.0f : 0.0f) + ((k & (k - 1)) == 0 ? 0.5f / std::sqrt(kf) : 0.0f) + f * 0.12f * std::exp(-(kf - 24.0f) * (kf - 24.0f) / 40.0f);
                break;
            case 8: {   // Evolving: seno -> quadrada -> serra -> pulso estreito
                const float sq = k % 2 ? 1.0f / kf : 0.0f, sw = 1.0f / kf;
                const float pu = std::fabs(std::sin(kf * 3.14159f * 0.12f)) / kf * 2.0f;
                if (f < 0.33f) { const float t = f / 0.33f; a = (k == 1 ? 1.0f - t : 0.0f) + sq * t; }
                else if (f < 0.66f) { const float t = (f - 0.33f) / 0.33f; a = sq * (1.0f - t) + sw * t; }
                else { const float t = (f - 0.66f) / 0.34f; a = sw * (1.0f - t) + pu * t; }
                break;
            }
            default:   // Experimental: padroes que alternam pares/impares e janelas
                a = std::pow(kf, -1.2f) * (0.5f + 0.5f * std::sin(kf * (1.0f + 6.0f * f))) * ((k / 4) % 2 ? 1.0f : 0.4f + 0.6f * f);
                ph = rnd * 6.283f;
                break;
        }
        s[size_t(k)] = std::polar(std::max(0.0f, a), ph);
    }
    return s;
}

inline const std::array<Wavetable, kNumBuiltinTables>& builtinWavetables() {
    static const std::array<Wavetable, kNumBuiltinTables> t = [] {
        std::array<Wavetable, kNumBuiltinTables> out;
        const char* names[kNumBuiltinTables] = {"Atmos", "Dark", "Cosmic", "Organic", "Metallic", "Vocal", "Cinematic", "Ethereal", "Evolving", "Experimental"};
        for (int b = 0; b < kNumBuiltinTables; ++b) {
            std::vector<std::vector<std::complex<float>>> spec;
            for (int f = 0; f < 16; ++f) spec.push_back(builtinFrame(b, float(f) / 15.0f, 7u));
            out[size_t(b)].buildFromSpectra(spec);
            out[size_t(b)].name = names[b];
        }
        return out;
    }();
    return t;
}

// importacao: audio (mono) -> quadros de 2048 amostras (ate 64). Se o arquivo for curto, vira 1 quadro reamostrado.
inline std::unique_ptr<Wavetable> wavetableFromAudio(const std::vector<float>& mono, const std::string& name) {
    auto wt = std::make_unique<Wavetable>();
    std::vector<std::vector<float>> frames;
    const int N = Wavetable::kSize;
    if (int(mono.size()) >= N * 2) {
        const int n = std::min(64, int(mono.size()) / N);
        for (int f = 0; f < n; ++f) frames.emplace_back(mono.begin() + f * N, mono.begin() + (f + 1) * N);
    } else if (!mono.empty()) {
        std::vector<float> fr(static_cast<size_t>(N));
        for (int i = 0; i < N; ++i) {
            const float p = float(i) / float(N) * float(mono.size());
            const int i0 = int(p);
            const float t = p - float(i0);
            fr[size_t(i)] = mono[size_t(i0)] + t * (mono[size_t((i0 + 1) % int(mono.size()))] - mono[size_t(i0)]);
        }
        frames.push_back(fr);
    }
    if (frames.empty()) return nullptr;
    // tira o DC de cada quadro
    for (auto& fr : frames) {
        double m = 0;
        for (float v : fr) m += v;
        m /= double(fr.size());
        for (float& v : fr) v -= float(m);
    }
    wt->buildFromFrames(frames);
    wt->name = name;
    return wt;
}

}  // namespace atmos
