; SPDX-License-Identifier: GPL-2.0-or-later
Unicode True
!include "MUI2.nsh"
!include "nsDialogs.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\FollowCam"
!define PLUGIN "dist\followcam"
Name "FollowCam 1.0"
Caption "FollowCam 1.0 Setup"
BrandingText "FollowCam by SyedLord   /   OBS Studio   •   Windows x64"
VIProductVersion "1.0.0.0"
VIAddVersionKey "CompanyName" "SyedLord"
VIAddVersionKey "ProductName" "FollowCam"
VIAddVersionKey "ProductVersion" "1.0.0"
VIAddVersionKey "FileVersion" "1.0.0"
VIAddVersionKey "FileDescription" "FollowCam Setup for OBS Studio"
VIAddVersionKey "LegalCopyright" "SyedLord and FollowCam contributors • GPL-2.0-or-later"
!ifdef TEST_BUILD
  !echo "Test in ${__FILEDIR__}\build\Sandbox"
  OutFile "build\Setup-Test.exe"
  RequestExecutionLevel user
!else
  OutFile "Setup\FollowCam-Setup-v1.0.exe"
  RequestExecutionLevel admin
!endif
SetCompressor /SOLID lzma
ShowInstDetails nevershow
Var CameraPath
Var ObsRoot
Var Edit
Var Dialog
Var Verdict
Var Upgrade
Var Mutex
Var ErrorText
!define MUI_ICON "assets\followcam.ico"
!define MUI_UNICON "assets\followcam.ico"
!define MUI_ABORTWARNING
Page custom Intro Validate
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "FollowCam is ready"
!define MUI_FINISHPAGE_TEXT "Open OBS Studio and choose Docks → FollowCam.$\r$\n$\r$\nSelect your camera and click Add FollowCam. Existing filters are recognized automatically.$\r$\n$\r$\nPrefer the standard controls? Right-click your camera and choose Filters → Effect Filters → FollowCam - Face Tracking.$\r$\n$\r$\nStart with the phone at 1x and FollowCam at 2x."
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

!macro InitPaths
  SetRegView 64
  SetShellVarContext all
  !ifdef TEST_BUILD
    StrCpy $INSTDIR "${__FILEDIR__}\build\Sandbox\App"
    StrCpy $CameraPath "${__FILEDIR__}\build\Sandbox\plugins\followcam"
  !else
    StrCpy $INSTDIR "$PROGRAMFILES64\FollowCam"
    StrCpy $CameraPath "$APPDATA\obs-studio\plugins\followcam"
  !endif
  System::Call 'kernel32::CreateMutexW(p 0,i 0,w "Local\FollowCamSetupV1")p .s ?e'
  Pop $0
  Pop $Mutex
  ${If} $0 = 183
    MessageBox MB_ICONSTOP "Another FollowCam installer is running." /SD IDOK
    Abort
  ${EndIf}
!macroend

; Query process names without interrupting OBS or invoking command shells.
!macro WaitForOBS PREFIX
Function ${PREFIX}WaitForOBS
  again:
    System::Call 'kernel32::CreateToolhelp32Snapshot(i 2,i 0)p .r0'
    StrCmp $0 -1 blocked
    System::Alloc 556
    Pop $1
    System::Call '*$1(i 556)'
    System::Call 'kernel32::Process32FirstW(p r0,p r1)i .r2'
    StrCmp $2 0 failed
  loop:
    System::Call '*$1(i,i,i,i,i,i,i,i,i,&w260 .r3)'
    StrCmp $3 "obs64.exe" failed
    System::Call 'kernel32::Process32NextW(p r0,p r1)i .r2'
    StrCmp $2 0 done loop
  failed:
    System::Free $1
    System::Call 'kernel32::CloseHandle(p r0)'
  blocked:
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "Close OBS Studio completely, including its tray icon, then click Retry. FollowCam will never close a live session for you." /SD IDCANCEL IDRETRY again
    SetErrorLevel 12
    Quit
  done:
    System::Free $1
    System::Call 'kernel32::CloseHandle(p r0)'
FunctionEnd
!macroend
!insertmacro WaitForOBS ""
!insertmacro WaitForOBS "un."

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "FollowCam requires 64-bit Windows." /SD IDOK
    Abort
  ${EndIf}
  !insertmacro InitPaths
  ReadRegStr $ObsRoot HKLM "SOFTWARE\OBS Studio" ""
  StrCmp $ObsRoot "" 0 +2
    StrCpy $ObsRoot "$PROGRAMFILES64\obs-studio"
  StrCpy $Upgrade "Install the dock and camera filter for all users."
  IfFileExists "$CameraPath\bin\64bit\followcam.dll" 0 +2
    StrCpy $Upgrade "Update FollowCam and keep your existing filter settings."
FunctionEnd

Function un.onInit
  !insertmacro InitPaths
FunctionEnd

