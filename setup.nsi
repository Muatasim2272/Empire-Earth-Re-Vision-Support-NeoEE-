; Empire Earth Re-Vision 3.5 - one-file installer (NSIS 3, Unicode)
; Build: makensis -DPKG=<path to the Empire-Earth-Re-Vision package folder> setup.nsi
;
; One run installs everything: it finds every copy of Empire Earth on the PC - the GOG / Gold game and
; NeoEE's copy (online play) - and installs Re-Vision into each one that is ticked (all of them by
; default), with the screen size of the monitor. It unpacks the package to a temporary folder and runs
; the same install script as "Install Re-Vision.bat" for each copy (backups, manifest, exe patch,
; settings). The maintenance scripts and an uninstaller stay in <game>\Empire-Earth-Re-Vision; Windows
; "Apps" lists "Empire Earth Re-Vision" (and "... (NeoEE)") with an Uninstall button.

Unicode true
ManifestDPIAware true
SetCompressor /SOLID lzma
SetCompressorDictSize 64
RequestExecutionLevel admin

!define VERSION "3.10.0"
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\EmpireEarthReVision"
!ifndef PKG
  !define PKG "..\pkg\Empire-Earth-Re-Vision"
!endif

Name "Empire Earth Re-Vision ${VERSION}"
OutFile "Re-Vision Setup.exe"
InstallDir "C:\GOG Games\Empire Earth"
BrandingText "Empire Earth Re-Vision ${VERSION}"
ShowInstDetails show
ShowUninstDetails show

VIProductVersion "3.10.0.0"
VIAddVersionKey "ProductName" "Empire Earth Re-Vision"
VIAddVersionKey "FileDescription" "Empire Earth Re-Vision ${VERSION} setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Empire Earth Re-Vision mod (not affiliated with Sierra, Activision or GOG)"

!include MUI2.nsh
!include nsDialogs.nsh
!include LogicLib.nsh
!include FileFunc.nsh
!include StrFunc.nsh
${StrStr}

!define MUI_ICON "ee2k.ico"
!define MUI_UNICON "ee2k.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "wizard.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "wizard.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_HEADERIMAGE_RIGHT
!define MUI_ABORTWARNING

Var Screen
Var Hud
Var HD
Var Dgv
Var RadScr0
Var RadScr1
Var RadScr2
Var RadScr3
Var RadHud0
Var RadHud1
Var RadHud2
Var ChkHD
Var ChkDgv
Var MonW
Var MonH
Var UnKey      ; 3.5: GOG / Gold and NeoEE each get their own entry in Windows Settings > Apps
Var UnName
Var GogDir     ; 3.5: every copy of the game Setup found, installed in one go
Var NeoDir
Var OtherDir
Var UseGog
Var UseNeo
Var AocGog     ; 3.9: The Art of Conquest next to the GOG / Gold game, and NeoEE's: the Re-Vision Renderer only
Var AocNeo
Var UseAoc
Var ChkAoc
Var ChkGog
Var ChkNeo
Var TxtOther
Var LastDir
Var RunDir     ; 3.5.1: the copy the finish page starts (the first one installed: GOG / Gold before NeoEE)
Var Done
Var Failed
Var FinText

!define MUI_WELCOMEPAGE_TITLE "Empire Earth Re-Vision ${VERSION}"
!define MUI_WELCOMEPAGE_TEXT "This installs Empire Earth Re-Vision in one go - into your GOG / Gold game and into NeoEE's copy for online play, whichever you have (The Art of Conquest gets the new graphics):$\r$\n$\r$\n\
  - New menus and HUD, sharp at 1440p and 4K$\r$\n\
  - Modern Direct3D 11 graphics: shadows, smooth edges, better water and weather$\r$\n\
  - A launcher, in-game settings (F12) and a report after every match$\r$\n$\r$\n\
  Everything it changes is backed up first, and Windows Settings > Apps can remove it again.$\r$\n$\r$\n\
  Close Empire Earth before you continue."
!insertmacro MUI_PAGE_WELCOME

Page custom OptionsShow OptionsLeave

!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TITLE "Empire Earth Re-Vision is installed"
!define MUI_FINISHPAGE_TEXT "$FinText"
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Open the Re-Vision launcher now"
!define MUI_FINISHPAGE_RUN_FUNCTION RunLauncher
!define MUI_FINISHPAGE_SHOWREADME "$RunDir\Empire-Earth-Re-Vision\README.txt"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Show the README"
!define MUI_FINISHPAGE_SHOWREADME_NOTCHECKED
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

