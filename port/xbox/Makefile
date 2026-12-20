# reG2 for Original Xbox (OXDK + RXDK-SDL3 + Direct3D 8)
#
# Builds Source/ + port/ + port/xbox/ into build/app_obj/default.xbe using OXDK.
# Usage: make -C port/xbox -j8   (OXDK_DIR=/path/to/OXDK to override)

OXDK_DIR      ?= $(HOME)/OXDK
XBE_TITLE      = reG2
XBE_NAME       = Grand Theft Auto 2 (reG2)
XBE_MODE       = RETAIL
XBE_TITLEID    = 47544132   # "GTA2" in ASCII
XBE_LIMIT64MB ?= no
# The dashboard's picture of the game and of its saves: port/resources/titleimage.bmp as XPR (DXT1), made with
# OXDK's tools/xbx/xbx_convert.py encode.
XBE_TITLEIMAGE = packaging/titleimage.xbx
XBE_SAVEIMAGE  = packaging/titleimage.xbx
OXDK_LIBCXX    = 1
OUTPUT_DIR     = build/app_obj

REG2_DIR := ../..
SDL3_DIR := third_party/RXDK-SDL3
SDL3_LIB := build/libSDL3.a

# Pull the exact upstream game source list from reG2/CMakeLists.txt (excluding ImGuiDebug, NetPlay, NetUi).
GTA2_GAME_SRCS := $(shell python3 list_sources.py --game $(REG2_DIR))
GTA2_NET_SRCS  := $(shell python3 list_sources.py --net $(REG2_DIR))
ENET_SRCS      := $(shell python3 list_sources.py --enet $(REG2_DIR))

