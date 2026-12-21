/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

    <:label-BRCM:2025:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/sysrq.h>
#include <linux/seq_file.h>
#include <linux/interrupt.h>
#include <linux/cpumask.h>
#include <board.h>


#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,6,0))
static void sysrq_handle_cpu_summary(u8 key);
static void sysrq_handle_show_intrs(u8 key);
static void sysrq_stop_wdt(u8 key);
#else
static void sysrq_handle_cpu_summary(int key);
static void sysrq_handle_show_intrs(int key);
static void sysrq_stop_wdt(int key);
#endif

static char intrs_output_buf[1024];

/*
 * This function is a "safe" function to call at anytime.  It should only
 * read data that do not require a lock and will not cause exceptions,
 * i.e. reading statistics but not dereferencing pointers.  It should not
 * assume interrupts are working on any of the CPU's.
 * The 'L' option is also good.
 */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6,6,0)
static void sysrq_handle_cpu_summary(u8 key)
#else
static void sysrq_handle_cpu_summary(int key)
#endif
{
	int cpu;
	cpumask_t available_cpus;

        cpumask_copy(&available_cpus, cpu_present_mask);
	pr_info("CPU summary invoked on cpu %d\n", smp_processor_id());
	for_each_cpu(cpu, &available_cpus) {
		if (cpu_online(cpu)) {
			pr_info("  cpu %d is online.\n", cpu);
		}
		else {
			pr_info("  WARNING: cpu %d is offline!\n", cpu);
		}
	}
	pr_info("\n\n");
	/* dump interrupt statistics
	 * print other CPU info that does not require getting a lock or
	 * interrupts to be enabled on that CPU
	 */
}

static const struct sysrq_key_op sysrq_cpu_summary_op = {
	.handler	= sysrq_handle_cpu_summary,
	.help_msg	= "BRCM: show summary status on all CPUs(A)",
	.action_msg	= "CPU Summary Status",
	.enable_mask	= SYSRQ_ENABLE_DUMP,
};

#if LINUX_VERSION_CODE >= KERNEL_VERSION(7,2,0)
__weak int show_interrupts(struct seq_file *p, void *v)
{
	return 0;
}
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6,6,0)
static void sysrq_handle_show_intrs(u8 key)
#else
static void sysrq_handle_show_intrs(int key)
#endif
{
	struct seq_file intrs_seq_file;
	loff_t pos=0;

	// Just initialize the parts of seq_file that seq_printf needs
	memset(&intrs_seq_file, 0, sizeof(intrs_seq_file));
	intrs_seq_file.buf = intrs_output_buf;
	intrs_seq_file.size = sizeof(intrs_output_buf);

	/*
	 * Leverage the show_interrupts() function in kernel/mips/irq.c to dump
	 * to our buffer.
	 */
	while (pos <= NR_IRQS)
	{
		memset(intrs_output_buf, 0, sizeof(intrs_output_buf));
		intrs_seq_file.count = 0;
		show_interrupts(&intrs_seq_file, &pos);
		printk("%s", intrs_output_buf);
		pos++;
	}
}

static const struct sysrq_key_op sysrq_show_intrs_op = {
	.handler	= sysrq_handle_show_intrs,
	.help_msg	= "BRCM: show interrupt counts on all CPUs(Y)",
	.action_msg	= "Interrupt Counts",
	.enable_mask	= SYSRQ_ENABLE_DUMP,
};

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6,6,0)
static void sysrq_stop_wdt(u8 key)
#else
static void sysrq_stop_wdt(int key)
#endif
{
#if defined(CONFIG_BCM96XXX_WDT) || defined(CONFIG_BCM3390_WDT)
	/* Kill the watchdog */
	bcmbca_wd_stop();
#endif
}
static const struct sysrq_key_op sysrq_stop_wdt_op = {
	.handler	= sysrq_stop_wdt,
	.help_msg	= "BRCM: stop watchdog timer(W)",
	.action_msg	= "Watchdog timer stopped",
	.enable_mask	= SYSRQ_ENABLE_DUMP,
};

static int __init bcm_sysrq_init(void)
{
	int ret = register_sysrq_key('A', &sysrq_cpu_summary_op);

	if (!ret)
		ret = register_sysrq_key('Y', &sysrq_show_intrs_op);
	if (!ret)
		ret = register_sysrq_key('W', &sysrq_stop_wdt_op);

#if LINUX_VERSION_CODE < KERNEL_VERSION(6,6,0)
	/* For backwards compatibility */
	if (!ret)
		ret = register_sysrq_key('a', &sysrq_cpu_summary_op);
	if (!ret)
		ret = register_sysrq_key('y', &sysrq_show_intrs_op);
#endif
	return ret;
}
arch_initcall(bcm_sysrq_init);