; ------------------------------------------------------------------ finding the game
Function GameIn
  ; $R9 = a folder someone chose or the registry named; on return $R9 = the folder that holds
  ; "Empire Earth.exe" ("" if none). 3.5.1: GOG's Gold edition keeps the game one folder down
  ; (<folder>\Empire Earth\Empire Earth.exe, next to "Empire Earth - The Art of Conquest").
  ${If} $R9 == ""
    Return
  ${EndIf}
  StrCpy $R8 $R9 1 -1
  ${If} $R8 == "\"
    StrCpy $R9 $R9 -1
  ${EndIf}
  IfFileExists "$R9\Empire Earth.exe" 0 +2
    Return
  IfFileExists "$R9\Empire Earth\Empire Earth.exe" 0 +3
    StrCpy $R9 "$R9\Empire Earth"
    Return
  StrCpy $R9 ""
FunctionEnd

Function TryDir
  ; $R9 = candidate folder: the GOG / Gold game goes to $GogDir, NeoEE's copy (neoee.dll) to $NeoDir
  Call GameIn
  ${If} $R9 != ""
    IfFileExists "$R9\Empire Earth.exe" 0 done
    IfFileExists "$R9\neoee.dll" neo
      ${If} $GogDir == ""
        StrCpy $GogDir $R9
      ${EndIf}
      Goto done
    neo:
      ${If} $NeoDir == ""
        StrCpy $NeoDir $R9
      ${EndIf}
  ${EndIf}
  done:
FunctionEnd

Function FindGOG
  ; every GOG game entry: the one whose name has "Empire Earth" (not Empire Earth II / III)
  StrCpy $0 0
  ${Do}
    EnumRegKey $1 HKLM "SOFTWARE\GOG.com\Games" $0
    ${If} $1 == ""
      ${Break}
    ${EndIf}
    ReadRegStr $2 HKLM "SOFTWARE\GOG.com\Games\$1" "gameName"
    ${StrStr} $3 $2 "Empire Earth"
    ${If} $3 != ""
      ReadRegStr $R9 HKLM "SOFTWARE\GOG.com\Games\$1" "path"
      Call TryDir
    ${EndIf}
    IntOp $0 $0 + 1
  ${Loop}
FunctionEnd

Function FindNeoEE
  ; NeoEE's Setup (the Empire Earth Community setup, Inno Setup) lists itself under Uninstall as "NeoEE";
  ; the game is in its "Empire Earth" subfolder
  StrCpy $0 0
  ${Do}
    EnumRegKey $1 HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall" $0
    ${If} $1 == ""
      ${Break}
    ${EndIf}
    ReadRegStr $2 HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\$1" "DisplayName"
    ${StrStr} $3 $2 "NeoEE"
    ${If} $3 != ""
      ReadRegStr $4 HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\$1" "InstallLocation"
      ${If} $4 != ""
        StrCpy $R9 "$4\Empire Earth"
        Call TryDir
        StrCpy $R9 "$4"
        Call TryDir
      ${EndIf}
    ${EndIf}
    IntOp $0 $0 + 1
  ${Loop}
FunctionEnd

