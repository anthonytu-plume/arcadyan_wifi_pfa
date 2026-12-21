

APP_VER=0ba0525
APP=https_dns_proxy-$(APP_VER)
EXE=https_dns_proxy
# Define object files based on source files that will exist after extraction
OBJS=$(APP)/src/dns_listener_tcp.o $(APP)/src/dns_listener_udp.o $(APP)/src/dns_poller.o $(APP)/src/dns_truncate.o $(APP)/src/doh_proxy.o $(APP)/src/https_client.o $(APP)/src/logging.o $(APP)/src/main.o $(APP)/src/options.o $(APP)/src/ring_buffer.o $(APP)/src/stat.o

all dynamic install: conditional_build


clean:
	rm -f $(OBJS)
	rm -rf $(APP)
	rm -f $(INSTALL_DIR)/bin/$(EXE)

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

# LIBS must be set after include so BUILD_LIBCURL_WITH_HTTP2 is defined (from target config)
ifeq ($(strip $(BUILD_LIBCURL_WITH_HTTP2)),y)
LIBS=-lcrypto -lssl -lcurl -lnghttp2 -lev -lcares -L$(BCM_FSBUILD_DIR)/public/lib
else
LIBS=-lcrypto -lssl -lcurl -lev -lcares -L$(BCM_FSBUILD_DIR)/public/lib
endif
INC_PATH=-I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/public/include/libev


ifneq ($(BUILD_DNSMASQWITHDOH),)
conditional_build: $(APP)/$(EXE)


else
conditional_build:
	@echo "Skipping $(APP) (not configured)"
endif


check_untar_patch_configure:
	(mkdir -p $(APP) && tar xkfz https_dns_proxy-$(APP_VER).tar.gz --strip-components=1 -C $(APP) 2> /dev/null && cd $(APP) && patch -p1 < ../https_dns_proxy.patch || true)
	@echo "$(APP) is untarred"

# Generic rule for compiling .c files to .o files
$(APP)/src/%.o: $(APP)/src/%.c
	$(CC) -c $< $(INC_PATH) -o $@

$(APP)/$(EXE): check_untar_patch_configure $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) $(LIBS) 
	install $(APP)/$(EXE) $(INSTALL_DIR)/bin/$(EXE)
