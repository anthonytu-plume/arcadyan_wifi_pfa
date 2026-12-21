include $(PROJECT_DIR)/make.proj_flags
include $(TOP_DIR)/make.common

CPP_SRCS := $(notdir $(shell ls *.cpp))
CPP_OBJS := $(CPP_SRCS:.cpp=.o)
C_SRCS := $(notdir $(shell ls *.c))
C_OBJS := $(C_SRCS:.c=.o)

OBJS := $(CPP_OBJS) $(C_OBJS)
-include $(OBJS:.o=.d)

CFLAGS = $(COMMON_CFLAGS) $(PROJ_CFLAGS) -DRDP_SIM -MMD
CPPFLAGS = $(COMMON_CFLAGS) $(PROJ_CFLAGS) -DRDP_SIM -MMD
LIB = $(PROJ_RDD_TARGET)/librdd.a
LABELS_HEADER = $(PROJECT_DIR)/firmware_bin/rdd_runner_labels.h

ifeq ("$(CONFIG_SYSTEM)", "sim")
	CFLAGS += -g -std=gnu99 $(HOST_PLATFORM_FLAGS)
	CPPFLAGS += -g -std=gnu++11 -DNO_SYSC
	LFLAGS = $(HOST_PLATFORM_FLAGS) -g
	ARLAGS = -s
endif

all: lib
	echo "Done building RDD lib"

validate:
	$(VALIDATE_FILES) rdd_*.[c,h]

lib: validate $(OBJS)
	$(AR) $(LIB) $(OBJS)

$(C_OBJS): %.o : %.c $(LABELS_HEADER)
	ls $<
	$(CC) $(CFLAGS) $< -o $@ $(LFLAGS)

$(CPP_OBJS): %.o : %.cpp $(LABELS_HEADER)
	ls $<
	$(CC) $(CPPFLAGS) $< -o $@ $(LFLAGS)

clean:
	rm -rf $(LIB) $(OBJS)
