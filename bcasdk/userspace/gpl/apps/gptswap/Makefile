EXE   := gptswap

OBJS  := gptswap.o

all: $(EXE)


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)



LIBS := -lfdisk -lblkid -luuid


$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -L$(BCM_FSBUILD_DIR)/public/lib -o $@ $(OBJS) $(CMS_OPTION_RPATH) $(CMS_LIB_PATH) $(LIBS)

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
