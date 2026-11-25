# 独立编译首进程。内核仍使用 proc.c 中嵌入的机器码。
TOOLPREFIX ?= $(firstword $(foreach prefix,riscv64-unknown-elf- riscv64-elf- riscv64-linux-gnu- riscv64-unknown-linux-gnu-,$(if $(shell command -v $(prefix)gcc),$(prefix))))
CC = $(TOOLPREFIX)gcc
LD = $(TOOLPREFIX)ld
OBJCOPY = $(TOOLPREFIX)objcopy
READELF = $(TOOLPREFIX)readelf

CFLAGS = -Wall -Werror -O -MD -I.. -mcmodel=medany -msmall-data-limit=0
CFLAGS += -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -mno-relax

.PHONY: init clean
.DELETE_ON_ERROR:

init: initcode.txt

initcode.txt: initcode.out initcode.bin
	$(READELF) -h -lW $< > $@
	perl -0777 -ne '@bytes = unpack("C*", $$_); while (@bytes) { print "  ", join(", ", map { sprintf "0x%02x", $$_ } splice(@bytes, 0, 8)), ",\n"; }' initcode.bin >> $@

initcode.bin: initcode.out
	$(OBJCOPY) -O binary -j .text $< $@

# 首进程需要单独的编译选项，避免与根 Makefile 的用户库目标共用对象。
INIT_OBJS = initcode.o initcode-usys.o initcode-printf.o

initcode.out: $(INIT_OBJS) user.ld
	$(LD) -z max-page-size=4096 -T user.ld -o $@ $(INIT_OBJS)

usys.S: usys.pl
	perl $< > $@

# make 的默认 .S 规则不使用 CFLAGS。
initcode-usys.o: usys.S
	$(CC) $(CFLAGS) -c $< -o $@

initcode-printf.o: printf.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(INIT_OBJS:.o=.d)

clean:
	$(RM) $(INIT_OBJS) $(INIT_OBJS:.o=.d) usys.S initcode.out initcode.bin initcode.txt