Function .onInit
  StrCpy $GogDir ""
  StrCpy $NeoDir ""
  StrCpy $OtherDir ""
  StrCpy $RunDir ""
  StrCpy $R9 "$EXEDIR"
  Call TryDir
  ${GetParent} "$EXEDIR" $R9
  Call TryDir
  SetRegView 32
  Call FindGOG
  Call FindNeoEE
  SetRegView 64
  Call FindGOG
  Call FindNeoEE
  SetRegView 32
  ReadRegStr $R9 HKLM "SOFTWARE\Sierra OnLine\Setup\EMPIREEARTH" "Directory"
  Call TryDir
  ReadRegStr $R9 HKLM "SOFTWARE\Sierra OnLine\Setup\EMPIREEARTH" "Path"
  Call TryDir
  SetRegView default
  StrCpy $R9 "C:\GOG Games\Empire Earth"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES32\GOG Galaxy\Games\Empire Earth"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES32\GOG.com\Empire Earth"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES32\Sierra\Empire Earth"
  Call TryDir
  StrCpy $R9 "D:\GOG Games\Empire Earth"
  Call TryDir
  StrCpy $R9 "C:\GOG Games\Empire Earth Gold"
  Call TryDir
  StrCpy $R9 "C:\GOG Games\Empire Earth Gold Edition"    ; 3.9.5: GOG's own folder name
  Call TryDir
  StrCpy $R9 "D:\GOG Games\Empire Earth Gold Edition"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES32\GOG Galaxy\Games\Empire Earth Gold Edition"
  Call TryDir
  StrCpy $R9 "D:\GOG Games\Empire Earth Gold"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES32\GOG Galaxy\Games\Empire Earth Gold"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES32\Neo Empire Earth\Empire Earth"
  Call TryDir
  StrCpy $R9 "$PROGRAMFILES64\Neo Empire Earth\Empire Earth"
  Call TryDir
  StrCpy $R9 "C:\Neo Empire Earth\Empire Earth"
  Call TryDir
  StrCpy $R9 "D:\Neo Empire Earth\Empire Earth"
  Call TryDir
  StrCpy $AocGog ""
  StrCpy $AocNeo ""
  StrCpy $R9 $GogDir
  Call FindAoc
  StrCpy $R9 $NeoDir
  Call FindAoc
  StrCpy $UseAoc 0
  ${If} $AocGog != ""
  ${OrIf} $AocNeo != ""
    StrCpy $UseAoc 1
  ${EndIf}
  StrCpy $UseGog 0
  StrCpy $UseNeo 0
  ${If} $GogDir != ""
    StrCpy $UseGog 1
  ${EndIf}
  ${If} $NeoDir != ""
    StrCpy $UseNeo 1
  ${EndIf}

  ; the monitor's own size picks the screen size
  System::Call "user32::GetSystemMetrics(i 0) i .r0"
  System::Call "user32::GetSystemMetrics(i 1) i .r1"
  StrCpy $MonW $0
  StrCpy $MonH $1
  StrCpy $Screen "2560x1440"
  ${If} $MonW == 1920
  ${AndIf} $MonH == 1080
    StrCpy $Screen "1920x1080"
  ${ElseIf} $MonW == 3440
  ${AndIf} $MonH == 1440
    StrCpy $Screen "3440x1440"
  ${ElseIf} $MonW == 3840
  ${AndIf} $MonH == 2160
    StrCpy $Screen "3840x2160"
  ${EndIf}
  StrCpy $Hud "100"
  StrCpy $HD 1
  StrCpy $Dgv 0
  ; an earlier install keeps its HUD size and screen size
  StrCpy $R9 $GogDir
  Call ReadSaved
  StrCpy $R9 $NeoDir
  Call ReadSaved
FunctionEnd

Function FindAoc
  ; 3.9: $R9 = an Empire Earth folder; The Art of Conquest sits next to it (GOG Gold and NeoEE:
  ; "Empire Earth - The Art of Conquest", the Gold CD: "The Art of Conquest")
  ${If} $R9 == ""
    Return
  ${EndIf}
  ${GetParent} "$R9" $R8
  StrCpy $R7 ""
  IfFileExists "$R8\Empire Earth - The Art of Conquest\EE-AOC.exe" 0 +2
    StrCpy $R7 "$R8\Empire Earth - The Art of Conquest"
  IfFileExists "$R8\The Art of Conquest\EE-AOC.exe" 0 +2
    StrCpy $R7 "$R8\The Art of Conquest"
  ${If} $R7 == ""
    Return
  ${EndIf}
  IfFileExists "$R7\neoee.dll" 0 +3
    StrCpy $AocNeo $R7
    Return
  StrCpy $AocGog $R7
FunctionEnd

Function AocLabel
  ; the text of the Art of Conquest line, into $R6
  ${If} $AocGog != ""
  ${AndIf} $AocNeo != ""
    StrCpy $R6 "The Art of Conquest (GOG / Gold and NeoEE): the new graphics only"
  ${ElseIf} $AocGog != ""
    StrCpy $R6 "The Art of Conquest (GOG / Gold): the new graphics only"
  ${ElseIf} $AocNeo != ""
    StrCpy $R6 "The Art of Conquest (NeoEE): the new graphics only"
  ${Else}
    StrCpy $R6 "The Art of Conquest: not found next to Empire Earth"
  ${EndIf}
FunctionEnd

