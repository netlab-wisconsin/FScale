ROOT_DIR = $(patsubst %/,%,$(dir $(abspath $(firstword $(MAKEFILE_LIST)))))

# Portable runtime toggle:
# - PORTABLE=1 links libstdc++/libgcc statically to reduce GLIBCXX mismatch risk
# - This does NOT remove glibc runtime dependency. Build on the oldest target distro for glibc compatibility.
PORTABLE ?= 0

# Full static toggle:
# - FULL_STATIC=1 attempts fully static linking (including libc)
# - Requires static archives for all dependencies in the current toolchain.
FULL_STATIC ?= 0

CPPFLAGS += -MMD -I$(ROOT_DIR)/inc
# DRAMSim3 include 경로 추가
CPPFLAGS += -I$(ROOT_DIR)/DRAMsim3/src -I$(ROOT_DIR)/DRAMsim3/ext/headers
CXXFLAGS += --std=c++17 -O3 -Wall -Wextra -Wshadow -Wpedantic -Wno-reorder -Wno-shadow -w -g -DDEBUG_PRINT

ifeq ($(PORTABLE),1)
CXXFLAGS += -static-libstdc++ -static-libgcc
endif

# vcpkg integration
TRIPLET_DIR = $(patsubst %/,%,$(firstword $(filter-out $(ROOT_DIR)/vcpkg_installed/vcpkg/, $(wildcard $(ROOT_DIR)/vcpkg_installed/*/))))
CPPFLAGS += -isystem $(TRIPLET_DIR)/include
LDFLAGS  += -L$(TRIPLET_DIR)/lib -L$(TRIPLET_DIR)/lib/manual-link

# DRAMSim3 library path 추가
LDFLAGS += -L$(ROOT_DIR)/DRAMsim3
DRAMSIM3_LIBRARY ?= $(ROOT_DIR)/DRAMsim3/libdramsim3.a
LDLIBS   += -llzma -lz -lbz2 -lfmt
# DRAMSim3 라이브러리 정적 링크로 변경
LDLIBS   += $(DRAMSIM3_LIBRARY)

ifeq ($(FULL_STATIC),1)
CXXFLAGS += -static-libstdc++ -static-libgcc
LDFLAGS  += -static
# Prefer explicit static archives from vcpkg to avoid shared-lib resolution.
LDLIBS   := $(TRIPLET_DIR)/lib/liblzma.a $(TRIPLET_DIR)/lib/libz.a $(TRIPLET_DIR)/lib/libbz2.a $(TRIPLET_DIR)/lib/libfmt.a $(DRAMSIM3_LIBRARY) -lpthread -ldl -lm
endif

.phony: all all_execs clean configclean test makedirs

test_main_name=$(ROOT_DIR)/test/bin/000-test-main

all: all_execs

# Generated configuration makefile contains:
#  - $(executable_name), the list of all executables in the configuration
#  - $(build_dirs), the list of all directories that hold executables
#  - $(build_objs), the list of all object files corresponding to core sources
#  - $(module_dirs), the list of all directories that hold module object files
#  - $(module_objs), the list of all object files corresponding to modules
#  - All dependencies and flags assigned according to the modules
include _configuration.mk

all_execs: $(filter-out $(test_main_name), $(executable_name))

# Remove all intermediate files
clean:
	@-find src test .csconfig $(module_dirs) \( -name '*.o' -o -name '*.d' \) -delete &> /dev/null
	@-$(RM) inc/champsim_constants.h
	@-$(RM) inc/cache_modules.h
	@-$(RM) inc/ooo_cpu_modules.h
	@-$(RM) src/core_inst.cc
	@-$(RM) $(test_main_name)

# Remove all configuration files
configclean: clean
	@-$(RM) -r $(module_dirs) _configuration.mk

# Make directories that don't exist
# exclude "test" to not conflict with the phony target
$(filter-out test, $(sort $(build_dirs) $(module_dirs))): | $(dir $@)
	-mkdir $@

# All .o files should be made like .cc files
$(build_objs) $(module_objs):
	$(COMPILE.cc) $(OUTPUT_OPTION) $<

# Add address sanitizers for tests
#$(test_main_name): CXXFLAGS += -fsanitize=address -fno-omit-frame-pointer
$(test_main_name): CXXFLAGS += -g3 -Og -Wconversion
$(test_main_name): LDLIBS   += -lCatch2Main -lCatch2

# Link test executable
$(test_main_name):
	$(LINK.cc) $(LDFLAGS) -o $@ $(filter-out %/main.o, $^) $(LOADLIBES) $(LDLIBS)

# Link main executables
$(filter-out $(test_main_name), $(executable_name)):
	$(LINK.cc) $(LDFLAGS) -o $@ $^ $(LOADLIBES) $(LDLIBS)

# Tests: build and run
test: $(test_main_name)
	$(test_main_name)

pytest:
	PYTHONPATH=$(PYTHONPATH):$(shell pwd) python3 -m unittest discover -v --start-directory='test/python'

-include $(foreach dir,$(wildcard .csconfig/*/) $(wildcard .csconfig/test/*/),$(wildcard $(dir)/obj/*.d))

