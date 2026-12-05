#!/usr/bin/env python3
"""Generate the Polivoks 1982 module parameter table and shadow-UI hierarchy.

The DSP parameter order matches the 41-parameter Polivoks engine exactly. UI
values are deliberately simple: most continuous controls are 0..127 and are
converted to the engine's 0..1 range by the plugin wrapper, while enums stay
as indices and volume/tune/detune keep their natural units.
"""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "src" / "dsp" / "param_table.h"

PROGRAM_NAMES = [
    "Factory Test", "Monster Bass", "Scream", "Duo Lead",
    "Trill Chord", "Looping Wobble", "Steam Train", "FM Growl",
]
WAVES = ["Tri", "Saw", "Sqr", "Pls1", "Pls2"]
OCTAVES = ["32'", "16'", "8'", "4'", "2'"]
FILTERS = ["LP", "BP"]
VOICES = ["1V", "2V"]
LFO_SHAPES = ["Tri", "Sqr", "S&H", "Noise"]
POLY_VOICES = ["2", "4", "8", "16"]
BEND = [str(i) for i in range(13)]
OFF_ON = ["Off", "On"]

# (key, label, kind, ui_min, ui_max, ui_def, engine_min, engine_max, options, level, unit)
# kind: norm (UI 0..127 -> engine 0..1), int (same value), float (same value),
#       enum (index), program (index), bool (0/1 enum).
P = [
    ("program",       "PROG",       "program", 0, 7, 0, 0, 7, PROGRAM_NAMES, "root", ""),
    ("volume",        "VOL",        "float", -40, 6, -10, -40, 6, None, "root", "dB"),
    ("tune",          "TUNE",       "float", -2, 2, 0, -2, 2, None, "root", "st"),
    ("glide",         "GLIDE",      "norm", 0, 127, 0, 0, 1, None, "root", ""),
    ("voice_mode",    "VOICE",      "enum", 0, 1, 1, 0, 1, VOICES, "root", ""),
    ("vco1_wave",     "WAVE1",      "enum", 0, 4, 1, 0, 4, WAVES, "vco", ""),
    ("vco1_oct",      "OCT1",       "enum", 0, 4, 0, 0, 4, OCTAVES, "vco", ""),
    ("vco1_level",    "LVL1",       "norm", 0, 127, 64, 0, 1, None, "vco", ""),
    ("lfo_vco1",      "LFO>1",      "norm", 0, 127, 0, 0, 1, None, "vco", ""),
    ("vco2_wave",     "WAVE2",      "enum", 0, 4, 1, 0, 4, WAVES, "vco", ""),
    ("vco2_oct",      "OCT2",       "enum", 0, 4, 2, 0, 4, OCTAVES, "vco", ""),
    ("vco2_detune",   "DETUNE",     "int", -4, 4, 0, -4, 4, None, "vco", "st"),
    ("vco2_level",    "LVL2",       "norm", 0, 127, 0, 0, 1, None, "vco", ""),
    ("lfo_vco2",      "LFO>2",      "norm", 0, 127, 0, 0, 1, None, "mod", ""),
    ("noise",         "NOISE",      "norm", 0, 127, 0, 0, 1, None, "mod", ""),
    ("xmod",          "XMOD",       "norm", 0, 127, 0, 0, 1, None, "mod", ""),
    ("cutoff",        "CUTOFF",     "norm", 0, 127, 127, 0, 1, None, "filter", "Hz"),
    ("resonance",     "RESO",       "norm", 0, 127, 0, 0, 1, None, "filter", ""),
    ("env_amount",    "ENVAMT",     "norm", 0, 127, 0, 0, 1, None, "filter", ""),
    ("lfo_vcf",       "LFO>F",      "norm", 0, 127, 0, 0, 1, None, "filter", ""),
    ("filter_mode",   "MODE",       "enum", 0, 1, 0, 0, 1, FILTERS, "filter", ""),
    ("filt_attack",   "F ATK",      "norm", 0, 127, 0, 0, 1, None, "fenv", "ms"),
    ("filt_decay",    "F DEC",      "norm", 0, 127, 70, 0, 1, None, "fenv", "ms"),
    ("filt_sustain",  "F SUS",      "norm", 0, 127, 127, 0, 1, None, "fenv", ""),
    ("filt_release",  "F REL",      "norm", 0, 127, 0, 0, 1, None, "fenv", "ms"),
    ("filt_loop",     "F LOOP",     "bool", 0, 1, 0, 0, 1, OFF_ON, "fenv", ""),
    ("amp_attack",    "A ATK",      "norm", 0, 127, 0, 0, 1, None, "aenv", "ms"),
    ("amp_decay",     "A DEC",      "norm", 0, 127, 70, 0, 1, None, "aenv", "ms"),
    ("amp_sustain",   "A SUS",      "norm", 0, 127, 127, 0, 1, None, "aenv", ""),
    ("amp_release",   "A REL",      "norm", 0, 127, 0, 0, 1, None, "aenv", "ms"),
    ("amp_loop",      "A LOOP",     "bool", 0, 1, 0, 0, 1, OFF_ON, "aenv", ""),
    ("gate_hold",     "GATE",       "bool", 0, 1, 0, 0, 1, OFF_ON, "aenv", ""),
    ("lfo_shape",     "SHAPE",      "enum", 0, 3, 0, 0, 3, LFO_SHAPES, "mod", ""),
    ("lfo_rate",      "RATE",       "norm", 0, 127, 87, 0, 1, None, "mod", "Hz"),
    ("lfo_vca",       "LFO>V",      "norm", 0, 127, 0, 0, 1, None, "mod", ""),
    ("key_track",     "KEYTRK",     "norm", 0, 127, 79, 0, 1, None, "mod", ""),
    ("velocity",      "VELOC",      "norm", 0, 127, 0, 0, 1, None, "mod", ""),
    ("bend_range",    "BEND",       "enum", 0, 12, 0, 0, 12, BEND, "root", ""),
    ("pedal",         "PEDAL",      "norm", 0, 127, 0, 0, 1, None, "filter", ""),
    ("poly",          "POLY",       "bool", 0, 1, 0, 0, 1, OFF_ON, "root", ""),
    ("poly_voices",   "VOICES",     "enum", 0, 3, 2, 0, 3, POLY_VOICES, "root", ""),
]
assert len(P) == 41

