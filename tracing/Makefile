ifndef PIN_ROOT
$(error Set PIN_ROOT to the Intel Pin toolkit directory)
endif
CONFIG_ROOT := $(PIN_ROOT)/source/tools/Config
include $(CONFIG_ROOT)/makefile.config
TOOL_ROOTS := fscale_trace
TOOL_CXXFLAGS += -std=c++17 -I$(abspath ../simulator/inc)

include $(TOOLS_ROOT)/Config/makefile.default.rules

$(OBJDIR)fscale_trace$(OBJ_SUFFIX): ../simulator/inc/trace_instruction.h
