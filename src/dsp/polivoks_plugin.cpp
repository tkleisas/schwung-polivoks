// polivoks_plugin.cpp — Schwung plugin_api_v2 wrapper for the Polivoks engine.
//
// Runs on the SPI audio callback: no heap, no file I/O, no logging.
// The engine itself is allocation-free; instances live in a fixed static pool.
//
// SPDX-License-Identifier: MIT
// Copyright (C) 2026 bokontep

#include "host/plugin_api_v1.h"

#include "PolivoksEngine.h"
#include "param_table.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace {

using plv::kNumParams;
using plv::ParamDesc;
using plv::kParamDescs;

const host_api_v1_t* g_host = nullptr;

bool key_is(const char* key, const char* wanted)
{
    if (!key || !wanted) return false;
    const char* colon = std::strrchr(key, ':');
    return std::strcmp(colon ? colon + 1 : key, wanted) == 0;
}

const char* local_key(const char* key)
{
    if (!key) return "";
    const char* colon = std::strrchr(key, ':');
    return colon ? colon + 1 : key;
}

int find_option(const ParamDesc& d, const char* text)
{
    if (!d.options || !text) return -1;
    for (int i = 0; i < d.optionCount; ++i)
        if (std::strcmp(text, d.options[i]) == 0) return i;
    // Case-insensitive fallback for hand-written state or controller strings.
    for (int i = 0; i < d.optionCount; ++i)
    {
        const char* a = text;
        const char* b = d.options[i];
        while (*a && *b)
        {
            char ca = (*a >= 'a' && *a <= 'z') ? char(*a - 32) : *a;
            char cb = (*b >= 'a' && *b <= 'z') ? char(*b - 32) : *b;
            if (ca != cb) break;
            ++a; ++b;
        }
        if (!*a && !*b) return i;
    }
    return -1;
}

float parse_value(const ParamDesc& d, const char* text)
{
    if (!text) return d.uiDef;
    char* end = nullptr;
    const float v = std::strtof(text, &end);
    if (end && end != text) return v;
    const int opt = find_option(d, text);
    return opt >= 0 ? float(opt) : d.uiDef;
}

struct MidiEvent
{
    uint8_t type; // 1 note on, 2 note off, 3 pitch bend, 4 all notes off
    uint8_t a;
    uint8_t b;
};

struct PluginInstance
{
    bool used = false;
    plv::PolivoksEngine engine;
    float ui[kNumParams] = {};
    char state[4096] = {};

    MidiEvent events[128] = {};
    int eventCount = 0;
};

alignas(PluginInstance) unsigned char g_instance_storage[8][sizeof(PluginInstance)];
bool g_instance_used[8] = {};

PluginInstance* instance_at(int i)
{
    return reinterpret_cast<PluginInstance*>(g_instance_storage[i]);
}

void sync_ui_from_engine(PluginInstance& inst)
{
    for (int i = 0; i < kNumParams; ++i)
        inst.ui[i] = plv::paramEngineToUi(i, inst.engine.getParameter(i));
}

void apply_ui_value(PluginInstance& inst, int index, float value)
{
    if (index < 0 || index >= kNumParams) return;
    const ParamDesc& d = kParamDescs[index];
    value = std::clamp(value, d.uiMin, d.uiMax);
    inst.ui[index] = value;

    inst.engine.setParameter(index, plv::paramUiToEngine(index, value));
    if (index == plv::PolivoksEngine::kProgram)
        sync_ui_from_engine(inst);
}

void apply_state_blob(PluginInstance& inst, const char* blob)
{
    if (!blob || std::strncmp(blob, "PLV1;", 5) != 0) return;
    const char* p = blob + 5;
    char key[48];
    char val[64];

    while (*p)
    {
        const char* eq = std::strchr(p, '=');
        if (!eq) break;
        const char* semi = std::strchr(eq, ';');
        if (!semi) semi = eq + std::strlen(eq);

        const size_t kl = size_t(eq - p);
        const size_t vl = size_t(semi - eq - 1);
        if (kl > 0 && kl < sizeof(key) && vl < sizeof(val))
        {
            std::memcpy(key, p, kl);
            key[kl] = 0;
            std::memcpy(val, eq + 1, vl);
            val[vl] = 0;

            const int idx = plv::paramIndex(key);
            if (idx >= 0)
            {
                const ParamDesc& d = kParamDescs[idx];
                apply_ui_value(inst, idx, parse_value(d, val));
            }
        }
        p = *semi ? semi + 1 : semi;
    }
}

