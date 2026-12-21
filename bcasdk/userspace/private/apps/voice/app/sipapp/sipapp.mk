do_build =
ifneq ($(strip $(BRCM_VOICE_APP_SIP)),)
  do_build = yes
endif

# Build app
ifneq ($(strip $(do_build)),)

  # Add generic sources
  LOCAL_SRCS := voiceMsgProcess.c          \
              voiceMainFsm.c             \
              voiceMainTask.c            \
              voiceSysAccess.c           \
              voiceUtil.c                \
              voiceCmSigLog.c

  # Add Audio wakewordengine interface support
  ifneq ($(strip $(BUILD_AVS_DEVICE_SDK)),)
    LOCAL_SRCS += voiceWakeWordEngine.c
  endif # BUILD_AVS_DEVICE_SDK


  # Add TR104 dependent sources
  ifneq ($(strip $(BUILD_DM_TR104_V1)),)
    LOCAL_SRCS += voiceCmInterface.c         \
                  voiceCmInterfaceFeature.c  \
                  voiceDispatch.c            \
                  voiceDispatchRouting.c
  else # BUILD_DM_TR104_V1
  LOCAL_SRCS += voiceCmInterface2.c         \
                voiceCmInterfaceFeature2.c  \
                voiceDispatch2.c            \
                voiceDispatchRouting2.c     \
                voiceAnnounce.c
  endif # BUILD_DM_TR104_V1

  $(call add-inc, $(LOCAL_DIR)/inc)

endif # do_build