LEVEL_ORDER = ["root", "vco", "mod", "filter", "fenv", "aenv"]
LEVEL_NAMES = {
    "root": "Polivoks 1982",
    "vco": "VCO",
    "mod": "MOD",
    "filter": "FILTER",
    "fenv": "F ENV",
    "aenv": "A ENV",
}
LEVEL_LINKS = [
    ("vco", "VCO"),
    ("mod", "MOD"),
    ("filter", "FILTER"),
    ("fenv", "F ENV"),
    ("aenv", "A ENV"),
]

# UI order is independent of the DSP parameter order. Keep graphics groups
# contiguous on one row of four knobs.
LEVEL_KEYS = {
    "root": ["program", "volume", "tune", "glide",
             "voice_mode", "bend_range", "poly", "poly_voices"],
    "vco": ["vco1_wave", "vco1_oct", "vco1_level", "lfo_vco1",
            "vco2_wave", "vco2_oct", "vco2_detune", "vco2_level"],
    "mod": ["lfo_shape", "lfo_rate", "lfo_vca", "lfo_vco2",
            "noise", "xmod", "key_track", "velocity"],
    "filter": ["cutoff", "resonance", "filter_mode", "env_amount",
               "lfo_vcf", "pedal"],
    "fenv": ["filt_attack", "filt_decay", "filt_sustain", "filt_release",
             "filt_loop"],
    "aenv": ["amp_attack", "amp_decay", "amp_sustain", "amp_release",
             "amp_loop", "gate_hold"],
}


def engine_default(kind: str, ui_def: float) -> float:
    if kind == "norm":
        return ui_def / 127.0
    return float(ui_def)


def c_float(v: float) -> str:
    s = f"{v:.9g}"
    if "." not in s and "e" not in s:
        s += ".0"
    return s + "f"


