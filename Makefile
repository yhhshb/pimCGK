OPTS := -pedantic-errors -Wno-comment -Wno-long-long -O3

MODULES   := cpu dpu bundled/fastrange bundled/klib bundled/xoshiro256++ #bundled/edlib
LIBS	  := -lpthread
SRC_DIR   := $(foreach item,$(MODULES),$(item)/src) #$(addprefix $(MODULES),src)
INC_DIR   := $(foreach item,$(MODULES),$(item)/include)
BUILD_DIR := build#$(addprefix build/,$(MODULES))

# $(info MODULES = $(MODULES))
# $(info SRC_DIR = $(SRC_DIR))
# $(info INC_DIR = $(INC_DIR))
# $(info BUILD_DIR = $(BUILD_DIR))

SRC := $(foreach sdir,$(SRC_DIR),$(wildcard $(sdir)/*.c))
# SRC += $(foreach sdir,$(SRC_DIR),$(wildcard $(sdir)/*.cpp))
INC := $(addprefix -I,$(INC_DIR))
BASE := $(foreach sdir,$(SRC_DIR),$(notdir $(wildcard $(sdir)/*.c)))
# BASE += $(foreach sdir,$(SRC_DIR),$(notdir $(wildcard $(sdir)/*.cpp)))
# OBJ       := $(foreach basename,$(BASE),build/$(basename))
OBJ := $(patsubst %.c,build/%.o,$(BASE))
# OBJ += $(patsubst %.cpp,build/%.o,$(BASE))

# $(info INC = $(INC))
# $(info SRC = $(SRC))
# $(info BASE = $(BASE))
# $(info OBJ = $(OBJ))

vpath %.c $(SRC_DIR)
# vpath %.cpp $(SRC_DIR)

define make-goal-cc
$1/%.o: %.c
	$(CC) $(OPTS) $(INC) -c $$< -o $$@
endef

# define make-goal-cxx
# $1/%.o: %.cpp
# 	$(CXX) $(INC) -c $$< -o $$@
# endef

.PHONY: all checkdirs clean

all: checkdirs build/pimCGK

build/pimCGK: $(OBJ)
	$(CC) $^ -o $@ $(LIBS)

checkdirs: $(BUILD_DIR)

$(BUILD_DIR):
	@mkdir -p $@

clean:
	@rm -rf $(BUILD_DIR)

$(foreach bdir,$(BUILD_DIR),$(eval $(call make-goal-cc,$(bdir))))
# $(foreach bdir,$(BUILD_DIR),$(eval $(call make-goal-cxx,$(bdir))))