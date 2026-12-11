TARGET		:= PS3_Discord
BUILD		:= build
SOURCES		:= source
INCLUDES	:= include
LIBS		:= -lnet -lio -lsysmodule -lm -lrsx -lgcm_sys -lsysutil -ldebug

TITLE		:= PS3 Discord RPC
APPID		:= PS3DRPC01
CONTENTID	:= UP0001-PS3DRPC01_00-0000000000000000
ICON0		:= pkg/ICON0.PNG
PKGFILES	:= pkg

include $(PSL1GHT)/ppu_rules

CPPFILES	:= $(wildcard $(SOURCES)/*.cpp)
OFILES		:= $(patsubst $(SOURCES)/%.cpp,$(BUILD)/%.o,$(CPPFILES))

CXXFLAGS	+= -O2 -Wall $(LIBPSL1GHT_INC) -I$(INCLUDES)
LDFLAGS		+= $(LIBPSL1GHT_LIB) $(LIBS)

.PHONY: all pkg clean

all: $(BUILD)/$(TARGET).self

pkg: $(BUILD)/$(TARGET).pkg

$(BUILD)/$(TARGET).pkg: $(BUILD)/$(TARGET).self

$(BUILD)/$(TARGET).self: $(BUILD)/$(TARGET).elf

$(BUILD)/$(TARGET).elf: $(OFILES)
	@mkdir -p $(BUILD)
	$(CXX) $(OFILES) $(LDFLAGS) -o $@

$(BUILD)/%.o: $(SOURCES)/%.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD) *.pkg *.self *.fake.self

