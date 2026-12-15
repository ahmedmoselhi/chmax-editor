# The release workflow passes /DVERSION=<version>; keep a fallback for local builds.
!ifdef VERSION
  !define APP_VERSION "${VERSION}"
!else
  !define APP_VERSION "1.0.4"
!endif

Name "CHMax Editor ${APP_VERSION}"
Caption "CHMax Editor Setup"
UninstallCaption "Uninstall CHMax Editor"
OutFile "dist\CHMaxEditor-Setup-${APP_VERSION}-x64.exe"
Icon "cpp\assets\chmax.ico"
InstallDir "$PROGRAMFILES64\CHMax Editor"
RequestExecutionLevel admin
# Non-solid LZMA and no forced CRC pre-check: /SOLID plus CRCCheck force made
# the setup decompress and CRC-scan the whole multi-hundred-MB Qt payload
# before showing its first page, causing a long delay after clicking it.
# Per-file CRCs are still verified during extraction (the default).
SetCompressor lzma
BrandingText "CHMax Editor"

!include "LogicLib.nsh"
!include "WinMessages.nsh"
!include "x64.nsh"

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "CHMax Editor"
VIAddVersionKey /LANG=1033 "ProductVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=1033 "FileVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=1033 "FileDescription" "CHMax Editor setup"
VIAddVersionKey /LANG=1033 "CompanyName" "CHMax"
VIAddVersionKey /LANG=1033 "OriginalFilename" "CHMaxEditor-Setup-${APP_VERSION}-x64.exe"

# Built-in pages keep the release build independent of optional MUI includes.
Page directory
Page components
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles
ShowInstDetails hide
ShowUninstDetails hide

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "This installer requires 64-bit Windows."
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all
    ReadRegStr $0 HKLM "Software\CHMaxEditor" "InstallDir"
    StrCmp $0 "" 0 useSavedDir

    # Migrate a custom path from earlier installers that only saved an
    # UninstallString instead of the install directory.
    ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "UninstallString"
    StrCmp $0 "" 0 parseOldInstallDir
    SetRegView 32
    ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "UninstallString"
    SetRegView 64
    StrCmp $0 "" onInitDone
parseOldInstallDir:
    StrCpy $1 $0 1
    StrCmp $1 '"' 0 onInitDone
    StrLen $1 $0
    IntOp $1 $1 - 2
    StrCpy $2 $0 $1 1
    GetFullPathName $0 "$2\.."
    IfFileExists "$0\chmax-editor.exe" 0 onInitDone
useSavedDir:
    StrCpy $INSTDIR $0
onInitDone:
FunctionEnd

Function .onInstSuccess
    IfSilent done
    MessageBox MB_YESNO|MB_ICONQUESTION "CHMax Editor was installed successfully.$\r$\nLaunch it now?" IDNO done
    ExecShell "" "$INSTDIR\chmax-editor.exe"
done:
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "CHMax Editor" Main
    SectionIn RO
    # Remove the flat Start menu link made by earlier versions before creating
    # the grouped shortcuts below.
    SetShellVarContext current
    Delete "$SMPROGRAMS\CHMax Editor.lnk"
    Delete "$DESKTOP\CHMax Editor.lnk"
    SetShellVarContext all

    SetOutPath "$INSTDIR"
    File /r "dist\portable\*"
    WriteUninstaller "$INSTDIR\CHMaxEditor-Uninstaller.exe"

    CreateDirectory "$SMPROGRAMS\CHMax Editor"
    CreateShortCut "$SMPROGRAMS\CHMax Editor\CHMax Editor.lnk" "$INSTDIR\chmax-editor.exe" "" "$INSTDIR\chmax-editor.exe" 0 SW_SHOWNORMAL
    CreateShortCut "$SMPROGRAMS\CHMax Editor\Uninstall CHMax Editor.lnk" "$INSTDIR\CHMaxEditor-Uninstaller.exe" "" "$INSTDIR\CHMaxEditor-Uninstaller.exe" 0 SW_SHOWNORMAL

    WriteRegStr HKLM "Software\CHMaxEditor" "InstallDir" "$INSTDIR"

    # Standard Add/Remove Programs metadata for a clear install and uninstall entry.
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "DisplayName" "CHMax Editor"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "DisplayVersion" "${APP_VERSION}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "Publisher" "CHMax"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "DisplayIcon" '"$INSTDIR\chmax-editor.exe"'
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "UninstallString" '"$INSTDIR\CHMaxEditor-Uninstaller.exe"'
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "QuietUninstallString" '"$INSTDIR\CHMaxEditor-Uninstaller.exe" /S'
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "URLInfoAbout" "https://github.com/ahmedmoselhi/chmax-editor"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor" "NoRepair" 1

    # Previous NSIS builds could have registered the app in the 32-bit view.
    SetRegView 32
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor"
    SetRegView 64
SectionEnd

Section /o "Desktop shortcut" DesktopShortcut
    CreateShortCut "$DESKTOP\CHMax Editor.lnk" "$INSTDIR\chmax-editor.exe" "" "$INSTDIR\chmax-editor.exe" 0 SW_SHOWNORMAL
SectionEnd

Section /o "Add an Open with CHMax Editor menu for .chl files" ChlContextMenu
    # Add a context-menu verb without replacing the user's default .chl app.
    WriteRegStr HKLM "Software\Classes\SystemFileAssociations\.chl\shell\CHMaxEditor" "" "Open with CHMax Editor"
    WriteRegStr HKLM "Software\Classes\SystemFileAssociations\.chl\shell\CHMaxEditor" "Icon" "$INSTDIR\chmax-editor.exe,0"
    WriteRegStr HKLM "Software\Classes\SystemFileAssociations\.chl\shell\CHMaxEditor\command" "" '"$INSTDIR\chmax-editor.exe" "%1"'
    SendMessage ${HWND_BROADCAST} ${WM_SETTINGCHANGE} 0 "STR:Software\Classes" /TIMEOUT=5000
SectionEnd

Section "Uninstall"
    SetRegView 64

    SetShellVarContext current
    Delete "$DESKTOP\CHMax Editor.lnk"
    Delete "$SMPROGRAMS\CHMax Editor.lnk"
    SetShellVarContext all

    Delete "$DESKTOP\CHMax Editor.lnk"
    Delete "$SMPROGRAMS\CHMax Editor\CHMax Editor.lnk"
    Delete "$SMPROGRAMS\CHMax Editor\Uninstall CHMax Editor.lnk"
    RMDir "$SMPROGRAMS\CHMax Editor"

    DeleteRegKey HKLM "Software\Classes\SystemFileAssociations\.chl\shell\CHMaxEditor"
    SetRegView 32
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor"
    SetRegView 64
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CHMaxEditor"
    DeleteRegKey HKLM "Software\CHMaxEditor"

    Delete "$INSTDIR\CHMaxEditor-Uninstaller.exe"
    RMDir /r "$INSTDIR"
    SendMessage ${HWND_BROADCAST} ${WM_SETTINGCHANGE} 0 "STR:Software\Classes" /TIMEOUT=5000
SectionEnd
