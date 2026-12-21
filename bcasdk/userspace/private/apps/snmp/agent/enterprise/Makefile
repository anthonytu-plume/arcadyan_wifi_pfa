OBJS = enterpriseMain.o

ifeq ($(strip $(BRCM_PKTCBL_SUPPORT)),y)
OBJS += cable/pktcDevEventLogMib.o   \
        cable/pktcEUEEventObjectsMib.o   \
        cable/pktcEUERSTFeaturesMib.o  \
        cable/pktcMtaDevServerMib.o    \
        cable/pktcMtaDevServerMib_DUP1.o    \
        cable/pktcDevEventStatusMib.o   \
        cable/pktcEUERSTProfileMib.o    \
        cable/usmStatsMib.o    \
        cable/pktcDevEvNotificationMib.o    \
        cable/pktcDevEventThrottleMib.o    \
        cable/pktcEUEUsrProfileMib.o    \
        cable/usmUserMib.o    \
        cable/pktcDevEventControlMib.o    \
        cable/pktcEUEDevProfileMib.o    \
        cable/pktcEDVAObjectsMib.o    \
        cable/pktcMtaDevBaseMib.o    \
        cable/pktcMtaDevBaseMib_DUP1.o    \
        cable/vacmMIBObjectsMib.o    \
        cable/pktcDevEventDescrMib.o    \
        cable/pktcEUEProvMgmtObjectsMib.o    \
        cable/pktcMtaDevSecurityMib.o    \
        cable/pktcMtaDevSecurityMib_DUP1.o    \
        cable/pktcSigMibObjectsMib.o    \
        cable/emtaMgmtBaseMib.o    \
        cable/emtaMgmtMaintenanceMib.o    \
        cable/emtaMgmtSignalingControlMib.o    \
        cable/emtaMgmtStatisticsMib.o    \
        cable/sipCallFeaturesMib.o    \
        cable/sipDeviceMib.o    \
        cable/sipEndPntMib.o    \
        cable/eueMgmtBaseMib.o    \
        cable/eueMgmtCodecMib.o    \
        cable/eueMgmtEDVAEndpointMib.o    \
        cable/eueMgmtObjectMib.o    \
        cable/eueMgmtOperatorMib.o    \
        cable/eueMgmtRSTMib.o    \
        cable/eueMgmtUserMib.o    \
        cable/brcmtr104ConformanceMib.o  \
        cable/brcmtr104NotificationsMib.o  \
        cable/brcmtr104ObjectsMib.o  \
        cable/cmEmtaConformanceMib.o  \
        cable/cmEmtaMIBObjectsMib.o  \
        cable/emtaFactorySecurityMib.o  \
        cable/snmpCommunityMIBObjectsMib.o  \
        cable/snmpTargetObjectsMib.o  \
        cable/clPktcUtils.o    \
        cable/clPktc.o
endif


ifeq ($(strip $(BUILD_SNMP_BRCM_CPE_MIB)),y)
OBJS += brcm/brcmCpeMib.o brcm/brcmCpeMibHelper.o
endif

enterprise.o: $(OBJS)
	$(LD) $(EXTRA_LDFLAGS) -r -o $@ $(OBJS)

%.o: %.c Makefile
	$(CC) $(BCM_LD_FLAGS) $(CFLAGS) $(EXTRA_CFLAGS) $(CFLAGS_$@) -c -o $@ $<

clean:
	rm -f $(OBJS) enterprise.o
	rm -f *.o *.d *.d.*
	rm -f */*.o */*.d */*.d.*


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


ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BCM_FSBUILD_DIR)/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR)


LIBS = -ldl
ifneq ($(strip $(BUILD_BRCM_CMS)),)
LIBS += -lcms_msg -lbcm_flashutil -lcms_dal -lxdslctl -latmctl -lbcm_boardct $(CMS_COMMON_LIBS) $(CMS_CORE_LIBS) 
endif
ifneq ($(strip $(BUILD_BRCM_BDK)),)
# The lib list is slightly different in BDK.  Same as voice_md
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))
COMPONENT_LIBS := -lmdm_cbk_voice
LIBS += $(MDM_CORE_LIBS) $(COMPONENT_LIBS) $(CMS_COMMON_LIBS)
endif

INC_PATH = -I$(BUILD_DIR)/userspace/private/apps/snmp/engine/ -I$(BUILD_DIR)/userspace/private/apps/snmp/agent/include
ifeq ($(strip $(BRCM_PKTCBL_SUPPORT)),y)
INC_PATH += -I$(BUILD_DIR)/userspace/private/apps/snmp/agent/include/cable
endif

CFLAGS += $(INC_PATH) $(ALLOWED_INCLUDE_PATHS) $(CMS_LOG_FLAGS)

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

ifeq ($(strip $(SNMP_ATM_MIB)), 1)
CFLAGS+= -DBUILD_SNMP_ATM_MIB
endif

ifeq ($(strip $(SNMP_BRIDGE_MIB)), 1)
CFLAGS+= -DBUILD_SNMP_BRIDGE_MIB
endif


ifeq ($(strip $(BUILD_SNMP_DEBUG)), y)
CFLAGS += -DBUILD_SNMP_DEBUG
endif


ifeq ($(strip $(BUILD_SNMP_BRCM_CPE_MIB)),y)
CFLAGS += -DBRCM_CPE_MIB
endif

ifeq ($(strip $(BRCM_PKTCBL_SUPPORT)),y)
CFLAGS += -DBRCM_PKTCBL_SUPPORT
endif


# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)
