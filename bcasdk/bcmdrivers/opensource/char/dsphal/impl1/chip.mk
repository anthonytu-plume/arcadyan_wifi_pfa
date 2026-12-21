#
# Chip custom files & defines, etc. as setup by make
#

# PCM
dsphal-chip-$(CONFIG_BCM_PCM_SUPPORT) += pcm/dsphal_pcm.o
dsphal-chip-$(CONFIG_PCM_V1) += pcm/impl2.o pcm/timeslot1.o
dsphal-chip-$(CONFIG_PCM_V2) += pcm/impl2.o pcm/timeslot1.o
dsphal-chip-$(CONFIG_PCM_V3) += pcm/impl3.o pcm/timeslot2.o
dsphal-chip-$(CONFIG_PCM_V4) += pcm/impl3.o pcm/timeslot2.o
dsphal-chip-$(CONFIG_PCM_V5) += pcm/impl3.o pcm/timeslot2.o
dsphal-chip-$(CONFIG_PCM_V6) += pcm/impl3.o pcm/timeslot2.o

dsphal-chip-$(CONFIG_BCM_DSP_ALSA_BRIDGE) += alsa/dsphal_alsa.o alsa/alsa_loop.o

# Extra
dsphal-chip-$(CONFIG_PCM_CHIP_NTR_PLL) += chip/$(BRCM_CHIP).o

# Add all the chip-specific objects
dsphal-objs += $(dsphal-chip-y)
