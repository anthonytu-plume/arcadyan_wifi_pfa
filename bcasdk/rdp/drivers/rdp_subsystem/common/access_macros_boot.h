#ifndef ACCESS_MACROS_BOOT
#define ACCESS_MACROS_BOOT

#if defined(_CFE_)
#include "lib_types.h"
#include "lib_string.h"
#else 
#include <linux/types.h>
#endif

#define BCM_HW_POLL_INTERVAL_US 1

#define DEVICE_ADDRESS(_a) ((volatile uint8_t * const)((uintptr_t)(_a)))

#if defined(_CFE_)
#define MEMSET(a, v, sz)                \
    do {\
        lib_memset(a, v, sz); \
        ACCESS_LOG(ACCESS_LOG_OP_MEMSET, a, v, sz); \
    } while (0)

#else
/*uboot */
#define MEMSET(a, v, sz)                \
    do {\
        memset(a, v, sz); \
        ACCESS_LOG(ACCESS_LOG_OP_MEMSET, a, v, sz); \
    } while (0)

#endif

#define MEMCPY_FROM_DDR(d, s, sz) memcpy(d, s, sz)
#define MEMCPY_TO_DDR(d, s, sz) memcpy(d, s, sz)

#define WMB()  /* */
#define RMB()  /* */

#define IF_EMU_THEN_READ(a,b,c)  _dummy()
#define IF_EMU_THEN_WRITE(a,b,c) _dummy()
static inline int _dummy(void) { return 0; }

#if (CHIP_VER < RDP_GEN_100)

#define RDP_ADDR_U8(a)          ((volatile uint8_t *)(a))
#define RDP_ADDR_U16(a)         ((volatile uint16_t *)(a))
#define RDP_VALUE_U16(v, a)     (swap2bytes(v))
#define RDP_VALUE_U32(v, a)     (swap4bytes(v))
#define RDP_VALUE_U64(v, a)     (swap4bytes64(v))

#else

#define RDP_ADDR_U8(a)          ((volatile uint8_t *)RDD_SWP_ADDR((a), MASK_SWP_ADDR_U8))
#define RDP_ADDR_U16(a)         ((volatile uint16_t *)RDD_SWP_ADDR((a), MASK_SWP_ADDR_U16))
#define RDP_VALUE_U16(v, a)     ((uint16_t)(v))
#define RDP_VALUE_U32(v, a)     ((uint32_t)(v))
#define RDP_VALUE_U64(v, a)     ((uint64_t)(v))

#endif

#define RDP_ADDR_U32(a)         ((volatile uint32_t *)(a))
#define RDP_ADDR_U64(a)         ((volatile uint64_t *)(a))
#define RDP_ADDR_I_U64(a, i)    RDP_ADDR_U64((uint64_t *)(a) + (i))

/* DDR-specific macros */
#define RDP_ADDR_U8_DDR_H(a)    ((volatile uint8_t *)(a))
#define RDP_ADDR_U16_DDR_H(a)   ((volatile uint16_t *)(a))
#define RDP_ADDR_U32_DDR_H(a)   ((volatile uint32_t *)(a))
#define RDP_VALUE_U16_DDR_H(v, a)   (swap2bytes(v))
#define RDP_VALUE_U32_DDR_H(v, a)   (swap4bytes(v))
#define RDP_VALUE_U64_DDR_H(v, a)   (swap4bytes64(v))

#define VAL32(_a)       (*(volatile uint32_t *)(DEVICE_ADDRESS(_a)))
#define READ_8(a, r)        (*(volatile uint8_t *)&(r) = *(volatile uint8_t *)DEVICE_ADDRESS(a))
#define READ_16(a, r)       (*(volatile uint16_t *)&(r) = *(volatile uint16_t *)DEVICE_ADDRESS(a))

#define READ_32_EXTERNAL(a)  ((*(volatile uint32_t *)DEVICE_ADDRESS(a)))
#define READ_32(a, r)           (*(volatile uint32_t *)&(r) = *(volatile uint32_t *)DEVICE_ADDRESS(a))

#define READ_64(a, r)           (*(volatile uint64_t *)&(r) = *(volatile uint64_t *)DEVICE_ADDRESS(a))

#if defined(CONFIG_GPL_RDP_GEN)
/*this version use read modify write method to save writes in CFE GPL mode */
#define WRITE_8(a, r) \
                do {\
                	uint8_t temp; \
                	uint8_t temp1 = *(uint8_t *)&r; \
                	READ_8(a, temp); \
                	if ((temp != temp1) || (temp != 0))\
                	{ \
						(*(volatile uint8_t *)DEVICE_ADDRESS(a) = *(uint8_t *)&(r)); \
						ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint8_t *)&(r), 1); \
                	} \
                } while (0)
