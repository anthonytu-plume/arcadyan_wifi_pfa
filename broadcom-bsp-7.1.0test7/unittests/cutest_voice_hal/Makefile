EXE = cutest_voice_hal

OBJS = main.o suite_voice.o

all: $(EXE) generic_exe_install

clean: generic_clean
	rm -f $(BCM_FSINSTALL_DIR)/bin/$(EXE)


#
# Set our CommEngine directory (by splitting the pwd into two words
# at /unittests and taking the first word only).
# Then include the common defines under CommEngine.
#
ifeq ($(strip $(RDK_BUILD)),y)
BUILD_DIR:=${BCASDK_WORK_DIR}
else
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /unittests, /unittests,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
endif

include $(BUILD_DIR)/make.common


# Remove all mdm_cbk_* and bcm_*_hal libs from CMS_CORE_LIBS.  The local
# Makefile will specify which mdm_cbk and hal libs it needs.
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))

#include mostly what dsl component needs.   To test other components, include the right cbk and hal lib
LIBS = -lcutest -lbcm_comp_md -lmdm_cli -lframework_cli $(MDM_CORE_LIBS) \
         -lbcm_generic_hal -lmdm_cbk_voice -lcms_msg $(CMS_COMMON_LIBS) \
         -lcms_dal -lbcm_voice_hal

ifneq ($(strip $(BUILD_WANCONF)),)
LIBS += -lwanconf
endif
CFLAGS += -Werror -Wfatal-errors


#
# Unittest apps and libs are allowed to include header files from the
# private and public directories.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BUILD_DIR)/userspace/private/include


ifeq ($(strip $(RDK_BUILD)),y)
ALLOWED_INCLUDE_PATHS += -I${STAGING_INCDIR}/ccsp/
ALLOWED_INCLUDE_PATHS += -I$(BUILD_DIR)/userspace/private/libs/bcm_voice_hal/
LIBS += -lhal_mta
else
LIBS += -lmta_hal
endif

#
# Unittest apps and libs are allowed to link with libraries from the
# private and public directories.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib



#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
# 
$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $^ $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS)


# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)

