; ==============================================================================
; MeMiPlayer Windows NSIS Installer Script
; ==============================================================================

!include "MUI2.nsh"

!ifndef APP_VERSION
  !define APP_VERSION "1.0.1-dev"
!endif
!ifndef DIST_DIR
  !define DIST_DIR "dist\windows-staged"
!endif
!ifndef OUT_FILE
  !define OUT_FILE "dist\MeMiPlayer_${APP_VERSION}_win64-setup.exe"
!endif

Name "MeMiPlayer ${APP_VERSION}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\MeMiPlayer"
InstallDirRegKey HKLM "Software\MeMiPlayer" "Install_Dir"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"

Section "MeMiPlayer (Required)" SEC_MAIN
  SectionIn RO
  SetOutPath "$INSTDIR"

  File /r "${DIST_DIR}\*.*"
  File "LICENSE"
  File "NOTICE"

  WriteRegStr HKLM "Software\MeMiPlayer" "Install_Dir" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeMiPlayer" "DisplayName" "MeMiPlayer"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeMiPlayer" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeMiPlayer" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeMiPlayer" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeMiPlayer" "NoRepair" 1
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  CreateDirectory "$SMPROGRAMS\MeMiPlayer"
  CreateShortcut "$SMPROGRAMS\MeMiPlayer\MeMiPlayer.lnk" "$INSTDIR\memiplayer.exe"
  CreateShortcut "$SMPROGRAMS\MeMiPlayer\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\MeMiPlayer.lnk" "$INSTDIR\memiplayer.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\MeMiPlayer.lnk"
  Delete "$SMPROGRAMS\MeMiPlayer\MeMiPlayer.lnk"
  Delete "$SMPROGRAMS\MeMiPlayer\Uninstall.lnk"
  RMDir "$SMPROGRAMS\MeMiPlayer"

  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeMiPlayer"
  DeleteRegKey HKLM "Software\MeMiPlayer"
SectionEnd
