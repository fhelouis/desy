#!/bin/bash
# FCP DESY: compila, installa i plugin nel Mac, li fa validare da macOS (auval), controlla che macOS veda la versione giusta
# della Audio Unit (da li' Logic decide se rileggere il nome), rifa' i PDF dei manuali e crea gli installer .pkg.
# Va lanciato dal Terminale (fuori dal sandbox di Claude):  bash "DESY/installer/installa-e-prova.sh"
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/.*kDesyVersion = "\([^"]*\)".*/\1/p' plugin/core/DesyCore.h | head -1)
LOG="$PWD/build/installa-e-prova-$V.log"; mkdir -p build; exec > >(tee "$LOG") 2>&1
make plugins plugin-test
make install-plugins
sleep 2
echo "---- auval (Audio Unit) ----"
A=$(auval -v aufx Siss Fcpl || true)
echo "$A" | grep -i -E "Component Version|AudioUnit Name|Manufacturer String|\* (PASS|FAIL)|VALIDATION" || true
echo "$A" | grep -q "AU VALIDATION SUCCEEDED" || { echo "ERRORE: auval non superato"; echo "$A" | tail -30; exit 1; }
echo "$A" | grep -i "Component Version" | grep -q "$V" || { echo "ERRORE: macOS non vede la versione $V della Audio Unit"; exit 1; }
echo "---- manuali PDF ----"
../VIXER/FCP-VIXER-app/node_modules/electron/dist/Electron.app/Contents/MacOS/Electron docs/manuale/genera-pdf.js
echo "---- installer .pkg ----"
make pkg
ls -la build/FCP-DESY-"$V"-*
echo "FATTO $V"
