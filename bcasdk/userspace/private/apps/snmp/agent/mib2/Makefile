ifneq ($(strip $(BUILD_XDSLCTL)),)
OBJS = snmpv2Mib.o  ifMib.o RMON.o qBridge.o pBridge.o adsl/vdslMib.o adsl/vdslMibHelper.o
else
OBJS = snmpv2Mib.o  ifMib.o RMON.o qBridge.o pBridge.o 
endif

mib2.o: $(OBJS)
	$(LD) $(EXTRA_LDFLAGS) -r -o $@ $(OBJS)

%.o: %.c Makefile
	$(CC) $(BCM_LD_FLAGS) $(CFLAGS) $(EXTRA_CFLAGS) $(CFLAGS_$@) -c -o $@ $<

clean:
	rm -f $(OBJS) mib2.o
	rm -f *.o *.d *.d.* adsl/*.o adsl/*.d adsl/*.d.*


ifeq ($(BCM_MODULAR_BUILD),)
# Old way: infer location of make.common based on pwd.
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
else
# New Modular Build way: EXT_BUILD_DIR must be set.
# Also point BUILD_DIR to EXT_BUILD_DIR
BUILD_DIR := $(EXT_BUILD_DIR)
include $(EXT_BUILD_DIR)/make.common
endif


ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BCM_FSBUILD_DIR)/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/shared/opensource/include/$(BRCM_BOARD) \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/apps/httpd \
                         -I$(KERNEL_LINKS_DIR)


INC_PATH = -I$(BUILD_DIR)/userspace/private/apps/snmp/engine/ -I$(BUILD_DIR)/userspace/private/apps/snmp/agent/include 
ifeq ($(strip $(BRCM_PKTCBL_SUPPORT)),y)
INC_PATH += -I$(BUILD_DIR)/userspace/private/apps/snmp/agent/include/cable
endif

CFLAGS += $(INC_PATH) $(ALLOWED_INCLUDE_PATHS) $(CMS_LOG_FLAGS) 
#$(CMS_COMPILE_FLAGS)

ifneq ($(strip $(BUILD_TR69_XBRCM)),)
CFLAGS+= -DADSL_MIBOBJ_PLN
endif

ifeq ($(strip $(SNMP_SNMP_MIB)), 1)
CFLAGS+= -DBUILD_SNMP_MIB
endif

ifneq ($(strip $(BUILD_SNMP_SET)),)
CFLAGS+= -DBUILD_SNMP_SET
endif

ifneq ($(strip $(BUILD_XDSLCTL)),)
ifeq ($(strip $(SNMP_ADSL_MIB)), 1)
CFLAGS+= -DBUILD_SNMP_ADSL_MIB
endif
endif

ifneq ($(strip $(BUILD_XDSLCTL)),)
ifeq ($(strip $(SNMP_ATM_MIB)), 1)
CFLAGS+= -DBUILD_SNMP_ATM_MIB
endif
endif

ifeq ($(strip $(SNMP_BRIDGE_MIB)), 1)
CFLAGS+= -DBUILD_SNMP_BRIDGE_MIB
endif


ifeq ($(strip $(BUILD_SNMP_DEBUG)), y)
CFLAGS += -DBUILD_SNMP_DEBUG
endif


# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)
