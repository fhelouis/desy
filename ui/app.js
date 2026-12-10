// FCP SISSY - pannello. Parla con il plugin attraverso window.sissy (WebEditor del plugin):
//   pannello -> plugin: send({type:'set', id, value}) / {type:'begin'|'end', id} (gesti per l'automazione della DAW)
//                       {type:'ui', data} (memorie A-D e preset, salvati nello stato del plugin)
//   plugin -> pannello: onEvent({type:'params', values}) / {type:'meters', m} / {type:'ui', data} / {type:'layout', key, channels}
// Aperto da solo in un browser (senza window.sissy) mostra una prova con misure finte.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
'use strict';

// ---------------------------------------------------------------- parametri (stessi id e intervalli di Sissy.cpp)
const P = {
  active: { min: 0, max: 1, def: 1, steps: 2 },
  target: { min: -30, max: 20, def: -2, unit: 'dB' },
  amount: { min: 0, max: 100, def: 80, unit: '%' },
  range: { min: 0, max: 24, def: 5, unit: 'dB' },
  split: { min: 2000, max: 8000, def: 3500, unit: 'Hz', log: true },
  shape: { min: 0, max: 100, def: 30, unit: '%' },
  lispGuard: { min: 0, max: 12, def: 0, unit: 'dB' },
  tGuard: { min: 0, max: 1, def: 1, steps: 2 },
  sens: { min: 0, max: 100, def: 50, unit: '%' },
  mode: { min: 0, max: 1, def: 0, steps: 2 },
  delta: { min: 0, max: 1, def: 0, steps: 2 },
  output: { min: -12, max: 12, def: 0, unit: 'dB', centre: 0 },
};
const V = {};
for (const k in P) V[k] = P[k].def;

// manopola (0..1) <-> valore
function toNorm(id, v) {
  const p = P[id];
  let n;
  if (p.log) n = Math.log(v / p.min) / Math.log(p.max / p.min);
  else if (p.centre !== undefined) n = v <= p.centre ? 0.5 * (v - p.min) / (p.centre - p.min) : 0.5 + 0.5 * (v - p.centre) / (p.max - p.centre);
  else n = (v - p.min) / (p.max - p.min);
  n = Math.min(1, Math.max(0, n));
  return p.invert ? 1 - n : n;
}
function fromNorm(id, n) {
  const p = P[id];
  n = Math.min(1, Math.max(0, n));
  if (p.invert) n = 1 - n;
  if (p.log) return p.min * Math.pow(p.max / p.min, n);
  if (p.centre !== undefined) return n <= 0.5 ? p.min + (p.centre - p.min) * n / 0.5 : p.centre + (p.max - p.centre) * (n - 0.5) / 0.5;
  return p.min + (p.max - p.min) * n;
}
function fmt(id, v) {
  const p = P[id];
  if (p.unit === 'Hz') return v >= 1000 ? (v / 1000).toFixed(2) + ' kHz' : Math.round(v) + ' Hz';
  if (id === 'lispGuard') return v < 0.05 ? '0 dB' : v.toFixed(1) + ' dB';
  if (p.unit === 'dB') return (v > 0 ? '+' : '') + v.toFixed(1) + ' dB';
  if (p.unit === '%') return Math.round(v) + ' %';
  if (id === 'mode') return v > 0.5 ? 'MIX' : 'VOICE';
  return v.toFixed(1);
}

// ---------------------------------------------------------------- lingua: inglese di default, italiano a scelta (tasto EN/IT nel piede).
// I comandi restano in inglese; cambiano aiuto, menu, descrizioni dei preset e suggerimenti. Scelta nel file condiviso "lang".
let IT = false;
const HELP = {
  target: ['Where the esses should sit, in dB relative to the voice (the body of the vowels). Lower = softer esses.', 'Dove devono stare le esse, in dB rispetto alla voce (il corpo delle vocali). Più basso = esse più morbide.'],
  amount: ['How much of the excess above Target is removed: 100 % brings every loud ess exactly to Target.', 'Quanto dell\'eccesso sopra Target viene tolto: 100 % porta ogni esse forte esattamente al Target.'],
  range: ['Maximum cut on any ess. Past about 6 dB an ess can start to lisp, however it is lowered: raise it only for backing vocals.', 'Taglio massimo su qualsiasi esse. Oltre circa 6 dB la esse può cominciare a scialengare, in qualunque modo si abbassi: alzalo solo per cori e doppie.'],
  split: ['Where the ess region starts. Below Split the voice is never touched in MIX mode.', 'Dove comincia la zona delle esse. Sotto Split la voce non si tocca mai in modo MIX.'],
  shape: ['Extra cut only where an ess is harsher than this singer\'s usual ess (learned while you play).', 'Taglio in più solo dove una esse è più dura del solito per questo cantante (lo impara mentre suoni).'],
  lispGuard: ['Anti-lisp. 0 = the whole ess goes down like a volume fader, with the same colour: the most natural. Higher values let the softer bands of the ess keep up to this much less cut.', 'Anti-lisp. 0 = tutta la esse scende come con un fader, con lo stesso colore: il suono più naturale. Valori più alti lasciano alle bande più morbide della esse fino a questo taglio in meno.'],
  tGuard: ['Protects t, k and p: the short burst after a silence is never cut, not even right after an ess ("st", "str").', 'Protegge t, k e p: lo scoppio breve dopo un silenzio non viene mai tagliato, nemmeno subito dopo una esse ("st", "str").'],
  sens: ['How bright a sound must be to count as an ess. Higher catches softer esses.', 'Quanto deve essere acuto un suono per essere una esse. Più alto prende anche le esse più deboli.'],
  mode: ['VOICE: for vocal tracks, the whole ess goes down together (no lisp). MIX: on a mix only the ess region is cut, the music below is untouched.', 'VOICE: per tracce voce, tutta la esse scende insieme (niente lisp). MIX: su un mix si taglia solo la zona delle esse, la musica sotto non si tocca.'],
  delta: ['DELTA: listen only to what SISSY removes, to check that only the esses go. Click again to hear the result.', 'DELTA: ascolta solo quello che SISSY toglie, per controllare che vadano via solo le esse. Clicca di nuovo per sentire il risultato.'],
  output: ['Output level.', 'Livello d\'uscita.'],
  active: ['On/off for A/B comparisons (the latency stays the same).', 'Acceso/spento per i confronti A/B (la latenza resta uguale).'],
  scopeView: ['DISPLAY: STEREO goniometer and correlation, WAVE 10 s waveform, SPECTRO 60 s spectrogram, SONO detailed 10 s sonogram.', 'DISPLAY: STEREO goniometro e correlazione, WAVE forma d\'onda di 10 s, SPECTRO spettrogramma di 60 s, SONO sonogramma dettagliato di 10 s.'],
  scopeSrc: ['What the scope shows: IN the original, OUT the processed signal, DELTA only what SISSY removes.', 'Cosa mostra lo scope: IN l\'originale, OUT il segnale processato, DELTA solo quello che SISSY toglie.'],
  bands: ['Cut on each band right now: BODY (below Split) and the four bands of the ess.', 'Taglio di ogni banda in questo momento: BODY (sotto Split) e le quattro bande della esse.'],
  status: ['S lights up while an ess is being cut, T when a t/k/p is protected. Counters since playback started.', 'S si accende mentre una esse viene tagliata, T quando una t/k/p viene protetta. Contatori dall\'avvio.'],
};
const help = id => (HELP[id] ? HELP[id][IT ? 1 : 0] : '');

