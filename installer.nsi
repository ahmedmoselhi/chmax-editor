# Version comes from version.txt; the CI workflow passes /DVERSION=<value> to
# makensis.  Fallback to 1.0.1 when building standalone.
!ifdef VERSION
  !define APP_VERSION "${VERSION}"
!else
  !define APP_VERSION "1.0.1"
!endif

Name "CHMax Editor"
OutFile "dist\CHMaxEditor-Setup-${APP_VERSION}-x64.exe"
InstallDir "$PROGRAMFILES64\CHMax Editor"
RequestExecutionLevel admin

!define MUI_ABORTWARNING
!include "MUI2.nsi"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${Main} "Install the CHMax Editor program files."
!insertmacro MUI_DESCRIPTION_TEXT ${DesktopShortcut} "Create a CHMax Editor shortcut on the desktop."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Main" Main
    SetOutPath "$INSTDIR"
    File /r "dist\portable\*"
    WriteUninstaller "$INSTDIR\CHMaxEditor-Uninstaller.exe"

    # Start menu shortcut (always created)
    CreateShortCut "$SMPROGRAMS\CHMax Editor.lnk" "$INSTDIR\chmax-editor.exe" "" "$INSTDIR\chmax-editor.exe" 0

    # Register in Add/Remove Programs
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "DisplayName" "CHMax Editor"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "UninstallString" '"$INSTDIR\CHMaxEditor-Uninstaller.exe"'
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "DisplayIcon" "$INSTDIR\chmax-editor.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "Publisher" "CHMax"
SectionEnd

Section /o "Desktop Shortcut" DesktopShortcut
    CreateShortCut "$DESKTOP\CHMax Editor.lnk" "$INSTDIR\chmax-editor.exe" "" "$INSTDIR\chmax-editor.exe" 0
SectionEnd

Section Uninstall
    # Remove shortcuts (safe even if they were never created)
    Delete "$DESKTOP\CHMax Editor.lnk"
    Delete "$SMPROGRAMS\CHMax Editor.lnk"

    Delete "$INSTDIR\CHMaxEditor-Uninstaller.exe"
    RMDir /r "$INSTDIR"
    DeleteRegKey /ifempty HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor"
SectionEnd
