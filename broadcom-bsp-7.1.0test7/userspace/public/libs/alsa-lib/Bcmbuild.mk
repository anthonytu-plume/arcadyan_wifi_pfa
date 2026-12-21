LIB = alsa-lib-1.2.6

all install: conditional_build 

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

export INSTDIR = $(BCM_FSBUILD_DIR)/public

ifneq ($(strip $(BUILD_ALSA_SUPPORT)),)
  conditional_build: 
	  @echo "Making $(LIB)"
	  $(MAKE) -f Makefile install
	  #modify alsa.pc to point to the correct directory
	  sed -i "s@prefix=@prefix=$(INSTDIR)@g" $(BCM_FSBUILD_DIR)/public/lib/pkgconfig/alsa.pc
	  mkdir -p $(BCM_FSINSTALL_DIR)/lib
	  mkdir -p $(BCM_FSINSTALL_DIR)/share/alsa
	  rm -f $(BCM_FSBUILD_DIR)/public/lib/libasound.la
	  cp -d $(BCM_FSBUILD_DIR)/public/lib/libasound*.so* $(BCM_FSINSTALL_DIR)/lib/
	  cp -d -r $(BCM_FSBUILD_DIR)/public/share/alsa/* $(BCM_FSINSTALL_DIR)/share/alsa/
	  $(STRIP) $(BCM_FSINSTALL_DIR)/lib/libasound*.so*
	  rm -f $(BCM_FSINSTALL_DIR)/etc/asound.conf
    ifneq ($(SND_SOC_MAPLELEAF), $(filter $(SND_SOC_MAPLETREE),y))
	  mkdir -p $(BCM_FSINSTALL_DIR)/etc/
	  mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	  mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	  install $(CURR_DIR)/config/audio-config.sh $(BCM_FSINSTALL_DIR)/etc/init.d
	  (cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S68audio-config; ln -s ../init.d/audio-config.sh S68audio-config)
    ifeq ($(SND_SOC_MAPLELEAF), y)
	    cp -df $(CURR_DIR)/config/asound.conf $(BCM_FSINSTALL_DIR)/etc
    endif
    ifeq ($(SND_SOC_MAPLETREE), y)
	    cp -df $(CURR_DIR)/config/asound_mapletree.conf $(BCM_FSINSTALL_DIR)/etc/asound.conf
    endif
  endif
  ifeq ($(SND_SOC_MAPLEGROVE), y)
	  cp -df $(CURR_DIR)/config/asound_maplegrove.conf $(BCM_FSINSTALL_DIR)/etc/asound.conf
	  cp -df $(CURR_DIR)/config/asound_maplegrove.conf $(BCM_FSINSTALL_DIR)/share/alsa/asound.conf
    ifeq ($(BUILD_BCM_FFV), y)
	    mkdir -p $(BCM_FSINSTALL_DIR)/etc/
	    mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	    mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	    install $(CURR_DIR)/config/audio-config-maplegrove.sh $(BCM_FSINSTALL_DIR)/etc/init.d
	    (cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S68audio-config; ln -s ../init.d/audio-config-maplegrove.sh S68audio-config)
    endif
  endif
  ifeq ($(BUILD_BVOICE_SUPPORT), y)
	  cp -df $(CURR_DIR)/config/asound_jabra.conf $(BCM_FSINSTALL_DIR)/etc/asound.conf
	  cp -df $(CURR_DIR)/config/asound_jabra.conf $(BCM_FSINSTALL_DIR)/share/alsa/asound.conf
	  mkdir -p $(BCM_FSINSTALL_DIR)/etc/
	  mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	  mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	  install $(CURR_DIR)/config/audio-config-jabra.sh $(BCM_FSINSTALL_DIR)/etc/init.d
	  (cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S68audio-config; ln -s ../init.d/audio-config-jabra.sh S68audio-config)
   endif
else
  conditional_build:
	  @echo "alsa-lib not configured. Skipping."
endif

clean:
	$(MAKE) -f Makefile clean
ifeq ($(SND_SOC_MAPLELEAF), y)
	rm -f $(BCM_FSINSTALL_DIR)/etc/init.d/audio-config.sh
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S68audio-config
endif
ifeq ($(SND_SOC_MAPLEGROVE), y)
	rm -f $(BCM_FSINSTALL_DIR)/share/alsa/asound.conf
  ifeq ($(BUILD_BCM_FFV), y)
	  rm -f $(BCM_FSINSTALL_DIR)/etc/init.d/audio-config-maplegrove.sh
	  rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S68audio-config
  endif
endif
ifeq ($(BUILD_BVOICE_SUPPORT), y)
	rm -f $(BCM_FSINSTALL_DIR)/share/alsa/asound.conf
	rm -f $(BCM_FSINSTALL_DIR)/etc/init.d/audio-config-jabra.sh
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S68audio-config
endif
	rm -f $(BCM_FSINSTALL_DIR)/etc/asound.conf

distclean: clean

bcm_dorel_distclean: distclean
