// FCP DESY - motore (vedi Desy.h)
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include <cstdio>
#include "desy/Desy.h"

#include <cstring>

namespace desy {

// ---------------------------------------------------------------- parametri
static const ParamInfo kInfo[kNumParams] = {
    {"active", "Active", 0, 1, 1, "", 2, false},
    {"target", "Target", -30, 20, -2, "dB", 0, false},        // livello della s rispetto alla voce
    {"amount", "Amount", 0, 100, 80, "%", 0, false},         // quanto dell'eccesso togliere
    {"range", "Range", 0, 24, 5, "dB", 0, false},            // taglio massimo: sulla voce di prova la s scialenga gia' a 8 dB (prova d'ascolto 10/12/2026)
    {"split", "Split", 2000, 8000, 3500, "Hz", 0, true},     // dove comincia la zona della s
    {"shape", "Shape", 0, 100, 30, "%", 0, false},           // taglio in piu' dove la s e' piu' dura del solito
    {"lispGuard", "Lisp Guard", 0, 12, 0, "dB", 0, false},   // 0 = la s si abbassa come un volume, senza cambiare colore
    {"tGuard", "T Guard", 0, 1, 1, "", 2, false},            // protezione delle t (e k, p)
    {"sens", "Sensitivity", 0, 100, 50, "%", 0, false},      // quanto deve essere acuto un suono per essere una s
    {"mode", "Mode", 0, 1, 0, "", 2, false},                 // 0 Voice (traccia voce), 1 Mix (il corpo non si tocca)
    {"delta", "Delta", 0, 1, 0, "", 2, false},               // ascolto di cio' che viene tolto
    {"output", "Output", -12, 12, 0, "dB", 0, false},
};

const ParamInfo& paramInfo(int i) { return kInfo[std::max(0, std::min(kNumParams - 1, i))]; }
int paramIndex(const std::string& id) {
    for (int i = 0; i < kNumParams; ++i)
        if (id == kInfo[i].id) return i;
    return -1;
}
const char* switchLabel(int i, int v) {
    if (i == pMode) return v ? "Mix" : "Voice";
    return v ? "On" : "Off";
}
Params::Params() { for (int i = 0; i < kNumParams; ++i) v[i] = kInfo[i].def; }
bool Params::set(const std::string& id, double value) {
    int i = paramIndex(id);
    if (i < 0) return false;
    v[i] = clampd(value, kInfo[i].min, kInfo[i].max);
    return true;
}

// ---------------------------------------------------------------- formati
Layout layoutFor(int n) {
    Layout l;
    l.channels = n;
    l.weight.assign(size_t(std::max(n, 1)), 1.0);
    auto sur = [&](int i) { l.weight[size_t(i)] = 1.41; };
    switch (n) {
        case 1: l.format = Format::Mono; l.key = "mono"; l.monos = {0}; break;
        case 2: l.format = Format::Stereo; l.key = "stereo"; l.pairs = {{0, 1}}; break;
        case 4: l.format = Format::Quad; l.key = "quad"; l.pairs = {{0, 1}, {2, 3}}; sur(2); sur(3); break;
        case 6:  // L R C LFE Ls Rs
            l.format = Format::S51; l.key = "5.1"; l.pairs = {{0, 1}, {4, 5}}; l.monos = {2}; l.lfe = 3;
            sur(4); sur(5); break;
        case 8:  // L R C LFE + due coppie surround (laterali e posteriori, in qualsiasi ordine)
            l.format = Format::S71; l.key = "7.1"; l.pairs = {{0, 1}, {4, 5}, {6, 7}}; l.monos = {2}; l.lfe = 3;
            for (int i = 4; i < 8; ++i) sur(i);
            break;
        case 12:  // 7.1 + Ltf Rtf Ltr Rtr
            l.format = Format::S714; l.key = "7.1.4";
            l.pairs = {{0, 1}, {4, 5}, {6, 7}, {8, 9}, {10, 11}}; l.monos = {2}; l.lfe = 3;
            for (int i = 4; i < 8; ++i) sur(i);
            break;
        default:
            l.format = Format::Discrete; l.key = "discrete";
            for (int i = 0; i < n; ++i) l.monos.push_back(i);
    }
    if (l.lfe >= 0) l.weight[size_t(l.lfe)] = 0.0;
    return l;
}
// ---------------------------------------------------------------- ordine dei canali
const char* orderKey(int o) {
    static const char* k[kNumOrders] = {"smpte", "film", "dts", "aac"};
    return k[o >= 0 && o < kNumOrders ? o : 0];
}
const char* orderName(int o) {
    static const char* k[kNumOrders] = {"SMPTE / ITU", "Film / Pro Tools", "DTS", "AAC / MPEG"};
    return k[o >= 0 && o < kNumOrders ? o : 0];
}
int orderFromKey(const std::string& key) {
    for (int o = 0; o < kNumOrders; ++o) if (key == orderKey(o)) return o;
    return kOrderSmpte;
}
const int* orderPerm(int o, int n) {
    //                                     L  R  C  LFE Ls Rs Lrs Rrs Ltf Rtf Ltr Rtr
    static const int film51[6] = {0, 2, 1, 5, 3, 4};                              // L C R Ls Rs LFE
    static const int dts51[6] = {0, 1, 4, 5, 2, 3};                               // L R Ls Rs C LFE
    static const int aac51[6] = {1, 2, 0, 5, 3, 4};                               // C L R Ls Rs LFE
    static const int film71[12] = {0, 2, 1, 7, 3, 4, 5, 6, 8, 9, 10, 11};         // L C R Ls Rs Lrs Rrs LFE (+ alti)
    static const int dts71[12] = {0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 10, 11};          // L R Ls Rs C LFE Lrs Rrs (+ alti)
    static const int aac71[12] = {1, 2, 0, 7, 3, 4, 5, 6, 8, 9, 10, 11};          // C L R Ls Rs Lrs Rrs LFE (+ alti)
    if (o <= kOrderSmpte || o >= kNumOrders) return nullptr;
    if (n == 6) return o == kOrderFilm ? film51 : o == kOrderDts ? dts51 : aac51;
    if (n == 8 || n == 12) return o == kOrderFilm ? film71 : o == kOrderDts ? dts71 : aac71;
    return nullptr;
}

Layout layoutFromKey(const std::string& key, int n) {
    static const std::pair<const char*, int> keys[] = {{"mono", 1}, {"stereo", 2}, {"quad", 4},
                                                       {"5.1", 6}, {"7.1", 8}, {"7.1.4", 12}};
    for (auto& k : keys)
        if (key == k.first && n == k.second) return layoutFor(n);
    Layout l = layoutFor(n);
    if (key == "discrete") {
        l.format = Format::Discrete; l.key = "discrete"; l.pairs.clear(); l.monos.clear(); l.lfe = -1;
        l.weight.assign(size_t(n), 1.0);
        for (int i = 0; i < n; ++i) l.monos.push_back(i);
    }
    return l;
}

// ---------------------------------------------------------------- filtri FIR a fase lineare
// Passa-basso a finestra (Blackman-Harris a 4 termini), 2F+1 coefficienti, guadagno 1 in continua.
static void firLowpass(std::vector<double>& h, int F, double fc, double fs) {
    const int N = 2 * F + 1;
    h.assign(size_t(N), 0.0);
    const double w = 2.0 * fc / fs;
    double sum = 0;
    for (int i = 0; i < N; ++i) {
        const double t = i - F, a = 2 * kPi * i / (N - 1);
        const double s = t == 0 ? w : std::sin(kPi * w * t) / (kPi * t);
        const double win = 0.35875 - 0.48829 * std::cos(a) + 0.14128 * std::cos(2 * a) - 0.01168 * std::cos(3 * a);
        h[size_t(i)] = s * win;
        sum += h[size_t(i)];
    }
    for (auto& v : h) v /= sum;
}

static double powDb(double p) { return p > 1e-20 ? 10.0 * std::log10(p) : -200.0; }

// ---------------------------------------------------------------- motore
Engine::Engine() = default;
Engine::~Engine() = default;

void Engine::prepare(double sampleRate, const Layout& layout, int maxBlock) {
    (void)maxBlock;
    fs_ = sampleRate > 0 ? sampleRate : 48000;
    lay_ = layout;
    fr_ = std::max(16, int(std::lround(fs_ / 1000.0)));
    L_ = (Dc_ + Ra_ + 2) * fr_;
    F_ = std::max(32, std::min(L_, int(std::lround(fs_ * 0.004))));
    ring_ = 1;
    while (ring_ < L_ + F_ + 4) ring_ <<= 1;
    hist_.assign(size_t(std::max(1, lay_.channels)), std::vector<float>(size_t(ring_), 0.f));
    for (auto& h : h_) h.assign(size_t(2 * F_ + 1), 0.0);
    for (auto& k : kern_) k.assign(size_t(2 * F_ + 1), 0.0);
    active_.setTime(10, fs_);
    out_.setTime(20, fs_);
    designedSplit_ = -1;
    setParams(p_);
    reset();
}

void Engine::design() {
    const double split = clampd(p_[pSplit], 500.0, 0.3 * fs_);
    const double mul[4] = {1.0, 1.6, 2.5, 3.6};
    for (int k = 0; k < 4; ++k) cross_[k] = std::min(split * mul[k], 0.45 * fs_);
    for (int k = 2; k >= 0; --k) cross_[k] = std::min(cross_[k], cross_[k + 1] / 1.2);
    // nuclei delle bande: corpo = LP(c0); banda k = LP(c_k) - LP(c_k-1); in cima = delta - LP(c3)
    std::vector<double> lp[4];
    for (int k = 0; k < 4; ++k) firLowpass(lp[k], F_, cross_[k], fs_);
    const size_t N = size_t(2 * F_ + 1);
    for (size_t i = 0; i < N; ++i) {
        h_[0][i] = lp[0][i];
        for (int k = 1; k < 4; ++k) h_[k][i] = lp[k][i] - lp[k - 1][i];
        h_[4][i] = (i == size_t(F_) ? 1.0 : 0.0) - lp[3][i];
    }
    // rilevazione (IIR, senza ritardo)
    dBodyHp_.setHighpass(fs_, 200, M_SQRT1_2);
    dBodyLp_.setLowpass(fs_, std::min(3000.0, 0.9 * cross_[0]), M_SQRT1_2);
    for (auto& b : dSHp_) b.setHighpass(fs_, cross_[0], M_SQRT1_2);
    dBandHp_[0] = dBodyHp_; dBandLp_[0] = dBodyLp_;
    for (int k = 1; k < kBands; ++k) {
        dBandHp_[k].setHighpass(fs_, cross_[k - 1], M_SQRT1_2);
        if (k < 4) dBandLp_[k].setLowpass(fs_, cross_[k], M_SQRT1_2);
        else dBandLp_[k].setIdentity();
    }
    dFullHp_.setHighpass(fs_, 80, M_SQRT1_2);
    designedSplit_ = p_[pSplit];
    haveProfile_ = false;  // cambia la divisione: il profilo della s si riapprende
}

void Engine::setParams(const Params& p) {
    p_ = p;
    if (!hist_.empty() && p_[pSplit] != designedSplit_) design();
    active_.set(!bypass_ && p_[pActive] > 0.5 ? 1.0 : 0.0);
    out_.set(dbToLin(p_[pOutput]));
}

void Engine::reset() {
    for (auto& h : hist_) std::fill(h.begin(), h.end(), 0.f);
    for (auto* b : {&dBodyHp_, &dBodyLp_, &dSHp_[0], &dSHp_[1], &dFullHp_}) b->reset();
    for (int k = 0; k < kBands; ++k) { dBandHp_[k].reset(); dBandLp_[k].reset(); }
    std::fill(std::begin(acc_), std::end(acc_), 0.0);
    accPos_ = 0;
    fCount_ = 0;
    n_ = 0;
    for (auto& f : feat_) { f.body = f.sTot = f.full = -200; for (auto& b : f.band) b = -200; }
    std::fill(std::begin(sib_), std::end(sib_), false);
    std::fill(std::begin(isS_), std::end(isS_), false);
    std::fill(std::begin(burst_), std::end(burst_), false);
    for (auto& n : need_) for (auto& v : n) v = 0;
    std::fill(std::begin(prom_), std::end(prom_), -99.0);
    backRun_ = 0;
    for (auto& v : runMax_) v = 0;
    for (auto& v : tailNeed_) v = 0;
    lastBase_ = 0;
    tail_ = 0;
    lastBurst_ = -1000;
    voiceN_ = 0;
    haveVoice_ = haveProfile_ = false;
    voiceRef_ = -30;
    for (int s = 0; s < 4; ++s) {
        kernZero_[s] = true; kernState_[s] = 0;
        for (auto& c : kernCut_[s]) c = 0;
    }
    active_.snap();
    out_.snap();
    m_ = Meters();
}

// Fotogramma appena completato (indice fCount_): livelli in dB e "e' acuto come una s?"
void Engine::analyseFrame() {
    const long long f = fCount_;
    Feat& F = feat(f);
    const double inv = 1.0 / fr_;
    F.body = powDb(acc_[0] * inv);
    for (int k = 0; k < kBands; ++k) F.band[k] = powDb(acc_[k + 1] * inv);
    F.band[0] = F.body;
    F.sTot = powDb(acc_[kBands + 1] * inv);
    F.full = powDb(acc_[kBands + 2] * inv);
    std::fill(std::begin(acc_), std::end(acc_), 0.0);
    const double rThr = 15.0 - 0.24 * p_[pSens];  // Sensitivity 50 % -> la s supera il corpo di 3 dB
    bool s = F.sTot - F.body > rThr && F.sTot > -75.0;
    if (haveVoice_ && F.sTot < voiceRef_ - 30.0) s = false;  // fruscio, respiro, rientri
    sib_[size_t(f & (kRingF - 1))] = s;
    burst_[size_t(f & (kRingF - 1))] = false;
}

void Engine::decide(long long j) {
    auto at = [&](long long i) -> size_t { return size_t(i & (kRingF - 1)); };
    auto sib = [&](long long i) { return i >= 0 && i < fCount_ && sib_[at(i)]; };
    // un fotogramma isolato non interrompe una s
    // (anche 2-3 ms: l'attacco di certe s e' a strappi, e la s va presa dall'inizio)
    auto sibB = [&](long long i) {
        if (sib(i)) return true;
        bool b = false, a = false;
        for (int k = 1; k <= 3; ++k) { b |= sib(i - k); a |= sib(i + k); }
        return a && b;
    };
    const Feat& F = feat(j);
    const bool here = sibB(j);
    backRun_ = here ? backRun_ + 1 : 0;
    int fwd = 0;
    if (here)
        for (int k = 1; k <= Dc_ && sibB(j + k); ++k) ++fwd;
    bool isS = here && backRun_ + fwd >= minRun_;
    isS_[at(j)] = isS;

    // livello della voce: corpo delle parti sonore (vocali), media lenta
    if (!here && F.body > F.sTot + 3.0 && F.body > -60.0) {
        // media vera sulle prime vocali (niente partenza sbilanciata), poi media lenta di 1,5 s
        if (!haveVoice_) { voiceRef_ = F.body; haveVoice_ = true; voiceN_ = 1; }
        else {
            const double n = double(voiceN_ < 1500 ? ++voiceN_ : 1500);
            voiceRef_ += (F.body - voiceRef_) / n;
        }
    }

    // scoppio di una consonante occlusiva (t, k, p): salto netto dopo una chiusura silenziosa
    bool burst = false;
    if (j >= 10) {
        double mn = 1e9, mx = -1e9;
        for (int k = 1; k <= 3; ++k) mn = std::min(mn, feat(j - k).full);
        for (int k = 3; k <= 10; ++k) mx = std::max(mx, feat(j - k).full);
        burst = F.full - mn > 12.0 && mx < F.full - 15.0 && F.full > (haveVoice_ ? voiceRef_ - 30.0 : -60.0);
        // ...oppure attacco degli acuti dopo una chiusura: per 15 ms prima acuti 30 dB sotto la voce e corpo 10 dB sotto
        // (la t di "artisti": sale in 8 ms e durante la chiusura resta un po' di corpo basso). Una s dopo una vocale non
        // e' uno scoppio (prima c'e' la vocale), una s dal silenzio si riconosce dopo (domina nettamente il corpo)
        if (!burst && haveVoice_ && j >= 20 && F.sTot > voiceRef_ - 30.0 && feat(j - 1).sTot <= voiceRef_ - 30.0) {
            bool closed = true;
            for (int q = 2; q <= 16 && closed; ++q) closed = feat(j - q).sTot < voiceRef_ - 30.0 && feat(j - q).full < voiceRef_ - 10.0;
            burst = closed;
        }
    }
    burst_[at(j)] = burst;
    // nei 10 ms dopo uno scoppio vale come s solo un fotogramma dove la s domina chiaramente (kTDom dB oltre la soglia):
    // il soffio di una t ha gli acuti al livello del corpo, l'attacco di una s dal silenzio molto sopra
    if (burst) lastBurst_ = j;
    if (j - lastBurst_ <= kTHold && F.sTot - F.body < 15.0 - 0.24 * p_[pSens] + kTDom) { isS = false; isS_[at(j)] = false; backRun_ = 0; }

    double* need = need_[at(j)];
    for (int k = 0; k < kBands; ++k) need[k] = 0;
    prom_[at(j)] = -99;
    if (!isS) { for (auto& v : runMax_) v = 0; lastBase_ = 0; }
    const double amount = clampd(p_[pAmount] / 100.0, 0, 1), range = std::max(0.0, p_[pRange]);
    // Lisp Guard (10/12/2026, prove d'ascolto sulla voce di prova): la s scialenga quando cambia colore o "ondeggia", non quando
    // si abbassa. Il riferimento migliore all'ascolto e' stato un semplice volume sulla s intera, fermo, con rampe di
    // 3 ms. Quindi: a Lisp Guard 0 tutte le bande (anche il corpo, in Voice) prendono lo stesso taglio e il banco di
    // filtri si annulla in un volume puro; Lisp Guard N lascia alle bande meno dure fino a N dB di taglio in meno.
    const double g = std::max(0.0, p_[pLispGuard]);
    const bool voice = p_[pMode] < 0.5;
    // coda della s (solo con Lisp Guard > 0): si segue la s che sfuma, mai piu' del taglio precedente, mai il corpo
    if (!isS && haveVoice_ && tail_ > 0) {
        --tail_;
        const double base = clampd((F.sTot - voiceRef_ - p_[pTarget]) * amount, 0.0, range);
        for (int k = 1; k < kBands; ++k) need[k] = std::min(tailNeed_[k], base);
        if (base <= 0.05) tailGap_ = tailGap_ + 1; else tailGap_ = 0;
        if (tailGap_ >= 3 || burst) tail_ = 0;
        return;
    }
    if (!isS || !haveVoice_) return;
    // quanto sporge la s sulla voce: media di potenza su 7 ms (stabile dentro la s)
    double pw = 0;
    int cnt = 0;
    for (long long i = j - 3; i <= j + 3; ++i)
        if (i >= 0 && i < fCount_ && sibB(i)) { pw += std::pow(10.0, feat(i).sTot / 10.0); ++cnt; }
    const double P = (cnt ? powDb(pw / cnt) : F.sTot) - voiceRef_;
    prom_[at(j)] = P;
    double base = clampd((P - p_[pTarget]) * amount, 0.0, range);
    // dentro la stessa s il taglio sale subito ma scende piano (0,05 dB per ms): la s non ondeggia
    base = std::max(base, lastBase_ - 0.05);
    lastBase_ = base;
    double rel[kBands];
    for (int k = 1; k < kBands; ++k) rel[k] = F.band[k] - F.sTot;
    if (base > 0) {
        const double shape = clampd(p_[pShape] / 100.0, 0, 1);
        double mx = 0;
        for (int k = 1; k < kBands; ++k) {
            const double ex = haveProfile_ ? rel[k] - profile_[k] : 0.0;
            need[k] = std::min(range, base + shape * std::max(0.0, ex));
            mx = std::max(mx, need[k]);
        }
        for (int k = 1; k < kBands; ++k) need[k] = std::max(need[k], mx - g);
        need[0] = voice ? std::max(0.0, mx - g) : 0.0;
    }
    for (int k = 1; k < kBands; ++k) tailNeed_[k] = need[k];
    tail_ = g > 0.0 ? 40 : 0;
    tailGap_ = 0;
    // profilo della s di questo cantante (solo esse vere e forti)
    if (P > p_[pTarget] - 6.0) {
        if (!haveProfile_) { for (int k = 1; k < kBands; ++k) profile_[k] = rel[k]; haveProfile_ = true; }
        else for (int k = 1; k < kBands; ++k) profile_[k] += (rel[k] - profile_[k]) / 300.0;
    }
}

void Engine::finalise(long long c) {
    auto at = [&](long long i) -> size_t { return size_t(i & (kRingF - 1)); };
    double cut[kBands] = {};
    // rampe: il taglio parte Ra fotogrammi prima e si chiude in Rr fotogrammi dopo
    for (long long j = c - Rr_; j <= c + Ra_; ++j) {
        if (j < 0) continue;
        const long long d = j - c;
        const double w = d > 0 ? 1.0 - double(d) / (Ra_ + 1) : 1.0 - double(-d) / (Rr_ + 1);
        for (int k = 0; k < kBands; ++k) cut[k] = std::max(cut[k], need_[at(j)][k] * w);
    }
    double mx = 0;
    for (double v : cut) mx = std::max(mx, v);
    int state = isS_[at(c)] && mx > 0.05 ? 1 : 0;
    // T Guard: dallo scoppio (b-1) a b+kTHold il guadagno resta a 0 dB
    if (p_[pTGuard] > 0.5) {
        bool prot = false;
        for (long long b = c - kTHold; b <= c + 1; ++b)
            if (b >= 0 && burst_[at(b)]) prot = true;
        if (prot && !isS_[at(c)]) {
            if (mx > 0.05) { state = 2; if (burst_[at(c)]) ++m_.tCount; }
            for (auto& v : cut) v = 0;
            mx = 0;
        }
    }
    if (state == 1 && c > 0 && !isS_[at(c - 1)]) ++m_.sCount;
    const int s = int(c & 3);
    kernState_[s] = state;
    for (int k = 0; k < kBands; ++k) kernCut_[s][k] = cut[k];
    kernZero_[s] = mx < 0.01;
    if (!kernZero_[s]) {
        auto& K = kern_[s];
        std::fill(K.begin(), K.end(), 0.0);
        const size_t N = K.size();
        for (int k = 0; k < kBands; ++k) {
            const double a = 1.0 - std::pow(10.0, -cut[k] / 20.0);
            if (a <= 0) continue;
            const double* h = h_[k].data();
            for (size_t i = 0; i < N; ++i) K[i] += a * h[i];
        }
    }
    if (log_) log_->push_back({c, state, mx});
}

void Engine::process(float* const* ch, int n) {
    const int nch = lay_.channels;
    const int mask = ring_ - 1, Df = Dc_ + Ra_;
    m_.inPeakDb = m_.outPeakDb = -240;
    m_.overload = false;
    m_.cutDb = 0;
    double inPk = 0, outPk = 0;
    const bool delta = p_[pDelta] > 0.5;
    int detN = 0;
    for (int c = 0; c < nch; ++c) if (c != lay_.lfe) ++detN;
    const double detK = detN ? 1.0 / detN : 0.0;
    for (int i = 0; i < n; ++i) {
        // ingresso nella storia e nella rilevazione
        const int w = int(n_ & mask);
        double d = 0;
        for (int c = 0; c < nch; ++c) {
            const float x = ch[c][i];
            hist_[size_t(c)][size_t(w)] = x;
            inPk = std::max(inPk, double(std::fabs(x)));
            if (c != lay_.lfe) d += x;
        }
        d *= detK;
        {
            const double b = dBodyLp_.process(dBodyHp_.process(d));
            acc_[0] += b * b;
            acc_[1] += b * b;
            for (int k = 1; k < kBands; ++k) {
                const double v = dBandLp_[k].process(dBandHp_[k].process(d));
                acc_[k + 1] += v * v;
            }
            const double s = dSHp_[1].process(dSHp_[0].process(d));
            acc_[kBands + 1] += s * s;
            const double f = dFullHp_.process(d);
            acc_[kBands + 2] += f * f;
        }
        if (++accPos_ >= fr_) {
            accPos_ = 0;
            analyseFrame();
            const long long f = fCount_++;
            if (f - Dc_ >= 0) decide(f - Dc_);
            if (f - Df >= 0) finalise(f - Df);
        }
        // uscita: campione m = n - L, nucleo interpolato fra l'inizio del suo fotogramma e del successivo
        const long long m = n_ - L_;
        ++n_;
        const double act = active_.next(), og = out_.next();
        if (m < 0) {
            for (int c = 0; c < nch; ++c) ch[c][i] = 0.f;
            continue;
        }
        const long long fc = m / fr_;
        const double t = double(m - fc * fr_) / fr_;
        const int s0 = int(fc & 3), s1 = int((fc + 1) & 3);
        if (m - fc * fr_ == 0) {
            for (int k = 0; k < kBands; ++k) {
                m_.bandCutDb[k] = kernCut_[s0][k];
                m_.cutDb = std::max(m_.cutDb, kernCut_[s0][k]);
            }
            m_.state = kernState_[s0];
        }
        const bool z0 = kernZero_[s0], z1 = kernZero_[s1];
        const int mi = int(m & mask);
        for (int c = 0; c < nch; ++c) {
            const float* hx = hist_[size_t(c)].data();
            const double x = hx[mi];
            double r = 0;
            if (c != lay_.lfe && !(z0 && z1)) {
                const double* K0 = kern_[s0].data() + F_;
                const double* K1 = kern_[s1].data() + F_;
                const double a0 = z0 ? 0.0 : 1.0 - t, a1 = z1 ? 0.0 : t;
                double r0 = 0, r1 = 0;
                if (a0 > 0) {
                    r0 = K0[0] * x;
                    for (int k = 1; k <= F_; ++k) r0 += K0[k] * (double(hx[(mi + k) & mask]) + hx[(mi - k) & mask]);
                }
                if (a1 > 0) {
                    r1 = K1[0] * x;
                    for (int k = 1; k <= F_; ++k) r1 += K1[k] * (double(hx[(mi + k) & mask]) + hx[(mi - k) & mask]);
                }
                r = a0 * r0 + a1 * r1;
            }
            const double wet = delta ? r : x - r;
            const double o = act >= 1.0 ? wet * og : act <= 0.0 ? x : act * wet * og + (1.0 - act) * x;
            ch[c][i] = float(o);
            outPk = std::max(outPk, std::fabs(o));
        }
    }
    m_.inPeakDb = linToDb(inPk);
    m_.outPeakDb = linToDb(outPk);
    m_.overload = outPk > 1.0;
    m_.voiceDb = haveVoice_ ? voiceRef_ : -99;
    for (long long j = fCount_ - 1 - Dc_; j >= 0 && j >= fCount_ - 1 - Dc_ - 300; --j)
        if (prom_[size_t(j & (kRingF - 1))] > -98) { m_.promDb = prom_[size_t(j & (kRingF - 1))]; break; }
    for (int k = 0; k < kBands; ++k) m_.profile[k] = haveProfile_ ? profile_[k] : 0.0;
}

void render(std::vector<std::vector<float>>& ch, double sampleRate, const Params& p, const Layout& lay, int block,
            std::vector<Engine::FrameLog>* frameLog) {
    Engine e;
    e.setParams(p);
    e.prepare(sampleRate, lay, block);
    e.setFrameLog(frameLog);
    const size_t frames = ch.empty() ? 0 : ch[0].size();
    const size_t L = size_t(e.latency());
    // si aggiunge in coda la latenza e poi si toglie in testa: uscita allineata all'ingresso
    for (auto& c : ch) c.resize(frames + L, 0.f);
    std::vector<float*> ptr(ch.size());
    for (size_t pos = 0; pos < frames + L; pos += size_t(block)) {
        const int n = int(std::min(frames + L - pos, size_t(block)));
        for (size_t c = 0; c < ch.size(); ++c) ptr[c] = ch[c].data() + pos;
        e.process(ptr.data(), n);
    }
    for (auto& c : ch) c.erase(c.begin(), c.begin() + long(L));
}

}  // namespace desy