Function ReadSaved
  ${If} $R9 == ""
    Return
  ${EndIf}
  IfFileExists "$R9\EE2K-backup\hudsize.txt" 0 +6
    FileOpen $0 "$R9\EE2K-backup\hudsize.txt" r
    FileRead $0 $1
    FileClose $0
    StrCpy $1 $1 3
    StrCpy $Hud $1
  IfFileExists "$R9\EE2K-backup\screen.txt" 0 +5
    FileOpen $0 "$R9\EE2K-backup\screen.txt" r
    FileRead $0 $1
    FileClose $0
    StrCpy $Screen $1 9
FunctionEnd

; ------------------------------------------------------------------ the options page
Function OptionsShow
  ${If} $GogDir == ""
  ${AndIf} $NeoDir == ""
    !insertmacro MUI_HEADER_TEXT "Ready to install" "Setup did not find Empire Earth by itself: click $\"Find the game...$\" and choose Empire Earth.exe."
  ${Else}
    !insertmacro MUI_HEADER_TEXT "Ready to install" "Setup found your Empire Earth. Click Install - everything can be changed later in the launcher."
  ${EndIf}
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateLabel} 0 0 100% 10u "Install Re-Vision into:"
  Pop $0
  ${If} $GogDir != ""
    ${NSD_CreateCheckbox} 6u 11u 100% 11u "Empire Earth (GOG / Gold):  $GogDir"
  ${Else}
    ${NSD_CreateCheckbox} 6u 11u 100% 11u "Empire Earth (GOG / Gold): not found"
  ${EndIf}
  Pop $ChkGog
  ${If} $GogDir == ""
    EnableWindow $ChkGog 0
  ${ElseIf} $UseGog == 1
    ${NSD_Check} $ChkGog
  ${EndIf}
  ${If} $NeoDir != ""
    ${NSD_CreateCheckbox} 6u 23u 100% 11u "NeoEE, for online play:  $NeoDir"
  ${Else}
    ${NSD_CreateCheckbox} 6u 23u 100% 11u "NeoEE, for online play: not installed (get it from neoee.net)"
  ${EndIf}
  Pop $ChkNeo
  ${If} $NeoDir == ""
    EnableWindow $ChkNeo 0
  ${ElseIf} $UseNeo == 1
    ${NSD_Check} $ChkNeo
  ${EndIf}
  Call AocLabel
  ${NSD_CreateCheckbox} 6u 35u 100% 11u "$R6"
  Pop $ChkAoc
  ${If} $AocGog == ""
  ${AndIf} $AocNeo == ""
    EnableWindow $ChkAoc 0
  ${ElseIf} $UseAoc == 1
    ${NSD_Check} $ChkAoc
  ${EndIf}
  ${NSD_CreateLabel} 6u 49u 58u 10u "Another folder:"
  Pop $0
  ${NSD_CreateText} 64u 47u 58% 12u "$OtherDir"
  Pop $TxtOther
  ${NSD_CreateBrowseButton} 82% 47u 18% 13u "Find the game..."
  Pop $0
  ${NSD_OnClick} $0 BrowseOther

  ${NSD_CreateLabel} 0 65u 100% 10u "Screen size (your monitor: $MonW x $MonH)"
  Pop $0
  ${NSD_CreateRadioButton} 6u 75u 24% 11u "1920 x 1080"
  Pop $RadScr0
  ${NSD_AddStyle} $RadScr0 ${WS_GROUP}
  ${NSD_CreateRadioButton} 26% 75u 24% 11u "2560 x 1440"
  Pop $RadScr1
  ${NSD_CreateRadioButton} 50% 75u 25% 11u "3440 x 1440"
  Pop $RadScr2
  ${NSD_CreateRadioButton} 75% 75u 25% 11u "3840 x 2160"
  Pop $RadScr3
  ${If} $Screen == "1920x1080"
    ${NSD_Check} $RadScr0
  ${ElseIf} $Screen == "3440x1440"
    ${NSD_Check} $RadScr2
  ${ElseIf} $Screen == "3840x2160"
    ${NSD_Check} $RadScr3
  ${Else}
    ${NSD_Check} $RadScr1
  ${EndIf}

  ${NSD_CreateLabel} 0 91u 100% 10u "HUD and text size"
  Pop $0
  ${NSD_CreateRadioButton} 6u 101u 24% 11u "100%  normal"
  Pop $RadHud0
  ${NSD_AddStyle} $RadHud0 ${WS_GROUP}
  ${NSD_CreateRadioButton} 26% 101u 24% 11u "115%  large"
  Pop $RadHud1
  ${NSD_CreateRadioButton} 50% 101u 30% 11u "130%  extra large"
  Pop $RadHud2
  ${If} $Hud == "115"
    ${NSD_Check} $RadHud1
  ${ElseIf} $Hud == "130"
    ${NSD_Check} $RadHud2
  ${Else}
    ${NSD_Check} $RadHud0
  ${EndIf}

  ${NSD_CreateCheckbox} 0 118u 100% 11u "Ultra HD textures: AI-upscaled units, buildings, trees and terrain (recommended)"
  Pop $ChkHD
  ${NSD_AddStyle} $ChkHD ${WS_GROUP}
  ${If} $HD == 1
    ${NSD_Check} $ChkHD
  ${EndIf}
  ${NSD_CreateCheckbox} 0 130u 100% 11u "Also download dgVoodoo2 (only for the old classic renderers - not needed)"
  Pop $ChkDgv
  ${If} $Dgv == 1
    ${NSD_Check} $ChkDgv
  ${EndIf}
  nsDialogs::Show
