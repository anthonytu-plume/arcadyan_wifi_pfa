#ifndef __LINUX_BRIDGE_EBT_BCMMARK_T_H
#define __LINUX_BRIDGE_EBT_BCMMARK_T_H

#include <linux/types.h>

struct ebt_bcmmark_t_info {
	__u64 mark, mask;
	/* EBT_ACCEPT, EBT_DROP, EBT_CONTINUE or EBT_RETURN */
	int target;
};
#define EBT_BCMMARK_TARGET "BCMMARK"

#endif
