# payload/Makefile — builds the flat boot payload (payload.bin).
#
#   make KEXEC_SRC=<ps4-linux-loader checkout>/linux/ps4-kexec-common
#
# The ps4-kexec sources come from the pinned upstream checkout created by
# scripts/fetch-deps.sh; they are built once per supported firmware and
# embedded into the payload.
#
# Part of PS4 Android TV — (c) 2026 Ali, MIT licence.

KEXEC_SRC ?= ../build/deps/ps4-linux-loader/linux/ps4-kexec-common
OUT       ?= ../build/payload

FIRMWARES := 505 672 700 750 800 850 900 903 960 1000 1050 1100 1102 \
             1150 1200 1250 1300 1302 1350 1352

CC      := gcc
CFLAGS  := -Os -std=gnu11 -masm=intel -ffreestanding -fno-builtin -nostdlib \
           -nostdinc -fPIE -fno-stack-protector -fno-asynchronous-unwind-tables \
           -fno-common -mno-red-zone -fcf-protection=none -Wall -Wextra -Werror \
           -Wno-unused-parameter
LDFLAGS := -nostdlib -static -Wl,-T,link.ld -Wl,--no-dynamic-linker \
           -Wl,--build-id=none -Wl,-z,noexecstack -Wl,--gc-sections

BLOBS := $(foreach fw,$(FIRMWARES),$(OUT)/kexec/$(fw)/kexec.bin)

fwdef = PS4_$(shell echo $(1) | sed -E 's/^([0-9]+)([0-9]{2})$$/\1_\2/')

.PHONY: all clean
all: $(OUT)/payload.bin

$(OUT)/kexec/%/kexec.bin:
	@mkdir -p $(dir $@)
	$(MAKE) -s -C $(KEXEC_SRC) FW_DEFINE=$(call fwdef,$*) \
	    BUILD_DIR=$(abspath $(dir $@)) $(abspath $@) >/dev/null

$(OUT)/blobs.S: $(BLOBS) Makefile
	@mkdir -p $(OUT)
	@{ echo '/* generated: embedded ps4-kexec blobs, one per firmware */'; \
	   echo '	.section .rodata'; \
	   for fw in $(FIRMWARES); do \
	     echo "	.balign 16"; \
	     echo "	.globl kexec_$${fw}_start, kexec_$${fw}_end"; \
	     echo "kexec_$${fw}_start:"; \
	     echo "	.incbin \"$(abspath $(OUT))/kexec/$$fw/kexec.bin\""; \
	     echo "kexec_$${fw}_end:"; \
	   done; \
	   echo '	.section .note.GNU-stack,"",@progbits'; } > $@

$(OUT)/payload.elf: start.S sys.S main.c types.h offsets.h link.ld $(OUT)/blobs.S
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ start.S main.c sys.S $(OUT)/blobs.S

$(OUT)/payload.bin: $(OUT)/payload.elf
	objcopy -O binary $< $@.tmp
	@# A flat payload must not need relocations: refuse to ship one that does.
	@if readelf -r $< | grep -q 'R_X86_64'; then echo "payload has relocations" >&2; exit 1; fi
	mv $@.tmp $@
	@ls -l $@

clean:
	rm -f $(OUT)/payload.bin $(OUT)/payload.elf $(OUT)/blobs.S