FunctionEnd

Function BrowseOther
  ; 3.9.5: pick the game's program itself ("Empire Earth.exe", or EE-AOC.exe for The Art of Conquest) in the
  ; normal Windows file window; the old folder tree was hard to use (and showed no files)
  ${NSD_GetText} $TxtOther $1
  nsDialogs::SelectFileDialog open "$1" "Empire Earth (Empire Earth.exe, EE-AOC.exe)|Empire Earth.exe;EE-AOC.exe|Programs (*.exe)|*.exe"
  Pop $1
  ${If} $1 == "error"
  ${OrIf} $1 == ""
    Return
  ${EndIf}
  ${GetParent} "$1" $R9
  Call UseFolder
FunctionEnd

Function UseFolder
  ; 3.5.1: a folder chosen with Browse (or typed) is checked at once: a GOG / Gold game fills and ticks
  ; the GOG / Gold line, NeoEE's copy the NeoEE line; anything else says what is wrong with it
  StrCpy $R7 $R9
  Call GameIn
  ${If} $R9 == ""
    IfFileExists "$R7\EE-AOC.exe" aoc
    IfFileExists "$R7\Empire Earth - The Art of Conquest\EE-AOC.exe" aoc
    MessageBox MB_ICONEXCLAMATION "There is no $\"Empire Earth.exe$\" in$\r$\n$R7$\r$\n$\r$\nChoose the folder Empire Earth is installed in (GOG: usually C:\GOG Games\Empire Earth or ...\Empire Earth Gold)."
    Return
    aoc:
    ; 3.9: The Art of Conquest gets the Re-Vision Renderer (its own line)
    StrCpy $R6 "$R7"
    IfFileExists "$R7\EE-AOC.exe" +2
      StrCpy $R6 "$R7\Empire Earth - The Art of Conquest"
    IfFileExists "$R6\neoee.dll" 0 +3
      StrCpy $AocNeo $R6
      Goto +2
    StrCpy $AocGog $R6
    Call AocLabel
    ${NSD_SetText} $ChkAoc "$R6"
    EnableWindow $ChkAoc 1
    ${NSD_Check} $ChkAoc
    StrCpy $OtherDir ""
    ${NSD_SetText} $TxtOther ""
    Return
  ${EndIf}
  IfFileExists "$R9\neoee.dll" neo
    StrCpy $GogDir $R9
    ${NSD_SetText} $ChkGog "Empire Earth (GOG / Gold):  $GogDir"
    EnableWindow $ChkGog 1
    ${NSD_Check} $ChkGog
    Goto used
  neo:
    StrCpy $NeoDir $R9
    ${NSD_SetText} $ChkNeo "NeoEE, for online play:  $NeoDir"
    EnableWindow $ChkNeo 1
    ${NSD_Check} $ChkNeo
  used:
  StrCpy $OtherDir ""
  ${NSD_SetText} $TxtOther ""
  StrCpy $R9 $GogDir                                  ; 3.9.5: The Art of Conquest next to the chosen game
  Call FindAoc
  StrCpy $R9 $NeoDir
  Call FindAoc
  ${If} $AocGog != ""
  ${OrIf} $AocNeo != ""
    Call AocLabel
    ${NSD_SetText} $ChkAoc "$R6"
    EnableWindow $ChkAoc 1
    ${NSD_Check} $ChkAoc
  ${EndIf}
