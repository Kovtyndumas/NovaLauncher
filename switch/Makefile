ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO to the devkitPro installation directory)
endif
include $(DEVKITPRO)/libnx/switch_rules

APP_TITLE := Nova Switch
APP_AUTHOR := Ktvx
APP_VERSION := 0.1.0
TARGET := NovaSwitch
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CPPFLAGS := -I$(LIBNX)/include
CXXFLAGS := -O2 -g -std=gnu++17 -Wall -Wextra $(ARCH)
LDFLAGS := -specs=$(LIBNX)/switch.specs $(ARCH) -Wl,-Map,$(TARGET).map
LIBS := -L$(LIBNX)/lib -lnx
NROFLAGS := --nacp=$(CURDIR)/$(TARGET).nacp

.PHONY: all clean test
all: $(TARGET).nro
$(TARGET).elf: source/main.cpp source/metadata.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) source/main.cpp $(LDFLAGS) $(LIBS) -o $@
$(TARGET).nro: $(TARGET).elf $(TARGET).nacp
	elf2nro $< $@ $(NROFLAGS)
clean:
	rm -f $(TARGET).elf $(TARGET).nro $(TARGET).nacp $(TARGET).map
