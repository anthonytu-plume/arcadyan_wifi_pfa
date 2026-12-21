
# For EPTAPP builds
ifneq ($(strip $(BRCM_VOICE_APP_EPTAPP)),)
ifneq ($(strip $(BRCM_VOICE_ANNOUNCEMENT)),)

LOCAL_SRCS := sndapi.c \
              vasapi.c

# Add dependency on install_announ to install
LOCAL_INSTALL := install_announ

# Add build rule for installing the announ
install_announ:
	@echo "  starting ... = $(ANNOUN_DIR) $(INSTALL_DIR)"
	mkdir -p $(INSTALL_DIR)/usr/share/voip/announcements
	install -m 755 $(ANNOUN_DIR)/*.wav $(INSTALL_DIR)/usr/share/voip/announcements
	@echo "  ending... = $(ANNOUN_DIR) $(INSTALL_DIR)"

# Save the announcement path for the install target
ANNOUN_DIR := $(LOCAL_DIR)/announcements

endif  # BRCM_VOICE_ANNOUNCEMENT

else  # !BRCM_VOICE_APP_EPTAPP
# NON-EPTAPP builds
LOCAL_SRCS := sndapi.c \
              vasapi.c

endif  # !BRCM_VOICE_APP_EPTAPP

$(call add-inc, $(LOCAL_DIR))