VIZ = {
    "volume": {"kind": "fader"},
    "poly": {"kind": "switch"},
    "vco1_wave": {"kind": "waveform"},
    "vco2_wave": {"kind": "waveform"},
    "vco1_level": {"kind": "fader"},
    "vco2_level": {"kind": "fader"},
    "cutoff": {"group": "filter", "role": "cutoff"},
    "resonance": {"group": "filter", "role": "resonance"},
    "filter_mode": {"group": "filter", "role": "mode"},
    "filt_attack": {"group": "fenv", "role": "attack"},
    "filt_decay": {"group": "fenv", "role": "decay"},
    "filt_sustain": {"group": "fenv", "role": "sustain"},
    "filt_release": {"group": "fenv", "role": "release"},
    "filt_loop": {"kind": "switch"},
    "amp_attack": {"group": "aenv", "role": "attack"},
    "amp_decay": {"group": "aenv", "role": "decay"},
    "amp_sustain": {"group": "aenv", "role": "sustain"},
    "amp_release": {"group": "aenv", "role": "release"},
    "amp_loop": {"kind": "switch"},
    "gate_hold": {"kind": "switch"},
    "lfo_shape": {"group": "lfo", "role": "shape"},
    "lfo_rate": {"group": "lfo", "role": "rate"},
    "lfo_vca": {"group": "lfo", "role": "depth"},
}


def json_param(p) -> dict:
    key, label, kind, ui_min, ui_max, ui_def, eng_min, eng_max, options, level, unit = p
    if kind in ("enum", "program", "bool"):
        d = {"key": key, "name": label, "type": "enum", "options": options}
    elif kind == "float":
        step = 0.1 if key == "volume" else 0.01
        d = {"key": key, "name": label, "type": "float",
             "min": ui_min, "max": ui_max, "step": step}
    else:
        d = {"key": key, "name": label, "type": "int",
             "min": int(ui_min), "max": int(ui_max)}
    if unit:
        d["unit"] = unit
    return d


def build_hierarchy() -> dict:
    levels = {}
    by_key = {p[0]: p for p in P}
    for lvl in LEVEL_ORDER:
        ps = [by_key[k] for k in LEVEL_KEYS[lvl]]
        levels[lvl] = {
            "name": LEVEL_NAMES[lvl],
            "params": [json_param(p) for p in ps],
            "knobs": [p[0] for p in ps],
        }
        if lvl == "root":
            levels[lvl]["list_param"] = "preset"
            levels[lvl]["count_param"] = "preset_count"
            levels[lvl]["name_param"] = "preset_name"
    # Root also links to the sub-pages. The extra links are list items, not
    # knobs, exactly like the stock hierarchy examples.
    levels["root"]["params"] += [
        {"level": lvl, "label": label} for lvl, label in LEVEL_LINKS
    ]
    return {"levels": levels}


def build_chain_params() -> list[dict]:
    out = []
    for p in P:
        key, label, kind, ui_min, ui_max, ui_def, *_ = p
        d = {"key": key, "name": label, "default": ui_def}
        if kind in ("enum", "program", "bool"):
            d["type"] = "enum"
            d["options"] = p[8]
        elif kind == "float":
            d["type"] = "float"
            d["min"] = ui_min
            d["max"] = ui_max
            d["step"] = 0.1 if key == "volume" else 0.01
        else:
            d["type"] = "int"
            d["min"] = int(ui_min)
            d["max"] = int(ui_max)
        if key in VIZ:
            d["viz"] = VIZ[key]
        out.append(d)
    return out


def cpp_array(name: str, values: list[str]) -> str:
    lines = [f"inline constexpr const char* {name}[] = {{"]
    for v in values:
        escaped = v.replace("\\", "\\\\").replace('"', '\\"')
        lines.append(f'    "{escaped}",')
    lines.append("};")
    return "\n".join(lines)


