OPTS := --std=c11 -Wno-comment -Wno-long-long -O3 `dpu-pkg-config --cflags --libs dpu`#-pedantic-errors
DPU_OPTS := --std=c11 -pedantic-errors -O3

BUILD_DIR := build/cpu
DPU_BUILD_DIR := build/dpu

MODULES := cpu bundled/klib bundled/xoshiro256++ bundled/xoshiro128++
LIBS	:= -lpthread `dpu-pkg-config --cflags --libs dpu`
SRC_DIR := $(foreach item,$(MODULES),$(item)/src)
INC_DIR := $(foreach item,$(MODULES),$(item)/include)

DPU_CC := dpu-upmem-dpurte-clang
NR_TASKLETS := 11
STACK_SIZE_DEFAULT := 64
DPU_MODULES := dpu bundled/fastrange
DPU_LIBS := ""
DPU_SRC_DIR := $(foreach item,$(DPU_MODULES),$(item)/src)
DPU_INC_DIR := $(foreach item,$(DPU_MODULES),$(item)/include)

# $(info MODULES = $(MODULES))
# $(info SRC_DIR = $(SRC_DIR))
# $(info INC_DIR = $(INC_DIR))
# $(info BUILD_DIR = $(BUILD_DIR))

SRC := $(foreach sdir,$(SRC_DIR),$(wildcard $(sdir)/*.c))
INC := $(addprefix -I,$(INC_DIR))
BASE := $(foreach sdir,$(SRC_DIR),$(notdir $(wildcard $(sdir)/*.c)))
OBJ := $(patsubst %.c,$(BUILD_DIR)/%.o,$(BASE))

DPU_SRC := $(foreach sdir,$(DPU_SRC_DIR),$(wildcard $(sdir)/*.c))
DPU_INC := $(addprefix -I,$(DPU_INC_DIR))
DPU_BASE := $(foreach sdir,$(DPU_SRC_DIR),$(notdir $(wildcard $(sdir)/*.c)))
DPU_OBJ := $(patsubst %.c,$(DPU_BUILD_DIR)/%.o,$(DPU_BASE))

# $(info INC = $(INC))
# $(info SRC = $(SRC))
# $(info BASE = $(BASE))
# $(info OBJ = $(OBJ))

# $(info DPU_INC = $(DPU_INC))
# $(info DPU_SRC = $(DPU_SRC))
# $(info DPU_BASE = $(DPU_BASE))
# $(info DPU_OBJ = $(DPU_OBJ))

vpath %.c $(SRC_DIR)
# vpath %.c $(DPU_SRC_DIR)

define make-goal-cc
$1/%.o: %.c
	$(CC) $(OPTS) $(INC) -c $$< -o $$@
endef

define make-goal-dpucc
$1/%.o: %.c
	$(DPU_CC) $(DPU_OPTS) $(DPU_INC) -c $(DPU_SRC) -o $$@
endef

.PHONY: all checkdirs clean

all: checkdirs build/pimCGK build/dpuSubroutine

build/pimCGK: $(OBJ)
	$(CC) $^ -o $@ $(LIBS)

build/dpuSubroutine: $(DPU_OBJ)
	$(DPU_CC) -DNR_TASKLETS=$(NR_TASKLETS) -DSTACK_SIZE_DEFAULT=$(STACK_SIZE_DEFAULT) $^ -o $@ $(DPU_LIBS)

checkdirs: $(BUILD_DIR) $(DPU_BUILD_DIR)

$(BUILD_DIR):
	@mkdir -p $@

$(DPU_BUILD_DIR):
	@mkdir -p $@

clean:
	@rm -rf $(BUILD_DIR)

$(foreach bdir,$(BUILD_DIR),$(eval $(call make-goal-cc,$(bdir))))
$(foreach bdir,$(DPU_BUILD_DIR),$(eval $(call make-goal-dpucc,$(bdir))))
# $(foreach bdir,$(DPU_BUILD_DIR),$(eval $(info $(bdir))))