// ---------------------------------------------------------------- preset
// Di fabbrica: FC_PRESETS (presets-data.js, generato da presets.json come Presets.h del motore).
// Dell'utente: lista [{name, values}] nel file condiviso "presets" (uguale per tutte le istanze del plugin).
const T = (en, it) => IT ? it : en;
let USER_PRESETS = [];
function allPresets() {  // ordine delle frecce: Init, fabbrica per gruppo, poi i tuoi
  const a = [{ name: 'Init', p: {} }];
  for (const g of FC_PRESETS) for (const it of g.items) a.push(it);
  for (const u of USER_PRESETS) a.push({ name: u.name, values: u.values, user: true });
  return a;
}

// ---------------------------------------------------------------- ponte con il plugin (o prova nel browser)
const H = window.sissy || (() => {
  const ls = [];
  return { plugin: false, send: () => {}, onEvent: f => ls.push(f), _emit: e => ls.forEach(f => f(e)) };
})();
const UI = { slot: 0, slots: [null, null, null, null], preset: 'Init', scope: true, scopeView: 'spectro', scopeSrc: 'out' };
const send = m => { try { H.send(m); } catch (e) {} };
const saveUi = () => send({ type: 'ui', data: UI });
// file condiviso (preset dell'utente): nel plugin H.store / H.storeSet, nel browser localStorage
const store = async k => { try { return H.store ? await H.store(k) : localStorage.getItem('sissy.' + k); } catch (e) { return null; } };
const storeSet = (k, v) => { try { if (H.storeSet) H.storeSet(k, v); else localStorage.setItem('sissy.' + k, v); } catch (e) {} };
async function loadUserPresets() {
  try { const j = JSON.parse(await store('presets') || '[]'); USER_PRESETS = Array.isArray(j) ? j.filter(x => x && x.name && x.values) : []; } catch (e) { USER_PRESETS = []; }
}
const saveUserPresets = () => storeSet('presets', JSON.stringify(USER_PRESETS));

// ---------------------------------------------------------------- disegno
const SVGNS = 'http://www.w3.org/2000/svg';
const el = (t, c, html) => { const e = document.createElement(t); if (c) e.className = c; if (html != null) e.innerHTML = html; return e; };
const A0 = -135, A1 = 135;  // corsa della manopola in gradi
const widgets = {};

function knobSvg(size, labels) {
  const R = size / 2, pad = 20, W = size + pad * 2, c = W / 2;
  let s = `<svg width="${W}" height="${W}" viewBox="0 0 ${W} ${W}"><defs>
    <radialGradient id="sk${size}" cx="45%" cy="35%" r="70%"><stop offset="0" stop-color="#fbe0ec"/><stop offset=".55" stop-color="#e2c8f0"/><stop offset="1" stop-color="#9ec9ea"/></radialGradient>
    <radialGradient id="cp${size}" cx="40%" cy="30%" r="75%"><stop offset="0" stop-color="#fffdf8"/><stop offset=".55" stop-color="#efe5d6"/><stop offset="1" stop-color="#cbbca5"/></radialGradient></defs>`;
  // tacche incise sul pannello
  const nt = labels.ticks || 11;
  for (let i = 0; i < nt; i++) {
    const a = (A0 + (A1 - A0) * i / (nt - 1) - 90) * Math.PI / 180, major = !labels.minor || i % labels.minor === 0;
    const r1 = R + 5, r2 = R + (major ? 11 : 8);
    s += `<line x1="${c + r1 * Math.cos(a)}" y1="${c + r1 * Math.sin(a)}" x2="${c + r2 * Math.cos(a)}" y2="${c + r2 * Math.sin(a)}" stroke="#a98bc4" stroke-width="${major ? 1.6 : 1}" stroke-linecap="round"/>`;
  }
  for (const [pos, txt] of labels.text || []) {
    const a = (A0 + (A1 - A0) * pos - 90) * Math.PI / 180, r = R + 18;
    s += `<text x="${c + r * Math.cos(a)}" y="${c + r * Math.sin(a) + 3}" text-anchor="middle" font-size="${size > 70 ? 8.5 : 7.5}" font-weight="700" font-family="Helvetica Neue, Arial" fill="#3d2e4f">${txt}</text>`;
  }
  // gonna zigrinata, cappello, indice
  s += `<circle cx="${c}" cy="${c + 2}" r="${R}" fill="rgba(0,0,0,.35)" filter="blur(2px)"/>`;
  s += `<g class="rot"><circle cx="${c}" cy="${c}" r="${R}" fill="url(#sk${size})"/>`;
  for (let i = 0; i < 60; i++) {
    const a = i * 6 * Math.PI / 180;
    s += `<line x1="${c + (R - 1) * Math.cos(a)}" y1="${c + (R - 1) * Math.sin(a)}" x2="${c + (R - 5) * Math.cos(a)}" y2="${c + (R - 5) * Math.sin(a)}" stroke="rgba(120,80,150,.25)" stroke-width="1.2"/>`;
  }
  s += `<circle cx="${c}" cy="${c}" r="${R * 0.72}" fill="url(#cp${size})" stroke="rgba(255,255,255,.12)" stroke-width="1"/>`;
  s += `<line x1="${c}" y1="${c - R * 0.2}" x2="${c}" y2="${c - R + 4}" stroke="#d06f9c" stroke-width="${size > 70 ? 3.5 : 2.5}" stroke-linecap="round"/></g></svg>`;
  return s;
}

