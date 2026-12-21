LOCAL_SRCS := src/lhapiAssert.c \
              src/lhapiDpr.c \
              src/lhapiInit.c \
              src/lhapiOS.c \
              src/lhapiPve.c \
              src/lhapiRtp.c \
              src/lhapiSupport.c \
              src/lhapiThreadDispatch.c \
              src/lhapiThreadDispatchHostOnlyLinux.c

$(call add-inc, $(LOCAL_DIR)/inc)