FunctionEnd

Function OptionsLeave
  ${NSD_GetState} $RadScr0 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Screen "1920x1080"
  ${EndIf}
  ${NSD_GetState} $RadScr1 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Screen "2560x1440"
  ${EndIf}
  ${NSD_GetState} $RadScr2 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Screen "3440x1440"
  ${EndIf}
  ${NSD_GetState} $RadScr3 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Screen "3840x2160"
  ${EndIf}
  ${NSD_GetState} $RadHud0 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Hud "100"
  ${EndIf}
  ${NSD_GetState} $RadHud1 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Hud "115"
  ${EndIf}
  ${NSD_GetState} $RadHud2 $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $Hud "130"
  ${EndIf}
  ${NSD_GetState} $ChkHD $HD
  ${NSD_GetState} $ChkDgv $Dgv
  ${NSD_GetState} $ChkGog $UseGog
  ${NSD_GetState} $ChkNeo $UseNeo
  ${NSD_GetState} $ChkAoc $UseAoc
  ${NSD_GetText} $TxtOther $OtherDir
  ${If} $OtherDir != ""
    ; a typed folder: the same check as Browse (it then shows on the GOG / Gold or NeoEE line)
    StrCpy $R9 $OtherDir
    StrCpy $R8 $R9 4 -4
    ${If} $R8 == ".exe"                               ; 3.9.5: the program's own path pasted in
      ${GetParent} "$R9" $R9
    ${EndIf}
    Call UseFolder
    ${NSD_GetText} $TxtOther $OtherDir
    ${If} $OtherDir != ""
      Abort
    ${EndIf}
    ${NSD_GetState} $ChkGog $UseGog
    ${NSD_GetState} $ChkNeo $UseNeo
    ${NSD_GetState} $ChkAoc $UseAoc
  ${EndIf}
  ${If} $UseGog != 1
  ${AndIf} $UseNeo != 1
  ${AndIf} $UseAoc != 1
  ${AndIf} $OtherDir == ""
    MessageBox MB_ICONEXCLAMATION "Setup did not find Empire Earth on this PC. Click $\"Find the game...$\" and choose $\"Empire Earth.exe$\" (GOG: usually C:\GOG Games\Empire Earth Gold Edition\Empire Earth)."
    Abort
  ${EndIf}
FunctionEnd

; ------------------------------------------------------------------ install
Section "Install"
  SetDetailsPrint both
  DetailPrint "Unpacking Empire Earth Re-Vision ${VERSION}..."
  SetDetailsPrint listonly
  SetOutPath "$PLUGINSDIR\pkg"
  File /r "${PKG}\*.*"
  SetDetailsPrint both
  StrCpy $Done 0
  StrCpy $Failed 0
  ${If} $UseGog == 1
    StrCpy $INSTDIR $GogDir
    Call InstallOne
  ${EndIf}
  ${If} $UseNeo == 1
    StrCpy $INSTDIR $NeoDir
    Call InstallOne
  ${EndIf}
  ${If} $OtherDir != ""
    StrCpy $INSTDIR $OtherDir
    Call InstallOne
  ${EndIf}
  ${If} $UseAoc == 1
    ${If} $AocGog != ""
      StrCpy $INSTDIR $AocGog
      Call InstallAoc
    ${EndIf}
    ${If} $AocNeo != ""
      StrCpy $INSTDIR $AocNeo
      Call InstallAoc
    ${EndIf}
  ${EndIf}
  SetOutPath "$TEMP"
  ${If} $Failed > 0
    MessageBox MB_ICONSTOP "The installation did not finish in $Failed folder(s). The list says where it stopped.$\r$\nNothing that was already copied is lost: running Setup again continues it."
    Abort
  ${EndIf}
  DetailPrint "Done: Empire Earth Re-Vision installed ($Done of the game's folders)."
  ; 3.9.9: one shortcut and one launcher for every copy: pick the game at the top of the launcher
  StrCpy $FinText "Start the game with the $\"Empire Earth Re-Vision$\" shortcut on the desktop. At the top of the launcher, pick the game to play:"
  ${If} $UseGog == 1
    StrCpy $FinText "$FinText$\r$\n  - Empire Earth (GOG / Gold)"
  ${EndIf}
  ${If} $UseNeo == 1
    StrCpy $FinText "$FinText$\r$\n  - Empire Earth (NeoEE): online play"
  ${EndIf}
  ${If} $OtherDir != ""
    StrCpy $FinText "$FinText$\r$\n  - Empire Earth in $OtherDir"
  ${EndIf}
  ${If} $UseAoc == 1
    StrCpy $FinText "$FinText$\r$\n  - The Art of Conquest: the new graphics"
  ${EndIf}
  StrCpy $FinText "$FinText$\r$\n$\r$\nIn a game, F12 opens the Re-Vision settings."