void build_state_blob(PluginInstance& inst)
{
    int o = std::snprintf(inst.state, sizeof(inst.state), "PLV1;");
    for (int i = 0; i < kNumParams && o > 0 && o < int(sizeof(inst.state)) - 48; ++i)
    {
        o += std::snprintf(inst.state + o, sizeof(inst.state) - size_t(o),
                           "%s=%g;", kParamDescs[i].key, double(inst.ui[i]));
    }
}

int write_str(char* buf, int buf_len, const char* s)
{
    if (!buf || buf_len <= 0) return -1;
    const int n = int(std::strlen(s));
    const int copy = std::min(n, buf_len - 1);
    std::memcpy(buf, s, size_t(copy));
    buf[copy] = 0;
    return copy;
}

int write_num(char* buf, int buf_len, float v)
{
    char tmp[32];
    std::snprintf(tmp, sizeof(tmp), "%g", double(v));
    return write_str(buf, buf_len, tmp);
}

void* create_instance(const char* module_dir, const char* json_defaults)
{
    (void)module_dir;
    (void)json_defaults;

    for (int i = 0; i < 8; ++i)
    {
        if (g_instance_used[i]) continue;
        g_instance_used[i] = true;

        PluginInstance* inst = new (g_instance_storage[i]) PluginInstance();
        inst->used = true;

        const double sr = (g_host && g_host->sample_rate > 0)
                              ? double(g_host->sample_rate) : 44100.0;
        inst->engine.init(sr);

        for (int p = 0; p < kNumParams; ++p)
            apply_ui_value(*inst, p, kParamDescs[p].uiDef);

        return inst;
    }
    return nullptr;
}

void destroy_instance(void* ptr)
{
    auto* inst = static_cast<PluginInstance*>(ptr);
    if (!inst) return;
    for (int i = 0; i < 8; ++i)
    {
        if (instance_at(i) == inst)
        {
            g_instance_used[i] = false;
            inst->~PluginInstance();
            return;
        }
    }
}

void queue_event(PluginInstance& inst, uint8_t type, uint8_t a, uint8_t b)
{
    if (inst.eventCount >= int(sizeof(inst.events) / sizeof(inst.events[0]))) return;
    inst.events[inst.eventCount++] = {type, a, b};
}

static void on_midi(void* ptr, const uint8_t* msg, int len, int source)
{
    (void)source;
    auto* inst = static_cast<PluginInstance*>(ptr);
    if (!inst || !msg || len < 2) return;

    const uint8_t status = msg[0] & 0xF0;
    if (status == 0x90)
    {
        if (len < 3) return;
        if (msg[2] == 0) queue_event(*inst, 2, msg[1], 0);
        else             queue_event(*inst, 1, msg[1], msg[2]);
    }
    else if (status == 0x80)
    {
        queue_event(*inst, 2, msg[1], 0);
    }
    else if (status == 0xE0)
    {
        if (len < 3) return;
        const int value = int(msg[1]) | (int(msg[2]) << 7);
        queue_event(*inst, 3, uint8_t(value & 0x7F), uint8_t((value >> 7) & 0x7F));
    }
    else if (status == 0xB0)
    {
        if (len < 3) return;
        if (msg[1] == 120 || msg[1] == 123) queue_event(*inst, 4, 0, 0);
    }
}

