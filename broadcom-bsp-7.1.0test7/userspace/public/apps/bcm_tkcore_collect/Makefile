EXE := bcm_tkcore_collect

OBJS := dump_collect.o

LIBS := -llzo2

CFLAGS += -Werror -Wfatal-errors

default: install

all: $(EXE)

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 $(EXE) $(EXE_INSTALL_DIR)

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)


$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) $(BCM_LIB_PATH) -o $@ $(OBJS) $(LIBS)


# Set VPATH because we want to compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)
