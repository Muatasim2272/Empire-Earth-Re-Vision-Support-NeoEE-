#!/bin/bash
# assemble the Re-Vision 3.1 package from the builds
set -e
S=/tmp/claude-0/-home-claude/96ac62ed-151f-5c2e-af96-f33eb07fe46c/scratchpad
P=/home/claude/work/pkg/Empire-Earth-Re-Vision
cp -a $S/m3/Data/. $P/files/Data/
cp $S/s_3440x1440_1.0/Data/Textures/ee2kuw_* $P/files/Data/Textures/
rm -rf $P/files/EE2K/hud $P/hud $P/files/EE2K/screen
for sc in 1920x1080 2560x1440 3440x1440 3840x2160; do
  for hud in 100 115 130; do
    k=$( [ $hud = 100 ] && echo 1.0 || ([ $hud = 115 ] && echo 1.15 || echo 1.3) )
    if [ $sc = 2560x1440 ]; then src=$S/m3$( [ $hud = 100 ] && echo "" || echo _$k ); else src=$S/s_${sc}_$k; fi
    d=$P/files/EE2K/screen/$sc/$hud; mkdir -p $d
    for f in dbuiback dbuicontrols dbuifonts dbuiforms; do cp $src/Data/db/$f.dat $d/; done
  done
done
cp "/home/claude/work/launcher/Re-Vision Launcher.exe" $P/files/
cp /home/claude/work/renderer/EE2KDisplay.dll $P/files/
# 3.5: the match report's fonts (SIL Open Font License; made by theme/report_fonts.py)
mkdir -p $P/files/EE2K/fonts
cp /home/claude/work/renderer/fonts/*.ttf $P/files/EE2K/fonts/
# 3.5: the Engineer rules (on by default; the launcher switches Data/db/dbtechtree.dat on and off)
python3 /home/claude/work/rules/rules_mod.py /home/claude/game/unpacked/data.ssa.decompressed/db/dbtechtree.dat /home/claude/work/rules/dbtechtree.dat
mkdir -p $P/files/EE2K/rules
cp /home/claude/work/rules/dbtechtree.dat $P/files/EE2K/rules/dbtechtree.dat
cp /home/claude/work/rules/dbtechtree.dat $P/files/Data/db/dbtechtree.dat
sed 's/\r$//; s/$/\r/' /home/claude/work/renderer/ee2k_renderer.ini > $P/files/ee2k_renderer.ini
cp $P/files/ee2k_renderer.ini $P/files/EE2K/ee2k_renderer.default.ini
for f in dbuiback dbuicontrols dbuifonts dbuiforms; do cmp $P/files/Data/db/$f.dat $P/files/EE2K/screen/2560x1440/100/$f.dat; done
echo assembled