Function CheckVersion
  StrCpy $ErrorText "Choose the OBS Studio folder that contains bin\64bit\obs64.exe."
  IfFileExists "$ObsRoot\bin\64bit\obs64.exe" 0 invalid
  StrCpy $ErrorText "This build needs OBS Studio 33 x64 with Qt 6.11 or newer in the Qt 6 series."
  ClearErrors
  GetDLLVersion "$ObsRoot\bin\64bit\obs.dll" $0 $1
  IfErrors invalid
  IntOp $0 $0 >> 16
  StrCmp $0 33 0 invalid
  GetDLLVersion "$ObsRoot\bin\64bit\Qt6Core.dll" $0 $1
  IfErrors invalid
  IntOp $1 $0 >> 16
  StrCmp $1 6 0 invalid
  IntOp $0 $0 & 0xFFFF
  IntCmp $0 11 +1 invalid +1
  IfFileExists "$ObsRoot\bin\64bit\obs-frontend-api.dll" 0 invalid
  IfFileExists "$ObsRoot\bin\64bit\Qt6Widgets.dll" 0 invalid
  StrCpy $ErrorText "Portable OBS is not supported. Choose a standard desktop installation."
  IfFileExists "$ObsRoot\portable_mode.txt" invalid
  IfFileExists "$ObsRoot\portable_mode" invalid
  StrCpy $ErrorText "Install Microsoft Visual C++ x64 Redistributable before continuing. See https://aka.ms/vc14/vc_redist.x64.exe"
  IfFileExists "$WINDIR\Sysnative\vcruntime140_1.dll" +2
  IfFileExists "$ObsRoot\bin\64bit\vcruntime140_1.dll" 0 invalid
  StrCpy $ErrorText ""
  invalid:
FunctionEnd

Function Info
  ${NSD_GetText} $Edit $ObsRoot
  Call CheckVersion
  ${If} $ErrorText == ""
    SetCtlColors $Verdict 08785F transparent
    ${NSD_SetText} $Verdict "Ready   •   OBS Studio 33 x64 detected"
  ${Else}
    SetCtlColors $Verdict A44914 transparent
    ${NSD_SetText} $Verdict "$ErrorText"
  ${EndIf}
FunctionEnd

Function BrowseOBS
  nsDialogs::SelectFolderDialog "Select the OBS Studio installation folder" "$ObsRoot"
  Pop $0
  StrCmp $0 "error" done
  ${NSD_SetText} $Edit "$0"
  Call Info
  done:
FunctionEnd

Function Intro
  !insertmacro MUI_HEADER_TEXT "FollowCam 1.0" "Face tracking and locked zoom for OBS Studio"
  nsDialogs::Create 1018
  Pop $Dialog
  ${NSD_CreateLabel} 0 2u 100% 15u "$Upgrade"
  Pop $0
  ${NSD_CreateLabel} 0 21u 100% 12u "OBS Studio installation folder"
  Pop $0
  ${NSD_CreateText} 0 36u 77% 14u "$ObsRoot"
  Pop $Edit
  ${NSD_CreateButton} 79% 35u 21% 16u "Browse..."
  Pop $0
  ${NSD_OnClick} $0 BrowseOBS
  ${NSD_CreateLabel} 0 57u 100% 29u ""
  Pop $Verdict
  ${NSD_OnChange} $Edit Info
  Call Info
  ${NSD_CreateLabel} 0 90u 100% 24u "Local face detection   •   No account or AI download needed$\r$\nIncludes the setup guide, source code and licenses."
  Pop $0
  ${NSD_CreateLabel} 0 119u 100% 23u "Close OBS before installing. Your scenes, camera feeds and streaming settings stay unchanged."
  Pop $0
  GetDlgItem $0 $HWNDPARENT 1
  SendMessage $0 ${WM_SETTEXT} 0 "STR:Install"
  nsDialogs::Show
FunctionEnd

Function Validate
  Call Info
  StrCmp $ErrorText "" ok
  MessageBox MB_ICONSTOP "$ErrorText" /SD IDOK
  Abort
  ok:
FunctionEnd

!macro FileSet ACTION
  !insertmacro ${ACTION} "bin\64bit" "followcam.dll"
  !insertmacro ${ACTION} "data" "followcam-ort.dll"
  !insertmacro ${ACTION} "data" "yunet.onnx"
  !insertmacro ${ACTION} "data" "COPYING"
  !insertmacro ${ACTION} "data" "ThirdPartyNotices.txt"
  !insertmacro ${ACTION} "data" "ORT-LICENSE.txt"
  !insertmacro ${ACTION} "data" "YuNet-LICENSE.txt"
!macroend
!macro Backup SUB NAME
  IfFileExists "$CameraPath\${SUB}\${NAME}" 0 +3
  CopyFiles /SILENT /FILESONLY "$CameraPath\${SUB}\${NAME}" "$PLUGINSDIR\backup"
  IfErrors backupFailed
!macroend
!macro Deploy SUB NAME
  SetOutPath "$CameraPath\${SUB}"
  IfErrors failed
  File "${PLUGIN}\${SUB}\${NAME}"
  IfErrors failed
!macroend
!macro Restore SUB NAME
  IfFileExists "$PLUGINSDIR\backup\${NAME}" 0 +3
  CopyFiles /SILENT /FILESONLY "$PLUGINSDIR\backup\${NAME}" "$CameraPath\${SUB}"
  Goto +2
  Delete "$CameraPath\${SUB}\${NAME}"
