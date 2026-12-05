// Native host smoke test for the Schwung plugin ABI.
// Builds and runs on the development machine; the same source is compiled for
// the Move as a load test in the Docker build.

#include "host/plugin_api_v1.h"
#include "dsp/param_table.h"

#include <dlfcn.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr int kFrames = 128;

double rms(const std::vector<int16_t>& b)
{
    double sum = 0.0;
    for (int16_t s : b) sum += double(s) * double(s);
    return std::sqrt(sum / std::max<size_t>(1, b.size())) / 32768.0;
}

void render(plugin_api_v2_t* api, void* inst, std::vector<int16_t>& out)
{
    out.assign(size_t(kFrames) * 2, 0);
    api->render_block(inst, out.data(), kFrames);
}

void midi(plugin_api_v2_t* api, void* inst, uint8_t a, uint8_t b, uint8_t c)
{
    const uint8_t msg[3] = {a, b, c};
    api->on_midi(inst, msg, 3, MOVE_MIDI_SOURCE_INTERNAL);
}

std::string get(plugin_api_v2_t* api, void* inst, const char* key)
{
    char buf[8192];
    const int n = api->get_param(inst, key, buf, sizeof(buf));
    if (n < 0) return {};
    return std::string(buf, size_t(n));
}

} // namespace

int main(int argc, char** argv)
{
    const char* path = argc > 1 ? argv[1] : "/tmp/opencode/polivoks-native.so";
    void* handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!handle)
    {
        std::fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return 1;
    }

    auto init = reinterpret_cast<move_plugin_init_v2_fn>(
        dlsym(handle, MOVE_PLUGIN_INIT_V2_SYMBOL));
    if (!init)
    {
        std::fprintf(stderr, "missing %s\n", MOVE_PLUGIN_INIT_V2_SYMBOL);
        return 1;
    }

    host_api_v1_t host {};
    host.api_version = 2;
    host.sample_rate = MOVE_SAMPLE_RATE;
    host.frames_per_block = MOVE_FRAMES_PER_BLOCK;

    plugin_api_v2_t* api = init(&host);
    if (!api || api->api_version != 2)
    {
        std::fprintf(stderr, "bad plugin api\n");
        return 1;
    }

    void* inst = api->create_instance(".", nullptr);
    if (!inst)
    {
        std::fprintf(stderr, "create_instance failed\n");
        return 1;
    }

    const std::string hierarchy = get(api, inst, "ui_hierarchy");
    if (hierarchy.find("\"levels\"") == std::string::npos ||
        hierarchy.find("\"poly_voices\"") == std::string::npos ||
        hierarchy.find("\"cutoff\"") == std::string::npos)
    {
        std::fprintf(stderr, "ui_hierarchy malformed: %s\n", hierarchy.c_str());
        return 1;
    }

    const std::string chain = get(api, inst, "chain_params");
    if (chain.find("\"vco1_wave\"") == std::string::npos)
    {
        std::fprintf(stderr, "chain_params malformed\n");
        return 1;
    }

    if (get(api, inst, "preset_count") != "8")
    {
        std::fprintf(stderr, "preset_count != 8\n");
        return 1;
    }

    std::vector<int16_t> out;
    render(api, inst, out);
    if (rms(out) > 0.0001)
    {
        std::fprintf(stderr, "not silent before note-on (rms %.6f)\n", rms(out));
        return 1;
    }

    midi(api, inst, 0x90, 60, 100);
    double peak = 0.0;
    for (int i = 0; i < 8; ++i)
    {
        render(api, inst, out);
        peak = std::max(peak, rms(out));
    }
    if (peak < 0.0005)
    {
        std::fprintf(stderr, "no audio after note-on (rms %.6f)\n", peak);
        return 1;
    }

    // Poly mode: four simultaneous notes, release one, the rest still play.
    api->set_param(inst, "poly", "1");
    api->set_param(inst, "poly_voices", "1"); // 4 voices
    midi(api, inst, 0x90, 48, 90);
    midi(api, inst, 0x90, 55, 100);
    midi(api, inst, 0x90, 60, 110);
    midi(api, inst, 0x90, 67, 120);
    render(api, inst, out);
    if (rms(out) < 0.0005)
    {
        std::fprintf(stderr, "poly notes produced no audio\n");
        return 1;
    }
    midi(api, inst, 0x80, 55, 0);
    render(api, inst, out);
    if (rms(out) < 0.0002)
    {
        std::fprintf(stderr, "releasing one poly note silenced the rest\n");
        return 1;
    }

    // All-notes-off releases the remaining voices.
    midi(api, inst, 0xB0, 123, 0);
    for (int i = 0; i < 8; ++i) render(api, inst, out);

    // State round-trip: change values, capture, scribble, restore.
    api->set_param(inst, "cutoff", "20");
    api->set_param(inst, "resonance", "100");
    const std::string state = get(api, inst, "state");
    api->set_param(inst, "cutoff", "127");
    api->set_param(inst, "resonance", "0");
    api->set_param(inst, "state", state.c_str());
    if (get(api, inst, "cutoff") != "20" || get(api, inst, "resonance") != "100")
    {
        std::fprintf(stderr, "state round-trip failed: cutoff=%s resonance=%s\n",
                     get(api, inst, "cutoff").c_str(),
                     get(api, inst, "resonance").c_str());
        return 1;
    }

    // A parameter sweep must stay finite.
    for (int i = 0; i < plv::kNumParams; ++i)
    {
        const auto& d = plv::kParamDescs[i];
        const std::string lo = std::to_string(int(d.uiMin));
        const std::string hi = std::to_string(int(d.uiMax));
        api->set_param(inst, d.key, lo.c_str());
        render(api, inst, out);
        api->set_param(inst, d.key, hi.c_str());
        render(api, inst, out);
    }

    // Preset aliases and recreation.
    api->set_param(inst, "preset", "1");
    if (get(api, inst, "preset_name") != "Monster Bass")
    {
        std::fprintf(stderr, "preset alias failed: %s\n",
                     get(api, inst, "preset_name").c_str());
        return 1;
    }

    api->destroy_instance(inst);
    inst = api->create_instance(".", nullptr);
    if (!inst) return 1;
    api->destroy_instance(inst);

    dlclose(handle);
    std::puts("plugin smoke test: PASS");
    return 0;
}
