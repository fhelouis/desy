// FCP SISSY - codici dell'Audio Unit (devono coincidere con Info.plist del bundle .component).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

#define kSissyAUType 'aufx'
#define kSissyAUSubtype 'Siss'
#define kSissyAUManufacturer 'Fcpl'
#define SISSY_AU_BUNDLE_ID "it.felicianochiriaco.sissy.au"
#define SISSY_AU_VIEW_CLASS "FCPSissyAUViewFactory"
// Proprieta' privata: puntatore al nucleo, per la finestra (stesso processo)
#define kSissyAUPropertyCore 64000
