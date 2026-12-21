EXE = cutest_epon_hal

OBJS = main.o suite_epon.o

all: $(EXE) generic_exe_install

clean: generic_clean
	rm -f $(INSTALL_DIR)/bin/$(EXE)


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

# Include mostly what gpon component needs
LIBS = -lcutest -lbcm_comp_md -lmdm_cli -lframework_cli $(MDM_CORE_LIBS) \
       -lmdm_cbk_epon -lbcm_generic_hal -lbcm_generic_epon_hal -lcms_msg \
       $(CMS_COMMON_LIBS) -leponctl 

ifeq ($(strip $(RDK_BUILD)),y)
LIBS += -lhal_pon
else
LIBS += -lbcm_epon_hal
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
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR)

ifeq ($(strip $(RDK_BUILD)),y)
ALLOWED_INCLUDE_PATHS += -I${STAGING_INCDIR}/ccsp/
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

