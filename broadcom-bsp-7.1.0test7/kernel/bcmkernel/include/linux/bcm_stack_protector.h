#ifndef _LINUX_BCM_STACK_PROTECTOR_H
#define _LINUX_BCM_STACK_PROTECTOR_H

#include <linux/types.h>
#include <linux/sched.h>

#ifdef CONFIG_STACKPROTECTOR

/* Runtime offset verification - similar to FKB/SKB layout tests */
static inline int bcm_verify_stack_canary_offset(const char *module_name,
                                                   size_t expected_offset)
{
	size_t actual_offset = offsetof(struct task_struct, stack_canary);
	
	if (actual_offset != expected_offset) {
		pr_err("BCM ABI MISMATCH: %s\n", module_name);
		pr_err("  Kernel canary offset: %zu\n", actual_offset);
		pr_err("  Module expects:       %zu\n", expected_offset);
		pr_err("  Rebuild module with current kernel headers & config!\n");
		return -EINVAL;
	}
	
	pr_info("%s: canary offset verified (%zu bytes)\n",
	        module_name, actual_offset);
	return 0;
}

#define BCM_GET_STACK_CANARY_OFFSET() \
	offsetof(struct task_struct, stack_canary)

#else /* !CONFIG_STACKPROTECTOR */

static inline int bcm_verify_stack_canary_offset(const char *module_name,
                                                   size_t expected_offset)
{
	pr_warn("%s: Stack protection disabled\n", module_name);
	return 0;
}

#define BCM_GET_STACK_CANARY_OFFSET() 0

#endif /* CONFIG_STACKPROTECTOR */

#endif /* _LINUX_BCM_STACK_PROTECTOR_H */

