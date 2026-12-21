
OBJS = agtEngine.o agtMib.o asn1.o snmpCommunity.o agtTransport.o
LIBS = -ldl
ifneq ($(strip $(BUILD_BRCM_CMS)),)
LIBS += $(CMS_CORE_LIBS) $(CMS_COMMON_LIBS)
endif
ifneq ($(strip $(BUILD_BRCM_BDK)),)
# The lib list is slightly different in BDK.  Same as voice_md
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))
COMPONENT_LIBS := -lmdm_cbk_voice
LIBS += $(MDM_CORE_LIBS) $(COMPONENT_LIBS) $(CMS_COMMON_LIBS)
endif

engine.o: $(OBJS)
	$(LD) $(EXTRA_LDFLAGS) -r -o $@ $(OBJS)

%.o: %.c Makefile
	$(CC) $(BCM_LD_FLAGS) $(CFLAGS) $(EXTRA_CFLAGS) $(CFLAGS_$@) -c -o $@ $<

clean:
	rm -f $(OBJS) engine.o
	rm -f *.o *.d *.d.*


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


ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
include $(BUILD_DIR)/make.voice
endif

ifeq ($(strip $(BUILD_SNMP_UDP)), y)
CFLAGS += -DBUILD_SNMP_UDP
endif

ifeq ($(strip $(BUILD_SNMP_EOC)), y)
CFLAGS += -DBUILD_SNMP_EOC
endif

ifeq ($(strip $(BUILD_SNMP_AAL5)), y)
CFLAGS += -DBUILD_SNMP_AAL5
endif

ifeq ($(strip $(BUILD_SNMP_AUTO)), y)
CFLAGS += -DBUILD_SNMP_AUTO
endif

ifeq ($(strip $(BUILD_SNMP_DEBUG)), y)
CFLAGS += -DBUILD_SNMP_DEBUG
endif

ifeq ($(strip $(BUILD_SNMP_TRANSPORT_DEBUG)), y)
CFLAGS += -DBUILD_SNMP_TRANSPORT_DEBUG
endif

ifeq ($(strip $(BUILD_SNMP_LAYER_DEBUG)), y)
CFLAGS += -DBUILD_SNMP_LAYER_DEBUG
endif

ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BCM_FSBUILD_DIR)/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR)

INC_PATH = -I$(BUILD_DIR)/userspace/private/apps/snmp/engine/ -I$(BUILD_DIR)/userspace/private/apps/snmp/agent/include 
ifeq ($(strip $(BRCM_PKTCBL_SUPPORT)),y)
INC_PATH += -I$(BUILD_DIR)/userspace/private/apps/snmp/agent/include/cable
endif

CFLAGS += $(INC_PATH) $(ALLOWED_INCLUDE_PATHS) $(CMS_LOG_FLAGS)


# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)
