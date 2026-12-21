ifneq ($(strip $(BRCM_VOICE_APP_SIP)),)
LOCAL_SRCS := src/cmgrApi.c               \
              src/fsm/cmFsm.c             \
              src/fsm/cmFsmCctk.c         \
              src/fsm/cmFsmPhy.c          \
              src/fsm/cmFsmTmr.c          \
              src/main/cmAccount.c        \
              src/main/cmCfg.c            \
              src/main/cmFeat.c           \
              src/main/cmMain.c           \
              src/main/cmMap.c            \
              src/main/cmPhy.c            \
              src/prof/cmProf.c           \
              src/res/cmCctkAccnt.c       \
              src/res/cmCdr.c             \
              src/res/cmDm.c              \
              src/res/cmSes.c             \
              src/res/cmTmr.c             \
              src/res/cmUsr.c             \
              src/util/cmDate.c           \
              src/util/cmShow.c           \
              src/util/cmUtil.c           \
              src/util/cmCctkCfg.c

LOCAL_INCLUDES := inc/priv

$(call add-inc, $(LOCAL_DIR)/inc/pub)
$(call add-inc, $(LOCAL_DIR)/cfginc)

# For some reason some headers from here are required by external modules - this should be fixed in the future.
$(call add-inc, $(LOCAL_DIR)/inc/priv)

endif
