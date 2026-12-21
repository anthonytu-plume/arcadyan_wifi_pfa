

#GLOBAL_RELEASE_SCRIPT_NOTOUCH

ifneq ($(wildcard Makefile.fullsrc),)

  include Makefile.fullsrc

else

  EXE = voice
  dynamic: generic_exe_install $(EXE)
  
  $(EXE):
	cp $(EXE)_$(PROFILE).save $(EXE)
  
  clean:
	rm -f $(EXE)
  
  #
  # Set our CommEngine directory (by splitting the pwd into two words
  # at /userspace and taking the first word only).
  # Then include the common defines under CommEngine.
  #
  CURR_DIR  := $(shell pwd)
  BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
  BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  
  include $(BUILD_DIR)/make.common
  
endif # ifneq($(wildcard Makefile.fullsrc),)