!macroend
!macro Remove SUB NAME
  Delete "$CameraPath\${SUB}\${NAME}"
!macroend
!macro CheckDir DIR
  System::Call 'kernel32::GetFileAttributesW(w "${DIR}")i .r0'
  ${If} $0 != -1
    IntOp $0 $0 & 1024
    ${If} $0 != 0
      MessageBox MB_ICONSTOP "Cannot use a redirected folder. Check ${DIR}" /SD IDOK
      Abort
    ${EndIf}
  ${EndIf}
!macroend
!macro CheckPaths
  !ifndef TEST_BUILD
    !insertmacro CheckDir "$APPDATA\obs-studio"
    !insertmacro CheckDir "$APPDATA\obs-studio\plugins"
  !endif
  !insertmacro CheckDir "$CameraPath"
  !insertmacro CheckDir "$CameraPath\bin"
  !insertmacro CheckDir "$CameraPath\bin\64bit"
  !insertmacro CheckDir "$CameraPath\data"
  !insertmacro CheckDir "$INSTDIR"
  !insertmacro CheckDir "$INSTDIR\source"
!macroend

Section
  Call CheckVersion
  ${If} $ErrorText != ""
    MessageBox MB_ICONSTOP "$ErrorText" /SD IDOK
    Abort
  ${EndIf}
  Call WaitForOBS
  !insertmacro CheckPaths
  InitPluginsDir
  ClearErrors
  CreateDirectory "$PLUGINSDIR\backup"
  IfErrors backupFailed
  !insertmacro FileSet Backup
  SetOverwrite on
  !insertmacro FileSet Deploy
  SetOutPath "$INSTDIR"
  File "FollowCam-1.0-Guide.html"
  SetOutPath "$INSTDIR\source"
  File "followcam.cpp" "detector.hpp" "dock.cpp" "docktest.cpp" "test.cpp" "integration.cpp"
  File "build.cmd" "verify.cmd" "resize.py" "installer.nsi" "SOURCE-1.0.txt" "BUILD.txt" "FollowCam-1.0-Guide.html"
  File "deps\obs-studio-33.0.3\COPYING"
  SetOutPath "$INSTDIR\source\assets"
  File "assets\followcam.ico"
  IfErrors failed
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  IfErrors failed
  !ifndef TEST_BUILD
    WriteRegStr HKLM "${ARP}" "DisplayName" "FollowCam for OBS Studio"
    WriteRegStr HKLM "${ARP}" "Publisher" "SyedLord"
    WriteRegStr HKLM "${ARP}" "URLInfoAbout" "https://github.com/SyedLord/FollowCam"
    WriteRegStr HKLM "${ARP}" "HelpLink" "https://github.com/SyedLord/FollowCam/issues"
    WriteRegStr HKLM "${ARP}" "DisplayVersion" "1.0.0"
    WriteRegStr HKLM "${ARP}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKLM "${ARP}" "DisplayIcon" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "${ARP}" "NoModify" 1
    WriteRegDWORD HKLM "${ARP}" "NoRepair" 1
    IfErrors failed
  !endif
  Goto success
  failed:
    !insertmacro FileSet Restore
  backupFailed:
    MessageBox MB_ICONSTOP "Installation failed. Close OBS, check folder permissions and retry." /SD IDOK
    SetErrorLevel 2
    Abort
  success:
SectionEnd

Section "Uninstall"
  Call un.WaitForOBS
  !insertmacro CheckPaths
  !insertmacro FileSet Remove
  IfFileExists "$CameraPath\bin\64bit\followcam.dll" 0 +3
    MessageBox MB_ICONSTOP "Could not remove the FollowCam filter. Close OBS and try again." /SD IDOK
    Abort
  RMDir "$CameraPath\bin\64bit"
  RMDir "$CameraPath\bin"
  RMDir "$CameraPath\data"
  RMDir "$CameraPath"
  Delete "$INSTDIR\FollowCam-1.0-Guide.html"
  Delete "$INSTDIR\source\followcam.cpp"
  Delete "$INSTDIR\source\detector.hpp"
  Delete "$INSTDIR\source\dock.cpp"
  Delete "$INSTDIR\source\docktest.cpp"
  Delete "$INSTDIR\source\test.cpp"
  Delete "$INSTDIR\source\integration.cpp"
  Delete "$INSTDIR\source\build.cmd"
  Delete "$INSTDIR\source\verify.cmd"
  Delete "$INSTDIR\source\resize.py"
  Delete "$INSTDIR\source\installer.nsi"
  Delete "$INSTDIR\source\SOURCE-1.0.txt"
  Delete "$INSTDIR\source\BUILD.txt"
  Delete "$INSTDIR\source\FollowCam-1.0-Guide.html"
  Delete "$INSTDIR\source\COPYING"
  Delete "$INSTDIR\source\assets\followcam.ico"
  RMDir "$INSTDIR\source\assets"
  RMDir "$INSTDIR\source"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  !ifndef TEST_BUILD
    DeleteRegKey HKLM "${ARP}"
  !endif
SectionEnd



