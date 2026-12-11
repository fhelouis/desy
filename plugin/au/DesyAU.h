// FCP DESY - codici dell'Audio Unit (devono coincidere con Info.plist del bundle .component).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

#define kDesyAUType 'aufx'
#define kDesyAUSubtype 'Siss'
#define kDesyAUManufacturer 'Fcpl'
#define DESY_AU_BUNDLE_ID "it.felicianochiriaco.desy.au"
#define DESY_AU_VIEW_CLASS "FCPDesyAUViewFactory"
// Proprieta' privata: puntatore al nucleo, per la finestra (stesso processo)
#define kDesyAUPropertyCore 64000
