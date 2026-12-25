// EPINOX ATMOS - verificacao do formato CLAP: abre o .clap, cria o plugin, toca um acorde e mede a saida.
// Uso: clap_check "<caminho>/EPINOX ATMOS.clap"   (Linux/Windows: o arquivo; Mac: o bundle)
#include <clap/clap.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if defined(_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#else
 #include <dlfcn.h>
#endif

static const void* hostExt(const clap_host*, const char*) { return nullptr; }
static void hostNoop(const clap_host*) {}

struct Events {
    std::vector<clap_event_note> notes;
};
static uint32_t evSize(const clap_input_events* l) { return uint32_t(static_cast<const Events*>(l->ctx)->notes.size()); }
static const clap_event_header* evGet(const clap_input_events* l, uint32_t i) { return &static_cast<const Events*>(l->ctx)->notes[i].header; }
static bool outPush(const clap_output_events*, const clap_event_header*) { return true; }

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("uso: clap_check <plugin.clap>\n"); return 2; }
    std::string path = argv[1];
#if defined(_WIN32)
    HMODULE lib = LoadLibraryA(path.c_str());
    auto* entry = lib ? reinterpret_cast<const clap_plugin_entry*>(GetProcAddress(lib, "clap_entry")) : nullptr;
#else
    std::string bin = path;
 #if defined(__APPLE__)
    bin = path + "/Contents/MacOS/EPINOX ATMOS";
 #endif
    void* lib = dlopen(bin.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!lib) std::printf("dlopen: %s\n", dlerror());
    auto* entry = lib ? static_cast<const clap_plugin_entry*>(dlsym(lib, "clap_entry")) : nullptr;
#endif
    int fails = 0;
    auto check = [&](bool ok, const char* msg) { std::printf("%s %s\n", ok ? "ok    " : "FALHOU", msg); if (!ok) ++fails; };
    check(entry != nullptr, "clap_entry encontrado");
    if (!entry) return 1;
    check(entry->init(path.c_str()), "init");
    auto* fac = static_cast<const clap_plugin_factory*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    check(fac && fac->get_plugin_count(fac) == 1, "fabrica com 1 plugin");
    const auto* desc = fac->get_plugin_descriptor(fac, 0);
    check(desc && std::strcmp(desc->id, "com.epinoxmusic.atmos") == 0, "id com.epinoxmusic.atmos");
    if (desc) std::printf("       nome: %s  fabricante: %s  versao: %s\n", desc->name, desc->vendor, desc->version);
    bool isInstrument = false;
    for (auto f = desc ? desc->features : nullptr; f && *f; ++f) if (std::strcmp(*f, CLAP_PLUGIN_FEATURE_INSTRUMENT) == 0) isInstrument = true;
    check(isInstrument, "feature instrument");
    clap_host host{};
    host.clap_version = CLAP_VERSION;
    host.name = "EPINOX clap_check";
    host.vendor = "EPINOX";
    host.version = "1";
    host.get_extension = hostExt;
    host.request_restart = hostNoop;
    host.request_process = hostNoop;
    host.request_callback = hostNoop;
    const clap_plugin* pl = fac->create_plugin(fac, &host, desc->id);
    check(pl != nullptr, "create_plugin");
    if (!pl) return 1;
    check(pl->init(pl), "plugin init");
    auto* params = static_cast<const clap_plugin_params*>(pl->get_extension(pl, CLAP_EXT_PARAMS));
    const uint32_t np = params ? params->count(pl) : 0;
    std::printf("       parametros: %u\n", np);
    check(np > 400, "parametros expostos");
    auto* notePorts = static_cast<const clap_plugin_note_ports*>(pl->get_extension(pl, CLAP_EXT_NOTE_PORTS));
    check(notePorts && notePorts->count(pl, true) >= 1, "entrada de notas");
    const double sr = 48000.0;
    const uint32_t block = 512;
    check(pl->activate(pl, sr, 32, block), "activate");
    check(pl->start_processing(pl), "start_processing");
    std::vector<float> L(block), R(block);
    float* chans[2] = {L.data(), R.data()};
    clap_audio_buffer out{};
    out.data32 = chans;
    out.channel_count = 2;
    clap_audio_buffer in{};
    Events ev;
    clap_input_events inEv{&ev, evSize, evGet};
    clap_output_events outEv{nullptr, outPush};
    double acc = 0;
    long n = 0;
    bool finite = true;
    for (int b = 0; b < int(4.0 * sr / block); ++b) {
        ev.notes.clear();
        if (b == 0)
            for (int k : {48, 55, 60, 63}) {
                clap_event_note e{};
                e.header.size = sizeof(e);
                e.header.time = 0;
                e.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
                e.header.type = CLAP_EVENT_NOTE_ON;
                e.note_id = -1;
                e.port_index = 0;
                e.channel = 0;
                e.key = int16_t(k);
                e.velocity = 0.8;
                ev.notes.push_back(e);
            }
        clap_process pr{};
        pr.steady_time = int64_t(b) * block;
        pr.frames_count = block;
        pr.audio_inputs = &in;
        pr.audio_inputs_count = 0;
        pr.audio_outputs = &out;
        pr.audio_outputs_count = 1;
        pr.in_events = &inEv;
        pr.out_events = &outEv;
        pl->process(pl, &pr);
        for (uint32_t i = 0; i < block; ++i) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i])) finite = false;
            if (b * block > uint32_t(2.0 * sr)) { acc += 0.5 * (double(L[i]) * L[i] + double(R[i]) * R[i]); ++n; }
        }
    }
    const double db = 10.0 * std::log10(acc / double(std::max(1L, n)) + 1e-20);
    std::printf("       nivel do acorde: %.1f dBFS\n", db);
    check(finite, "saida finita");
    check(db > -30.0 && db < -10.0, "acorde soa no CLAP (nivel do preset padrao)");
    pl->stop_processing(pl);
    pl->deactivate(pl);
    pl->destroy(pl);
    entry->deinit();
    std::printf("%d falhas\n", fails);
    return fails == 0 ? 0 : 1;
}