function knob(id, name, size, labels, extra) {
  const w = el('div', 'kw' + (size < 70 ? ' small' : ''));
  w.innerHTML = knobSvg(size, labels) + `<div class="klabel">${name}</div><div class="kval"></div>`;
  if (extra) w.append(extra);
  const rot = w.querySelector('.rot'), val = w.querySelector('.kval'), svg = w.querySelector('svg');
  const c = (size + 40) / 2;
  const draw = () => {
    const a = A0 + (A1 - A0) * toNorm(id, V[id]);
    rot.setAttribute('transform', `rotate(${a} ${c} ${c})`);
    if (!val.querySelector('input')) val.textContent = fmt(id, V[id]);
  };
  let drag = null;
  svg.addEventListener('pointerdown', e => {
    svg.setPointerCapture(e.pointerId);
    drag = { y: e.clientY, n: toNorm(id, V[id]) };
    send({ type: 'begin', id }); tip(e, id);
  });
  svg.addEventListener('pointermove', e => {
    if (!drag) return;
    const sens = e.shiftKey || e.metaKey ? 0.0008 : 0.004;
    const n = drag.n + (drag.y - e.clientY) * sens;
    drag.y = e.clientY; drag.n = Math.min(1, Math.max(0, n));
    setParam(id, fromNorm(id, drag.n), true); tip(e, id);
  });
  const up = () => { if (drag) { drag = null; send({ type: 'end', id }); tip(null); } };
  svg.addEventListener('pointerup', up); svg.addEventListener('pointercancel', up);
  svg.addEventListener('dblclick', () => { send({ type: 'begin', id }); setParam(id, P[id].def, true); send({ type: 'end', id }); });
  svg.addEventListener('wheel', e => {
    e.preventDefault();
    const n = toNorm(id, V[id]) - Math.sign(e.deltaY) * (e.shiftKey || e.metaKey ? 0.002 : 0.012);
    send({ type: 'begin', id }); setParam(id, fromNorm(id, n), true); send({ type: 'end', id });
  }, { passive: false });
  w.addEventListener('mouseenter', () => showHelp(id)); w.addEventListener('mouseleave', () => showHelp(null));
  // clic sul valore: si scrive il numero (Invio conferma, Esc annulla)
  val.title = T('Click to type a value', 'Clic per scrivere il valore');
  val.addEventListener('click', () => editValue(id, val));
  widgets[id] = draw;
  draw();
  return w;
}

// testo scritto -> valore: "2.8k", "2800", "2,8 kHz", "-3 dB", "soft 4", "tight 2", "off"
function parseValue(id, text) {
  let t = String(text).trim().toLowerCase().replace(',', '.');
  const p = P[id];
  if (t === 'off') return id === 'monoFreq' ? 0 : p.min;
  let sign = 1;
  if (id === 'bass') { if (t.startsWith('soft')) { sign = -1; t = t.slice(4); } else if (t.startsWith('tight')) t = t.slice(5); }
  const m = t.match(/^\s*([-+]?\d*\.?\d+)\s*(k)?/);
  if (!m) return null;
  let v = parseFloat(m[1]) * sign;
  if (m[2] || (p.unit === 'Hz' && /khz/.test(t))) v *= 1000;
  else if (p.unit === 'Hz' && p.max >= 10000 && v > 0 && v < 30) v *= 1000;  // "2.8" per Tune = 2,8 kHz
  return isFinite(v) ? v : null;
}
function editValue(id, val) {
  if (val.querySelector('input')) return;
  const inp = document.createElement('input');
  inp.className = 'kedit'; inp.spellcheck = false;
  const v = V[id], p = P[id];
  inp.value = p.unit === 'Hz' && v >= 1000 ? (v / 1000).toFixed(2).replace(/\.?0+$/, '') + 'k' : String(Math.round(v * 100) / 100);
  val.textContent = ''; val.append(inp); inp.focus(); inp.select();
  let done = false;
  const finish = ok => {
    if (done) return; done = true;
    const x = ok ? parseValue(id, inp.value) : null;
    inp.remove();
    if (x !== null) { send({ type: 'begin', id }); setParam(id, x, true); send({ type: 'end', id }); }
    if (widgets[id]) widgets[id]();
  };
  inp.addEventListener('keydown', e => { e.stopPropagation(); if (e.key === 'Enter') finish(true); else if (e.key === 'Escape') finish(false); });
  inp.addEventListener('blur', () => finish(true));
}

function toggle(id, name, up = 'ON', dn = 'OFF', compact = false) {
  const t = el('div', 'tg' + (compact ? ' compact' : ''));
  t.innerHTML = compact ? `<div class="base"><div class="bat"></div></div><span class="tl">${compact === 'led' ? '<i class="led sm"></i>' : ''}${name}</span>`
    : `<span class="up">${up}</span><div class="base"><div class="bat"></div></div><span class="dn">${dn}</span><span class="tl">${name}</span>`;
  const draw = () => { t.classList.toggle('off', V[id] < 0.5); const l = t.querySelector('.led'); if (l) l.classList.toggle('on', V[id] > 0.5); };
  t.addEventListener('click', () => { send({ type: 'begin', id }); setParam(id, V[id] > 0.5 ? 0 : 1, true); send({ type: 'end', id }); });
  t.addEventListener('mouseenter', () => showHelp(id)); t.addEventListener('mouseleave', () => showHelp(null));
  widgets[id] = draw;
  draw();
  return t;
}

// tasto illuminato (Delta): si deve vedere subito che si sta ascoltando solo il taglio
function pushBtn(id, name, sub) {
  const b = el('div', 'pbtn');
  b.innerHTML = `<i class="led"></i><b>${name}</b><small>${sub}</small>`;
  const led = b.querySelector('.led');
  const draw = () => {
    const on = V[id] > 0.5;
    b.classList.toggle('on', on); led.classList.toggle('on', on);
    const vu = document.querySelector('.vu'); if (vu) vu.classList.toggle('delta', on);
  };
  b.addEventListener('click', () => { send({ type: 'begin', id }); setParam(id, V[id] > 0.5 ? 0 : 1, true); send({ type: 'end', id }); });
  b.addEventListener('mouseenter', () => showHelp(id)); b.addEventListener('mouseleave', () => showHelp(null));
  widgets[id] = draw;
  draw();
  return b;
}

