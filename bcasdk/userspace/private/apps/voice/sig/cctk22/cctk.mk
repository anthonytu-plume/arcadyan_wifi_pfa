ifneq ($(strip $(BRCM_VOICE_APP_SIP)),)
LOCAL_OPTIONS  := -Wno-error -w -std=c++98

LOCAL_SRCS     := src/ce/cdr/ceCdr.cpp          \
                  src/ce/cdr/ceCdrMgr.cpp       \
                  src/ce/ceMain.cpp             \
                  src/ce/dlg/ceDlg.cpp          \
                  src/ce/fsm/ceFsmBase.cpp      \
                  src/ce/fsm/ceFsmCall.cpp      \
                  src/ce/fsm/ceFsmCallIn.cpp    \
                  src/ce/fsm/ceFsmCallOut.cpp   \
                  src/ce/fsm/ceFsmHold.cpp      \
                  src/ce/fsm/ceFsmPub.cpp       \
                  src/ce/fsm/ceFsmReg.cpp       \
                  src/ce/fsm/ceFsmSub.cpp       \
                  src/ce/fsm/ceFsmXfer.cpp      \
                  src/ce/loc/ceLoc.cpp          \
                  src/ce/res/ceResBase.cpp      \
                  src/ce/res/ceResCall.cpp      \
                  src/ce/res/ceResNot.cpp       \
                  src/ce/res/ceResSub.cpp       \
                  src/ce/res/ceResUser.cpp      \
                  src/ce/uap/ceUap.cpp          \
                  src/cfg/cfgMain.cpp           \
                  src/cfg/cfgConvert.cpp        \
                  src/cfg/cfgEngine.cpp         \
                  src/main/cctkApi.cpp          \
                  src/main/cctkFramework.cpp    \
                  src/mse/mseMain.cpp           \
                  src/ns/br/nsBrApi.cpp         \
                  src/ns/br/nsBrCore.cpp        \
                  src/ns/dlm/nsDlmCore.cpp      \
                  src/ns/nat/nsNatApi.cpp       \
                  src/ns/nat/nsNatKa.cpp        \
                  src/ns/nat/nsNatStun.cpp      \
                  src/ns/sc/nsScCore.cpp        \
                  src/pm/pmObserver.cpp         \
                  src/util/utilData.cpp         \
                  src/util/utilMain.cpp         \
                  src/util/utilMem.cpp          \
                  src/util/utilStr.cpp          \
                  src/util/utilTel.cpp

LOCAL_INCLUDES := src/ce                      \
                  src/ce/cdr                  \
                  src/ce/dlg                  \
                  src/ce/fsm                  \
                  src/ce/loc                  \
                  src/ce/res                  \
                  src/ce/uap                  \
                  src/cfg                     \
                  src/cfg/extcfg              \
                  src/main                    \
                  src/mse                     \
                  src/ns/br                   \
                  src/ns/dlm                  \
                  src/ns/nat                  \
                  src/ns/sc                   \
                  src/util                    \
                  src/pm

# Externally-available configs and interfaces
$(call add-inc, $(LOCAL_DIR)/cfginc)
$(call add-inc, $(LOCAL_DIR)/inc)

# These are required in order to expose the internal CCTK structures to CMGR
$(call add-inc, $(LOCAL_DIR)/src/cfg)
$(call add-inc, $(LOCAL_DIR)/src/main)
$(call add-inc, $(LOCAL_DIR)/src/ce)
$(call add-inc, $(LOCAL_DIR)/src/mse)
$(call add-inc, $(LOCAL_DIR)/src/util)
$(call add-inc, $(LOCAL_DIR)/src/pm)
$(call add-inc, $(LOCAL_DIR)/src/ns/nat)
$(call add-inc, $(LOCAL_DIR)/src/ns/sc)
$(call add-inc, $(LOCAL_DIR)/src/ns/br)

endif
