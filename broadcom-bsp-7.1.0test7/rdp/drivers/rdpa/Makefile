RDP_TARGET		        ?= target

# When building FC & PRV - need to update the project dir for PRV
ifneq (,$(findstring PRV,$(obj)))
PROJECT_DIR := $(subst FC,PRV,$(PROJECT_DIR))
endif

include $(PROJECT_DIR)/make.proj_flags
-include $(PROJECT_DIR)/$(RDP_TARGET)/rdpa/make.proj_objs
ifeq ("$(CONFIG_SYSTEM)", "sim")
include $(TOP_DIR)/make.common
endif

# Set the following options according to configuration
CONFIG_SYSTEM		?= sim
CONFIG_BDMF_DEBUG	?= y
CONFIG_EDITLINE		?= n

ifneq (x"$(V)", x"1")
	SILENT_BUILD = @
endif

ifeq ("$(CONFIG_SYSTEM)", "sim")
	BUILDARCH=$(shell uname -i)
	CC 	   ?= gcc
	AR	   ?= ar 
	_CFLAGS = -g -Wall -Werror -Werror=undef -std=gnu99 $(HOST_PLATFORM_FLAGS) $(COMMON_CFLAGS) $(EXTRA_DEFINES) -DBDMF_SYSTEM_SIM -DRDP_SIM
	LFLAGS = $(HOST_PLATFORM_FLAGS) -g -D$(PLATFORM) 
	ARLAGS = -s 
	LIBS   = -L$(PROJ_BDMF_TARGET) -L$(PROJ_RDD_TARGET) -L$(PROJ_RDP_SUBSYS_TARGET) -lrdd -lrdpsubsys -lbdmf -lrdd -lrt -lpthread -lstdc++
endif

OBJS = rdpa_module.o $(RDPA_OBJS) misc_shell.o rdpa_module_fini.o

