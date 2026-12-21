#
# WiFi datamodel owner selection, shared by Makefile.fullsrc and test/Makefile
# so the library and its test always compile against the same owner.
# Include after make.common (the profile file defines the BUILD_* flags).
#
#   pwhm       - prplOS without SmartMesh (pwhm + mod-whm-brcm)
#   tr181wifi  - Neo BDK, and prplOS with SmartMesh (userspace/private/apps/tr181-wifi)
#

NVRAMODL_DATAMODEL_OWNER := tr181wifi
ifeq ($(strip $(BUILD_PRPL_FEEDS)),y)
ifeq ($(strip $(BUILD_SMARTMESH_FOR_PRPL)),)
NVRAMODL_DATAMODEL_OWNER := pwhm
endif
endif

ifeq ($(NVRAMODL_DATAMODEL_OWNER),pwhm)
CFLAGS += -DNVRAMODL_DATAMODEL_OWNER_PWHM
else
CFLAGS += -DNVRAMODL_DATAMODEL_OWNER_TR181WIFI
endif