static void set_param(void* ptr, const char* key, const char* val)
{
    auto* inst = static_cast<PluginInstance*>(ptr);
    if (!inst || !key || !val) return;

    if (key_is(key, "state"))
    {
        apply_state_blob(*inst, val);
        return;
    }

    if (key_is(key, "preset"))
    {
        const ParamDesc& d = kParamDescs[plv::PolivoksEngine::kProgram];
        apply_ui_value(*inst, plv::PolivoksEngine::kProgram, parse_value(d, val));
        return;
    }

    const int idx = plv::paramIndex(local_key(key));
    if (idx >= 0)
        apply_ui_value(*inst, idx, parse_value(kParamDescs[idx], val));
}

static int get_param(void* ptr, const char* key, char* buf, int buf_len)
{
    auto* inst = static_cast<PluginInstance*>(ptr);
    if (!inst || !key || !buf || buf_len <= 1) return -1;

    if (key_is(key, "name"))         return write_str(buf, buf_len, "Polivoks 1982");
    if (key_is(key, "version"))      return write_str(buf, buf_len, "0.1.0");
    if (key_is(key, "ui_hierarchy")) return write_str(buf, buf_len, plv::kUiHierarchyJson);
    if (key_is(key, "chain_params")) return write_str(buf, buf_len, plv::kChainParamsJson);
    if (key_is(key, "is_loading"))   return write_str(buf, buf_len, "0");
    if (key_is(key, "module_id"))    return write_str(buf, buf_len, "polivoks-1982");

    if (key_is(key, "state"))
    {
        build_state_blob(*inst);
        return write_str(buf, buf_len, inst->state);
    }
    if (key_is(key, "preset_count")) return write_str(buf, buf_len, "8");
    if (key_is(key, "preset"))
    {
        return write_num(buf, buf_len,
                         inst->ui[plv::PolivoksEngine::kProgram]);
    }
    if (key_is(key, "preset_name"))
    {
        const int p = int(std::lround(inst->ui[plv::PolivoksEngine::kProgram]));
        return write_str(buf, buf_len,
                         plv::kOptsProgram[std::clamp(p, 0, 7)]);
    }

    const int idx = plv::paramIndex(local_key(key));
    if (idx < 0) return -1;

    const ParamDesc& d = kParamDescs[idx];
    if (d.options)
    {
        const int opt = std::clamp(int(std::lround(inst->ui[idx])), 0, d.optionCount - 1);
        return write_str(buf, buf_len, d.options[opt]);
    }
    return write_num(buf, buf_len, inst->ui[idx]);
}

static int get_error(void*, char*, int) { return 0; }

static void render_block(void* ptr, int16_t* out_lr, int frames)
{
    auto* inst = static_cast<PluginInstance*>(ptr);
    if (!inst || !out_lr || frames <= 0) return;

    // Parameter changes and mode resets happen before the block's events.
    inst->engine.beginBlock();

    for (int i = 0; i < inst->eventCount; ++i)
    {
        const MidiEvent& e = inst->events[i];
        switch (e.type)
        {
            case 1: inst->engine.noteOn(e.a, e.b); break;
            case 2: inst->engine.noteOff(e.a); break;
            case 3: inst->engine.pitchBend(int(e.a) | (int(e.b) << 7)); break;
            case 4: inst->engine.allNotesOff(); break;
            default: break;
        }
    }
    inst->eventCount = 0;

    constexpr int kChunk = 256;
    float mono[kChunk];

    int done = 0;
    while (done < frames)
    {
        const int n = std::min(kChunk, frames - done);
        inst->engine.renderBlock(mono, n);
        for (int i = 0; i < n; ++i)
        {
            float v = std::clamp(mono[i], -1.0f, 1.0f);
            const auto s = int16_t(std::lrintf(v * 32767.0f));
            out_lr[(done + i) * 2] = s;
            out_lr[(done + i) * 2 + 1] = s;
        }
        done += n;
    }
}

plugin_api_v2_t g_api = {
    2,
    create_instance,
    destroy_instance,
    on_midi,
    set_param,
    get_param,
    get_error,
    render_block,
};

} // namespace

extern "C" plugin_api_v2_t* move_plugin_init_v2(const host_api_v1_t* host)
{
    g_host = host;
    return &g_api;
}
