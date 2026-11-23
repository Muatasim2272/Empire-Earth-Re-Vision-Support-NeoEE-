CC = i686-w64-mingw32-gcc
WINDRES = i686-w64-mingw32-windres
CFLAGS = -O2 -Wall -Wextra -Wno-unused-parameter -Wno-cast-function-type -municode -std=gnu11
"Re-Vision Launcher.exe": launcher.c report.inc repair.inc update.inc hotkeys.inc launcher.res
	$(CC) $(CFLAGS) -mwindows -o "Re-Vision Launcher.exe" launcher.c launcher.res -lgdi32 -luser32 -lole32 -loleaut32 -luuid -lshell32 -lwinhttp -static-libgcc -s
launcher.res: launcher.rc ee2k.ico bg.jpg ee2k_title.ttf ee2k_ui.ttf ee2k_ui_bold.ttf launcher.manifest
	$(WINDRES) launcher.rc -O coff -o launcher.res
