REPRODUCIBILE_BUILD_OPTIONS=-Wl,--no-insert-timestamp

EXTRA_BUILD_OPTS=

#                   Optimisations  Enable warnings  Fail on warnings  Strip symbols
BUILD_OPTS=-std=c99 -O2            -Wall            -Werror           -s             $(REPRODUCIBILE_BUILD_OPTIONS) $(EXTRA_BUILD_OPTS)
DLL_BUILD_OPTS=-shared -static-libgcc

CC=i686-w64-mingw32-gcc-win32
DLLTOOL=i686-w64-mingw32-dlltool

SOURCES=api_mod.c destroy_proxy.c hooks.c proxy.c proxy_metatables.c transfer.c util.c
EXT_SOURCES=minhook/src/buffer.c minhook/src/hook.c minhook/src/trampoline.c minhook/src/hde/hde32.c

CHROOT_DIR = ../../chroot-current

all: $(CHROOT_DIR)/build/api_mod.dll

lua51.a: lua51.def
	$(DLLTOOL) --dllname lua51.dll --input-def lua51.def --output-lib lua51.a

BUILD_DEPS = *.h luajit/src/*.h minhook/include/*.h lua51.a Makefile

# This is run in the chroot.
api_mod.dll: $(SOURCES) $(EXT_SOURCES) $(BUILD_DEPS)
	$(CC) $(BUILD_OPTS) $(DLL_BUILD_OPTS) -Iluajit/src -Iminhook/include -o api_mod.dll $(SOURCES) $(EXT_SOURCES) lua51.a

test.exe: test.c $(BUILD_DEPS)
	$(CC) $(BUILD_OPTS) -Iluajit/src -Iminhook/include -o test.exe test.c lua51.a

test: test.exe
	wine test.exe

.PHONY:
clean: .PHONY
	rm -rf api_mod.dll liblua51.a

CHROOT = env -i PATH=/bin:/usr/bin HOME=/build-ApiMod fakechroot fakeroot chroot

.PHONY:
../../chroot-*: .PHONY
	$(CHROOT) $@ apt install -yy binutils-mingw-w64-i686 gcc-mingw-w64-i686-win32 make

build/api_mod.dll: $(SOURCES) $(EXT_SOURCES) $(BUILD_DEPS)
	mkdir -p build
	rsync --delete --delete-excluded --exclude=.git -a *.[ch] lua51.def Makefile luajit minhook $(CHROOT_DIR)/build-ApiMod
	$(CHROOT) $(CHROOT_DIR) bash -c 'cd /build-ApiMod && make api_mod.dll'
	cp -a $(CHROOT_DIR)/build-ApiMod/api_mod.dll build/