const sect = (title, ...kids) => { const s = el('div', 'sect'); s.append(el('div', 'stitle', title)); const k = el('div', 'knobs'); k.append(...kids); s.append(k); return s; };
const ten = { ticks: 11, text: [[0, '0'], [0.2, '2'], [0.4, '4'], [0.6, '6'], [0.8, '8'], [1, '10']] };
const dbScale = { ticks: 11, text: [[0, '-20'], [0.25, '-10'], [0.5, '0'], [1, '+6']] };

function build() {
  const main = document.getElementById('main');
  const ovlLed = el('i', 'led red');
  ovlLed.id = 'ovlLed';
  const ovBox = el('div', 'extra'); ovBox.append(ovlLed, el('span', 'engr', 'OVL'));
  const sLed = el('i', 'led'); sLed.id = 'sLed';
  const sBox = el('div', 'extra'); sBox.append(sLed, el('span', 'engr', 'S'));
  main.append(
    sect('DETECT', knob('sens', 'SENSITIVITY', 56, { ticks: 6, text: [[0, '0'], [1, '100']] }),
                   knob('split', 'SPLIT', 74, { ticks: 11, text: [[0, '2k'], [0.5, '4k'], [1, '8k']] })),
    sect('LEVEL', knob('target', 'TARGET', 74, { ticks: 11, text: [[0, '-30'], [0.6, '0'], [1, '+20']] }, sBox),
                  knob('amount', 'AMOUNT', 74, { ticks: 11, text: [[0, '0'], [0.5, '50'], [1, '100']] }),
                  knob('range', 'RANGE', 56, { ticks: 7, text: [[0, '0'], [0.5, '12'], [1, '24']] })),
    sect('SHAPE', knob('shape', 'SHAPE', 56, { ticks: 6, text: [[0, '0'], [1, '100']] }),
                  knob('lispGuard', 'LISP GUARD', 74, { ticks: 7, text: [[0, '0'], [0.5, '6'], [1, '12']] })),
    sect('OUTPUT', knob('output', 'OUTPUT', 74, { ticks: 11, text: [[0, '-12'], [0.5, '0'], [1, '+12']] }, ovBox)),
  );
  document.getElementById('sw-active').append(toggle('active', 'ACTIVE', 'ON', 'OFF', true));
  const g = document.getElementById('guard');
  g.append(el('div', 'gt', 'SISSY GUARD'));
  const tgs = el('div', 'tgs');
  tgs.append(toggle('tGuard', 'T GUARD'), toggle('mode', 'MODE', 'MIX', 'VOICE'), pushBtn('delta', 'DELTA', 'HEAR CUT'));
  g.append(tgs);
  const st = el('div', 'status');
  st.innerHTML = '<div class="sbox"><i class="led big" id="stS"></i><b>S</b><span id="cntS">0</span></div>' +
    '<div class="sbox"><i class="led big amber" id="stT"></i><b>T</b><span id="cntT">0</span></div>' +
    '<div class="sread" id="promRead">ESS --</div><div class="sread" id="latRead">LATENCY 12 ms</div>';
  st.addEventListener('mouseenter', () => showHelp('status')); st.addEventListener('mouseleave', () => showHelp(null));
  g.append(st);
  // memorie A-D
  const mem = document.getElementById('mem');
  ['A', 'B', 'C', 'D'].forEach((n, i) => {
    const b = el('button', 'mbtn', `${n}<i></i>`);
    b.onclick = () => selectSlot(i);
    mem.append(b);
  });
  // preset
  document.querySelectorAll('.arrow').forEach(a => a.onclick = () => stepPreset(+a.dataset.step));
  document.getElementById('presetName').onclick = presetMenu;
  // taglio per banda
  const lad = document.getElementById('ladder');
  lad.addEventListener('mouseenter', () => showHelp('bands')); lad.addEventListener('mouseleave', () => showHelp(null));
  for (let k = 0; k < 5; k++) {
    const c = el('div', 'col');
    for (let i = 0; i < 11; i++) c.append(el('i', ''));
    c.append(el('b', '', ''));
    lad.append(c);
  }
  bandLabels();
  // selettore del VU
  const vs = document.getElementById('vusel');
  [['OUT', 'out'], ['CUT', 'cut']].forEach(([t, k]) => {
    const b = el('button', k === VU.mode ? 'on' : '', t);
    b.onclick = () => { VU.mode = k; vs.querySelectorAll('button').forEach(x => x.classList.toggle('on', x === b)); };
    vs.append(b);
  });
  // meter IN/OUT: 32 LED da -48 a +3 dBFS (giallo da -9, rosso da 0), picco con tenuta di 1,5 s
  const lv = document.getElementById('levels');
  for (const n of ['IN', 'OUT']) {
    const r = el('div', 'lrow2'); r.append(el('b', '', n));
    const sg = el('div', 'seg');
    for (let i = 0; i < 32; i++) { const db = LV_DB(i); sg.append(el('i', db >= 0 ? 'r' : db >= -9 ? 'y' : '')); }
    r.append(sg, el('em', '', '-inf')); lv.append(r);
  }
  const sc = el('div', 'lscale'); sc.innerHTML = '<span>-48</span><span>-36</span><span>-24</span><span>-12</span><span>-6</span><span>0</span>'; lv.append(sc);
  refreshSlots();
}
// etichette delle bande: BODY e i bordi delle bande della s (Split x1, x1,6, x2,5, x3,6)
function bandLabels() {
  const f = k => { const v = V.split * [1, 1.6, 2.5, 3.6][k]; return v >= 10000 ? (v / 1000).toFixed(0) + 'k' : (v / 1000).toFixed(1) + 'k'; };
  const t = ['BODY', f(0), f(1), f(2), f(3)];
  document.querySelectorAll('.ladder .col b').forEach((b, k) => b.textContent = t[k]);
}

const LV_DB = i => -48 + 51 * i / 31;
const LV = { in: { v: -90, hold: -90, t: 0 }, out: { v: -90, hold: -90, t: 0 } };

