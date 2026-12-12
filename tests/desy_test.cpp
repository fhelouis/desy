// FCP DESY - prove del motore
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

#include "desy/Presets.h"
#include "desy/Desy.h"

using namespace desy;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FALLITA: "); std::printf(__VA_ARGS__); std::printf("\n"); } \
                           else { std::printf("ok: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// Voce finta: vocale (tono 220 Hz con armoniche fino a 3 kHz), poi "s" (rumore sopra 6 kHz, 90 ms, molto forte),
// chiusura (30 ms di silenzio), "t" (scoppio di 4 ms di rumore), di nuovo vocale. Ripetuta.
struct Synth {
    std::vector<float> x;
    std::vector<std::pair<size_t, size_t>> s, t, v;  // intervalli
};
static Synth makeVoice(double fs, int reps, double sDb) {
    Synth o;
    std::mt19937 rng(7);
    std::normal_distribution<double> g(0, 1);
    double hp1 = 0, hp2 = 0, prev = 0, prev2 = 0;
    auto add = [&](size_t n, int kind) {
        const size_t a = o.x.size();
        for (size_t i = 0; i < n; ++i) {
            double y = 0;
            const double tt = double(a + i) / fs;
            if (kind == 0) for (int h = 1; h <= 12; ++h) y += 0.25 / h * std::sin(2 * kPi * 220 * h * tt);
            if (kind == 1 || kind == 3) {
                // rumore passato due volte da una differenza (circa +12 dB/ottava: energia in alto)
                const double w = g(rng);
                hp1 = w - prev; prev = w;
                hp2 = hp1 - prev2; prev2 = hp1;
                y = hp2 * (kind == 1 ? dbToLin(sDb) * 0.05 : 0.12);
            }
            o.x.push_back(float(y));
        }
        const std::pair<size_t, size_t> r{a, o.x.size()};
        if (kind == 0) o.v.push_back(r);
        if (kind == 1) o.s.push_back(r);
        if (kind == 3) o.t.push_back(r);
    };
    for (int r = 0; r < reps; ++r) {
        add(size_t(0.25 * fs), 0);
        add(size_t(0.09 * fs), 1);
        add(size_t(0.03 * fs), 2);
        add(size_t(0.004 * fs), 3);
        add(size_t(0.25 * fs), 0);
        add(size_t(0.1 * fs), 2);
    }
    return o;
}
static double energyDb(const std::vector<float>& x, size_t a, size_t b) {
    double e = 0;
    for (size_t i = a; i < b && i < x.size(); ++i) e += double(x[i]) * x[i];
    return 10 * std::log10(e / double(std::max<size_t>(1, b - a)) + 1e-30);
}

