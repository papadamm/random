HL :=
$(if $(shell echo $(HL)),, $(error Unable to parse HL environment variable))

CROSS_COMPILE := $(shell $(HL) get-cross-compile)
CFLAGS := $(shell $(HL) get-cflags) $(shell $(HL) get-extra-flags) -Os
ASMFLAGS := $(shell $(HL) get-asmflags) $(shell $(HL) get-extra-flags)
LDFLAGS := $(shell $(HL) get-ldflags)
OBJ := aes-test-na4-standalone.o \
 uart-ch32v003f4p6-r0-1v1.o uart-pixhawk-6c-stm32h7.o \
 printf.o \
 aes256-riscv.o

%.o: %.S
	$(CROSS_COMPILE)gcc $(ASMFLAGS) -c -x assembler-with-cpp $< -o $@
%.o: %.c
	$(CROSS_COMPILE)gcc $(CFLAGS) -Wall -c $< -o $@

.PHONY: file.hex
default: file.hex
clean:
	rm -f $(OBJ) file.hex

file.hex: $(OBJ)
	$(HL) link $^ $(LDFLAGS) > $@
