$(info "bas_voice")

OBJS := main.o bas_voice.o

LIBS += -lrdd-client -lcjson -luv -luriparser $(MDM_CORE_LIBS) -lmdm_cbk_voice $(CMS_COMMON_LIBS) -lcms_dal

# required compiler macros: 
# DMP_VOICE_SERVICE_2=1 if TR-104v2 profile is built
# BRCM_BDK_BUILD needs to be defined if BDK build is done
#

# required make variables:
# CFLAGS BCM_LD_FLAGS BCM_FSBUILD_DIR CMS_LIB_RPATH CMS_LIB_PATH
# EXE_INSTALL_DIR CMS_COMMON_LIBS EXE
# LIBS variable specifying the list of library dependencies (different between BDK and CMS builds)

all: $(EXE)

CURR_DIR := $(shell pwd)

# We are currently in objs directory. Need to go up one level for the inc
CFLAGS += -DEXTERNAL_CJSON -I$(CURR_DIR)/../inc

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) \
          $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS)

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

CFLAGS += -MD -Werror -Wfatal-errors
-include $(OBJS:.o=.d)
