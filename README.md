# FCP DESY

FCP DESY, the de-esser for vocals by Feliciano Chiriaco Plugins (AU / VST3, Mac; Windows and Linux VST3 Beta): tames the esses without a lisp and without eating the t's. Lookahead detection, target level relative to the voice, the whole ess lowered like a fader, T Guard for t, k and p, Delta, up to 7.1.4. C++ engine, web interface.

Part of **Feliciano Chiriaco Plugins (FCP)** · https://felicianochiriaco.it/software-desy.html · all FCP software: **FCP Factory** (https://felicianochiriaco.it/software-factory.html).

## License
GNU AGPL-3.0-only (see `LICENSE.txt`), with the additional terms of AGPL §7 (see `NOTICE.txt`): visible attribution to Feliciano Chiriaco; the names and logos FCP and FCP DESY are not licensed as trademarks.

## Notes
- This repository contains the source code only, published without the private development history.
- Private services (license server, download storage, tester lists) are not included; release scripts that use them are omitted.
- Third-party SDKs (Steinberg VST3 SDK, WebView2 and the others listed below) are not included: download them as described in the project notes.
- The project notes below are in Italian.

---


**Feliciano Chiriaco Plugins** · de-esser per la voce: taglia le esse senza renderle scialenghe (lisp) e senza
mangiare le t. Licenza AGPL-3.0-only (`LICENSE.txt`). Latenza 12 ms, dichiarata all'host.

La 1.0.2 (12/12/2026) non cambia suono ne' comandi: alza il numero di versione della Audio Unit (`version` in `AudioComponents`, 65538), cosi' Logic Pro rilegge il plugin e mostra FCP DESY anche a chi aveva la 1.0.0. `make au-version` (dentro `make plugins`) ferma la build se quell'intero non segue `kDesyVersion`.

La 1.0.1 (11/12/2026) cambia il nome del plugin e tiene tutto il resto della 1.0.0: stessi codici AU (`aufx Siss Fcpl`) e VST3, stesso id del prodotto sul server (email, donazioni, sostenitori); la cartella dei dati della 1.0.0 passa da sola a "FCP DESY" e gli installer tolgono la versione 1.0.0. I progetti salvati con la 1.0.0 si aprono con DESY (provato in REAPER, VST3 e AU).

Stato (10/12/2026): **1.0.0 uscita** su Mac (AU e VST3, Apple Silicon e Intel) e, come Beta, su Windows e Linux (VST3).
AU validato da `auval`; provato in REAPER (VST3 e AU, render identico alla riga di comando), Ableton Live 12 e Logic Pro
(finestra, preset, DELTA, automazione, salva e riapri). Windows e Linux sono compilati dal Mac (Zig) e controllati
(simboli esportati, dipendenze), ma **non sono ancora stati provati su un sistema vero**. Sito, FCP Factory, `Code.gs`
(foglio "SW · DESY"), Drive e manuali IT/EN fatti.

## Il problema (misure su una voce rap di prova, 132 esse)

- La s di questa voce sta in alto: centro ~9,8 kHz, banda 8-12 kHz dominante in 108 esse su 132; sporge ~25 dB sul corpo
  della voce. I de-esser classici tagliano a 5-7 kHz: per domarla si taglia tanto e la s cambia carattere.
- In "st", "str" la t arriva poche decine di ms dopo la fine della s: con i release classici il taglio e' ancora
  attivo e lo scoppio della t (corto, pieno di acuti) viene preso per una s. Misura con il de-esser di PRECISION 1.5
  (voce, Amount 100, Range 12): acuti delle t -1,25 dB di mediana, fino a -8 dB.

## Come lavora

1. Rilevazione a fotogrammi di 1 ms con 8 ms di lookahead (latenza 12 ms). Una s e' un fruscio acuto (energia sopra
   Split piu' forte del corpo 200 Hz-3 kHz, soglia data da Sensitivity) che dura almeno 12 ms; buchi fino a 3 ms non la
   interrompono (certe s attaccano a strappi).
2. T Guard: uno scoppio (t, k, p) si riconosce dal salto netto dopo una chiusura, oppure dal primo attacco degli acuti
   dopo almeno 15 ms di chiusura (la t di "artisti", che sale in 8 ms). Nei 10 ms dopo lo scoppio non parte nessuna s,
   a meno che la s domini nettamente il corpo (una s che parte dal silenzio); lo scoppio resta a 0 dB.