SectionEnd

Function InstallOne
  DetailPrint "Installing into $INSTDIR (screen $Screen, HUD $Hud%)..."
  StrCpy $1 ""
  ${If} $HD != 1
    StrCpy $1 "-NoHD"
  ${EndIf}
  ${If} $Dgv != 1
    StrCpy $1 "$1 -SkipDgVoodoo"
  ${EndIf}
  nsExec::ExecToLog 'powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$PLUGINSDIR\pkg\ee2k_install.ps1" -GameDir "$INSTDIR" -HudSize $Hud -Screen $Screen $1'
  Pop $0
  ${If} $0 != 0
    DetailPrint "Not finished in $INSTDIR (error $0): the list above says where it stopped."
    IntOp $Failed $Failed + 1
    Return
  ${EndIf}

  ; the maintenance tools stay next to the game: HUD size, renderer switches, README, the uninstaller
  DetailPrint "Adding the uninstaller..."
  CreateDirectory "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\README.txt" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\ee2k_hudsize.ps1" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\ee2k_safe_renderer.ps1" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\ee2k_uninstall.ps1" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\dgVoodoo.ee2k.conf" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\Change HUD size.bat" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\Use Re-Vision Renderer.bat" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\Re-Vision Renderer - classic mode (dgVoodoo).bat" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\Safe Renderer (fixes crash on map start).bat" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\classic" "$INSTDIR\Empire-Earth-Re-Vision"
  WriteUninstaller "$INSTDIR\Empire-Earth-Re-Vision\Uninstall Re-Vision.exe"

  StrCpy $UnKey "${UNKEY}"
  StrCpy $UnName "Empire Earth Re-Vision"
  IfFileExists "$INSTDIR\neoee.dll" 0 +3
    StrCpy $UnKey "${UNKEY}NeoEE"
    StrCpy $UnName "Empire Earth Re-Vision (NeoEE)"

  WriteRegStr HKLM "$UnKey" "DisplayName" "$UnName"
  WriteRegStr HKLM "$UnKey" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "$UnKey" "Publisher" "Empire Earth Re-Vision mod"
  WriteRegStr HKLM "$UnKey" "Comments" "New menus and HUD, widescreen and modern Direct3D 11 graphics for Empire Earth"
  WriteRegStr HKLM "$UnKey" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "$UnKey" "DisplayIcon" "$INSTDIR\Re-Vision Launcher.exe,0"
  WriteRegStr HKLM "$UnKey" "UninstallString" '"$INSTDIR\Empire-Earth-Re-Vision\Uninstall Re-Vision.exe"'
  WriteRegStr HKLM "$UnKey" "QuietUninstallString" '"$INSTDIR\Empire-Earth-Re-Vision\Uninstall Re-Vision.exe" /S'
  WriteRegDWORD HKLM "$UnKey" "NoModify" 1
  WriteRegDWORD HKLM "$UnKey" "NoRepair" 1
  ${If} $HD == 1
    WriteRegDWORD HKLM "$UnKey" "EstimatedSize" 520000
  ${Else}
    WriteRegDWORD HKLM "$UnKey" "EstimatedSize" 390000
  ${EndIf}
  StrCpy $LastDir $INSTDIR
  ${If} $Done == 0
    StrCpy $RunDir $INSTDIR
  ${EndIf}
  IntOp $Done $Done + 1
  DetailPrint "Installed into $INSTDIR."
FunctionEnd

