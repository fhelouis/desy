// FCP SISSY - preset di fabbrica. FILE GENERATO da tools/gen-presets.py (sorgente: presets.json): non modificarlo a mano.
'use strict';
const FC_PRESETS = [
 {
  "name": [
   "Rap",
   "Rap"
  ],
  "items": [
   {
    "fc": true,
    "name": "Rap vocal",
    "d": [
     "Strong esses tamed, t and k untouched, no lisp",
     "Esse forti domate, t e k intatte, niente lisp"
    ],
    "p": {
     "target": -3,
     "amount": 80,
     "range": 5
    }
   },
   {
    "fc": true,
    "name": "Rap vocal hard esses",
    "d": [
     "For very loud, high esses (like GEDEM)",
     "Per esse molto forti e alte (come GEDEM)"
    ],
    "p": {
     "target": -6,
     "amount": 90,
     "range": 5
    }
   },
   {
    "name": "Rap ad-libs",
    "d": [
     "Doubles and ad-libs further back in the esses",
     "Doppie e ad-lib con le esse più indietro"
    ],
    "p": {
     "target": -8,
     "amount": 90,
     "range": 8
    }
   }
  ]
 },
 {
  "name": [
   "Vocals",
   "Voce"
  ],
  "items": [
   {
    "fc": true,
    "name": "Sung vocal",
    "d": [
     "Natural esses on sung vocals",
     "Esse naturali sulla voce cantata"
    ],
    "p": {
     "target": 0,
     "amount": 75,
     "shape": 40
    }
   },
   {
    "fc": true,
    "name": "Bright female vocal",
    "d": [
     "Higher esses, split moved up",
     "Esse più alte, divisione più in alto"
    ],
    "p": {
     "target": -2,
     "split": 4500,
     "shape": 40
    }
   },
   {
    "name": "Gentle",
    "d": [
     "Only the loudest esses, barely noticeable",
     "Solo le esse più forti, quasi non si sente"
    ],
    "p": {
     "target": 3,
     "amount": 60,
     "range": 4
    }
   },
   {
    "name": "Podcast voice",
    "d": [
     "Spoken word, lower esses",
     "Parlato, esse più basse"
    ],
    "p": {
     "target": -2,
     "split": 3000,
     "amount": 80
    }
   }
  ]
 },
 {
  "name": [
   "Mix and master",
   "Mix e master"
  ],
  "items": [
   {
    "fc": true,
    "name": "Mix bus esses",
    "d": [
     "Whole mix: only the esses, the music below untouched",
     "Mix intero: solo le esse, la musica sotto non si tocca"
    ],
    "p": {
     "mode": 1,
     "target": 2,
     "amount": 60,
     "range": 6
    }
   },
   {
    "name": "Master safety",
    "d": [
     "Mastering: only esses that really stick out",
     "Mastering: solo le esse che sporgono davvero"
    ],
    "p": {
     "mode": 1,
     "target": 8,
     "amount": 50,
     "range": 4
    }
   }
  ]
 }
];
