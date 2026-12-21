Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "WordFunc.nsh"
Var OldVersion
Var OldSuffix
Var RemovePrevious
Var CLAPDir
Var VSTDir
Var OldVSTDir
Name "Surco"
OutFile "..\dist\Surco-${VERSION}-Windows-x64-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Surco"
RequestExecutionLevel user
SetCompressor /SOLID lzma
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Surco"
VIAddVersionKey "FileDescription" "Surco scrapers instrument setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Surco contributors"
!define UninstallKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\SurcoScrapers"
!insertmacro MUI_PAGE_WELCOME
!define MUI_PAGE_HEADER_TEXT "Choose the VST3 folder"
!define MUI_PAGE_HEADER_SUBTEXT "Install Surco and Surco Multi for your DAW."
!define MUI_DIRECTORYPAGE_VARIABLE $VSTDir
!define MUI_DIRECTORYPAGE_TEXT_TOP "Choose a writable folder your DAW scans for VST3 plug-ins. The default folder is for your Windows account. CLAP plug-ins go in $LOCALAPPDATA\Programs\Common\CLAP. The standalone app will be installed separately."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "VST3 plug-in folder"
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckVSTDir
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Surco.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
  StrCpy $CLAPDir "$LOCALAPPDATA\Programs\Common\CLAP"
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Surco requires 64-bit Windows."
    Abort
  ${EndIf}
  ReadRegStr $OldVSTDir HKCU "${UninstallKey}" "VST3Dir"
  StrCpy $RemovePrevious "0"
  ReadRegStr $OldVersion HKCU "${UninstallKey}" "DisplayVersion"
  ReadRegStr $0 HKCU "${UninstallKey}" "VersionedVST3"
  StrCpy $OldSuffix ""
  ${If} $0 == "1"
    StrCpy $OldSuffix "-$OldVersion"
  ${EndIf}
  StrCpy $VSTDir "$OldVSTDir"
  ${If} $VSTDir == ""
    StrCpy $VSTDir "$LOCALAPPDATA\Programs\Common\VST3"
  ${EndIf}
  ${GetParameters} $0
  ${GetOptions} $0 "/VST3DIR=" $1
  ${IfNot} ${Errors}
    StrCpy $VSTDir "$1"
  ${EndIf}
  ClearErrors
  ${GetOptions} $0 "/REMOVEPREVIOUS" $1
  ${IfNot} ${Errors}
    StrCpy $RemovePrevious "1"
  ${EndIf}
  ClearErrors
FunctionEnd

Function CheckVSTDir
  ClearErrors
  CreateDirectory "$VSTDir"
  GetTempFileName $0 "$VSTDir"
  ${If} ${Errors}
    MessageBox MB_ICONSTOP "Choose a VST3 folder you have permission to write to." /SD IDOK
    SetErrorLevel 1
    Abort
  ${EndIf}
  Delete "$0"
  GetFullPathName $VSTDir "$VSTDir"
  SetErrorLevel 0
FunctionEnd

!macro RemovePlugin DIR NAME
  Delete "${DIR}\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
  RMDir "${DIR}\${NAME}.vst3\Contents\x86_64-win"
  RMDir "${DIR}\${NAME}.vst3\Contents"
  RMDir "${DIR}\${NAME}.vst3"
!macroend

Section "Install"
  SetOutPath "$CLAPDir"
  File "..\bin\windows\Surco-${VERSION}.clap"
  File "..\bin\windows\SurcoMulti-${VERSION}.clap"
  WriteRegStr HKCU "${UninstallKey}" "CLAPDir" "$CLAPDir"
  Call CheckVSTDir
  ${If} $OldVersion != ""
  ${AndIf} $OldVSTDir != ""
    ${VersionCompare} "$OldVersion" "${VERSION}" $2
    ${If} $2 == 2
      IfSilent +3
      MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "Remove the previous Surco $OldVersion VST3 pair after updating? Existing projects may need it. Choose No to keep both versions." IDNO +2
      StrCpy $RemovePrevious "1"
    ${Else}
      StrCpy $RemovePrevious "0"
    ${EndIf}
  ${Else}
    StrCpy $RemovePrevious "0"
  ${EndIf}
  ClearErrors
  SetOutPath "$VSTDir\Surco-${VERSION}.vst3\Contents\x86_64-win"
  File "..\bin\windows\Surco-${VERSION}.vst3\Contents\x86_64-win\Surco-${VERSION}.vst3"
  SetOutPath "$VSTDir\SurcoMulti-${VERSION}.vst3\Contents\x86_64-win"
  File "..\bin\windows\SurcoMulti-${VERSION}.vst3\Contents\x86_64-win\SurcoMulti-${VERSION}.vst3"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File "..\Source\standalone\out\Surco.exe"
  File "${SDL_DLL}"
  File "..\Source\standalone\out\Surco.app\Contents\Resources\Notices.txt"
  File "..\Source\standalone\PLAY.txt"
  ${If} ${Errors}
    SetErrorLevel 1
    Abort
  ${EndIf}
  WriteRegStr HKCU "${UninstallKey}" "VST3Dir" "$VSTDir"
  WriteRegStr HKCU "${UninstallKey}" "VersionedVST3" "1"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Surco.lnk" "$INSTDIR\Surco.exe"
  WriteRegStr HKCU "${UninstallKey}" "DisplayName" "Surco Scrapers"
  WriteRegStr HKCU "${UninstallKey}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UninstallKey}" "DisplayIcon" "$INSTDIR\Surco.exe"
  WriteRegStr HKCU "${UninstallKey}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKCU "${UninstallKey}" "NoModify" 1
  WriteRegDWORD HKCU "${UninstallKey}" "NoRepair" 1
  ${If} $OldVersion == "${VERSION}"
  ${AndIf} $OldVSTDir != "$VSTDir"
  ${AndIf} $OldVSTDir != ""
    StrCpy $RemovePrevious "1"
  ${EndIf}
  ${If} $RemovePrevious == "1"
    !insertmacro RemovePlugin "$OldVSTDir" "Surco$OldSuffix"
    !insertmacro RemovePlugin "$OldVSTDir" "SurcoMulti$OldSuffix"
  ${EndIf}
SectionEnd
Section "Uninstall"
  ReadRegStr $CLAPDir HKCU "${UninstallKey}" "CLAPDir"
  ${If} $CLAPDir != ""
    Delete "$CLAPDir\Surco-${VERSION}.clap"
    Delete "$CLAPDir\SurcoMulti-${VERSION}.clap"
  ${EndIf}
  ReadRegStr $VSTDir HKCU "${UninstallKey}" "VST3Dir"
  ${If} $VSTDir != ""
    !insertmacro RemovePlugin "$VSTDir" "Surco-${VERSION}"
    !insertmacro RemovePlugin "$VSTDir" "SurcoMulti-${VERSION}"
  ${EndIf}
  SetShellVarContext current
  Delete "$SMPROGRAMS\Surco.lnk"
  Delete "$INSTDIR\Surco.exe"
  Delete "$INSTDIR\SDL2.dll"
  Delete "$INSTDIR\PLAY.txt"
  Delete "$INSTDIR\Notices.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${UninstallKey}"
SectionEnd