// ---------------------------------------------------------------- stato
function setParam(id, v, fromUser) {
  const p = P[id];
  v = Math.min(p.max, Math.max(p.min, v));
  if (p.steps === 2) v = v > 0.5 ? 1 : 0;
  V[id] = v;
  if (widgets[id]) widgets[id]();
  if (id === 'active') document.getElementById('powerLed').classList.toggle('on', v > 0.5);
  if (id === 'split') bandLabels();
  if (fromUser) { send({ type: 'set', id, value: v }); if (id !== 'active' && id !== 'delta') markPresetEdited(); }  // A/B e Delta non cambiano il preset
}
function markPresetEdited() { showPresetName(true); }
function applyValues(vals, fromUser = true) {
  for (const k in P) {
    const v = vals[k] !== undefined ? vals[k] : P[k].def;
    if (k === 'active' || k === 'delta') continue;  // il confronto A/B non cambia con i preset
    if (fromUser) send({ type: 'begin', id: k });
    setParam(k, v, fromUser);
    if (fromUser) send({ type: 'end', id: k });
  }
}
function showPresetName(edited) { document.getElementById('presetName').textContent = UI.preset + (edited ? ' *' : ''); }
function loadPreset(pr) {
  applyValues(pr.values || pr.p || {});
  UI.preset = pr.name; showPresetName(); saveUi();
}
function stepPreset(d) {
  const a = allPresets(), i = Math.max(0, a.findIndex(p => p.name === UI.preset));
  loadPreset(a[(i + d + a.length) % a.length]);
}
const esc = t => String(t).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
function closeMenus() { document.querySelectorAll('.menu,.sub').forEach(m => m.remove()); }
function placeAt(m, x, y, alt) {  // dentro la finestra; se non c'e' posto a destra va a sinistra
  document.body.append(m);
  if (x + m.offsetWidth > innerWidth - 6) x = alt !== undefined ? alt - m.offsetWidth : innerWidth - 6 - m.offsetWidth;
  if (y + m.offsetHeight > innerHeight - 6) y = Math.max(6, innerHeight - 6 - m.offsetHeight);
  m.style.left = Math.max(6, x) + 'px'; m.style.top = Math.max(6, y) + 'px';
}
function presetMenu() {
  closeMenus();
  const m = el('div', 'menu'), cur = UI.preset;
  const item = (html, cls, onClick) => { const d = el('div', 'mi ' + (cls || ''), html); if (onClick) d.onclick = e => { e.stopPropagation(); onClick(); }; return d; };
  const presetItem = pr => item(esc(pr.name) + (pr.d ? `<small>${esc(pr.d[IT ? 1 : 0])}</small>` : ''), pr.name === cur ? 'cur' : '', () => { closeMenus(); loadPreset(pr); });
  const fly = (row, fill) => {  // sottomenu al passaggio del mouse
    row.classList.add('fly');
    row.addEventListener('mouseenter', () => {
      document.querySelectorAll('.sub').forEach(x => x.remove()); m.querySelectorAll('.mi.open').forEach(x => x.classList.remove('open'));
      row.classList.add('open');
      const sb = el('div', 'sub'); fill(sb);
      const r = row.getBoundingClientRect(); placeAt(sb, r.right + 2, r.top - 6, r.left - 2);
    });
  };
  m.addEventListener('mouseover', e => { const r = e.target.closest('.mi'); if (r && !r.classList.contains('fly')) { document.querySelectorAll('.sub').forEach(x => x.remove()); m.querySelectorAll('.mi.open').forEach(x => x.classList.remove('open')); } });
  m.append(item('Init<small>' + T('Starting values', 'Valori di partenza') + '</small>', cur === 'Init' ? 'cur' : '', () => { closeMenus(); loadPreset({ name: 'Init', p: {} }); }));
  m.append(el('div', 'msep'));
  // Feliciano Chiriaco: i preferiti, divisi per gruppo
  const fc = item('<b>Feliciano Chiriaco</b>', 'fc');
  fly(fc, sb => { for (const g of FC_PRESETS) { const best = g.items.filter(x => x.fc); if (!best.length) continue; sb.append(el('div', 'mh', esc(g.name[IT ? 1 : 0]))); best.forEach(pr => sb.append(presetItem(pr))); } });
  m.append(fc, el('div', 'msep'));
  // menu generale: gli altri preset per gruppo
  for (const g of FC_PRESETS) {
    const rest = g.items.filter(x => !x.fc); if (!rest.length) continue;
    const row = item(esc(g.name[IT ? 1 : 0]));
    fly(row, sb => rest.forEach(pr => sb.append(presetItem(pr))));
    m.append(row);
  }
  m.append(el('div', 'msep'));
  // i tuoi preset
  const mine = item(T('My presets', 'I miei preset') + (USER_PRESETS.length ? `<span class="cnt">${USER_PRESETS.length}</span>` : ''));
  fly(mine, sb => {
    if (!USER_PRESETS.length) sb.append(el('div', 'mempty', T('No presets saved yet', 'Nessun preset salvato')));
    USER_PRESETS.forEach((u, i) => {
      const r = item(esc(u.name), u.name === cur ? 'cur' : '', () => { closeMenus(); loadPreset(u); });
      const x = el('em', 'del', '×'); x.title = T('Delete this preset', 'Elimina questo preset');
      x.onclick = e => {  // secondo clic per confermare (i dialoghi del browser non sempre esistono dentro la DAW)
        e.stopPropagation();
        if (!x.classList.contains('ask')) { x.classList.add('ask'); x.textContent = T('Delete?', 'Elimina?'); return; }
        USER_PRESETS.splice(i, 1); saveUserPresets(); presetMenu();
      };
      r.append(x); sb.append(r);
    });
  });
  m.append(mine);
  // salva le impostazioni attuali come preset
  const sv = el('div', 'msave');
  sv.innerHTML = `<input maxlength="40" placeholder="${T('Name of the new preset', 'Nome del nuovo preset')}"><button>${T('Save', 'Salva')}</button>`;
  const inp = sv.querySelector('input');
  inp.value = UI.preset !== 'Init' && USER_PRESETS.some(u => u.name === UI.preset) ? UI.preset : '';
  const doSave = () => {
    const n = inp.value.trim(); if (!n) { inp.focus(); return; }
    if (n === 'Init' || allPresets().some(p => !p.user && p.name === n)) { inp.value = ''; inp.placeholder = T('Name used by a factory preset', 'Nome usato da un preset di fabbrica'); inp.focus(); return; }
    const k = USER_PRESETS.findIndex(x => x.name === n);
    const btn = sv.querySelector('button');
    if (k >= 0 && btn.dataset.ask !== n) { btn.dataset.ask = n; btn.textContent = T('Replace?', 'Sostituisci?'); return; }
    const pr = { name: n, values: snapshot().values };
    if (k >= 0) USER_PRESETS[k] = pr; else USER_PRESETS.push(pr);
    USER_PRESETS.sort((a, b) => a.name.localeCompare(b.name));
    saveUserPresets(); UI.preset = n; showPresetName(); saveUi(); closeMenus();
  };
  sv.querySelector('button').onclick = e => { e.stopPropagation(); doSave(); };
  inp.oninput = () => { const b = sv.querySelector('button'); delete b.dataset.ask; b.textContent = T('Save', 'Salva'); };
  inp.onkeydown = e => { e.stopPropagation(); if (e.key === 'Enter') doSave(); if (e.key === 'Escape') closeMenus(); };
  sv.onclick = e => e.stopPropagation();
  m.append(sv);
  const r = document.getElementById('presetName').getBoundingClientRect();
  placeAt(m, r.left, r.bottom + 6);
}
document.addEventListener('pointerdown', e => { if (!(e.target.closest && e.target.closest('.menu,.sub,#presetName'))) closeMenus(); });
function snapshot() { const s = {}; for (const k in P) if (!['active', 'delta'].includes(k)) s[k] = V[k]; return { values: s, preset: UI.preset }; }
function selectSlot(i) {
  if (i === UI.slot) return;
  UI.slots[UI.slot] = snapshot();  // la memoria attuale si salva da sola
  UI.slot = i;
  const s = UI.slots[i];
  if (s) { applyValues(s.values); UI.preset = s.preset || 'Init'; showPresetName(); }
  refreshSlots(); saveUi();
}
function refreshSlots() { document.querySelectorAll('.mbtn').forEach((b, i) => b.classList.toggle('on', i === UI.slot)); }

