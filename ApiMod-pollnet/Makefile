all: package

CHROOT = env -i HOME=/build-pollnet fakechroot fakeroot chroot

# Makes about a 1GB environment completely frozen at our point in time.
# Needs: apt install fakechroot fakeroot debootstrap
.PHONY:
../chroot-*: .PHONY
	# Of course, we're using rustup so we have no idea how reproducible any
	# of the rust stuff is as it'll use the latest index and we can't lock
	# to a SHA or anything like this.
	$(CHROOT) $@ apt install -yy rustup gcc-mingw-w64-i686-win32 gcc

	#$(CHROOT) $@ rustup rustup default 1.100.0
	#$(CHROOT) $@ rustup target add i686-pc-windows-gnu
	# Rustup docs do not explain how to install only a cross compile; the above will install native too.
	# I had to steal the below from Claude as rustup options are a mystery to me.
	$(CHROOT) $@ rustup toolchain install 1.100.0 --profile minimal --target i686-pc-windows-gnu

RUST_SOURCES := $(shell find pollnet/src pollnet/Cargo.* -type f)
CHROOT_DIR = ../chroot-current

chroot-pollnet.dll: $(RUST_SOURCES)
	# Builds in the chroot; use pollnet/pollnet.dll to build locally.
	mkdir -p $(CHROOT_DIR)/build-pollnet/pollnet
	rsync --delete -a --exclude=target Makefile pollnet $(CHROOT_DIR)/build-pollnet/
	$(CHROOT) $(CHROOT_DIR) bash -c 'make -C /build-pollnet pollnet/pollnet.dll'
	rsync $(CHROOT_DIR)/build-pollnet/pollnet/pollnet.dll chroot-pollnet.dll

pollnet/pollnet.dll: $(RUST_SOURCES)
	# Woo, hidden only half-documented environment variables! I had to steal these from
	# Claude, too; there seems to be really scant docs on how to do this stuff.
	( cd pollnet && RUSTUP_TOOLCHAIN=1.100.0 CARGO_TARGET_I686_PC_WINDOWS_GNU_LINKER=i686-w64-mingw32-gcc RUSTFLAGS="-C link-arg=-Wl,--no-insert-timestamp" cargo build --target=i686-pc-windows-gnu --release --locked )
	cp -a pollnet/target/i686-pc-windows-gnu/release/pollnet.dll pollnet/pollnet.dll

pollnet.dll:
	if [ -d $(CHROOT_DIR) ]; then $(MAKE) chroot-pollnet.dll && chroot-pollnet.dll pollnet.dll; else $(MAKE) pollnet/pollnet.dll && cp pollnet/pollnet.dll pollnet.dll; fi

# Strictly, depends on sha256sums but if it does then it will always pass...
.PHONY:
check_sha256sums: .PHONY
	sha256sum --check sha256sums

PACKAGE_CONTENTS=mod/init.lua mod/settings.lua mod/mod.xml pollnet.dll

sha256sums: $(PACKAGE_CONTENTS)
	sha256sum $(PACKAGE_CONTENTS) > sha256sums

# This isn't directly used except by make-mod/init.lua, which you can run
# optionally to verify it/if you pull pollnet and the patch seems to be undoing
# changes made in the update.
binding.patch: pollnet/bindings/luajit/pollnet.lua mod/init.lua
	diff -Z pollnet/bindings/luajit/pollnet.lua mod/init.lua > binding.patch || true

make-mod/init.lua: pollnet/bindings/luajit/pollnet.lua binding.patch
	patch pollnet/bindings/luajit/pollnet.lua binding.patch -o mod/init.lua

.PHONY:
clean: .PHONY
	rm -rf package pollnet.dll

package: $(PACKAGE_CONTENTS) check_sha256sums binding.patch
	rsync -r $(PACKAGE_CONTENTS) package/