3. Livello obiettivo: la s si porta a Target dB rispetto al livello della voce (corpo delle vocali: media vera sulle
   prime vocali, poi media mobile di 1,5 s), togliendo Amount % dell'eccesso, al massimo Range dB. Il taglio parte 2 ms
   prima e si chiude in 3 ms; nella coda (la s che sfuma nella vocale) continua a seguire la s finche' sporge oltre il
   Target, mai oltre il taglio della s e mai sul corpo.
4. Anti-lisp: banco FIR a fase lineare a ricostruzione perfetta (corpo sotto Split + 4 bande della s: Split, x1,6,
   x2,5, x3,6). Senza taglio l'uscita e' l'ingresso ritardato, bit per bit. In modo VOICE con Lisp Guard 0 tutte le
   bande, corpo compreso, prendono lo stesso taglio: il banco si annulla e la s si abbassa come con un volume, senza
   cambiare colore. Dentro la stessa s il taglio sale subito e scende di 0,05 dB per ms, cosi' la s non ondeggia.
   Lisp Guard N lascia alle bande meno dure fino a N dB di taglio in meno (Shape aggiunge taglio dove la s e' piu' dura
   del profilo appreso). In modo MIX il corpo non si tocca.
5. Quanto si puo' togliere: prove d'ascolto sulla voce di prova (10/12/2026, file in `ascolto/lisp/`). La s abbassata
   con un semplice volume di 5 dB non scialenga; a 8 e 11 dB scialenga, in qualunque modo la si abbassi (anche senza
   filtri). Ogni taglio per bande, anche con baricentro e livello sopra la vocale perfetti alle misure, e' stato
   giudicato peggio. Per questo Range parte da 5 dB e i preset per la voce non vanno oltre: le misure spettrali non
   prevedono il lisp, l'orecchio si'.
6. Delta: si ascolta solo quello che DESY toglie. In bypass (anche senza email) l'audio passa dal motore con la stessa
   latenza: la compensazione della DAW non cambia mai.

## Comandi

| Comando | Intervallo (partenza) | Cosa fa |
|---|---|---|
| `target` | -30..+20 dB (-2) | livello delle esse rispetto alla voce |
| `amount` | 0..100 % (80) | quanto dell'eccesso togliere |
| `range` | 0..24 dB (5) | taglio massimo (oltre ~6 dB la s della voce di prova scialenga) |
| `split` | 2..8 kHz (3,5k) | inizio della zona delle esse |
| `shape` | 0..100 % (30) | taglio in piu' dove la s e' piu' dura del solito |
| `lispGuard` | 0..12 dB (0) | 0 = la s si abbassa come un volume; N = le bande meno dure tagliano fino a N dB in meno |
| `tGuard` | Off/On (On) | protezione di t, k, p |
| `sens` | 0..100 % (50) | quanto acuto deve essere un suono per essere una s |
| `mode` | Voice/Mix (Voice) | Voice per tracce voce, Mix per mix e master |
| `delta`, `active`, `output` | | ascolto di cio' che viene tolto, A/B, uscita |

## Misure: DESY contro i de-esser del Mac, a taglio pari (`tools/aucompare/confronta.py`)

Attenzione: queste tabelle sono del motore precedente (taglio per bande) e misurano il baricentro, che alle prove
d'ascolto non ha previsto il lisp. Da rifare con il motore attuale.

Voce rap di prova (estratto di 40 s, 49 esse, 27 t dopo le esse). Ogni de-esser e' regolato da solo (bisezione sul comando
principale) per abbassare le esse della stessa quantita'; misure di `desy measure`, indipendente dal motore. Baricentro
della s: se scende molto la s diventa "sh" (scialenga). Tabelle complete e file d'ascolto in `ascolto/confronto/`.

Taglio forte, esse giu' di 9 dB (il caso "se la taglio troppo"):

