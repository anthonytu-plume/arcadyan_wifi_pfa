include $(PROJECT_DIR)/make.proj_flags

obj-$(CONFIG_BCM_RDPA_GPL)	 := rdpa_gpl.o
SRCS     := $(subst rdpa_gpl.mod.c,,$(notdir $(shell ls $(src)/*.c)))
OBJS 	 := $(SRCS:.c=.o)
-include $(OBJS:.o=.d)
rdpa_gpl-objs = $(OBJS)

ifeq ("$(CONFIG_64BIT)" ,"y")
EXTRA_DEFINES += -DPHYS_ADDR_64BIT
endif

EXTRA_INCLUDES += $(INC_RDP_FLAGS)

ccflags-y += -Werror $(EXTRA_INCLUDES) $(EXTRA_DEFINES) -MMD
ccflags-y += -include rdpa_api.h