ifeq ("$(CONFIG_SYSTEM)", "linux")
    RDD_SRCS := $(notdir $(shell ls $(PROJECT_DIR)/$(RDP_TARGET)/rdd/*.c))
    RDD_OBJS := $(join $(addsuffix ../rdd/, $(dir $(RDD_SRCS))), $(notdir $(RDD_SRCS:.c=.o)))
    SUBSYS_SRCS := $(notdir $(shell ls $(PROJECT_DIR)/$(RDP_TARGET)/rdp_subsystem/*.c))
    SUBSYS_OBJS := $(join $(addsuffix ../rdp_subsystem/, $(dir $(SUBSYS_SRCS))), $(notdir $(SUBSYS_SRCS:.c=.o)))
ifneq (,$(findstring XRDP,$(PROJ_DEFS)))
ifeq ("$(CONFIG_64BIT)" ,"y")
    EXTRA_DEFINES += -DPHYS_ADDR_64BIT
endif
ifneq ($(CONFIG_BCM_WLAN),)
    EXTRA_DEFINES += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/bcm9$(BRCM_CHIP)/include
    EXTRA_DEFINES += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/bcm9$(BRCM_CHIP)/main/src/include
    EXTRA_DEFINES += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/shared/impl1
    EXTRA_DEFINES += -DDSLCPE -DBCMDRIVER -DPKTC
endif
endif
    EXTRA_DEFINES += -DBDMF_SYSTEM_LINUX -DUSE_BDMF_SHELL 
    ifneq ("$(CONFIG_BCM_RDPA_GPL)",)
		EXTRA_DEFINES += -DBDMF_DRIVER_GPL_LAYER
    endif

    ifneq ($(CONFIG_BCM_GLB_COHERENCY),)
		EXTRA_DEFINES += -DCONFIG_BCM_CACHE_COHERENCY
    endif 

    # In RDPA we can have 2 different PROJECT_DIR for FC and PRV. So general INC_RDP_FLAGS from main make.common can't 
    # be used and needed here includes and project defines per RDP_PROJECT.
    INC_RDPA_FLAGS = \
                -I$(PROJECT_DIR)/target/bdmf/system \
                -I$(PROJECT_DIR)/target/bdmf/system/linux \
                -I$(PROJECT_DIR)/target/bdmf/system/linux/ce \
                -I$(PROJECT_DIR)/target/bdmf/framework \
                -I$(PROJECT_DIR)/target/bdmf/shell \
                -I$(PROJECT_DIR)/target/rdp_subsystem \
                -I$(PROJECT_DIR)/target/rdp_subsystem/RU \
                -I$(PROJECT_DIR)/target/rdpa \
                -I$(PROJECT_DIR)/target/rdpa_gpl \
                -I$(PROJECT_DIR)/target/rdd

	INC_GENERAL_FLAGS := $(subst rdp_flags.txt,rdp_general_flags.txt,$(INC_RDP_FLAGS))

    ccflags-y = -Werror -Wimplicit-fallthrough -Wvla $(INC_RDPA_FLAGS) $(INC_GENERAL_FLAGS) $(PROJ_DEFS) $(RDP_PROJ_DEFS) $(EXTRA_DEFINES) --include bdmf_system_common.h
    
    RDPA_KO_NAME ?= rdpa
    OBJS += $(RDD_OBJS)
    OBJS += $(SUBSYS_OBJS)
    $(RDPA_KO_NAME)-objs = $(OBJS)

    # GCC 13 fixes
    GCC_VERSION_MAJOR=$(shell $(CC) -dumpversion | awk -F. '{print $$1}')
    GCC_VERSION_MAJOR_GE_12=$(shell test $(GCC_VERSION_MAJOR) -ge 12 && echo -n "y" || echo -n "n")
    ifeq ("$(GCC_VERSION_MAJOR_GE_12)", "y")
        ccflags-y += -Wno-enum-int-mismatch
    endif
endif

_CFLAGS += $(PROJ_CFLAGS)

ifeq ("$(CONFIG_SYSTEM)", "sim")
	RDPA_OBJS += rdpa_main.o 
	RDPA_OBJS += rdpa_sim.o

ifeq ($(PKTRUNNER_UT_SIM),y)
  ifeq ($(PKTRNR_IMPL),impl1)
    RDPA_OBJS += pktrunner_sim.o
  else
    RDPA_OBJS += pktrunner_ucast.o pktrunner_mcast.o pktrunner_l2_ucast.o
    RDPA_OBJS += cmdlist_driver.o cmdlist_sim.o cmdlist_fpe.o cmdlist_ucast.o cmdlist_l2_ucast.o
    RDPA_OBJS += fcache_fpe_ut.o
  endif
    RDPA_OBJS += rdpa_mw_blog_parse.o rdpa_mw_qos.o \
                 pktrunner_common.o pktrunner_proto.o
    RDPA_OBJS += pktrunner_wlan.o
    RDPA_OBJS += rdpa_blog.o

    _CFLAGS +=	-I$(PKTRNR_SOURCE_DIR) \
                -I$(PKTRNR_SHARED_DIR) \
                -I$(CMDLIST_SOURCE_DIR) \
                -I$(TOP_DIR)/drivers/rdpa \
                $(PKTRUNNER_SIM_INCLUDES) \
                -DCC_PKTRUNNER_IPV6 \
                -DCC_CMDLIST_IPV6

  ifeq ($(PKTRNR_IMPL),impl2)
    _CFLAGS += -I$(FPE_SOURCE_DIR)
  endif

ifeq ("$(CONFIG_XPE_PKTMOD)","y")
     RDPA_OBJS += xpe_api.o
    _CFLAGS += -DCONFIG_BCM_CMDLIST_XPE

xpe_api.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/xpe_api.c
else
     RDPA_OBJS += gpe_api.o
    _CFLAGS += -DCONFIG_BCM_CMDLIST_GPE

gpe_api.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/gpe_api.c
endif

pktrunner_proto.c:
	$(LN) $(PKTRNR_SOURCE_DIR)/pktrunner_proto.c

pktrunner_sim.c:
	$(LN) $(PKTRNR_SOURCE_DIR)/pktrunner_sim.c

pktrunner_ucast.c:
	$(LN) $(PKTRNR_SOURCE_DIR)/pktrunner_ucast.c

pktrunner_mcast.c:
	$(LN) $(PKTRNR_SOURCE_DIR)/pktrunner_mcast.c

pktrunner_l2_ucast.c:
	$(LN) $(PKTRNR_SOURCE_DIR)/pktrunner_l2_ucast.c

pktrunner_wlan.c:
	$(LN) $(PKTRNR_SHARED_DIR)/pktrunner_wlan.c

pktrunner_common.c:
	$(LN) $(PKTRNR_SHARED_DIR)/pktrunner_common.c

cmdlist_driver.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/cmdlist_driver.c

cmdlist_sim.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/cmdlist_sim.c

cmdlist_ucast.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/cmdlist_ucast.c

cmdlist_l2_ucast.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/cmdlist_l2_ucast.c

cmdlist_fpe.c:
	$(LN) $(CMDLIST_SOURCE_DIR)/cmdlist_fpe.c

rdpa_mw_blog_parse.c:
	$(LN) $(RDPA_MW_SOURCE_DIR)/rdpa_mw_blog_parse.c

rdpa_mw_qos.c:
	$(LN) $(RDPA_MW_SOURCE_DIR)/rdpa_mw_qos.c

fcache_fpe.c:
	$(LN) $(FPE_SOURCE_DIR)/fcache_fpe.c

fcache_fpe.h:
	$(LN) $(FPE_SOURCE_DIR)/fcache_fpe.h
endif
endif

ifeq ("$(CONFIG_BDMF_DEBUG)", "y")
    EXTRA_DEFINES += -DBDMF_DEBUG
endif

ifeq ("$(CONFIG_EDITLINE)", "y")
	EXTRA_DEFINES += -DBDMF_EDITLINE
	LIBS +=  -ledit -ltermcap
endif

# Autogenerated headers and gpl shim location
RDPA_GPL_DIR 	= $(PROJECT_DIR)/$(RDP_TARGET)/rdpa_gpl
RDPA_INC_DIR 	= $(PROJECT_DIR)/$(RDP_TARGET)/rdpa_gpl
RDPA_GPL_AG_DIR = $(PROJECT_DIR)/$(RDP_TARGET)/rdpa_gpl/new_ag
RDPA_USR_HOME_DIR = $(DRIVERS_DIR)/rdpa_user
RDPA_USR_DIR    = $(RDPA_USR_HOME_DIR)/include/autogen
RDPA_USR_AG_DIR = $(PROJECT_DIR)/$(RDP_TARGET)/rdpa_user/new_ag
AGH_DONE    	= $(RDPA_GPL_DIR)/agh_generated
UPD_LICENSE     = $(PERL) $(TOOLS_BIN)/update_licenses.pl
RDPA_AG_DIR 	= $(DRIVERS_DIR)/rdpa_gpl/include/autogen
RDP_UT_PY_DIR  ?= $(PROJECT_DIR)/$(RDP_TARGET)/ut/ag

# 
# Simulation build
#
ifeq ("$(CONFIG_SYSTEM)", "sim")

all: sim_all

sim_all: build_and_generate_headers rebuild

# Special rule for fcache_fpe_ut.o to ignore Linux warnings from Blog API
# This must come before the general pattern rule
ifeq ($(PKTRNR_IMPL),impl2)
fcache_fpe_ut.o: $(RDPA_SRC_DIR)/sim/fcache_fpe_ut.c fcache_fpe.c fcache_fpe.h
	@echo "Building fcache_fpe_ut.o with Warnings ignored..."
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -Wno-error -c -o $@ $<
endif

# General pattern rule for all other object files
$(filter-out fcache_fpe_ut.o, $(OBJS)): %.o: %.c
	$(SILENT_BUILD)$(VALIDATE_FILES) $<
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

$(PROJ_RDPA_TARGET)/%.d: %.c Makefile
	$(SILENT_BUILD)$(CC) -MM -MT $(PROJ_RDPA_TARGET)/$(<:.c=.o) $(_CFLAGS) $< | sed 's,\($*\.o\)[ :]*,\1 $@ : ,g' > $@

-include $(OBJS:.o=.d)

endif

validate:
	$(SILENT_BUILD)$(VALIDATE_FILES) *.h
	$(SILENT_BUILD)$(VALIDATE_FILES) $(RDPA_INC_DIR)/*.h

build_and_generate_headers: $(PROJ_RDPA_TARGET)/rdpa agh

rebuild: validate $(PROJ_RDPA_TARGET)/rdpa

$(PROJ_RDPA_TARGET)/rdpa: $(OBJS) $(PROJ_RDP_SUBSYS_TARGET)/librdpsubsys.a $(PROJ_RDD_TARGET)/librdd.a $(PROJ_BDMF_TARGET)/libbdmf.a
	$(SILENT_BUILD)$(CC) -o $@ $(LFLAGS) $(OBJS) $(LIBS)

agh: $(AGH_DONE)

lib: $(OBJS)
	$(AR) $(PROJ_RDPA_TARGET)/librdpa.a $(OBJS)

$(AGH_DONE): *.c $(RDPA_INC_DIR)/*.h $(PROJ_BDMF_TARGET)/libbdmf.a $(PROJ_RDPA_TARGET)/rdpa
	$(SILENT_BUILD)rm -f $(RDP_UT_PY_DIR)/*.py

	sed "s@AG_INC_DIR@$(RDPA_GPL_AG_DIR)@" gen_headers.bdmf | \
		sed "s@AG_GPL_DIR@$(RDPA_GPL_AG_DIR)@" | \
		sed "s@UT_PY_DIR@$(RDP_UT_PY_DIR)@" | \
		sed "s@AG_USR_DIR@$(RDPA_USR_AG_DIR)@" | $(PROJ_RDPA_TARGET)/rdpa
	$(SILENT_BUILD)$(UPD_LICENSE) --stage=1 $(RDPA_GPL_AG_DIR)
	$(SILENT_BUILD)$(UPD_LICENSE) --stage=1 $(RDPA_USR_AG_DIR)
	$(SILENT_BUILD)touch $(AGH_DONE) 

clean:
	$(SILENT_BUILD)rm -fr $(PROJ_RDPA_TARGET)/*.[o,d]
	$(SILENT_BUILD)rm -fr $(PROJ_RDPA_TARGET)/*~
	$(SILENT_BUILD)rm -fr $(PROJ_RDPA_TARGET)/*.ko
	$(SILENT_BUILD)rm -fr $(PROJ_RDPA_TARGET)/rdpa.mod.c modules.order $(PROJ_RDPA_TARGET)/Module.symvers $(PROJ_RDPA_TARGET)/.tmp_versions
	$(SILENT_BUILD)rm -fr $(PROJ_RDPA_TARGET)/.*.cmd
	$(SILENT_BUILD)rm -fr $(PROJ_RDPA_TARGET)/rdpa
	$(SILENT_BUILD)rm -f  $(RDP_UT_PY_DIR)/*.py

ifeq ($(PKTRUNNER_UT_SIM),y)
rdpa_blog.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

pktrunner_sim.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

pktrunner_proto.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

pktrunner_ucast.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

pktrunner_mcast.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

pktrunner_l2_ucast.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

cmdlist_ucast.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

cmdlist_l2_ucast.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

cmdlist_fpe.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

gpe_api.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

pktrunner_wlan.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

cmdlist_driver.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

cmdlist_sim.o:
	$(SILENT_BUILD)$(CC) $(_CFLAGS) -c -o $@ $<

endif
