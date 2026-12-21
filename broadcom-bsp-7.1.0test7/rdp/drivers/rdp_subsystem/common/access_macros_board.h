#ifndef ACCESS_MACROS_BOARD
#define ACCESS_MACROS_BOARD
#include "linux/types.h"
#ifndef RDP_SIM
#include <asm/barrier.h>
#endif
#include "bcm_ubus4.h"

/* Stub definitions for simulation mode */
#ifdef RDP_SIM
#ifndef wmb
#define wmb() do { } while(0)
#endif
#ifndef rmb
#define rmb() do { } while(0)
#endif
#ifndef smp_rmb
#define smp_rmb() do { } while(0)
#endif
#ifndef dma_rmb
#define dma_rmb() do { } while(0)
#endif
#ifndef dma_wmb
#define dma_wmb() do { } while(0)
#endif
#ifndef bdmf_dcache_inv
#define bdmf_dcache_inv(addr, size) do { } while(0)
#endif
#ifndef bdmf_dcache_flush
#define bdmf_dcache_flush(addr, size) do { } while(0)
#endif
#endif

volatile void *_xrdp__memcpy(volatile void *dst, const volatile void *src, size_t len) ;
volatile void *_xrdp__memset(volatile void *dst, int val, size_t len);

#define BCM_HW_POLL_INTERVAL_US 1

#define NATC_VAR_CONTEXT_MARK  0x00000000
#define DEVICE_ADDRESS(_a) ((volatile uint8_t * const)((uintptr_t)(_a)))

#if CHIP_VER >= RDP_GEN_50
#define MEMSET(a, v, sz)                \
    do {\
        _xrdp__memset(a, v, sz); \
        ACCESS_LOG(ACCESS_LOG_OP_MEMSET, a, v, sz); \
    } while (0)
#else
#define MEMSET(a, v, sz)                memset_io(a, v, sz)
#endif

#define WMB()  wmb() /* memory barrier */
#define RMB()  rmb() /* memory barrier */
#define DMA_WMB dma_wmb
#define DMA_RMB dma_rmb
#define sim_wait() do { } while(0)

#define VAL32(_a)       (*(volatile uint32_t *)(DEVICE_ADDRESS(_a)))

#define READ_8(a, r)        (*(volatile uint8_t *)&(r) = *(volatile uint8_t *)DEVICE_ADDRESS(a))
#define READ_16(a, r)       (*(volatile uint16_t *)&(r) = *(volatile uint16_t *)DEVICE_ADDRESS(a))

#define READ_32_EXTERNAL(a)  ((*(volatile uint32_t *)DEVICE_ADDRESS(a)))
#define READ_32(a, r)           (*(volatile uint32_t *)&(r) = *(volatile uint32_t *)DEVICE_ADDRESS(a))

#define READ_64(a, r)           (*(volatile uint64_t *)&(r) = *(volatile uint64_t *)DEVICE_ADDRESS(a))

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
#define WRITE_32_V2(a, r)  \
                do {\
                    (*(volatile uint32_t *)DEVICE_ADDRESS(a) = (r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), (r), 4); \
                } while (0)
#define WRITE_64(a, r) \
                do {\
                    (*(volatile uint64_t *)DEVICE_ADDRESS(a) = *(uint64_t *)&(r)); \
                    ACCESS_LOG(ACCESS_LOG_OP_WRITE, DEVICE_ADDRESS(a), *(uint64_t *)&(r), 8); \
                } while (0)


#if CHIP_VER >= RDP_GEN_50
    #define MEMCPY_FROM_DDR(d, s, sz) \
        do { \
            _MEMCPY_FROM_DDR_INV(s, sz); \
            _xrdp__memcpy(d, s, sz); \
        } while (0)
    #define MEMCPY_TO_DDR(d, s, sz) \
        do { \
            _xrdp__memcpy(d, s, sz); \
            _MEMCPY_TO_DDR_FLUSH(d, sz); \
        } while (0)
