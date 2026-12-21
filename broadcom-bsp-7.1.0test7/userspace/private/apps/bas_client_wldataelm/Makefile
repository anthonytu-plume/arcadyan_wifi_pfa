OBJS := wldataelm.o bas_wldataelm.o
LIBS := -lrdd-client -lcjson -luv -luriparser

LIBS += -lcms_msg $(CMS_COMMON_LIBS) $(MDM_CORE_LIBS)

#XML_TO_JSON := 1
USE_DEMAP := 1

ifeq ($(strip $(XML_TO_JSON)),1)
LIBS += -lwldataelm_util
CFLAGS += -DXML_TO_JSON
else ifeq ($(strip $(USE_DEMAP)),1)
LIBS += -ldemap
CFLAGS += -DUSE_DEMAP
endif

all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON -Werror -Wfatal-errors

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

CFLAGS += -MD
-include $(OBJS:.o=.d)