// ---------------------------------------------------------------- aiuto e valore durante il trascinamento
const tipEl = document.getElementById('tip');
function tip(e, id) {
  if (!e) { tipEl.classList.remove('show'); return; }
  tipEl.textContent = fmt(id, V[id]);
  tipEl.style.left = e.clientX + 16 + 'px'; tipEl.style.top = e.clientY - 10 + 'px';
  tipEl.classList.add('show');
}
function showHelp(id) { document.getElementById('help').textContent = id ? help(id) : ' '; }

// ---------------------------------------------------------------- VU a lancetta retroilluminato
const VU = { mode: 'out', pos: 0, ctx: null };
function vuDraw(dt) {
  const cv = document.getElementById('vu'), g = VU.ctx || (VU.ctx = cv.getContext('2d'));
  const W = cv.width, Hh = cv.height;
  const bg = g.createRadialGradient(W / 2, Hh * 1.1, 20, W / 2, Hh, W * 0.8);
  bg.addColorStop(0, '#ffffff'); bg.addColorStop(0.6, '#fbe6f0'); bg.addColorStop(1, '#dcebfa');
  g.fillStyle = bg; g.fillRect(0, 0, W, Hh);
  // raggio scelto perche' 20 e +3 restino dentro il quadrante con 30 px di margine (sin 0,85 = apertura della scala)
  const r = Math.min(Hh * 0.98, (W / 2 - 30) / Math.sin(0.85) - 34), cx = W / 2, cy = r + 58;
  const scale = VU.mode === 'out' ? [[-20, '20'], [-10, '10'], [-7, '7'], [-5, '5'], [-3, '3'], [-1, '1'], [0, '0'], [1, '1'], [3, '+3']]
    : [[0, '0'], [-2, '2'], [-4, '4'], [-6, '6'], [-9, '9'], [-12, '12'], [-20, '20']];
  const ang = v => VU.mode === 'out' ? -0.85 + 1.7 * Math.pow((v + 20) / 23, 1.6) : 0.85 - 1.7 * Math.pow(-v / 20, 0.6);
  g.strokeStyle = '#3d2e4f'; g.fillStyle = '#3d2e4f'; g.lineWidth = 2;
  g.beginPath(); g.arc(cx, cy, r, -Math.PI / 2 - 0.85, -Math.PI / 2 + 0.85); g.stroke();
  if (VU.mode === 'out') { g.strokeStyle = '#c0281c'; g.lineWidth = 6; g.beginPath(); g.arc(cx, cy, r - 4, -Math.PI / 2 + ang(0), -Math.PI / 2 + 0.85); g.stroke(); }
  g.font = '700 20px Helvetica Neue, Arial'; g.textAlign = 'center';
  for (const [v, t] of scale) {
    const a = ang(v) - Math.PI / 2;
    g.strokeStyle = VU.mode === 'out' && v > 0 ? '#c0281c' : '#3d2e4f'; g.lineWidth = 3;
    g.beginPath(); g.moveTo(cx + r * Math.cos(a), cy + r * Math.sin(a)); g.lineTo(cx + (r + 16) * Math.cos(a), cy + (r + 16) * Math.sin(a)); g.stroke();
    g.fillStyle = VU.mode === 'out' && v > 0 ? '#c0281c' : '#3d2e4f';
    g.fillText(t, cx + (r + 34) * Math.cos(a), cy + (r + 34) * Math.sin(a) + 7);
  }
  g.fillStyle = '#3d2e4f'; g.font = '800 26px Helvetica Neue, Arial';
  g.fillText(VU.mode === 'out' ? 'VU' : 'ESS CUT', cx, Hh - 62);
  g.font = '700 14px Helvetica Neue, Arial'; g.fillText('SISSY', cx, Hh - 38);
  // lancetta con balistica (300 ms)
  const m = METERS;
  const target = VU.mode === 'out' ? Math.max(-20, Math.min(3, m.outRmsDb + 18)) : -Math.min(20, m.cutDb);
  VU.pos += (target - VU.pos) * Math.min(1, dt / 0.3);
  const a = ang(VU.pos) - Math.PI / 2;
  g.strokeStyle = '#111'; g.lineWidth = 3;
  g.beginPath(); g.moveTo(cx + 40 * Math.cos(a), cy + 40 * Math.sin(a)); g.lineTo(cx + (r + 10) * Math.cos(a), cy + (r + 10) * Math.sin(a)); g.stroke();
  // vetro
  const gl = g.createLinearGradient(0, 0, 0, Hh); gl.addColorStop(0, 'rgba(255,255,255,.28)'); gl.addColorStop(0.35, 'rgba(255,255,255,0)');
  g.fillStyle = gl; g.fillRect(0, 0, W, Hh);
}