int main() {
    const double fs = 48000;
    // 1. latenza dichiarata: 12 ms
    {
        Engine e;
        e.prepare(fs, layoutFor(2), 512);
        CHECK(e.latency() == 576, "latenza %d campioni a 48 kHz (12 ms)", e.latency());
        Engine e2;
        e2.prepare(44100, layoutFor(2), 512);
        CHECK(e2.latency() == 12 * 44, "latenza %d campioni a 44,1 kHz", e2.latency());
    }
    // 2. voce senza esse: uscita identica all'ingresso (ritardo compensato), bit per bit
    {
        std::vector<std::vector<float>> ch(2);
        for (int i = 0; i < int(fs * 2); ++i) {
            const double t = i / fs;
            ch[0].push_back(float(0.3 * std::sin(2 * kPi * 220 * t) + 0.1 * std::sin(2 * kPi * 880 * t)));
            ch[1].push_back(ch[0].back() * 0.8f);
        }
        auto in = ch;
        render(ch, fs, Params(), layoutFor(2));
        double mx = 0;
        for (int c = 0; c < 2; ++c) for (size_t i = 0; i < in[0].size(); ++i) mx = std::max(mx, double(std::fabs(ch[c][i] - in[c][i])));
        CHECK(mx == 0.0, "voce senza esse identica (scarto %.3g)", mx);
    }
    // 3. Active spento: identico
    {
        Synth v = makeVoice(fs, 4, 0);
        std::vector<std::vector<float>> ch{v.x};
        Params p;
        p[pActive] = 0;
        render(ch, fs, p, layoutFor(1));
        double mx = 0;
        for (size_t i = 0; i < v.x.size(); ++i) mx = std::max(mx, double(std::fabs(ch[0][i] - v.x[i])));
        CHECK(mx == 0.0, "Active spento identico (scarto %.3g)", mx);
    }
    // 4. esse forti tagliate, t e vocali intatte
    {
        Synth v = makeVoice(fs, 8, 6);
        std::vector<std::vector<float>> ch{v.x};
        Params p;
        p[pTarget] = -6;
        std::vector<Engine::FrameLog> log;
        render(ch, fs, p, layoutFor(1), 512, &log);
        double sRed = 0, tMax = 0, vMax = 0;
        for (size_t k = 1; k < v.s.size(); ++k)
            sRed += energyDb(v.x, v.s[k].first + 960, v.s[k].second - 960) - energyDb(ch[0], v.s[k].first + 960, v.s[k].second - 960);
        sRed /= double(v.s.size() - 1);
        for (auto& r : v.t) tMax = std::max(tMax, std::fabs(energyDb(ch[0], r.first, r.second) - energyDb(v.x, r.first, r.second)));
        for (auto& r : v.v) vMax = std::max(vMax, std::fabs(energyDb(ch[0], r.first, r.second) - energyDb(v.x, r.first, r.second)));
        CHECK(sRed > 4.0, "esse forti abbassate di %.1f dB", sRed);
        CHECK(tMax < 0.5, "t dopo le esse: variazione massima %.2f dB", tMax);
        CHECK(vMax < 0.1, "vocali: variazione massima %.3f dB", vMax);
    }
    // 5. esse sotto il Target: non si toccano
    {
        Synth v = makeVoice(fs, 4, -20);
        std::vector<std::vector<float>> ch{v.x};
        render(ch, fs, Params(), layoutFor(1));
        double mx = 0;
        for (size_t i = 0; i < v.x.size(); ++i) mx = std::max(mx, double(std::fabs(ch[0][i] - v.x[i])));
        CHECK(mx < 1e-6, "esse deboli non toccate (scarto %.3g)", mx);
    }
    // 6. Delta: uscita = ingresso - elaborato
    {
        Synth v = makeVoice(fs, 4, 6);
        std::vector<std::vector<float>> a{v.x}, b{v.x};
        Params p;
        render(a, fs, p, layoutFor(1));
        p[pDelta] = 1;
        render(b, fs, p, layoutFor(1));
        double mx = 0;
        for (size_t i = 0; i < v.x.size(); ++i) mx = std::max(mx, double(std::fabs(v.x[i] - a[0][i] - b[0][i])));
        CHECK(mx < 1e-5, "Delta = ingresso - uscita (scarto %.3g)", mx);
    }
    // 7. 5.1: LFE intatto, canali collegati (stesso taglio su L e R)
    {
        Synth v = makeVoice(fs, 4, 6);
        std::vector<std::vector<float>> ch(6, v.x);
        for (auto& s : ch[3]) s *= 0.5f;
        auto in = ch;
        render(ch, fs, Params(), layoutFor(6));
        double lfe = 0, lr = 0;
        for (size_t i = 0; i < v.x.size(); ++i) { lfe = std::max(lfe, double(std::fabs(ch[3][i] - in[3][i]))); lr = std::max(lr, double(std::fabs(ch[0][i] - ch[1][i]))); }
        CHECK(lfe == 0.0 && lr == 0.0, "5.1: LFE intatto (%.3g), L = R (%.3g)", lfe, lr);
    }
    // 8. parametri a caso e frequenze diverse: niente NaN
    {
        std::mt19937 rng(3);
        bool ok = true;
        for (double sr : {44100.0, 48000.0, 96000.0, 192000.0}) {
            Synth v = makeVoice(sr, 2, 6);
            for (int k = 0; k < 4; ++k) {
                Params p;
                for (int i = 0; i < kNumParams; ++i) {
                    const ParamInfo& pi = paramInfo(i);
                    p[i] = pi.min + (pi.max - pi.min) * std::uniform_real_distribution<double>(0, 1)(rng);
                    if (pi.steps == 2) p[i] = std::round(p[i]);
                }
                std::vector<std::vector<float>> ch(2, v.x);
                render(ch, sr, p, layoutFor(2), 333);
                for (auto& c : ch) for (float s : c) if (!std::isfinite(s) || std::fabs(s) > 10) ok = false;
            }
        }
        CHECK(ok, "parametri a caso a 44,1/48/96/192 kHz senza NaN");
    }
    // 9. preset: tutti si caricano
    {
        size_t n = 0;
        const Preset* ps = presets(n);
        bool ok = true;
        for (size_t i = 0; i < n; ++i) { Params p; ok = ok && applyPreset(ps[i].name, p); }
        CHECK(ok && n >= 8, "%zu preset caricati", n);
    }
    // 10. velocita': 60 s stereo di voce con esse
    {
        Synth v = makeVoice(fs, 90, 6);
        std::vector<std::vector<float>> ch(2, v.x);
        const auto t0 = std::chrono::steady_clock::now();
        render(ch, fs, Params(), layoutFor(2));
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        const double dur = double(v.x.size()) / fs;
        CHECK(s < dur / 20, "%.0f s stereo calcolati in %.2f s", dur, s);
    }
    std::printf(fails ? "\n%d prove fallite\n" : "\ntutte le prove passate\n", fails);
    return fails ? 1 : 0;
}
