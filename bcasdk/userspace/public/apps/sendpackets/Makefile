
EXE := sendpackets

all install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))


include $(BUILD_DIR)/make.common

CFLAGS += -Werror -Wfatal-errors

ifneq ($(strip $(BUILD_SENDPACKETS)),)
conditional_build: sanity_check generic_exe_install

else
conditional_build: sanity_check
	@echo "Skipping $(EXE) (not configured)"
endif


sendpackets: sendpackets.c
	$(CC)  $(CFLAGS) $(BCM_LD_FLAGS) -L$(BCM_FSBUILD_DIR)/public/lib -I$(BCM_FSBUILD_DIR)/public/include  sendpackets.c -lcrypto -lssl -lpcap -o sendpackets


clean: generic_clean
	rm -f $(INSTALL_DIR)/bin/$(EXE)



