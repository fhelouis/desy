// FCP DESY - finestra del plugin: l'interfaccia HTML (ui/) in una WKWebView collegata al nucleo (DesyCore).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

namespace desy { class DesyCore; }

// Crea la vista (NSView*, +1: chi la riceve la rilascia con desyReleaseEditor o CFRelease).
void* desyCreateEditor(desy::DesyCore* core, const char* uiDir, double width, double height);
void desyReleaseEditor(void* view);
void desyAttachEditor(void* view, void* parent);
void desyResizeEditor(void* view, double width, double height);
// Cartella Resources/ui del bundle che contiene questo codice (vuota se non trovata).
const char* desyUiDir();

// Dimensioni predefinite della finestra (il rack si scala sempre intero, vedi fit() in ui/app.js)
constexpr double kDesyEditorWidth = 1116, kDesyEditorHeight = 567;  // 0,9 x il rack 1240 x 630
