; Prototype installer; build from the directory containing the CMake install tree.
Unicode true
!include "WinVer.nsh"
!include "x64.nsh"

!ifndef NUMERIC_VERSION
!define NUMERIC_VERSION "0.0.0.0"
!endif
VIProductVersion "${NUMERIC_VERSION}"
VIAddVersionKey /LANG=1033 "ProductName" "Speedball"
VIAddVersionKey /LANG=1033 "FileDescription" "Speedball installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${NUMERIC_VERSION}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${BUILD_LABEL}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "Speedball contributors"
Name "Speedball ${BUILD_LABEL}"
OutFile "Speedball-${BUILD_LABEL}-windows-x64.exe"
InstallDir "$PROGRAMFILES64\Speedball"
RequestExecutionLevel admin
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Speedball"

Function .onInit
    ${IfNot} ${RunningX64}
    ${OrIfNot} ${AtLeastWin10}
        MessageBox MB_ICONSTOP "Speedball requires 64-bit Windows 10 or later." /SD IDOK
        SetErrorLevel 1
        Quit
    ${EndIf}
    ; This prototype uses one fixed machine-wide directory, including in silent mode.
    StrCpy $INSTDIR "$PROGRAMFILES64\Speedball"
FunctionEnd

Section "Install"
    SetRegView 64
    SetShellVarContext all
    SetOutPath "$INSTDIR\bin"
    File /r "stage\bin\*"
    SetOutPath "$INSTDIR"
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    CreateShortCut "$SMPROGRAMS\Speedball.lnk" "$INSTDIR\bin\speedball.exe"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "Speedball"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${BUILD_LABEL}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd

Section "Uninstall"
    SetRegView 64
    SetShellVarContext all
    StrCpy $INSTDIR "$PROGRAMFILES64\Speedball"
    Delete "$SMPROGRAMS\Speedball.lnk"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    !include "owned-payload.nsh"
    RMDir "$INSTDIR\bin"
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"
SectionEnd
