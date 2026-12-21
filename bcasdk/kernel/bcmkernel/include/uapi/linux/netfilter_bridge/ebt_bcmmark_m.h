#ifndef __LINUX_BRIDGE_EBT_BCMMARK_M_H
#define __LINUX_BRIDGE_EBT_BCMMARK_M_H

#include <linux/types.h>

struct ebt_bcmmark_m_info {
	__u64 mark, mask;
	__u8 invert;
};
#define EBT_BCMMARK_MATCH "bcmmark"

#endif

