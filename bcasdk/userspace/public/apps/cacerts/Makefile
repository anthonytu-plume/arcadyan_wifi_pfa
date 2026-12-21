cacerts: conditional_build

.PHONY: all distclean clean conditional_build cacerts

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ifeq ($(strip $(DO_BUILD_OPENSSL)),y)
conditional_build: all
else
conditional_build:
	@echo "skipping cacerts build (not configured)"
endif

# We want to ignore errors returned from mkdir and install commonad.
# Later on, if cacerts were to be built again for some reason,
# mkdir will return error as File exists because /etc/ssl/certs is
# symbolic link to /var/cert.
#
all: cert.pem
	-mkdir -p $(INSTALL_DIR)/etc/ssl/certs
	-install -m 644 cert.pem $(INSTALL_DIR)/etc/ssl/certs/

clean:
	rm -f $(INSTALL_DIR)/etc/ssl/certs/cert.pem

distclean: clean
