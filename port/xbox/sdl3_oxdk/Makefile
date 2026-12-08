# Build RXDK-SDL3 as a static library (../build/libSDL3.a) using OXDK.
OXDK_DIR   ?= /Users/milenko/OXDK
OXDK_ROOT  := $(OXDK_DIR)
OXDK_XBOX_DIR := $(OXDK_DIR)/xbox
XDK_DIR    ?= $(OXDK_XBOX_DIR)/xdk

include $(OXDK_DIR)/common/toolchain.mk

CLANG   ?= $(call oxdk-tool,clang)
LLVM_AR ?= $(call oxdk-tool,llvm-ar)

SDL3_DIR  := ../third_party/RXDK-SDL3
BUILD_DIR := ../build/sdl3_obj
LIB_OUT   := ../build/libSDL3.a

# Pull the exact xboxog source list from rxdk.project.json, swapping out the
# three picolibc/POSIX files for our MS XDK XAPI implementations.
RAW_SRCS := $(shell python3 -c 'import json; d=json.load(open("$(SDL3_DIR)/rxdk.project.json")); print(" ".join(d["sources"]))')
DROP_SRCS := \
	src/filesystem/posix/SDL_sysfsops.c \
	src/filesystem/xboxog/SDL_sysfilesystem.c \
	src/time/unix/SDL_systime.c \
	src/video/yuv2rgb/yuv_rgb_sse.c \
	src/main/xboxog/SDL_sysmain_runapp.c \
	src/video/xboxog/SDL_xboxogkeyboard.c \
	src/video/xboxog/SDL_xboxogmouse.c

SDL3_SRCS := $(addprefix $(SDL3_DIR)/,$(filter-out $(DROP_SRCS),$(RAW_SRCS)))
OXDK_SRCS := SDL_oxdk_filesystem.c SDL_oxdk_fsops.c SDL_oxdk_time.c SDL_oxdk_stubs.c

ALL_SRCS := $(SDL3_SRCS) $(OXDK_SRCS)

# Flatten object names using path hash/mangling to avoid any basename collisions.
obj_path = $(BUILD_DIR)/$(subst /,__,$(patsubst ../third_party/RXDK-SDL3/%,%,$(1:.c=.obj)))
OBJS := $(foreach s,$(ALL_SRCS),$(call obj_path,$(s)))

# Use the same OXDK libc++ cshim (snprintf/vsnprintf/stdint) and XDK headers.
OXDK_CLANG_RES := $(shell $(CLANG) -print-resource-dir)/include

CFLAGS := \
	-target i386-pc-windows-msvc -march=pentium3 \
	-fms-extensions -fms-compatibility -fms-compatibility-version=19.00 \
	-O2 -c \
	-DXBOX -D_XBOX -D__XBOX__ -D_X86_ -DWIN32_LEAN_AND_MEAN -D_NTOS_ -D_MT -D_LIB -DNDEBUG \
	-DSDL_STATIC_LIB -DSDL_DISABLE_IMMINTRIN_H -U__SSE__ -U__MMX__ \
	-fno-builtin-exp2 -fno-builtin-exp2f -fno-builtin-log2 -fno-builtin-log2f \
	-Xclang -fdefault-calling-conv=stdcall \
	-w \
	-I. \
	-I$(SDL3_DIR)/include \
	-I$(SDL3_DIR)/include/build_config \
	-I$(SDL3_DIR)/src \
	-isystem $(OXDK_XBOX_DIR)/oxdk/libcxx-cshim \
	-isystem $(OXDK_CLANG_RES) \
	-isystem $(XDK_DIR)/include \
	-include SDL_build_config_xboxog.h \
	-include sdl3x_oxdk_shim.h

.PHONY: all clean

all: $(LIB_OUT)

$(LIB_OUT): $(OBJS)
	@mkdir -p $(dir $@)
	$(LLVM_AR) rcs $@ $^
	@echo "=== Built $(LIB_OUT) ($(words $(OBJS)) objects) ==="

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

define make_rule
$(call obj_path,$(1)): $(1) | $(BUILD_DIR)
	@$(CLANG) $$(CFLAGS) -o $$@ $$<
endef

$(foreach s,$(ALL_SRCS),$(eval $(call make_rule,$(s))))

clean:
	rm -rf $(BUILD_DIR) $(LIB_OUT)