| | baricentro della s (mediana / peggiore) | t dopo le esse (peggiore / danneggiate oltre 2 dB) | acuti delle vocali |
|---|---|---|---|
| **DESY** | **-1 / -353 Hz** | **-3,0 dB / 1 di 27** (in realta' l'inizio di un'altra s) | **0,00 dB** |
| FabFilter Pro-DS (wide) | -43 / -357 Hz | -8,1 dB / 3 | 0,00 dB |
| FabFilter Pro-DS (split) | -236 / -697 Hz | -8,5 dB / 3 | 0,00 dB |
| Eiosis E2Deesser | +381 / -175 Hz (schiarisce) | -7,8 dB / 4 | -0,02 dB |
| iZotope RX 11 De-ess classic | -48 / -491 Hz | -8,8 dB / 8 | -0,10 dB |
| iZotope RX 11 De-ess spectral | -274 / -775 Hz | -2,8 dB / 4 | -1,47 dB |
| SPL De-Esser Dual-Band | -231 / -694 Hz | -9,2 dB / 9 | -2,61 dB |
| Accusonus ERA De-Esser Pro | +146 / -1595 Hz | -8,0 dB / 8 | -0,25 dB |
| PRECISION 1.5, SSL DeEss, SPL De-Esser, ERA De-Esser | non arrivano a 9 dB | | |

Taglio medio, esse giu' di 6,5 dB: DESY -6 / -270 Hz, t peggiore -1,7 dB (0 di 27); il migliore degli altri sulle t e'
RX spectral (-1,1 dB) che pero' scurisce la s (-184 Hz) e le vocali (-0,6 dB); Pro-DS wide -37 / -284 Hz con t a -4,6 dB.
Dove DESY non e' primo: la s piu' forte dopo il taglio resta un po' piu' alta che con RX classic ed Eiosis (-11,5
contro -13,8 dB sulla voce a 9 dB), perche' la misura conta come s anche un paio di scoppi di t/z che DESY non tocca.
IK T-RackS De Esser fuori dalla DAW restituisce solo silenzio: escluso.

## Uso

```
make            # build/desy
make test       # prove del motore
make plugin-test
make plugins    # build/plugins/FCP DESY.component e .vst3
build/desy render IN.wav OUT.wav [--preset "Rap vocal"] [--target -4 ...] [--bits 24]
build/desy measure DRY.wav WET.wav
bash tests/daw/prova-mac.sh   # dal Terminale: installa, auval, render in REAPER (VST3 e AU) e confronto
```

## Preset

Unica sorgente `presets.json` (9 preset in 3 gruppi: Rap, Voce, Mix e master). `make` lancia `tools/gen-presets.py`, che
ne ricava `engine/include/desy/Presets.h` e `ui/presets-data.js`. Preset dell'utente come in HOMER (file condiviso `presets`).

## Cartelle

- `engine/` motore C++17 senza dipendenze (`Desy.h/.cpp`, `Dsp.h`, `Presets.h`, `Wav.h/.cpp`)
- `plugin/` AU (API C) e VST3 (SDK di PRECISION), nucleo comune `DesyCore`, email obbligatoria (`Account`, condivisa
  con PRECISION e Factory)
- `ui/` pannello compatto in colori pastello (rosa e azzurro) sull'impianto di HOMER; prova nel browser: configurazione `desy-ui` in
  `.claude/launch.json` (misure finte)
- `installer/` pkg Mac, setup Windows (NSIS), tar.gz Linux, link di Drive (`drive-links.json`)
- `docs/manuale/` manuale e guida rapida IT/EN (HTML -> PDF)
- brand kit: `VIXER/brand/desy/` (`python3 -I brand/desy/genera-brand.py` da VIXER)

## Rilascio

```
make pkg                                              # build/FCP-DESY-1.0.2-AppleSilicon.pkg e -Intel.pkg (con FCP Factory)
ZIG=.../zig zsh tools/cross-build.sh all              # build/win-x64 e build/linux-x64
NSIS=.../nsis zsh installer/build-xplat.sh all        # setup .exe e .tar.gz (con FCP Factory)
electron docs/manuale/genera-pdf.js                   # manuali e guide rapide PDF (schermate: tools/screenshots.js)
DRIVE_LINKS=$PWD/installer/drive-links.json python3 -I ../VIXER/FCP-FACTORY-app/scripts/pubblica-drive.py <chiave> <file>
python3 -I tools/sito-desy.py && python3 -I tools/factory-desy.py   # sito-2.0 e FCP Factory (si possono rilanciare)
```

## Da fare

1. Prove vere su Windows (REAPER, finestra WebView2) e Linux (REAPER, controlli della DAW): poi togliere "Beta".
2. Interfaccia grafica VST3 su Linux.