// ---------------------------------------------------------------- misure
const METERS = { inPeakDb: -90, outRmsDb: -60, outPeakDb: -60, cutDb: 0, bands: [0, 0, 0, 0, 0], state: 0, promDb: -99, voiceDb: -99, sCount: 0, tCount: 0, latency: 576, overload: false };
const HOLD = { s: 0, t: 0 };
function showMeters() {
  const ov = document.getElementById('ovlLed');
  if (METERS.overload) { ov.classList.add('on'); clearTimeout(ov._t); ov._t = setTimeout(() => ov.classList.remove('on'), 600); }
  // taglio per banda: 11 LED da 0 a Range
  const rg = Math.max(1, V.range);
  document.querySelectorAll('.ladder .col').forEach((c, i) => {
    const lit = Math.round(Math.min(11, (METERS.bands[i] || 0) / rg * 11 + ((METERS.bands[i] || 0) > 0.2 ? 0.5 : 0)));
    c.querySelectorAll('i').forEach((s, k) => s.classList.toggle('on', k < lit));
  });
  // LED S e T: restano accesi 120 ms per farsi vedere
  const now = performance.now();
  if (METERS.state === 1) HOLD.s = now;
  if (METERS.state === 2) HOLD.t = now;
  document.getElementById('stS').classList.toggle('on', now - HOLD.s < 120);
  document.getElementById('sLed').classList.toggle('on', now - HOLD.s < 120);
  document.getElementById('stT').classList.toggle('on', now - HOLD.t < 120);
  document.getElementById('cntS').textContent = METERS.sCount;
  document.getElementById('cntT').textContent = METERS.tCount;
  document.getElementById('promRead').textContent = METERS.promDb > -98 ? T('LAST ESS ', 'ULTIMA ESSE ') + (METERS.promDb > 0 ? '+' : '') + METERS.promDb.toFixed(1) + ' dB' : T('NO ESSES YET', 'NESSUNA ESSE');
  document.getElementById('latRead').textContent = T('LATENCY ', 'LATENZA ') + (H.plugin && METERS.sr ? (METERS.latency / METERS.sr * 1000).toFixed(0) : '12') + ' ms';
  document.querySelectorAll('.lrow2').forEach((row, k) => {
    const L = k ? LV.out : LV.in, db = k ? METERS.outPeakDb : METERS.inPeakDb;
    L.v = db > L.v ? db : L.v - 0.6;  // ricaduta di circa 36 dB/s
    if (db >= L.hold || now - L.t > 1500) { L.hold = db; L.t = now; }
    const hi = L.hold;
    row.querySelectorAll('i').forEach((s, i) => { s.classList.toggle('on', LV_DB(i) <= L.v); s.classList.toggle('hold', i > 0 && LV_DB(i) <= hi && LV_DB(i + 1) > hi && LV_DB(i) > L.v); });
    row.querySelector('em').textContent = hi < -89 ? '-inf' : (hi > 0 ? '+' : '') + hi.toFixed(1);
  });
}

let last = performance.now();
function frame(t) {
  requestAnimationFrame(frame);  // prima di tutto: il ciclo continua anche se una vista da' errore
  const dt = Math.min(0.1, Math.max(0, (t - last) / 1000)); last = t;
  if (!H.plugin) { fakeMeters(t / 1000); if (UI.scope) scopePush(...demoAudio(dt, V)); }
  vuDraw(dt); showMeters();
  if (UI.scope) scDraw();
}
function fakeMeters(s) {  // prova nel browser: una esse ogni 0,8 s, a volte una t dopo
  const ph = s % 0.8, ess = ph > 0.5 && ph < 0.6, tt = ph > 0.63 && ph < 0.64;
  const syl = Math.pow(Math.max(0, Math.sin(s * Math.PI * 2 * 2.5)), 4);
  METERS.outRmsDb = -22 + 6 * syl + V.output;
  METERS.inPeakDb = -14 + 6 * syl + (ess ? 4 : 0);
  METERS.outPeakDb = METERS.inPeakDb + V.output;
  const prom = 6 + 3 * Math.sin(s * 0.9);
  const cut = ess ? Math.min(V.range, Math.max(0, (prom - V.target) * V.amount / 100)) : 0;
  METERS.cutDb = cut;
  METERS.bands = [V.mode > 0.5 ? 0 : Math.max(0, cut - V.lispGuard), cut, cut, cut + V.shape / 100 * 2, cut];
  METERS.state = ess && cut > 0 ? 1 : tt && V.tGuard > 0.5 ? 2 : 0;
  if (ess && ph < 0.52) METERS.promDb = prom;
  METERS.sCount = Math.floor(s / 0.8); METERS.tCount = Math.floor(s / 1.6);
}

// ---------------------------------------------------------------- eventi del plugin
H.onEvent(ev => {
  if (!ev || !ev.type) return;
  if (ev.type === 'params') { for (const k in ev.values) if (P[k]) setParam(k, ev.values[k], false); }
  else if (ev.type === 'meters') Object.assign(METERS, ev.m);
  else if (ev.type === 'audio') { if (UI.scope) scopePush(ev.il, ev.ir, ev.ol, ev.or, ev.sr); }
  else if (ev.type === 'ui' && ev.data) {
    Object.assign(UI, ev.data);
    UI.preset = UI.preset || 'Init'; showPresetName();
    refreshSlots(); applyScopeUi();
  } else if (ev.type === 'layout') { Object.assign(IO, ev); showIo(); }
});

// ---------------------------------------------------------------- formato e ordine dei canali (protocollo multicanale)
// Dentro SISSY l'ordine e' SMPTE/ITU; IN e OUT dicono in che ordine arrivano e devono uscire i canali.
const IO = { key: 'stereo', channels: 2, inOrder: 'smpte', outOrder: 'smpte',
  orders: [{ key: 'smpte', name: 'SMPTE / ITU' }, { key: 'film', name: 'Film / Pro Tools' }, { key: 'dts', name: 'DTS' }, { key: 'aac', name: 'AAC / MPEG' }] };
