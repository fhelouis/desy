// FCP DESY - preset di fabbrica. FILE GENERATO da tools/gen-presets.py (sorgente: presets.json): non modificarlo a mano.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#pragma once
#include <cstddef>
#include <string>

#include "desy/Desy.h"

namespace desy {

struct PresetValue { const char* id; double value; };
struct Preset {
    const char* name;
    const char* group;
    const char* description;
    bool fc;                 // tra i preset di Feliciano Chiriaco
    PresetValue values[16];  // fino a 15 valori + chiusura; gli altri restano quelli di partenza
};

inline const Preset* presets(size_t& n) {
    static const Preset p[] = {
        {"Init", "", "Starting values", false, {{nullptr, 0}}},
        {"Rap vocal", "Rap", "Strong esses tamed, t and k untouched, no lisp", true, {{"target", -3}, {"amount", 80}, {"range", 5}, {nullptr, 0}}},
        {"Rap vocal hard esses", "Rap", "For very loud, high esses (like GEDEM)", true, {{"target", -6}, {"amount", 90}, {"range", 5}, {nullptr, 0}}},
        {"Rap ad-libs", "Rap", "Doubles and ad-libs further back in the esses", false, {{"target", -8}, {"amount", 90}, {"range", 8}, {nullptr, 0}}},
        {"Sung vocal", "Vocals", "Natural esses on sung vocals", true, {{"target", 0}, {"amount", 75}, {"shape", 40}, {nullptr, 0}}},
        {"Bright female vocal", "Vocals", "Higher esses, split moved up", true, {{"target", -2}, {"split", 4500}, {"shape", 40}, {nullptr, 0}}},
        {"Gentle", "Vocals", "Only the loudest esses, barely noticeable", false, {{"target", 3}, {"amount", 60}, {"range", 4}, {nullptr, 0}}},
        {"Podcast voice", "Vocals", "Spoken word, lower esses", false, {{"target", -2}, {"split", 3000}, {"amount", 80}, {nullptr, 0}}},
        {"Mix bus esses", "Mix and master", "Whole mix: only the esses, the music below untouched", true, {{"mode", 1}, {"target", 2}, {"amount", 60}, {"range", 6}, {nullptr, 0}}},
        {"Master safety", "Mix and master", "Mastering: only esses that really stick out", false, {{"mode", 1}, {"target", 8}, {"amount", 50}, {"range", 4}, {nullptr, 0}}},
    };
    n = sizeof(p) / sizeof(p[0]);
    return p;
}

inline bool applyPreset(const std::string& name, Params& out) {
    size_t n = 0;
    const Preset* ps = presets(n);
    for (size_t i = 0; i < n; ++i)
        if (name == ps[i].name) {
            out = Params();
            for (const PresetValue& v : ps[i].values) {
                if (!v.id) break;
                out.set(v.id, v.value);
            }
            return true;
        }
    return false;
}

}  // namespace desy
