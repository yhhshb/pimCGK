CPU_CC := $(CC)
CPU_OPTS := --std=c11 -Wno-comment -Wno-long-long -O3 `dpu-pkg-config --cflags --libs dpu`
CPU_MODULES := cpu bundled/klib bundled/xoshiro256++ bundled/xoshiro128++
CPU_LIBS	:= -lpthread `dpu-pkg-config --cflags --libs dpu`
CPU_BUILD_DIR := build/cpu
CPU_SRC_DIR := $(foreach item,$(CPU_MODULES),$(item)/src)
CPU_INC_DIR := $(foreach item,$(CPU_MODULES),$(item)/include)
CPU_SRC := $(foreach sdir,$(CPU_SRC_DIR),$(wildcard $(sdir)/*.c))
CPU_INC := $(addprefix -I,$(CPU_INC_DIR))
CPU_BASE := $(foreach sdir,$(CPU_SRC_DIR),$(notdir $(wildcard $(sdir)/*.c)))
CPU_OBJ := $(patsubst %.c,$(CPU_BUILD_DIR)/%.o,$(CPU_BASE))

NR_TASKLETS := 24
STACK_SIZE_DEFAULT := 2560

DPU_CC := dpu-upmem-dpurte-clang
DPU_OPTS := --std=c11 -pedantic-errors -g0 -O3
DPU_MODULES := dpu bundled/fastrange bundled/xoshiro128++
DPU_LIBS := ""
DPU_BUILD_DIR := build/dpu
DPU_SRC_DIR := $(foreach item,$(DPU_MODULES),$(item)/src)
DPU_INC_DIR := $(foreach item,$(DPU_MODULES),$(item)/include)
DPU_SRC := $(foreach sdir,$(DPU_SRC_DIR),$(wildcard $(sdir)/*.c))
DPU_INC := $(addprefix -I,$(DPU_INC_DIR))
DPU_BASE := $(foreach sdir,$(DPU_SRC_DIR),$(notdir $(wildcard $(sdir)/*.c)))
DPU_OBJ := $(patsubst %.c,$(DPU_BUILD_DIR)/%.o,$(DPU_BASE))

# $(info CPU_MODULES = $(CPU_MODULES))
# $(info CPU_SRC_DIR = $(CPU_SRC_DIR))
# $(info CPU_INC_DIR = $(CPU_INC_DIR))
# $(info CPU_BUILD_DIR = $(CPU_BUILD_DIR))

# $(info CPU_INC = $(CPU_INC))
# $(info CPU_SRC = $(CPU_SRC))
# $(info CPU_BASE = $(CPU_BASE))
# $(info CPU_OBJ = $(CPU_OBJ))

# $(info DPU_INC = $(DPU_INC))
# $(info DPU_SRC = $(DPU_SRC))
# $(info DPU_BASE = $(DPU_BASE))
# $(info DPU_OBJ = $(DPU_OBJ))

.PHONY: all checkdirs clean

all: checkdirs build/pimCGK build/dpuSubroutine

build/pimCGK: $(CPU_OBJ)
	$(CPU_CC) $^ -o $@ $(CPU_LIBS)

build/dpuSubroutine: $(DPU_OBJ)
	$(DPU_CC) -DNR_TASKLETS=$(NR_TASKLETS) -DSTACK_SIZE_DEFAULT=$(STACK_SIZE_DEFAULT) $^ -o $@ $(DPU_LIBS)

checkdirs: $(CPU_BUILD_DIR) $(DPU_BUILD_DIR)

$(CPU_BUILD_DIR):
	@mkdir -p $@

$(DPU_BUILD_DIR):
	@mkdir -p $@

clean:
	@rm -rf $(CPU_BUILD_DIR) $(DPU_BUILD_DIR)

.SECONDEXPANSION:
PERCENT = %

$(CPU_OBJ): %.o : $$(filter $$(PERCENT)/$$(notdir %).c, $(CPU_SRC))
	$(CPU_CC) $(CPU_OPTS) $(CPU_INC) -c $< -o $@

$(DPU_OBJ): %.o : $$(filter $$(PERCENT)/$$(notdir %).c, $(DPU_SRC))
	$(DPU_CC) -DNR_TASKLETS=$(NR_TASKLETS) -DSTACK_SIZE_DEFAULT=$(STACK_SIZE_DEFAULT) $(DPU_OPTS) $(DPU_INC) -c $< -o $@

# vpath %.c $(CPU_SRC_DIR)
# vpath %.c $(DPU_SRC_DIR)

# define make-goal-cc
# $1/%.o: %.c
# 	$(CC) $(CPU_OPTS) $(CPU_INC) -c $$< -o $$@
# endef

# define make-goal-dpucc
# $1/%.o: %.c
# 	$(DPU_CC) $(DPU_OPTS) $(DPU_INC) -c $$< -o $$@
# endef

# $(foreach bdir,$(CPU_BUILD_DIR),$(eval $(call make-goal-cc,$(bdir))))
# $(foreach bdir,$(DPU_BUILD_DIR),$(eval $(call make-goal-dpucc,$(bdir))))
# $(foreach bdir,$(DPU_BUILD_DIR),$(eval $(info $(bdir))))