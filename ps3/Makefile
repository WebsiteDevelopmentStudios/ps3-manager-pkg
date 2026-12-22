# PS3 Toolkit - PSL1GHT build
include $(PSL1GHT)/ppu_rules

APPID = PKTK00001
TITLE = PS3 Toolkit
CONTENTID = UP0001-PKTK00001_00-PS3TOOLKIT000001
TARGET = ps3-toolkit
BUILD = build
SOURCES = src
INCLUDES = include
CFLAGS = -O2 -Wall -Wextra -std=gnu99
LIBS = -lnet -lio -lsysutil -llv2

OBJS := $(patsubst %.c,$(BUILD)/%.o,$(shell find $(SOURCES) -name '*.c' 2>/dev/null))

.PHONY: all clean pkg
all: $(BUILD)/$(TARGET).elf

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)
	$(STRIP) $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDE) -I$(INCLUDES) -c $< -o $@

pkg: all
	mkdir -p $(BUILD)/pkg/USRDIR
	cp $(BUILD)/$(TARGET).elf $(BUILD)/pkg/USRDIR/EBOOT.BIN
	cp PARAM.SFO $(BUILD)/pkg/PARAM.SFO
	cp ICON0.PNG $(BUILD)/pkg/ICON0.PNG
	$(PKGTOOL) --contentid $(CONTENTID) --pkg $(BUILD)/$(TARGET).pkg $(BUILD)/pkg

clean:
	rm -rf $(BUILD)
