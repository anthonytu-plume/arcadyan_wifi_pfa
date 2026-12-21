EXE = cutest_fwupgrade_hal

OBJS = main.o suite_fwupgrade.o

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

LIBS = -lcutest -lbcm_util -lsys_util -lgen_util \
	-lbcm_boardctl -lbcm_flashutil -lpthread -lcurl -lrt
ifeq ($(strip $(RDK_BUILD)),y)
LIBS += -lfw_upgrade
else
LIBS += -lbcm_fwupgrade_hal
endif

ifeq ($(strip $(BUILD_LIBCURL_WITH_SSL)),y)
LIBS += -lssl -lcrypto
endif

ifneq ($(strip $(RDK_BUILD)),y)
ifeq ($(strip $(BUILD_LIBCURL_WITH_HTTP2)),y)
LIBS += -lnghttp2
endif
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
                         -I$(BCM_FSBUILD_DIR)/private/include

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