#define WRITE_16(a, r) \
                do {\
                	uint16_t temp; \
                	uint16_t temp1 = *(uint16_t *)&r; \
                	READ_16(a, temp); \
                	if ((temp != temp1) || (temp != 0))\
                	{ \
						(*(volatile uint16_t *)DEVICE_ADDRESS(a) = *(uint16_t *)&(r)); \
						ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint16_t *)&(r), 2); \
						} \
                } while (0)

#define WRITE_32(a, r) \
                do {  \
                	uint32_t temp; \
                	uint32_t temp1 = *(uint32_t *)&r; \
                	READ_32(a, temp); \
                	if ((temp != temp1) || (temp != 0)) \
                	{ \
						(*(volatile uint32_t *)DEVICE_ADDRESS(a) = *(uint32_t *)&(r)); \
						ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint32_t *)&(r), 4); \
                	} \
                } while (0)

#define WRITE_32_V2(a, r)  \
                do {  \
                	uint32_t temp; \
                	uint32_t temp1 = r; \
                	READ_32(a, temp); \
                	if ((temp != temp1) || (temp != 0)) \
                	{ \
						(*(volatile uint32_t *)DEVICE_ADDRESS(a) = (r)); \
						ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), (r), 4); \
                	} \
                } while (0)
                
#define WRITE_64(a, r) \
                do {\
                	uint64_t temp; \
                	uint64_t temp1 = *(uint64_t *)&r; \
                	READ_64(a, temp); \
                	if ((temp != temp1) || (temp != 0))\
                	{ \
						(*(volatile uint64_t *)DEVICE_ADDRESS(a) = *(uint64_t *)&(r)); \
						ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint64_t *)&(r), 8); \
                	} \
                } while (0)

#else
#define WRITE_8(a, r) \
                do {\
                    (*(volatile uint8_t *)DEVICE_ADDRESS(a) = *(uint8_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint8_t *)&(r), 1); \
                } while (0)
#define WRITE_16(a, r) \
                do {\
                    (*(volatile uint16_t *)DEVICE_ADDRESS(a) = *(uint16_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint16_t *)&(r), 2); \
                } while (0)
#define WRITE_32(a, r) \
                do {\
                    (*(volatile uint32_t *)DEVICE_ADDRESS(a) = *(uint32_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint32_t *)&(r), 4); \
                } while (0)
#define WRITE_32_V2(a, r) \
                do {\
                    (*(volatile uint32_t *)DEVICE_ADDRESS(a) = (r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), (r), 4); \
                } while (0)
#define WRITE_64(a, r) \
                do {\
                    (*(volatile uint64_t *)DEVICE_ADDRESS(a) = *(uint64_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint64_t *)&(r), 8); \
                } while (0)

#endif

#define READ_I_8(a, i, r)       (*(volatile uint8_t *)&(r) = *((volatile uint8_t *)DEVICE_ADDRESS(a) + (i)))
#define READ_I_16(a, i, r)  (*(volatile uint16_t *)&(r) = *((volatile uint16_t *)DEVICE_ADDRESS(a) + (i)))
#define READ_I_32(a, i, r)  (*(volatile uint32_t *)&(r) = *((volatile uint32_t *)DEVICE_ADDRESS(a) + (i)))

#define WRITE_I_8(a, i, r) \
                do {\
                    (*((volatile uint8_t *)DEVICE_ADDRESS(a) + (i)) = *(uint8_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, (volatile uint8_t *)DEVICE_ADDRESS(a) + (i), *(uint8_t *)&(r), 1); \
                } while (0)
#define WRITE_I_16(a, i, r) \
                do {\
                    (*((volatile uint16_t *)DEVICE_ADDRESS(a) + (i)) = *(uint16_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, (volatile uint16_t *)DEVICE_ADDRESS(a) + (i), *(uint16_t *)&(r), 2); \
                } while (0)
#define WRITE_I_32(a, i, r) \
                do {\
                    (*((volatile uint32_t *)DEVICE_ADDRESS(a) + (i)) = *(uint32_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, (volatile uint32_t *)DEVICE_ADDRESS(a) + (i), *(uint32_t *)&(r), 4); \
                } while (0)

#define MREAD_BLK_8(d, s, sz) memcpy(d, s, sz)
#define MREAD_BLK_16(d, s, sz) memcpy(d, s, sz)
#define MREAD_BLK_32(d, s, sz) memcpy(d, s, sz)

#if defined(_CFE_)
#define MWRITE_BLK_8(d, s, sz) memcpy(d, s, sz)
#else /*__UBOOT__*/
#if CHIP_VER >= RDP_GEN_50
#define MWRITE_BLK_8(d, s, sz) _xrdp__memcpy(d, s, sz)
#else
#if defined(CONFIG_ARM64)
#define MWRITE_BLK_8(d, s, sz) memcpy_toio(d, s, sz)
#else
#define MWRITE_BLK_8(d, s, sz) memcpy(d, s, sz)
#endif /*CONFIG_ARM64*/
#endif /*CHIP_VER*/ 
#endif /*_CFE_ */

#endif /* ACCESS_MACROS_ARC */
