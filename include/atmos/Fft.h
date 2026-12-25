// EPINOX ATMOS - FFT complexa radix-2 (iterativa, in-place). Tabelas calculadas no prepare(); sem alocacao no audio.
#pragma once

#include <cmath>
#include <complex>
#include <vector>

namespace atmos {

class Fft {
public:
    void prepare(int n) {   // n = potencia de 2
        N = n;
        bits = 0;
        while ((1 << bits) < N) ++bits;
        rev.assign(size_t(N), 0);
        for (int i = 0; i < N; ++i) {
            int r = 0;
            for (int b = 0; b < bits; ++b) r |= ((i >> b) & 1) << (bits - 1 - b);
            rev[size_t(i)] = r;
        }
        tw.resize(size_t(N / 2));
        for (int i = 0; i < N / 2; ++i) tw[size_t(i)] = std::polar(1.0f, float(-2.0 * 3.14159265358979323846 * double(i) / double(N)));
    }
    int size() const { return N; }

    // inverse = true: multiplica por 1/N
    void transform(std::complex<float>* x, bool inverse) const {
        for (int i = 0; i < N; ++i) if (i < rev[size_t(i)]) std::swap(x[i], x[rev[size_t(i)]]);
        for (int len = 2; len <= N; len <<= 1) {
            const int half = len >> 1, step = N / len;
            for (int i = 0; i < N; i += len)
                for (int j = 0; j < half; ++j) {
                    auto w = tw[size_t(j * step)];
                    if (inverse) w = std::conj(w);
                    const auto u = x[i + j], v = x[i + j + half] * w;
                    x[i + j] = u + v;
                    x[i + j + half] = u - v;
                }
        }
        if (inverse) {
            const float s = 1.0f / float(N);
            for (int i = 0; i < N; ++i) x[i] *= s;
        }
    }

private:
    int N = 0, bits = 0;
    std::vector<int> rev;
    std::vector<std::complex<float>> tw;
};

}  // namespace atmos
