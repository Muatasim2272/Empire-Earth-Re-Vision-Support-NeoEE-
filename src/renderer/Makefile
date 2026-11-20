CC = i686-w64-mingw32-gcc
CFLAGS = -O2 -Wall -Wextra -Wno-unused-parameter -Wno-cast-function-type -Wno-missing-field-initializers -std=gnu11
SRC = ee2k_renderer.c dd_main.c d3d_device.c text.c shadow.c msaa.c post.c panel.c matchinfo.c net.c lang.c graphs.c diag.c techtree.c
EE2KDisplay.dll: $(SRC) d3d11_backend.h ee2k_renderer.def
	$(CC) $(CFLAGS) -shared -o $@ $(SRC) ee2k_renderer.def -ld3d11 -ldxguid -lgdi32 -luser32 -lwinmm -lws2_32 -static-libgcc -s
clean:
	rm -f EE2KDisplay.dll
