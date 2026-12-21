$(info "dhcpe")

EXE := dhcpe
OBJS := dhcpe.o

all: $(EXE)

$(EXE): $(OBJS)
	$(CC) -o $@ $(OBJS)

install: all
	mkdir -p $(INSTALL_DIR)/bin$(EXE_INSTALL_SUFFIX_DIR)
	install -m 755 $(EXE) $(INSTALL_DIR)/bin$(EXE_INSTALL_SUFFIX_DIR)

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

-include $(OBJS:.o=.d)
