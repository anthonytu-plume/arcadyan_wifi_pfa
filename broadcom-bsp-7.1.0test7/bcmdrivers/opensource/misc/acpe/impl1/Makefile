obj-$(CONFIG_BCM_ACPE) += bcm-acpe.o

bcm-acpe-objs := acpe.o acpe_sw.o acpe_sysfs.o acpe_test.o acpe_stats.o

# The HW engine is ARM64 only (writeq); 32-bit builds are SW-only
bcm-acpe-$(CONFIG_ARM64) += acpe_hw.o

# Conditionally compile perf counter support if perf events are enabled
bcm-acpe-$(CONFIG_PERF_EVENTS) += acpe_perf.o

clean:
	rm -f *.o .*.cmd *.ko

.PHONY: clean
