#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

#---------------------------------------------------------------------------------
# Configurazione Progetto
#---------------------------------------------------------------------------------
TARGET		:=	centipede-3ds
BUILD		:=	build
SOURCES		:=	source
DATA		:=	data
INCLUDES	:=	include
GRAPHICS	:=	gfx
ROMFS		:=	romfs

APP_TITLE	:=	Centipede 3DS
APP_DESCRIPTION	:=	Centipede Modern Remake
APP_AUTHOR	:=	Cuki

#---------------------------------------------------------------------------------
# Opzioni di compilazione C / C++
#---------------------------------------------------------------------------------
ARCH	:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS	:=	-g -Wall -O2 -mword-relocations \
			-fomit-frame-pointer -ffunction-sections \
			$(ARCH)

CFLAGS	+=	$(INCLUDE) -D__3DS__

CXXFLAGS	:= $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17

ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS	:= -lcitro2d -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lctru -lm
LIBDIRS	:= $(CTRULIB) $(PORTLIBS)

#---------------------------------------------------------------------------------
# Regole interne
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export TOPDIR	:=	$(CURDIR)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
			$(foreach dir,$(DATA),$(CURDIR)/$(dir)) \
			$(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir))

export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
PICAFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.v.pica)))
SHLISTFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.shlist)))
GFXFILES	:=	$(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
	export LD	:=	$(CC)
else
	export LD	:=	$(CXX)
endif

export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export OFILES_BIN := $(addsuffix .o,$(BINFILES)) \
			$(PICAFILES:.v.pica=.shbin.o) $(SHLISTFILES:.shlist=.shbin.o)

export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)

export HFILES := $(PICAFILES:.v.pica=_shbin.h) $(SHLISTFILES:.shlist=_shbin.h) \
			$(addsuffix .h,$(subst .,_,$(BINFILES))) \
			$(GFXFILES:.t3s=.h)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean all cia

#---------------------------------------------------------------------------------
all: $(BUILD)

cia: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile cia

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(TARGET).smdh $(TARGET).elf $(TARGET).cia banner.bnr $(ROMFS)/gfx/*.t3x

#---------------------------------------------------------------------------------
else
.PHONY:	all cia

DEPENDS	:=	$(OFILES:.o=.d)

#---------------------------------------------------------------------------------
# Regola principale di build: copia .t3x in romfs/gfx prima di creare .3dsx e .cia
#---------------------------------------------------------------------------------
all	:	$(OUTPUT).3dsx

cia	:	$(OUTPUT).cia

$(OUTPUT).smdh	:	$(TOPDIR)/icon.png
	@echo building $(notdir $@)
	@smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $< $@

$(OUTPUT).3dsx	:	$(OUTPUT).elf $(OUTPUT).smdh $(GFXFILES:.t3s=$(DEPSDIR)/%.t3x)
	@echo building $(notdir $@)
	@mkdir -p $(TOPDIR)/$(ROMFS)/gfx
	@cp $(DEPSDIR)/*.t3x $(TOPDIR)/$(ROMFS)/gfx/
	@3dsxtool $< $@ --smdh=$(OUTPUT).smdh --romfs=$(TOPDIR)/$(ROMFS)

$(DEPSDIR)/banner.bnr	:	$(TOPDIR)/banner.png $(TOPDIR)/banner.wav
	@echo building banner.bnr
	@bannertool makebanner -i $(TOPDIR)/banner.png -a $(TOPDIR)/banner.wav -o $@

$(DEPSDIR)/romfs.bin	:	$(OUTPUT).3dsx
	@echo building romfs.bin
	@3dstool -cvtf romfs $@ --romfs-dir $(TOPDIR)/$(ROMFS)

$(OUTPUT).cia	:	$(OUTPUT).3dsx $(DEPSDIR)/banner.bnr $(DEPSDIR)/romfs.bin $(TOPDIR)/app.rsf
	@echo building $(notdir $@)
	@makerom -f cia -o $@ -elf $(OUTPUT).elf -rsf $(TOPDIR)/app.rsf -desc app:4 -icon $(OUTPUT).smdh -banner $(DEPSDIR)/banner.bnr -romfs $(DEPSDIR)/romfs.bin -exefslogo -target t
	@perl -0777 -i -pe 's/(\x00\x04\x00\x00\x0f\x84\x21\x00\x00\x00)\x00\x00/$${1}\x04\x20/s' $@
	@perl -0777 -i -pe 's/(\x00\x04\x00\x00\x0f\x84\x21\x00\x00\x00\x00\x40.*?)\x00\x00(\x00\x01\x00\x00\x00\x00)/$${1}\x04\x20$${2}/s' $@

$(OFILES_SOURCES) : $(HFILES)

$(OUTPUT).elf	:	$(OFILES)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------