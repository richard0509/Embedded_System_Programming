CC = arm-none-eabi-gcc
MACH = cortex-m4
CFLAGS = -c -mcpu=$(MACH) -mthumb -mfloat-abi=soft -std=gnu11 -Wall -O0 -g
LDFLAGS = -mcpu=$(MACH) -mthumb -mfloat-abi=soft --specs=nano.specs -T stm32_ls.ld -Wl,-Map=final.map
LDFLAGS_SH = -mcpu=$(MACH) -mthumb -mfloat-abi=soft --specs=rdimon.specs -T stm32_ls.ld -Wl,-Map=final.map

SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)
SRCS_SH = $(filter-out syscalls.c, $(SRCS))
OBJS_SH = $(SRCS_SH:.c=.o)

all: final.elf

semi: final_sh.elf

final.elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

final_sh.elf: $(OBJS_SH)
	$(CC) $(LDFLAGS_SH) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f $(OBJS) final.elf final_sh.elf

load:
	openocd -f board/stm32f4discovery.cfg