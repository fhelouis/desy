// FCP DESY - de-esser per la voce: taglia le esse senza renderle scialenghe e senza mangiare le t.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
//
// Perche' i de-esser classici sbagliano (misure su una voce rap di prova, 132 esse):
//   - la s di molti rapper sta in alto (centro ~9,8 kHz, 8-12 kHz), mentre i de-esser tagliano a 5-7 kHz: per domarla
//     si taglia tanto e solo una parte, l'energia della s scende verso i 3-5 kHz e la s diventa "sc" (lisp);
//   - in "st" la t arriva 15-40 ms dopo la fine della s: con release di decine di ms il taglio e' ancora attivo e lo
//     scoppio della t (corto e pieno di acuti) viene preso per una s.
// Come lavora DESY (latenza 12 ms, dichiarata all'host):
//   1. Rilevazione a fotogrammi di 1 ms con 10 ms di lookahead. Una s e' un fruscio acuto (energia sopra Split piu'
//      forte del corpo 200 Hz-3 kHz di Sensitivity) che dura almeno 12 ms; uno scoppio breve dopo una chiusura
//      silenziosa (t, k, p) non e' una s e con T Guard viene protetto: li' il guadagno resta a 0 dB.
//   2. Livello obiettivo: la s si porta a Target dB rispetto al livello della voce (corpo delle vocali, media mobile),
//      togliendo Amount % dell'eccesso, al massimo Range dB. Il taglio e' costante dentro la s (niente pompaggio),
//      parte 2 ms prima e torna a 0 dB in 3 ms dopo la fine (lo sappiamo in anticipo): la t successiva e' intatta.
//   3. Anti-lisp: la zona della s e' divisa in 4 bande (Split, x1,6, x2,5, x3,6) piu' il corpo sotto Split, con un
//      banco di filtri FIR a fase lineare a ricostruzione perfetta (senza taglio l'uscita e' l'ingresso ritardato,
//      bit per bit). Tutte le bande della s scendono insieme, cosi' la s mantiene il suo baricentro; Shape aggiunge
//      taglio solo dove una s e' piu' dura del solito per quel cantante (profilo appreso); Lisp Guard impedisce che una
//      banda bassa resti piu' di N dB sopra quella sopra (la s non si sposta mai verso la "sc"). In modo Voice anche il
//      corpo segue durante la s; in modo Mix il corpo non si tocca mai.
//   4. Delta: si ascolta solo quello che DESY toglie.
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "desy/Dsp.h"

namespace desy {

// Parametri: l'ordine e gli id sono fissi (id dei parametri AU/VST3). Nuovi parametri solo in fondo.
enum ParamId {
    pActive, pTarget, pAmount, pRange, pSplit, pShape, pLispGuard, pTGuard, pSens, pMode, pDelta, pOutput,
    kNumParams
};

struct ParamInfo {
    const char* id;     // id stabile ("target")
    const char* name;   // nome mostrato ("Target")
    double min, max, def;
    const char* unit;   // "dB", "Hz", "%", ""...
    int steps;          // 0 continuo, altrimenti numero di valori (interruttori: 2)
    bool log;           // manopola logaritmica (frequenze)
};
const ParamInfo& paramInfo(int i);
int paramIndex(const std::string& id);  // -1 se non c'e'
const char* switchLabel(int i, int v);  // nomi dei due valori di un interruttore ("Off"/"On", Mode "Voice"/"Mix")

struct Params {
    double v[kNumParams];
    Params();
    double& operator[](int i) { return v[i]; }
    double operator[](int i) const { return v[i]; }
    bool set(const std::string& id, double value);  // false se l'id non c'e'; valore limitato all'intervallo
};

// Formati dei canali (ordine dell'host e dei file WAV)
enum class Format { Mono, Stereo, Quad, S51, S71, S714, Discrete };
struct Layout {
    Format format = Format::Stereo;
    int channels = 2;
    std::vector<std::pair<int, int>> pairs;
    std::vector<int> monos;
    int lfe = -1;                // l'LFE passa (solo ritardato)
    std::vector<double> weight;
    const char* key = "stereo";
};
enum ChannelOrder { kOrderSmpte, kOrderFilm, kOrderDts, kOrderAac, kNumOrders };
const char* orderKey(int order);
const char* orderName(int order);
int orderFromKey(const std::string& key);
const int* orderPerm(int order, int channels);
Layout layoutFor(int channels);
Layout layoutFromKey(const std::string& key, int channels);

constexpr int kBands = 5;  // 0 corpo (sotto Split), 1-4 zona della s dal basso verso l'alto

struct Meters {
    double inPeakDb = -240, outPeakDb = -240;
    double cutDb = 0;               // taglio massimo sulle bande della s nel blocco (dB >= 0)
    double bandCutDb[kBands] = {};  // taglio di ogni banda nell'ultimo fotogramma uscito
    int state = 0;                  // 0 voce/silenzio, 1 s in taglio, 2 t protetta
    double promDb = -99;            // quanto l'ultima s sporgeva sulla voce (dB)
    double voiceDb = -99;           // livello di riferimento della voce (corpo, dBFS)
    double profile[kBands] = {};    // profilo appreso della s (dB di ogni banda rispetto al totale della s)
    int sCount = 0, tCount = 0;     // esse tagliate e t protette dall'avvio
    bool overload = false;
};

class Engine {
public:
    Engine();
    ~Engine();
    void prepare(double sampleRate, const Layout& layout, int maxBlock);  // alloca: fuori dal thread audio
    void setParams(const Params& p);                                     // senza allocazioni
    void reset();
    void process(float* const* ch, int n);  // sul posto, ch[0..channels-1]
    int latency() const { return L_; }
    void setBypass(bool on) { bypass_ = on; active_.set(!on && p_[pActive] > 0.5 ? 1.0 : 0.0); }
    const Layout& layout() const { return lay_; }
    const Params& params() const { return p_; }
    Meters meters() const { return m_; }

