// FCP SISSY - finestra del plugin: l'interfaccia HTML (ui/) in una WKWebView collegata al nucleo (SissyCore).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

namespace sissy { class SissyCore; }

// Crea la vista (NSView*, +1: chi la riceve la rilascia con sissyReleaseEditor o CFRelease).
void* sissyCreateEditor(sissy::SissyCore* core, const char* uiDir, double width, double height);
void sissyReleaseEditor(void* view);
void sissyAttachEditor(void* view, void* parent);
void sissyResizeEditor(void* view, double width, double height);
// Cartella Resources/ui del bundle che contiene questo codice (vuota se non trovata).
const char* sissyUiDir();

// Dimensioni predefinite della finestra (il rack si scala sempre intero, vedi fit() in ui/app.js)
constexpr double kSissyEditorWidth = 1116, kSissyEditorHeight = 567;  // 0,9 x il rack 1240 x 630
