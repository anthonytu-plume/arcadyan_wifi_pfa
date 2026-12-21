
all : default
.PHONY: default

ifeq ($(BCM_MODULAR_BUILD),)
# Old way: infer location of make.common based on pwd.
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
else
# New Modular Build way: EXT_BUILD_DIR must be set.
# Also point BUILD_DIR to EXT_BUILD_DIR
BUILD_DIR := $(EXT_BUILD_DIR)
include $(EXT_BUILD_DIR)/make.common
endif

ifneq ($(strip $(BUILD_AMBIORIX)),)
default:
	$(MAKE) -C amxc/ -f Bcmbuild.mk
	$(MAKE) -C amxm/ -f Bcmbuild.mk
	$(MAKE) -C amxp/ -f Bcmbuild.mk
	$(MAKE) -C amxd/ -f Bcmbuild.mk
	$(MAKE) -C amxb/ -f Bcmbuild.mk
	$(MAKE) -C amxj/ -f Bcmbuild.mk
	$(MAKE) -C amxs/ -f Bcmbuild.mk
	$(MAKE) -C amxo/ -f Bcmbuild.mk
	$(MAKE) -C amxrt/ -f Bcmbuild.mk
	$(MAKE) -C amxb_ubus/ -f Bcmbuild.mk
	$(MAKE) -C libsahtrace/ -f Bcmbuild.mk
	$(MAKE) -C modsahtrace/ -f Bcmbuild.mk
	$(MAKE) -C amxt/ -f Bcmbuild.mk
	$(MAKE) -C amxa/ -f Bcmbuild.mk
	$(MAKE) -C mod-ba-cli/ -f Bcmbuild.mk
	$(MAKE) -C mod-dmext/ -f Bcmbuild.mk
else
default:
	@echo "skipping Ambiorix (not configured)"
endif


clean:
	$(MAKE) -C amxc/ -f Bcmbuild.mk clean
	$(MAKE) -C amxm/ -f Bcmbuild.mk clean
	$(MAKE) -C amxp/ -f Bcmbuild.mk clean
	$(MAKE) -C amxd/ -f Bcmbuild.mk clean
	$(MAKE) -C amxb/ -f Bcmbuild.mk clean
	$(MAKE) -C amxj/ -f Bcmbuild.mk clean
	$(MAKE) -C amxs/ -f Bcmbuild.mk clean
	$(MAKE) -C amxo/ -f Bcmbuild.mk clean
	$(MAKE) -C amxrt/ -f Bcmbuild.mk clean
	$(MAKE) -C amxb_ubus/ -f Bcmbuild.mk clean
	$(MAKE) -C libsahtrace/ -f Bcmbuild.mk clean
	$(MAKE) -C modsahtrace/ -f Bcmbuild.mk clean
	$(MAKE) -C amxt/ -f Bcmbuild.mk clean
	$(MAKE) -C amxa/ -f Bcmbuild.mk clean
	$(MAKE) -C mod-ba-cli/ -f Bcmbuild.mk clean
	$(MAKE) -C mod-dmext/ -f Bcmbuild.mk clean