def main() -> None:
    hierarchy = build_hierarchy()
    chain = build_chain_params()
    hjson = json.dumps(hierarchy, ensure_ascii=False, separators=(",", ":"))
    cjson = json.dumps(chain, ensure_ascii=False, separators=(",", ":"))

    # Deduplicate option arrays; names are stable and human-readable.
    option_arrays = {
        "kOptsProgram": PROGRAM_NAMES,
        "kOptsWaves": WAVES,
        "kOptsOctaves": OCTAVES,
        "kOptsFilters": FILTERS,
        "kOptsVoices": VOICES,
        "kOptsLfoShapes": LFO_SHAPES,
        "kOptsPolyVoices": POLY_VOICES,
        "kOptsBend": BEND,
        "kOptsOffOn": OFF_ON,
    }
    opt_name = {
        tuple(PROGRAM_NAMES): "kOptsProgram",
        tuple(WAVES): "kOptsWaves",
        tuple(OCTAVES): "kOptsOctaves",
        tuple(FILTERS): "kOptsFilters",
        tuple(VOICES): "kOptsVoices",
        tuple(LFO_SHAPES): "kOptsLfoShapes",
        tuple(POLY_VOICES): "kOptsPolyVoices",
        tuple(BEND): "kOptsBend",
        tuple(OFF_ON): "kOptsOffOn",
    }

    # Parameter IDs in engine order.
    ids = []
    for i, p in enumerate(P):
        ids.append(f"    {p[0]} = {i},")

    descs = []
    for p in P:
        key, label, kind, ui_min, ui_max, ui_def, eng_min, eng_max, options, level, unit = p
        edef = engine_default(kind, ui_def)
        conv = {"norm": "kConvNorm", "int": "kConvDirect", "float": "kConvDirect",
                "enum": "kConvEnum", "program": "kConvEnum", "bool": "kConvEnum"}[kind]
        opts = opt_name[tuple(options)] if options else "nullptr"
        nopts = len(options) if options else 0
        descs.append(
            f'    {{ "{key}", "{label}", {conv}, '
            f'{c_float(ui_min)}, {c_float(ui_max)}, {c_float(ui_def)}, '
            f'{c_float(eng_min)}, {c_float(eng_max)}, {c_float(edef)}, '
            f'{opts}, {nopts}, "{level}" }},'
        )

    header = f"""// Generated by tools/gen_params.py — DO NOT EDIT.
// Parameter order and DSP defaults match the 41-parameter Polivoks engine.

#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace plv {{

enum ParamId : int {{
{chr(10).join(ids)}
    kNumParams = {len(P)}
}};

enum ParamConv : uint8_t {{
    kConvNorm = 0,   // UI 0..127 mapped to engine 0..1
    kConvDirect = 1, // same numeric value
    kConvEnum = 2,   // index (rounded)
}};

struct ParamDesc {{
    const char* key;
    const char* name;
    ParamConv conv;
    float uiMin, uiMax, uiDef;
    float engMin, engMax, engDef;
    const char* const* options;
    uint8_t optionCount;
    const char* level;
}};

{chr(10).join(cpp_array(n, v) for n, v in option_arrays.items())}

inline constexpr ParamDesc kParamDescs[kNumParams] = {{
{chr(10).join(descs)}
}};

inline int paramIndex(const char* key)
{{
    if (!key) return -1;
    for (int i = 0; i < kNumParams; ++i)
        if (std::strcmp(key, kParamDescs[i].key) == 0) return i;
    return -1;
}}

inline float paramUiToEngine(int index, float value)
{{
    if (index < 0 || index >= kNumParams) return 0.0f;
    const ParamDesc& d = kParamDescs[index];
    if (value < d.uiMin) value = d.uiMin;
    if (value > d.uiMax) value = d.uiMax;
    if (d.conv == kConvNorm) return value * (1.0f / 127.0f);
    if (d.conv == kConvEnum) return std::round(value);
    return value;
}}

inline float paramEngineToUi(int index, float value)
{{
    if (index < 0 || index >= kNumParams) return 0.0f;
    const ParamDesc& d = kParamDescs[index];
    if (d.conv == kConvNorm) return std::round(value * 127.0f);
    if (d.conv == kConvEnum) return std::round(value);
    return value;
}}

inline constexpr const char kUiHierarchyJson[] = R"PLVJSON({hjson})PLVJSON";

inline constexpr const char kChainParamsJson[] = R"PLVJSON({cjson})PLVJSON";

}} // namespace plv
"""
    OUT.write_text(header, encoding="utf-8")
    print(f"wrote {OUT} ({len(header)} bytes, hierarchy {len(hjson)} bytes)")


if __name__ == "__main__":
    main()