# Port game-enhancement sources (everything except Android touch_controls.cpp).
REG2_PORT_SRCS := \
	$(filter-out $(REG2_DIR)/port/src/touch_controls.cpp,$(wildcard $(REG2_DIR)/port/src/*.cpp)) \
	$(REG2_DIR)/port/src/rand/rand.cpp \
	$(REG2_DIR)/port/src/rand/particle.cpp \
	$(REG2_DIR)/port/src/pool/guard.cpp \
	$(REG2_DIR)/port/renderer/gbh_api.cpp \
	$(REG2_DIR)/port/renderer/cmdlog.cpp \
	$(REG2_DIR)/port/renderer/capture.cpp

# Reusable compat modules from reG2/port/compat/src/ (window/log/crt/video/main/guids are replaced by xbox/src/).
REG2_COMPAT_SRCS := \
	$(REG2_DIR)/port/compat/src/dinput.cpp \
	$(REG2_DIR)/port/compat/src/dll.cpp \
	$(REG2_DIR)/port/compat/src/kernel.cpp \
	$(REG2_DIR)/port/compat/src/miles.cpp \
	$(REG2_DIR)/port/compat/src/miles3d.cpp \
	$(REG2_DIR)/port/compat/src/mouse.cpp \
	$(REG2_DIR)/port/compat/src/pad.cpp \
	$(REG2_DIR)/port/compat/src/registry.cpp

# Vendored Bink 1 decoder (bink.c wrapped via xbox_libbink_bink.c to avoid APFS collision with Source/Bink.cpp).
LIBBINK_SRCS := $(filter-out $(REG2_DIR)/port/3rdParty/libbink/bink.c,$(wildcard $(REG2_DIR)/port/3rdParty/libbink/*.c))

# Xbox-specific sources.
XBOX_SRCS := \
	src/xbox_main.cpp \
	src/xbox_d3d8_renderer.cpp \
	src/xbox_video.cpp \
	src/xbox_window.cpp \
	src/xbox_crt.cpp \
	src/xbox_log.cpp \
	src/xbox_crash.cpp \
	src/xbox_kernel_extra.cpp \
	src/xbox_guids.cpp \
	src/xbox_libcxx_extra.cpp \
	src/xbox_bink_compat.cpp \
	src/xbox_libbink_bink.c \
	src/xbox_enet.c

SRCS := \
	$(GTA2_GAME_SRCS) \
	$(GTA2_NET_SRCS) \
	$(ENET_SRCS) \
	$(REG2_DIR)/test.cpp \
	$(REG2_DIR)/StdAfx.cpp \
	$(REG2_PORT_SRCS) \
	$(REG2_COMPAT_SRCS) \
	$(LIBBINK_SRCS) \
	$(XBOX_SRCS) \
	$(OXDK_DIR)/xbox/oxdk/libcxx-shim/libcxx_runtime.cpp

# Common includes and defines.
# Note: include/ comes BEFORE reG2/port/compat/include so <windows.h> resolves to
# xbox/include/windows.h (<xtl.h> + desktop Win32 extras), while <dinput.h>, <ddraw.h>,
# <dplay.h>, <mmsystem.h>, etc. resolve cleanly from reG2/port/compat/include/.
REG2_INCLUDES := \
	-Iinclude \
	-Isdl3_oxdk \
	-I$(SDL3_DIR)/include \
	-I$(SDL3_DIR)/include/build_config \
	-I$(REG2_DIR)/port/net/enet/include \
	-I$(REG2_DIR)/port/net/session \
	-I$(REG2_DIR)/port/net/engine \
	-I$(REG2_DIR)/port/compat/src \
	-I$(REG2_DIR)/port/include \
	-I$(REG2_DIR)/port/renderer \
	-I$(REG2_DIR)/port/src \
	-I$(REG2_DIR)/Source \
	-I$(REG2_DIR)

# NDEBUG as in the other ports' release builds: some of the game's asserts check a pointer before it is set (CarAI.cpp,
# a police car near its target) and a failed assert stops the console.
REG2_DEFINES := \
	-DNDEBUG \
	-DGTA2_XBOX \
	-DGTA2_PORT \
	-DGTA2_PORT_SDL \
	-DGTA2_NET_PLAY \
	-DHAS_OFFSETOF=1 \
	-DENET_CALLBACK= \
	-DBUILD_MSS \
	-DBUILD_BINK \
	-D_CRT_SECURE_NO_WARNINGS \
	-D_CRT_NON_CONFORMING_SWPRINTFS \
	-D_CRT_NONSTDC_NO_WARNINGS \
	-DSDL_DISABLE_ANALYZE_MACROS \
	-DSDL_DISABLE_IMMINTRIN_H

# Exact UB-preserving flags reG2 requires for decompiled VC6 game code.
REG2_CODEGEN := \
	-fasm-blocks -fsigned-char -fno-strict-aliasing -fwrapv \
	-ftrivial-auto-var-init=zero -fno-delete-null-pointer-checks -fno-autolink \
	-w

CFLAGS   += -std=c99 $(REG2_DEFINES) $(REG2_INCLUDES) -w -include include/xbox_c99_math.h
CXXFLAGS += -std=c++20 $(REG2_DEFINES) $(REG2_INCLUDES) $(REG2_CODEGEN) \
            -Wno-address-of-temporary -Wno-c++11-narrowing -Wno-dynamic-exception-spec \
            -include include/xbox_prelude.hpp

# Link against retail XDK libs + xnet.lib + our prebuilt RXDK-SDL3 static archive.
OXDK_LIBS := \
	libcmt.lib libcpmt.lib oldnames.lib xboxkrnl.lib \
	d3d8.lib d3dx8.lib xgraphics.lib dsound.lib xnet.lib xapilib.lib

LIBS := $(SDL3_LIB)

# Extra kernel import used by RXDK-SDL3's SDL_SYS_DelayNS.
LDFLAGS += /alternatename:__imp__KeDelayExecutionThread=__imp__KeDelayExecutionThread@12

# lld-link (20 and 22) crashes writing reG2.exe with XDK 5849's d3d8.lib and dsound.lib, whose zero-initialised data
# sits in their own BSS sections. Folding those into .bss links; the data stays zero-initialised as before.
LDFLAGS += /merge:D3D_URW=.bss /merge:DSOUND_URW=.bss

include $(OXDK_DIR)/oxdk.mk

$(OUTPUT_DIR)/default.xbe: $(XBE_TITLEIMAGE)

# Ensure libSDL3.a is built before linking.
$(OUTPUT_DIR)/$(XBE_TITLE).exe: $(SDL3_LIB)

$(SDL3_LIB):
	$(MAKE) -C sdl3_oxdk -j8

# make package: build/reG2-xbox.zip, a reG2 folder ready to FTP to the console.
PKG_DIR := build/package/reG2

.PHONY: package
package: $(OUTPUT_DIR)/default.xbe
	rm -rf build/package build/reG2-xbox.zip
	mkdir -p $(PKG_DIR)/data
	cp $(OUTPUT_DIR)/default.xbe packaging/README.txt packaging/cmdline.txt $(PKG_DIR)/
	cp packaging/data/PUT_YOUR_GAME_FILES_HERE.txt $(PKG_DIR)/data/
	cp $(REG2_DIR)/port/LICENSE $(PKG_DIR)/LICENSE.txt
	cp $(REG2_DIR)/port/NOTICE $(PKG_DIR)/NOTICE.txt
	{ echo "Third-party code in default.xbe"; echo; \
	  echo "== SDL 3 (RXDK-SDL3), zlib license"; cat $(SDL3_DIR)/LICENSE.txt; echo; \
	  echo "== libbink, LGPL-2.1. Its source is in port/3rdParty/libbink of https://github.com/MrMilenko/reG2"; cat $(REG2_DIR)/port/3rdParty/libbink/LICENSE; echo; \
	  echo "== ENet, MIT license"; cat $(REG2_DIR)/port/net/enet/LICENSE; } > $(PKG_DIR)/THIRD_PARTY.txt
	cd build/package && zip -qrX ../reG2-xbox.zip reG2
	cd build && shasum -a 256 reG2-xbox.zip > reG2-xbox.zip.sha256
	@echo "=== Package: build/reG2-xbox.zip ==="
