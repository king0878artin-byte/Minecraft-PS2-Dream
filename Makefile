EE_BIN = build/MinecraftPS2Dream.elf
EE_OBJS = src/main.o src/world.o src/mesh.o src/player.o src/profiles.o src/map_storage.o src/renderer.o
EE_INCS = -Isrc -I$(PS2DEV)/gsKit/include -I$(PS2DEV)/gsKit/ee/gs/include -I$(PS2DEV)/gsKit/ee/dma/include
EE_CFLAGS = -O2 -G0 -Wall -Wextra -std=gnu99
EE_LDFLAGS += -L$(PS2DEV)/gsKit/lib
EE_LIBS += -lgskit -ldmakit -ldebug -lpad -lmc -lm

all: $(EE_BIN)

$(EE_BIN): $(EE_OBJS)
	@mkdir -p build
	$(EE_CC) $(EE_LDFLAGS) -o $@ $^ $(EE_LIBS)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

run:
	@echo "Copy build/MinecraftPS2Dream.elf to your PS2 and launch it with uLaunchELF or OPL."

.PHONY: all clean run

include $(PS2SDK)/samples/Makefile.eeglobal