const ORDER_SEQ = {
  smpte: ['L R C LFE Ls Rs', 'L R C LFE Ls Rs Lrs Rrs'], film: ['L C R Ls Rs LFE', 'L C R Ls Rs Lrs Rrs LFE'],
  dts: ['L R Ls Rs C LFE', 'L R Ls Rs C LFE Lrs Rrs'], aac: ['C L R Ls Rs LFE', 'C L R Ls Rs Lrs Rrs LFE'] };
const ORDER_SHORT = { smpte: 'SMPTE', film: 'FILM', dts: 'DTS', aac: 'AAC' };
function showIo() {
  const multi = [6, 8, 12].includes(IO.channels);
  document.getElementById('ver').textContent = 'SISSY 1.0 · ' + String(IO.key || '').toUpperCase();
  const b = document.getElementById('ioBtn');
  b.textContent = multi ? `IN ${ORDER_SHORT[IO.inOrder] || 'SMPTE'} · OUT ${ORDER_SHORT[IO.outOrder] || 'SMPTE'}` : 'I/O ' + (IO.channels === 1 ? 'MONO' : IO.channels === 2 ? 'STEREO' : IO.channels + ' CH');
  b.classList.toggle('on', multi && (IO.inOrder !== 'smpte' || IO.outOrder !== 'smpte'));
  b.title = T('Multichannel format: channel order at the input and at the output (5.1, 7.1, 7.1.4)', 'Formato multicanale: ordine dei canali in ingresso e in uscita (5.1, 7.1, 7.1.4)');
}
function ioMenu(e) {
  closeMenus();
  const m = el('div', 'menu io');
  const multi = [6, 8, 12].includes(IO.channels);
  m.append(el('div', 'mh', T('Channels: ', 'Canali: ') + IO.channels + ' · ' + String(IO.key).toUpperCase()));
  if (!multi) m.append(el('div', 'mempty', T('The channel order matters with 5.1, 7.1 and 7.1.4 tracks. Mono, stereo and quad need no choice.',
    'L\'ordine dei canali conta con tracce 5.1, 7.1 e 7.1.4. Mono, stereo e quad non richiedono scelte.')));
  const seq = k => ORDER_SEQ[k][IO.channels === 6 ? 0 : 1] + (IO.channels === 12 ? ' Ltf Rtf Ltr Rtr' : '');
  const cols = el('div', 'iocols'); m.append(cols);
  for (const [side, label] of [['inOrder', T('INPUT order', 'Ordine INGRESSO')], ['outOrder', T('OUTPUT order', 'Ordine USCITA')]]) {
    const col = el('div', 'iocol'); cols.append(col);
    col.append(el('div', 'mh', label));
    for (const o of IO.orders) {
      const it = el('div', 'mi' + (IO[side] === o.key ? ' cur' : '') + (multi ? '' : ' dis'), `${IO[side] === o.key ? '● ' : ''}${o.name}<small>${multi ? seq(o.key) : ''}</small>`);
      if (multi) it.onclick = () => {
        IO[side] = o.key; showIo();
        send({ type: 'order', in: IO.inOrder, out: IO.outOrder });
        closeMenus();
      };
      col.append(it);
    }
  }
  const r = e.currentTarget.getBoundingClientRect();
  placeAt(m, r.left, r.top - 8);
  m.style.top = Math.max(6, r.top - m.offsetHeight - 6) + 'px';
}
document.getElementById('ioBtn').onclick = ioMenu;

// ---------------------------------------------------------------- scala: il rack sta sempre intero nella finestra
function fit() {
  const st = document.getElementById('stage');
  const s = Math.min(st.clientWidth / 1240, st.clientHeight / (UI.scope ? 630 : 422));
  document.getElementById('rack').style.transform = `translate(-50%, -50%) scale(${s})`;
}
window.addEventListener('resize', fit);
if (window.ResizeObserver) new ResizeObserver(fit).observe(document.getElementById('stage'));
// niente scorciatoie da tastiera: nelle DAW lo spazio e' play/stop e spegneva Active senza che si vedesse (Ableton, 10/12/2026)

// ---------------------------------------------------------------- unita' SCOPE (si chiude per un pannello piu' piccolo)
let SCOPE = null;
function applyScopeUi() {
  if (!SCOPE) return;
  document.getElementById('rack').classList.toggle('noscope', !UI.scope);
  document.getElementById('scopeBtn').classList.toggle('on', !!UI.scope);
  SCOPE.setView(UI.scopeView || 'spectro'); SCOPE.setSrc(UI.scopeSrc || 'out');
  fit();
}
function buildScope() {
  SCOPE = scBuild();
  const b = document.getElementById('scopeBtn');
  b.onclick = () => { UI.scope = !UI.scope; applyScopeUi(); saveUi(); };
  const sh = (sel, id) => { const e = document.getElementById(sel); e.addEventListener('mouseenter', () => showHelp(id)); e.addEventListener('mouseleave', () => showHelp(null)); };
  sh('scopeSel', 'scopeView'); sh('scopeSrc', 'scopeSrc');
  applyScopeUi();
}

function applyLang() {
  document.querySelectorAll('.mbtn').forEach((b, i) => b.title = T('Memory ', 'Memoria ') + 'ABCD'[i] + T(': saved automatically when you switch', ': si salva da sola quando passi a un\'altra'));
  document.getElementById('scopeBtn').title = T('Show or hide the SISSY SCOPE unit: stereo, waveform, spectrogram, sonogram', 'Mostra o nasconde l\'unità SISSY SCOPE: stereo, forma d\'onda, spettrogramma, sonogramma');
  document.getElementById('presetName').title = T('Presets: click for the menu, save your own', 'Preset: clic per il menu, salva i tuoi');
  const lb = document.getElementById('langBtn');
  lb.innerHTML = `<b class="${IT ? '' : 'on'}">EN</b> <b class="${IT ? 'on' : ''}">IT</b>`;
  lb.title = T('Language of help and menus', 'Lingua di aiuto e menu');
  document.documentElement.lang = IT ? 'it' : 'en';
  closeMenus(); showHelp(null); showIo();
}
async function loadLang() { const l = await store('lang'); IT = l === 'it'; applyLang(); }
document.getElementById('langBtn').onclick = () => { IT = !IT; storeSet('lang', IT ? 'it' : 'en'); applyLang(); };

build();
buildScope();
applyLang();
loadLang();
fit();
loadUserPresets();
requestAnimationFrame(frame);