    // per le prove: stato di ogni fotogramma deciso (0 niente, 1 s, 2 t protetta) e taglio della banda piu' tagliata
    struct FrameLog { long long frame; int state; double cutDb; };
    void setFrameLog(std::vector<FrameLog>* log) { log_ = log; }

private:
    struct Feat { double body, sTot, band[kBands], full; };  // dB del fotogramma
    void design();
    void analyseFrame();
    void decide(long long j);       // classificazione e taglio necessario del fotogramma j
    void finalise(long long c);     // rampe, protezione T e nucleo FIR del fotogramma c
    Feat& feat(long long j) { return feat_[size_t(j & (kRingF - 1))]; }

    static constexpr int kRingF = 128;
    Layout lay_;
    Params p_;
    double fs_ = 48000;
    int fr_ = 48, Dc_ = 8, Ra_ = 2, Rr_ = 3, L_ = 576, F_ = 192, minRun_ = 12;
    double cross_[4] = {};
    double designedSplit_ = -1;

    // rilevazione (mono, somma dei canali senza LFE)
    Biquad dBodyHp_, dBodyLp_, dSHp_[2], dBandHp_[kBands], dBandLp_[kBands], dFullHp_;
    double acc_[kBands + 3] = {};
    int accPos_ = 0;
    long long fCount_ = 0;          // fotogrammi analizzati
    Feat feat_[kRingF];
    bool sib_[kRingF] = {}, isS_[kRingF] = {}, burst_[kRingF] = {};
    double need_[kRingF][kBands] = {}, prom_[kRingF] = {};
    int backRun_ = 0;
    double voiceRef_ = 0, profile_[kBands] = {}, runMax_[kBands] = {}, tailNeed_[kBands] = {};
    double lastBase_ = 0;            // taglio del fotogramma prima, dentro la stessa s (scende piano)
    int tail_ = 0, tailGap_ = 0;
    long long lastBurst_ = -1000;
    int voiceN_ = 0;
    static constexpr int kTHold = 10;  // ms protetti dopo lo scoppio di una t
    static constexpr double kTDom = 5.0;  // dB in piu' oltre la soglia per una s subito dopo uno scoppio
    bool haveVoice_ = false, haveProfile_ = false;


    // nuclei FIR per fotogramma: kern_[slot] = somma (1 - g_k) h_k ; zero_ = nessun taglio
    std::vector<double> h_[kBands];      // nuclei delle bande (2F+1)
    std::vector<double> kern_[4];
    bool kernZero_[4] = {true, true, true, true};
    double kernCut_[4][kBands] = {};
    int kernState_[4] = {};

    // storia dell'ingresso per canale (anello)
    std::vector<std::vector<float>> hist_;
    int ring_ = 2048;
    long long n_ = 0;  // campioni entrati

    Smoothed active_, out_;
    bool bypass_ = false;
    Meters m_;
    std::vector<FrameLog>* log_ = nullptr;
};

// Render offline (latenza compensata: l'uscita e' allineata all'ingresso)
void render(std::vector<std::vector<float>>& ch, double sampleRate, const Params& p, const Layout& lay,
            int block = 512, std::vector<Engine::FrameLog>* frameLog = nullptr);

}  // namespace desy
