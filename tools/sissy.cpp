// FCP SISSY - riga di comando
//   sissy render IN.wav OUT.wav [--preset NOME] [--<id> valore ...] [--bits 16|24|32] [--layout chiave]
//   sissy params              elenco dei parametri (id, intervallo, partenza)
//   sissy presets             elenco dei preset
//   sissy loudness FILE.wav   loudness integrata BS.1770 (senza porta relativa) e picco
//   sissy measure DRY.wav WET.wav   misura indipendente dal motore: esse (quanto scendono, quanto si sposta il loro
//                             baricentro = lisp), scoppi delle t, parti sonore della voce
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "sissy/Sissy.h"
#include "sissy/Presets.h"
#include "sissy/Wav.h"

using namespace sissy;

// ---------------------------------------------------------------- misura (indipendente dal motore)
namespace {
struct Bq {
    double b0, b1, b2, a1, a2, z1 = 0, z2 = 0;
    Bq(bool hp, double fs, double f) {
        const double w = 2 * kPi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * M_SQRT1_2), a0 = 1 + al;
        if (hp) { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; } else { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
// energia per fotogrammi di 2 ms: corpo 200-3k, 3-5k, 5-8k, 8-12k, 12-18k, tutto, zona della 'sc' 1,8-3,5k
std::vector<std::array<double, 7>> bandFrames(const WavData& w) {
    const double fs = w.sampleRate, ed[6][2] = {{200, 3000}, {3000, 5000}, {5000, 8000}, {8000, 12000}, {12000, 18000}, {1800, 3500}};
    std::vector<Bq> f;
    for (auto& e : ed) for (int k = 0; k < 2; ++k) { f.emplace_back(true, fs, e[0]); f.emplace_back(false, fs, std::min(e[1], 0.45 * fs)); }
    const int fr = int(fs * 0.002);
    std::vector<std::array<double, 7>> out;
    std::array<double, 7> acc{};
    int cnt = 0;
    for (size_t i = 0; i < w.frames(); ++i) {
        double x = 0;
        for (auto& c : w.ch) x += c[i];
        x /= double(w.ch.size());
        for (int b = 0; b < 6; ++b) {
            double y = x;
            for (int k = 0; k < 4; ++k) y = f[size_t(b * 4 + k)].run(y);
            acc[size_t(b < 5 ? b : 6)] += y * y;
        }
        acc[5] += x * x;
        if (++cnt == fr) { for (auto& a : acc) a /= fr; out.push_back(acc); acc = {}; cnt = 0; }
    }
    return out;
}
double pdb(double p) { return 10 * std::log10(p + 1e-20); }
double hfOf(const std::array<double, 7>& a) { return a[1] + a[2] + a[3] + a[4]; }
double median(std::vector<double> v) { if (v.empty()) return NAN; std::sort(v.begin(), v.end()); return v[v.size() / 2]; }
double pct(std::vector<double> v, double q) { if (v.empty()) return NAN; std::sort(v.begin(), v.end()); return v[size_t(q * (v.size() - 1))]; }

int measure(const WavData& dry, const WavData& wet, bool json) {
    auto D = bandFrames(dry), W = bandFrames(wet);
    const size_t N = std::min(D.size(), W.size());
    // esse sull'originale: acuti (3-18k) oltre il corpo di 3 dB, sopra -45 dBFS, almeno 30 ms (ammessi buchi di 1)
    if (const char* fr = std::getenv("SISSY_FRAMES")) {
        double t0 = 0, t1 = 0;
        if (std::sscanf(fr, "%lf,%lf", &t0, &t1) == 2)
            for (size_t i = size_t(t0 / 0.002); i < std::min(N, size_t(t1 / 0.002)); ++i)
                std::fprintf(stderr, "%7.3f  corpo %6.1f  dry %6.1f %6.1f %6.1f %6.1f  taglio %5.1f %5.1f %5.1f %5.1f\n", i * 0.002,
                             pdb(D[i][0]), pdb(D[i][1]), pdb(D[i][2]), pdb(D[i][3]), pdb(D[i][4]), pdb(D[i][1]) - pdb(W[i][1]),
                             pdb(D[i][2]) - pdb(W[i][2]), pdb(D[i][3]) - pdb(W[i][3]), pdb(D[i][4]) - pdb(W[i][4]));
    }
    std::vector<char> sib(N);
    for (size_t i = 0; i < N; ++i) sib[i] = pdb(hfOf(D[i])) - pdb(D[i][0]) > 3 && pdb(D[i][5]) > -45;
    std::vector<double> red, shift, cutTop, cutLow, levD, levW, sh, relD, relW;
    std::vector<std::pair<size_t, size_t>> ev;
    for (size_t i = 0; i < N;) {
        if (!sib[i]) { ++i; continue; }
        size_t j = i;
        while (j < N && (sib[j] || (j + 1 < N && sib[j + 1]))) ++j;
        if ((j - i) * 2 >= 30) ev.push_back({i, j});
        i = j;
    }
    const double fc[4] = {4000, 6300, 9800, 14700};
    for (auto& e : ev) {
        double ed[4] = {}, ew[4] = {};
        for (size_t k = e.first; k < e.second; ++k)
            for (int b = 0; b < 4; ++b) { ed[b] += D[k][size_t(b + 1)]; ew[b] += W[k][size_t(b + 1)]; }
        double sd = 0, sw = 0, cd = 0, cw = 0;
        for (int b = 0; b < 4; ++b) { sd += ed[b]; sw += ew[b]; cd += ed[b] * fc[b]; cw += ew[b] * fc[b]; }
        red.push_back(pdb(sd) - pdb(sw));
        levD.push_back(pdb(sd / double(e.second - e.first)));
        levW.push_back(pdb(sw / double(e.second - e.first)));
        shift.push_back(cw / sw - cd / sd);
        cutLow.push_back(pdb(ed[0]) - pdb(ew[0]));
        cutTop.push_back(pdb(ed[2]) - pdb(ew[2]));
        // 'sc': quanto sale la zona 1,8-3,5 kHz rispetto a 5-12 kHz dentro la esse (positivo = la s va verso la sc)
        double zd = 0, zw = 0, hd = 0, hw = 0;
        for (size_t k = e.first; k < e.second; ++k) { zd += D[k][6]; zw += W[k][6]; hd += D[k][2] + D[k][3]; hw += W[k][2] + W[k][3]; }
        sh.push_back((pdb(zw) - pdb(hw)) - (pdb(zd) - pdb(hd)));
        // s contro la vocale vicina nella stessa zona (3-8 kHz, Hedrick e Ohde): se la s non sta sopra la vocale,
        // l'orecchio la sente come una fricativa debole (th): e' il lisp. Vocali: 6-40 ms prima e dopo, corpo sopra gli acuti
        {
            double vs[2] = {}, vv[2] = {}, sw2[2] = {};
            int nv = 0;
            for (long long k = (long long)e.first - 20; k < (long long)e.second + 20; ++k) {
                if (k < 0 || k >= (long long)N) continue;
                const bool in = k >= (long long)e.first && k < (long long)e.second;
                const bool nearEdge = k >= (long long)e.first - 3 && k < (long long)e.second + 3;
                if (in) { vs[0] += D[k][1]; vs[1] += D[k][2]; sw2[0] += W[k][1]; sw2[1] += W[k][2]; }
                else if (!nearEdge && pdb(D[k][0]) > pdb(hfOf(D[k])) && pdb(D[k][0]) > -50) { vv[0] += D[k][1]; vv[1] += D[k][2]; ++nv; }
            }
            if (nv >= 3) {
                const double L = double(e.second - e.first);
                double rd = 1e9, rw = 1e9;
                for (int b = 0; b < 2; ++b) {
                    rd = std::min(rd, pdb(vs[b] / L) - pdb(vv[b] / nv));
                    rw = std::min(rw, pdb(sw2[b] / L) - pdb(vv[b] / nv));  // la vocale si misura sull'originale
                }
                relD.push_back(rd); relW.push_back(rw);
                if (std::getenv("SISSY_EVENTS")) {
                    // per banda (3-5, 5-8, 8-12, 12-18 kHz): s meno vocale, prima e dopo
                    double S4[4] = {}, W4[4] = {}, V4[4] = {};
                    for (long long k = (long long)e.first - 20; k < (long long)e.second + 20; ++k) {
                        if (k < 0 || k >= (long long)N) continue;
                        const bool in = k >= (long long)e.first && k < (long long)e.second;
                        const bool nearEdge = k >= (long long)e.first - 3 && k < (long long)e.second + 3;
                        for (int b = 0; b < 4; ++b) {
                            if (in) { S4[b] += D[k][size_t(b + 1)]; W4[b] += W[k][size_t(b + 1)]; }
                            else if (!nearEdge && pdb(D[k][0]) > pdb(hfOf(D[k])) && pdb(D[k][0]) > -50) V4[b] += D[k][size_t(b + 1)];
                        }
                    }
                    std::fprintf(stderr, "  s sopra la vocale per banda (3-5/5-8/8-12/12-18 kHz): prima");
                    for (int b = 0; b < 4; ++b) std::fprintf(stderr, " %+5.1f", pdb(S4[b] / L) - pdb(V4[b] / nv));
                    std::fprintf(stderr, "  dopo");
                    for (int b = 0; b < 4; ++b) std::fprintf(stderr, " %+5.1f", pdb(W4[b] / L) - pdb(V4[b] / nv));
                    std::fprintf(stderr, "\n");
                }
            }
        }
        if (std::getenv("SISSY_EVENTS"))
            std::fprintf(stderr, "esse %7.3f s %4.0f ms: giu' %5.2f dB, baricentro %6.0f -> %+5.0f Hz, bande %5.2f %5.2f %5.2f %5.2f, livello %5.1f\n",
                         e.first * 0.002, (e.second - e.first) * 2.0, red.back(), cd / sd, shift.back(), pdb(ed[0]) - pdb(ew[0]),
                         pdb(ed[1]) - pdb(ew[1]), pdb(ed[2]) - pdb(ew[2]), pdb(ed[3]) - pdb(ew[3]), pdb(sd / double(e.second - e.first)));
    }
    // scoppi (t, k, p): salto di 12 dB degli acuti dopo una chiusura (tutto 12 dB sotto) che arriva entro 150 ms
    // dalla fine di una s; si misura l'energia 3-18 kHz dello scoppio (4 fotogrammi = 8 ms)
    std::vector<double> tch;
    for (auto& e : ev) {
        const size_t j = e.second;
        for (size_t k = j + 3; k < std::min(N - 5, j + 75); ++k) {
            double prev = 1e9, quiet = -1e9;
            for (size_t q = k - 3; q < k; ++q) prev = std::min(prev, pdb(hfOf(D[q])));
            for (size_t q = j; q < k; ++q) quiet = std::max(quiet, pdb(D[q][5]));
            const double hk = pdb(hfOf(D[k]));
            if (hk - prev >= 12 && pdb(D[k][5]) > -50 && pdb(D[k][5]) - std::min(quiet, pdb(D[k - 2][5])) > 10) {
                double sd = 0, sw = 0;
                for (size_t q = k; q < k + 4; ++q) { sd += hfOf(D[q]); sw += hfOf(W[q]); }
                tch.push_back(pdb(sw) - pdb(sd));
                if (std::getenv("SISSY_EVENTS")) std::fprintf(stderr, "t %7.3f s (dopo la s che finisce a %.3f): %+5.2f dB\n", k * 0.002, j * 0.002, tch.back());
                break;
            }
        }
    }
    // parti sonore (vocali): corpo forte e acuti sotto il corpo, lontano dalle esse (20 ms)
    std::vector<char> nearS(N, 0);
    for (auto& e : ev) for (size_t k = e.first >= 10 ? e.first - 10 : 0; k < std::min(N, e.second + 10); ++k) nearS[k] = 1;
    double vd = 0, vw = 0, vhd = 0, vhw = 0;
    for (size_t i = 0; i < N; ++i)
        if (!nearS[i] && pdb(D[i][0]) > -40 && pdb(hfOf(D[i])) < pdb(D[i][0])) { vd += D[i][5]; vw += W[i][5]; vhd += hfOf(D[i]); vhw += hfOf(W[i]); }
    // quanto sporgono le esse sulla voce (livello medio delle vocali), prima e dopo: le piu' forti contano
    size_t nv = 0;
    for (size_t i = 0; i < N; ++i)
        if (!nearS[i] && pdb(D[i][0]) > -40 && pdb(hfOf(D[i])) < pdb(D[i][0])) ++nv;
    const double vRef = nv ? pdb(vd / double(nv)) : 0.0;
    for (auto& v : levD) v -= vRef;
    for (auto& v : levW) v -= vRef;
    if (json) {
        int tBad = 0;
        for (double v : tch) if (v < -2.0) ++tBad;
        std::printf("{\"esses\":%zu,\"red\":%.3f,\"redP10\":%.3f,\"redP90\":%.3f,\"shift\":%.1f,\"shiftWorst\":%.1f,"
                    "\"shiftP10\":%.1f,\"cutLow\":%.3f,\"cutTop\":%.3f,\"t\":%zu,\"tMed\":%.3f,\"tWorst\":%.3f,\"tBad\":%d,"
                    "\"vowel\":%.3f,\"vowelHi\":%.3f,\"promD90\":%.2f,\"promDmax\":%.2f,\"promW50\":%.2f,\"promW90\":%.2f,\"promWmax\":%.2f,\"promWspread\":%.2f,\"sh\":%.2f,\"shP90\":%.2f,\"shMax\":%.2f,\"relD\":%.2f,\"relW\":%.2f,\"relWp10\":%.2f,\"relWmin\":%.2f}\n",
                    ev.size(), median(red), pct(red, 0.1), pct(red, 0.9), median(shift), pct(shift, 0.0), pct(shift, 0.1),
                    median(cutLow), median(cutTop), tch.size(), median(tch), pct(tch, 0.0), tBad, pdb(vw) - pdb(vd), pdb(vhw) - pdb(vhd),
                    pct(levD, 0.9), pct(levD, 1.0), median(levW), pct(levW, 0.9), pct(levW, 1.0), pct(levW, 0.9) - pct(levW, 0.1), median(sh), pct(sh, 0.9), pct(sh, 1.0), median(relD), median(relW), pct(relW, 0.1), pct(relW, 0.0));
        return 0;
    }
    std::printf("esse misurate: %zu\n", ev.size());
    std::printf("  quanto scendono (3-18 kHz): mediana %.1f dB, p10 %.1f, p90 %.1f, massimo %.1f\n", median(red), pct(red, 0.1),
                pct(red, 0.9), pct(red, 1.0));
    std::printf("  spostamento del baricentro (lisp se molto negativo): mediana %+.0f Hz, peggiore %+.0f Hz\n", median(shift), pct(shift, 0.0));
    std::printf("  taglio 3-5 kHz %.1f dB contro 8-12 kHz %.1f dB (mediane)\n", median(cutLow), median(cutTop));
    std::printf("  verso la 'sc' (1,8-3,5 kHz contro 5-12 kHz, positivo = scialenga): mediana %+.1f dB, p90 %+.1f, peggiore %+.1f\n",
                median(sh), pct(sh, 0.9), pct(sh, 1.0));
    std::printf("  s sopra la vocale vicina (3-8 kHz, sotto 0 = th, lisp): prima mediana %+.1f dB; dopo mediana %+.1f, p10 %+.1f, peggiore %+.1f\n",
                median(relD), median(relW), pct(relW, 0.1), pct(relW, 0.0));
    std::printf("scoppi dopo le esse (t, k, p): %zu, variazione degli acuti mediana %+.2f dB, peggiore %+.2f dB\n", tch.size(),
                median(tch), pct(tch, 0.0));
    std::printf("vocali lontano dalle esse: livello %+.2f dB, acuti %+.2f dB\n", pdb(vw) - pdb(vd), pdb(vhw) - pdb(vhd));
    std::printf("esse sulla voce: prima p90 %+.1f dB, massimo %+.1f; dopo mediana %+.1f, p90 %+.1f, massimo %+.1f, p10..p90 %.1f dB\n",
                pct(levD, 0.9), pct(levD, 1.0), median(levW), pct(levW, 0.9), pct(levW, 1.0), pct(levW, 0.9) - pct(levW, 0.1));
    return 0;
}
}  // namespace

static double loudness(const WavData& w, double* peakDb) {
    // blocchi di 400 ms, porta assoluta a -70 LUFS
    const Layout lay = layoutFor(int(w.ch.size()));
    const size_t B = size_t(w.sampleRate * 0.4), nb = B ? w.frames() / B : 0;
    std::vector<double> acc(nb, 0.0);
    double pk = 0;
    for (size_t c = 0; c < w.ch.size(); ++c) {
        Biquad a, b;
        designKWeighting(w.sampleRate, a, b);
        for (size_t i = 0; i < w.frames(); ++i) {
            const double v = b.process(a.process(w.ch[c][i]));
            pk = std::max(pk, double(std::fabs(w.ch[c][i])));
            if (i / B < nb) acc[i / B] += lay.weight[c] * v * v;
        }
    }
    double sum = 0;
    size_t used = 0;
    for (double e : acc) {
        const double ms = e / double(B);
        if (-0.691 + 10 * std::log10(ms + 1e-30) > -70) { sum += ms; ++used; }
    }
    if (peakDb) *peakDb = linToDb(pk);
    return used ? -0.691 + 10 * std::log10(sum / double(used)) : -INFINITY;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "uso: sissy render IN.wav OUT.wav [--preset NOME] [--id valore ...] [--bits 24]\n"
                             "     sissy params | presets | loudness FILE.wav | measure DRY.wav WET.wav\n");
        return 2;
    }
    const std::string cmd = argv[1];
    if (cmd == "params") {
        for (int i = 0; i < kNumParams; ++i) {
            const ParamInfo& p = paramInfo(i);
            std::printf("%-12s %-16s %8g .. %-8g partenza %-6g %s\n", p.id, p.name, p.min, p.max, p.def, p.unit);
        }
        return 0;
    }
    if (cmd == "presets") {
        size_t n = 0;
        const Preset* ps = presets(n);
        for (size_t i = 0; i < n; ++i) std::printf("%-22s %s\n", ps[i].name, ps[i].description);
        return 0;
    }
    if (cmd == "loudness" && argc >= 3) {
        WavData w; std::string err;
        if (!readWav(argv[2], w, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        double pk;
        const double l = loudness(w, &pk);
        std::printf("%.2f LUFS  picco %.2f dBFS  %zu canali  %.0f Hz\n", l, pk, w.ch.size(), w.sampleRate);
        return 0;
    }
    if (cmd == "measure" && argc >= 4) {
        WavData a, b; std::string err;
        if (!readWav(argv[2], a, err) || !readWav(argv[3], b, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        return measure(a, b, argc > 4 && std::string(argv[4]) == "--json");
    }
    if (cmd == "render" && argc >= 4) {
        Params p;
        int bits = 0;
        std::string layoutKey;
        for (int i = 4; i < argc; ++i) {
            std::string a = argv[i];
            if (a.rfind("--", 0) != 0 || i + 1 >= argc) { std::fprintf(stderr, "argomento non valido: %s\n", a.c_str()); return 2; }
            std::string id = a.substr(2), v = argv[++i];
            if (id == "bits") bits = std::atoi(v.c_str());
            else if (id == "layout") layoutKey = v;
            else if (id == "preset") {
                if (!applyPreset(v, p)) { std::fprintf(stderr, "preset sconosciuto: %s (sissy presets)\n", v.c_str()); return 2; }
            } else if (!p.set(id, std::atof(v.c_str()))) {
                std::fprintf(stderr, "parametro sconosciuto: %s (sissy params)\n", id.c_str()); return 2;
            }
        }
        WavData w; std::string err;
        if (!readWav(argv[2], w, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        const int nch = int(w.ch.size());
        const Layout lay = layoutKey.empty() ? layoutFor(nch) : layoutFromKey(layoutKey, nch);
        double pkIn;
        const double lin = loudness(w, &pkIn);
        std::vector<Engine::FrameLog> log;
        render(w.ch, w.sampleRate, p, lay, 512, &log);
        int sF = 0, tF = 0, sOn = 0, tOn = 0, prev = 0;
        double mx = 0;
        for (auto& f : log) {
            if (f.state == 1) { ++sF; if (prev != 1) ++sOn; }
            if (f.state == 2) { ++tF; if (prev != 2) ++tOn; }
            mx = std::max(mx, f.cutDb);
            prev = f.state;
        }
        std::printf("esse tagliate %d (%d ms), t protette %d (%d ms), taglio massimo %.1f dB\n", sOn, sF, tOn, tF, mx);
        double pkOut;
        const double lout = loudness(w, &pkOut);
        if (!bits) bits = w.isFloat ? 32 : (w.bits == 16 ? 16 : 24);
        if (!writeWav(argv[3], w, bits, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::printf("%s (%s, %d canali): %.2f -> %.2f LUFS, picco %.2f -> %.2f dBFS\n", argv[3], lay.key, nch, lin, lout,
                    pkIn, pkOut);
        return 0;
    }
    std::fprintf(stderr, "comando sconosciuto\n");
    return 2;
}