#else /* CHIP_VER >= RDP_GEN_50 */
    #define MEMCPY_FROM_DDR(d, s, sz) \
        do { \
            _MEMCPY_FROM_DDR_INV(s, sz); \
            memcpy_fromio(d, s, sz); \
        } while (0)
    #define MEMCPY_TO_DDR(d, s, sz) \
        do { \
            memcpy_toio(d, s, sz); \
            _MEMCPY_TO_DDR_FLUSH(d, sz); \
        } while (0)
#endif /* CHIP_VER >= RDP_GEN_50 */

#ifndef CONFIG_BCM_CACHE_COHERENCY
#define _MEMCPY_FROM_DDR_INV(s, sz) \
    do { \
        bdmf_dcache_inv((unsigned long)(s), (sz)); \
        smp_rmb(); \
    } while (0)
#define _MEMCPY_TO_DDR_FLUSH(d, sz) \
    do { \
        wmb(); \
        bdmf_dcache_flush((unsigned long)(d), (sz)); \
    } while (0)
#else
#define _MEMCPY_FROM_DDR_INV(s, sz) do { } while (0)
#define _MEMCPY_TO_DDR_FLUSH(d, sz) do { } while (0)
#endif

static inline int _dummy(void) { return 0; }
#define IF_EMU_THEN_READ(a,b,c)  _dummy()
#define IF_EMU_THEN_WRITE(a,b,c) _dummy()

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

#if (CHIP_VER >= RDP_GEN_100)
   #define MREAD_BLK_8(d, s, sz)                   \
     do { \
         uint32_t i; \
         uint8_t val;                \
         for (i = 0; i < (sz); i++) { \
             MREAD_I_8(s, i, val); \
             *((volatile uint8_t *)(d) + (i)) = val; \
     } \
    } while (0)

#elif CHIP_VER >= RDP_GEN_50
    #define MREAD_BLK_8(d, s, sz)   _xrdp__memcpy(d, s, sz)
#else /* CHIP_VER >= RDP_GEN_50 */
    #define MREAD_BLK_8(d, s, sz)  memcpy_fromio(d, s, sz)
#endif /* CHIP_VER >= RDP_GEN_50 */

#define MREAD_BLK_16(d, s, sz) \
    do { \
        uint32_t i, val; \
        for (i = 0; i < (sz/sizeof(uint16_t)); i++) \
        { \
            MREAD_I_16(s, i, val); \
            *((volatile uint16_t *)(d) + (i)) = val; \
        } \
    } while (0)

#define MREAD_BLK_32(d, s, sz) \
    do { \
        uint32_t i, val; \
        for (i = 0; i < (sz/sizeof(uint32_t)); i++) \
        { \
            MREAD_I_32(s, i, val); \
            *((volatile uint32_t *)(d) + (i)) = val; \
        } \
    } while (0)

#if (CHIP_VER >= RDP_GEN_100)
#define MWRITE_BLK_8(d, s, sz)                  \
    do { \
        uint32_t i;                  \
        uint8_t val;                 \
        for (i = 0; i < (sz); i++) { \
            val = *((volatile uint8_t *)(s) + (i)); \
            MWRITE_I_8(d, i, val); \
        } \
    } while (0)
#elif CHIP_VER >= RDP_GEN_50
#define MWRITE_BLK_8(d, s, sz) _xrdp__memcpy(d, s, sz)
#else
#if defined(CONFIG_ARM64)
#define MWRITE_BLK_8(d, s, sz) memcpy_toio(d, s, sz)
#else
#define MWRITE_BLK_8(d, s, sz) memcpy(d, s, sz)
#endif  /*CONFIG_ARM64 */ 
#endif  /* CHIP_VER */
#define drv_sbpm_default_val_init() do {} while(0)
#endif /* ACCESS_MACROS_ARC */
