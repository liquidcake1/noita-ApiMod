package: chroot-current
	$(MAKE) -C ApiMod package
	$(MAKE) -C ApiMod-pollnet package

# Refresh the sha256sums so that package can run
sha256sums: chroot-current
	$(MAKE) -C ApiMod sha256sums
	$(MAKE) -C ApiMod-pollnet sha256sums

install: package
	rsync --delete -a ApiMod/package/* Noita/mods/ApiMod/
	rsync --delete -a ApiMod-pollnet/package/* Noita/mods/ApiMod-pollnet/
	rsync --delete -a ApiMod-disable-unsafe/mod/* Noita/mods/ApiMod-disable-unsafe/

run: install
	cd Noita; env WINEPREFIX=$(CURDIR)/wineprefix wine noita.exe
run_dev: install
	cd Noita; env WINEPREFIX=$(CURDIR)/wineprefix wine noita_dev.exe

.PHONY:
ApiMod/native/test.exe: .PHONY
	$(MAKE) -C ApiMod/native test.exe

DEPS = /usr/bin/fakechroot /usr/bin/fakeroot /usr/sbin/debootstrap
DEP_PACKAGES = fakechroot fakeroot debootstrap
$(DEPS):
	echo "Missing dependencies; invoking sudo apt install"
	sudo apt install $(DEP_PACKAGES)

# Makes about a 1GB environment completely frozen at our point in time.
# Needs: apt install fakechroot fakeroot debootstrap
SNAPSHOT = 20261129T000000Z
CHROOT_DIR = chroot-$(SNAPSHOT)
$(CHROOT_DIR): $(DEPS)
	[ -d $(CHROOT_DIR) ] || fakechroot fakeroot debootstrap trixie $(CHROOT_DIR) https://snapshot.debian.org/archive/debian/$(SNAPSHOT)/
	make -C ApiMod/native ../../$(CHROOT_DIR)
	make -C ApiMod-pollnet ../$(CHROOT_DIR)

.PHONY:
chroot-current: $(CHROOT_DIR) .PHONY
	ln -sf $(CHROOT_DIR) chroot-current

Noita:
	echo "Noita not found; either symlink Noita to the Noita directory or make a copy there"

.PHONY:
install_test_env: package .PHONY
	mkdir -p test_env/mods
	rsync --delete -a ApiMod/package/* test_env/mods/ApiMod/
	rsync --delete -a ApiMod-pollnet/package/* test_env/mods/ApiMod-pollnet/
	# TODO test disable-unsafe. Noita injects unsafe symbols in a particular way; we don't do that
	# ourselves, so we cannot easily test it. (It'll probably block io, os, debug though.)

test_env/lua51.dll:
	mkdir -p test_env
	if [ -e Noita/lua51.dll ]; then \
		ln -sf ../Noita/lua51.dll test_env; \
	else \
		echo "Cannot find lua51.dll; please either copy Noita to this directory, symlink it here, or place its lua51.dll in the test_env directory."; \
		false; \
	fi

TEST_SRCS = ${shell find tests -name '*.lua' | sort}
TESTS = ${shell find $(TEST_SRCS) -printf "../%p\n" | sort}

# Needs Noita/lua51.dll but nothing else.
test: ApiMod/native/test.exe install_test_env test_env/lua51.dll $(TEST_SRCS)
	cd test_env && wine ../ApiMod/native/test.exe mods/ApiMod/init.lua mods/ApiMod-pollnet/init.lua $(TESTS)

clean:
	rm -rf chroot-* wineprefix test_env
