Name "CHMax Editor"
OutFile "dist\CHMaxEditor-Setup-1.0.0-x64.exe"
InstallDir "$PROGRAMFILES64\CHMax Editor"
RequestExecutionLevel admin

Section "Main"
    SetOutPath "$INSTDIR"
    File /r "dist\portable\*"
    WriteUninstaller "$INSTDIR\CHMaxEditor-Uninstaller.exe"
SectionEnd

Section Uninstall
    Delete "$INSTDIR\CHMaxEditor-Uninstaller.exe"
    RMDir /r "$INSTDIR"
SectionEnd