Function InstallAoc
  ; 3.9: The Art of Conquest: the Re-Vision Renderer only (ee2k_aoc.ps1), with its own uninstaller
  DetailPrint "The Art of Conquest: adding the Re-Vision Renderer in $INSTDIR..."
  nsExec::ExecToLog 'powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$PLUGINSDIR\pkg\ee2k_aoc.ps1" -GameDir "$INSTDIR"'
  Pop $0
  ${If} $0 != 0
    DetailPrint "Not finished in $INSTDIR (error $0)."
    IntOp $Failed $Failed + 1
    Return
  ${EndIf}
  CreateDirectory "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\ee2k_aoc.ps1" "$INSTDIR\Empire-Earth-Re-Vision"
  CopyFiles /SILENT "$PLUGINSDIR\pkg\README.txt" "$INSTDIR\Empire-Earth-Re-Vision"
  WriteUninstaller "$INSTDIR\Empire-Earth-Re-Vision\Uninstall Re-Vision.exe"
  StrCpy $UnKey "${UNKEY}AoC"
  StrCpy $UnName "Empire Earth Re-Vision Renderer (The Art of Conquest)"
  IfFileExists "$INSTDIR\neoee.dll" 0 +3
    StrCpy $UnKey "${UNKEY}AoCNeoEE"
    StrCpy $UnName "Empire Earth Re-Vision Renderer (The Art of Conquest, NeoEE)"
  WriteRegStr HKLM "$UnKey" "DisplayName" "$UnName"
  WriteRegStr HKLM "$UnKey" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "$UnKey" "Publisher" "Empire Earth Re-Vision mod"
  WriteRegStr HKLM "$UnKey" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "$UnKey" "UninstallString" '"$INSTDIR\Empire-Earth-Re-Vision\Uninstall Re-Vision.exe"'
  WriteRegStr HKLM "$UnKey" "QuietUninstallString" '"$INSTDIR\Empire-Earth-Re-Vision\Uninstall Re-Vision.exe" /S'
  WriteRegDWORD HKLM "$UnKey" "NoModify" 1
  WriteRegDWORD HKLM "$UnKey" "NoRepair" 1
  WriteRegDWORD HKLM "$UnKey" "EstimatedSize" 2000
  IntOp $Done $Done + 1
  DetailPrint "The Art of Conquest: done ($INSTDIR)."
FunctionEnd

Function RunLauncher
  ; 3.5.1: start the launcher from the folder Setup just installed into (it was started through
  ; Explorer before, and Explorer opened a folder window instead on some PCs)
  ${If} $RunDir == ""
  ${OrUnless} ${FileExists} "$RunDir\Re-Vision Launcher.exe"
    MessageBox MB_ICONEXCLAMATION "Setup could not find the Re-Vision launcher to start it.$\r$\nStart the game with its $\"Empire Earth Re-Vision$\" shortcut on the desktop."
    Return
  ${EndIf}
  SetOutPath "$RunDir"
  ExecShell "open" "$RunDir\Re-Vision Launcher.exe" "--here"
  SetOutPath "$TEMP"
FunctionEnd

; ------------------------------------------------------------------ uninstall
Section "Uninstall"
  SetDetailsPrint both
  ; the uninstaller lives in <game>\Empire-Earth-Re-Vision
  ${GetParent} "$INSTDIR" $R0
  ${If} ${FileExists} "$R0\EE-AOC.exe"
    ; 3.9: The Art of Conquest had the Re-Vision Renderer only
    DetailPrint "Removing the Re-Vision Renderer from $R0..."
    nsExec::ExecToLog 'powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$INSTDIR\ee2k_aoc.ps1" -GameDir "$R0" -Uninstall'
    Pop $0
    SetOutPath "$TEMP"
    RMDir /r "$INSTDIR"
    IfFileExists "$R0\neoee.dll" 0 +3
      DeleteRegKey HKLM "${UNKEY}AoCNeoEE"
      Return
    DeleteRegKey HKLM "${UNKEY}AoC"
    Return
  ${EndIf}
  DetailPrint "Removing Empire Earth Re-Vision from $R0..."
  nsExec::ExecToLog 'powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "$INSTDIR\ee2k_uninstall.ps1" -GameDir "$R0"'
  Pop $0
  ${If} $0 != 0
    MessageBox MB_ICONEXCLAMATION "The uninstall script reported a problem (error $0). The list above says what happened."
  ${EndIf}
  SetOutPath "$TEMP"
  RMDir /r "$INSTDIR"
  IfFileExists "$R0\neoee.dll" 0 +3
    DeleteRegKey HKLM "${UNKEY}NeoEE"
    Goto +2
  DeleteRegKey HKLM "${UNKEY}"
SectionEnd
