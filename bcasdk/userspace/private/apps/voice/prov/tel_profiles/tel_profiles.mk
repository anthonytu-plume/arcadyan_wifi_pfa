LOCAL_SRCS := tpFile.c \
              tpNanoxml.c \
              tpProfiles.c \
              tpProfilesMaps.c \
              tpProfilesProc.c


# Add dependency on install_locales to install
LOCAL_INSTALL := install_locales

# Add build rule for installing the locales
install_locales:
	$(Q)mkdir -p $(INSTALL_DIR)/etc/telephonyProfiles.d
	$(Q)install -m 755 $(TELPROF_DIR)/*.xml $(INSTALL_DIR)/etc/telephonyProfiles.d

# Save the telephony profiles path for the install target
TELPROF_DIR := $(LOCAL_DIR)/profiles

$(call add-inc, $(LOCAL_DIR))
