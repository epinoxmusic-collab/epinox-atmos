// EPINOX ATMOS - mede o nivel de cada preset (acorde de 4 notas) e grava tools/preset_levels.txt
// com o ajuste de MASTER VOLUME para todos ficarem perto de -20 dBFS RMS. Depois rode tools/gen_presets.py.
// Compilar: g++ -std=c++20 -O2 -Iinclude tools/calibrate_levels.cpp -o calib && ./calib tools/preset_levels.txt
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "atmos/Engine.h"
#include "atmos/Presets.h"

using namespace atmos;

int main(int argc, char** argv) {
    const char* out = argc > 1 ? argv[1] : "tools/preset_levels.txt";
    std::map<std::string, float> prev;
    if (FILE* f = std::fopen(out, "r")) {
        char name[256];
        float v;
        while (std::fscanf(f, " %255[^=]=%f", name, &v) == 2) prev[name] = v;
        std::fclose(f);
    }
    FILE* f = std::fopen(out, "w");
    const double target = -20.0;
    for (int i = 0; i < kNumFactoryPresets; ++i) {
        auto e = std::make_unique<Engine>();
        e->prepare(48000.0, 512);
        EvoCurveData c;
        applyFactoryPreset(i, e->params, c);
        e->setEvolutionCurve(c);
        std::vector<float> l(512), r(512);
        double acc = 0; long cnt = 0;
        Transport tr;
        for (int b = 0; b < int(6.0 * 48000 / 512); ++b) {
            MidiEvent ev[4];
            int n = 0;
            if (b == 0) { const int notes[4] = {48, 55, 60, 63}; for (int k = 0; k < 4; ++k) ev[n++] = {0, 0x90, uint8_t(notes[k]), 100}; }
            e->process(l.data(), r.data(), 512, ev, n, tr);
            if (b * 512 > 2 * 48000) for (int k = 0; k < 512; ++k) { acc += 0.5 * (double(l[k]) * l[k] + double(r[k]) * r[k]); ++cnt; }
        }
        const double db = 10.0 * std::log10(acc / double(cnt) + 1e-20);
        const std::string name = kFactoryPresets[i].name;
        const float old = prev.count(name) ? prev[name] : 0.0f;
        const float adj = float(std::round((old + (target - db)) * 2.0) / 2.0);
        std::fprintf(f, "%s=%.1f\n", name.c_str(), adj);
        std::printf("%-26s %6.1f dBFS  ajuste %+5.1f dB\n", name.c_str(), db, adj);
    }
    std::fclose(f);
    return 0;
}
