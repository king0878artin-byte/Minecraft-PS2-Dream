EE_BIN = build/MinecraftPS2Dream.elf
EE_OBJS = src/main.o
EE_INCS =
EE_CFLAGS = -O2 -G0 -Wall -Wextra
EE_LIBS = -ldebug -lpad

all: $(EE_BIN)

$(EE_BIN): $(EE_OBJS)
	@mkdir -p build
	$(EE_CC) $(EE_LDFLAGS) -o $@ $^ $(EE_LIBS)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

run:
	@echo "Copy build/MinecraftPS2Dream.elf to your PS2 homebrew device and launch it with uLaunchELF or OPL."

include $(PS2SDK)/samples/Makefile.eeglobal
