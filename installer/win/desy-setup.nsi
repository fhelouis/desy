; FCP DESY - setup per Windows (NSIS, compilato sul Mac con makensis), 09/12/2026. AGPL-3.0-only
; - plugin VST3 nella cartella comune C:\Program Files\Common Files\VST3 (tutte le DAW la controllano);
; - README, LEGGIMI, LICENSE e l'installer di FCP Factory in C:\Program Files\FCP DESY, con il disinstallatore;
; - alla fine propone FCP Factory (niente domanda nelle installazioni silenziose).
; makensis -DVERSION=1.0.1 -DSRC=<cartella con FCP DESY.vst3, i txt e FCP-Factory-win-setup.exe> -DOUT=<setup.exe> desy-setup.nsi
Unicode true
SetCompressor /SOLID lzma
!include "MUI2.nsh"
!include "x64.nsh"
Name "FCP DESY ${VERSION}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES64\FCP DESY"
RequestExecutionLevel admin
BrandingText "Feliciano Chiriaco Plugins"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "FCP DESY"
VIAddVersionKey "CompanyName" "Feliciano Chiriaco Plugins"
VIAddVersionKey "FileDescription" "FCP DESY setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "(c) 2026 Feliciano Chiriaco Plugins - AGPL-3.0-only"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_LICENSE "${SRC}\README - License and privacy.txt"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Italian"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "FCP DESY needs 64-bit Windows 10 or 11. / FCP DESY richiede Windows 10 o 11 a 64 bit."
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd

Section "FCP DESY"
  SetShellVarContext all
  SetOutPath "$INSTDIR"
  File "${SRC}\README - License and privacy.txt"
  File "${SRC}\LEGGIMI - Licenza e privacy.txt"
  File "${SRC}\LICENSE.txt"
  File "${SRC}\FCP-Factory-win-setup.exe"
  CreateDirectory "$COMMONFILES64\VST3"
  RMDir /r "$COMMONFILES64\VST3\FCP DESY.vst3"
  ; fino alla 1.0.0 il plugin si chiamava FCP SISSY (stessi codici VST3): si toglie, se no le DAW vedono due plugin uguali
  RMDir /r "$COMMONFILES64\VST3\FCP SISSY.vst3"
  Delete "$PROGRAMFILES64\FCP SISSY\README - License and privacy.txt"
  Delete "$PROGRAMFILES64\FCP SISSY\LEGGIMI - Licenza e privacy.txt"
  Delete "$PROGRAMFILES64\FCP SISSY\LICENSE.txt"
  Delete "$PROGRAMFILES64\FCP SISSY\FCP-Factory-win-setup.exe"
  Delete "$PROGRAMFILES64\FCP SISSY\Uninstall FCP SISSY.exe"
  RMDir "$PROGRAMFILES64\FCP SISSY"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP SISSY"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${SRC}\FCP DESY.vst3"
  WriteUninstaller "$INSTDIR\Uninstall FCP DESY.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "DisplayName" "FCP DESY"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "Publisher" "Feliciano Chiriaco Plugins"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "URLInfoAbout" "https://felicianochiriaco.it/software-desy.html"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "UninstallString" '"$INSTDIR\Uninstall FCP DESY.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY" "NoRepair" 1
  IfSilent done
  MessageBox MB_YESNO|MB_ICONQUESTION "Install FCP Factory too? It is the free app to download and update all FCP software, manuals, patches and tutorials.$\r$\n$\r$\nInstallare anche FCP Factory? È l'app gratuita per scaricare e aggiornare tutti i software FCP, i manuali, le patch e i tutorial." IDNO done
  Exec '"$INSTDIR\FCP-Factory-win-setup.exe"'
  done:
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  SetRegView 64
  RMDir /r "$COMMONFILES64\VST3\FCP DESY.vst3"
  Delete "$INSTDIR\README - License and privacy.txt"
  Delete "$INSTDIR\LEGGIMI - Licenza e privacy.txt"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\FCP-Factory-win-setup.exe"
  Delete "$INSTDIR\Uninstall FCP DESY.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FCP DESY"
SectionEnd
