#ifndef ACCESS_MACROS_SIM
#define ACCESS_MACROS_SIM
#include "rdd_simulator.h"
#include "rdp_cpu_sim.h"
#include "rdpa_net_sim.h"

/*
 * This is a woraround for SIM vs HW mismatch. SIM is not masking out variable context
 *  length field as happens in HW.
 * */

#define BCM_HW_POLL_INTERVAL_US 10 

#if defined(USE_NATC_VAR_CONTEXT_LEN) 
#define NATC_VAR_CONTEXT_MARK  0x0000000f
#else 
#define NATC_VAR_CONTEXT_MARK  0x00000000
#endif

#if (CHIP_VER < RDP_GEN_100)
#define SOC_BASE_ADDRESS        0x82000000
extern uint8_t *soc_base_address;
#define DEVICE_ADDRESS(_a) \
    (((bdmf_phys_addr_t)(_a) < SOC_BASE_ADDRESS) ? \
        ((volatile uint8_t * const)(soc_base_address + RDP_BLOCK_SIZE + ((bdmf_phys_addr_t)(_a) & WAN_BLOCK_ADDRESS_MASK))) \
        : ((volatile uint8_t * const)(soc_base_address + ((bdmf_phys_addr_t)(_a) & (RDP_BLOCK_SIZE - 1)))))

static inline int _dummy(void) { return 0; }

#define IF_EMU_THEN_READ(a,b,c)  _dummy()
#define IF_EMU_THEN_WRITE(a,b,c) _dummy()

#define RDP_ADDR_U8(a)          ((volatile uint8_t *)(a))
#define RDP_ADDR_U16(a)         ((volatile uint16_t *)(a))
#define RDP_VALUE_U16(v, a)     (swap2bytes(v))
#define RDP_VALUE_U32(v, a)     (swap4bytes(v))
#define RDP_VALUE_U64(v, a)     (swap4bytes64(v))

#define RDP_ADDR_U8_DDR_H(a)    ((volatile uint8_t *)(a))
#define RDP_ADDR_U16_DDR_H(a)   ((volatile uint16_t *)(a))
#define RDP_VALUE_U16_DDR_H(v, a)   (swap2bytes(v))
#define RDP_VALUE_U32_DDR_H(v, a)   (swap4bytes(v))
#define RDP_VALUE_U64_DDR_H(v, a)   (swap4bytes64(v))

#else

#define DEVICE_ADDRESS(a)  DEVICE_ADDRESS_FUNC((bdmf_phys_addr_t) a)
extern uint8_t *DEVICE_ADDRESS_FUNC(bdmf_phys_addr_t _a);

extern int sim_platform_shmem_created(void);
extern uint32_t sim_platform_shmem_get_endianness_from_ptr(void *ptr);
extern int sim_platform_if_emu_push_read_event(int addr_type, uint64_t address, int num_bytes);
extern int sim_platform_if_emu_push_write_event(int addr_type, uint64_t address, int num_bytes);

#define IF_EMU_THEN_READ(a,b,c)  sim_platform_if_emu_push_read_event(a,b,c)
#define IF_EMU_THEN_WRITE(a,b,c) sim_platform_if_emu_push_write_event(a,b,c)
#define IF_BIG_ENDIAN(a) IF_NO_ADDR_SWAP(a)
#define IF_NO_ADDR_SWAP(a)      (sim_platform_shmem_created()== 0 || sim_platform_shmem_get_endianness_from_ptr((a)))
#define RDP_ADDR_U8(a)          (IF_NO_ADDR_SWAP(a) ? (volatile uint8_t *)(a) : (volatile uint8_t *)RDD_SWP_ADDR((a), MASK_SWP_ADDR_U8))
#define RDP_ADDR_U16(a)         (IF_NO_ADDR_SWAP(a) ? (volatile uint16_t *)(a) : (volatile uint16_t *)RDD_SWP_ADDR((a), MASK_SWP_ADDR_U16))
#define RDP_VALUE_U16(v, a)     (IF_BIG_ENDIAN(a) ? swap2bytes(v) : (v))
#define RDP_VALUE_U32(v, a)     (IF_BIG_ENDIAN(a) ? swap4bytes(v) : (v))
#define RDP_VALUE_U64(v, a)     (IF_BIG_ENDIAN(a) ? swap4bytes64(v) : (v))

#define RDP_ADDR_U8_DDR_H(a)    (IF_NO_ADDR_SWAP(a) ? (volatile uint8_t *)(a) : (volatile uint8_t *)RDD_SWP_ADDR((a), MASK_SWP_ADDR_U8))
#define RDP_ADDR_U16_DDR_H(a)   (IF_NO_ADDR_SWAP(a) ? (volatile uint16_t *)(a) : (volatile uint16_t *)RDD_SWP_ADDR((a), MASK_SWP_ADDR_U16))
#define RDP_VALUE_U16_DDR_H(v, a)   (IF_BIG_ENDIAN(a) ? swap2bytes(v) : (v))
#define RDP_VALUE_U32_DDR_H(v, a)   (IF_BIG_ENDIAN(a) ? swap4bytes(v) : (v))
#define RDP_VALUE_U64_DDR_H(v, a)   (IF_BIG_ENDIAN(a) ? swap4bytes64(v) : (v))

#endif

#define RDP_ADDR_U32(a)         ((volatile uint32_t *)(a))
#define RDP_ADDR_U64(a)         ((volatile uint64_t *)(a))
#define RDP_ADDR_I_U64(a, i)    RDP_ADDR_U64((uint64_t *)(a) + (i))

#define RDP_ADDR_U32_DDR_H(a)   ((volatile uint32_t *)(a))

#define MEMSET(a, v, sz)                memset(a, v, sz)
#define WMB() do {} while(0)  
#define RMB() do {} while(0)  
#define DMA_WMB() do {} while(0)
#define DMA_RMB() do {} while(0)

#define READ_8(a, r)            do { \
                                       IF_EMU_THEN_READ(0,(uint64_t)(a),1);                                  \
                                       (*(volatile uint8_t *)&(r) = *(volatile uint8_t *)DEVICE_ADDRESS(a)); \
                                } while (0)


#define READ_16(a, r)           do { \
                                       IF_EMU_THEN_READ(0,(uint64_t)(a),2);                     \
                                       uint16_t u16 = *(volatile uint16_t *)DEVICE_ADDRESS(a); \
                                       *(volatile uint16_t *)&(r) = (u16); \
                                } while (0)



#define READ_32_EXTERNAL(a)  \
    (IF_EMU_THEN_READ(0, (uint64_t)(a), 4), (*(volatile uint32_t *)DEVICE_ADDRESS(a)))

#define READ_32(a, r)           do { \
                                       IF_EMU_THEN_READ(0,(uint64_t)(a),4);                     \
                                       uint32_t u32 = *(volatile uint32_t *)DEVICE_ADDRESS(a); \
                                       *(volatile uint32_t *)&(r) = (u32); \
                                } while (0)
                                

#define WRITE_32(a, r)          do { \
                                       (*(volatile uint32_t *)DEVICE_ADDRESS(a) = (*(uint32_t *)&(r))); \
                                       IF_EMU_THEN_WRITE(0,(uint64_t)(a),4);     \
                                } while (0)

#define WRITE_32_V2(a, r)     do { \
                                       (*(volatile uint32_t *)DEVICE_ADDRESS(a) = (r)); \
                                       IF_EMU_THEN_WRITE(0,(uint64_t)(a),4);     \
                                } while (0)

#define READ_64(a, r)           do { \
                                       IF_EMU_THEN_READ(0,(uint64_t)(a),8);                            \
                                       uint64_t u64 = *(volatile uint64_t *)DEVICE_ADDRESS(a); \
                                       *(volatile uint64_t *)&(r) = (u64); \
                                } while (0)

#define WRITE_8(a, r)           do {                                    \
                                       (*(volatile uint8_t *)DEVICE_ADDRESS(a) = *(uint8_t *)&(r));     \
                                       IF_EMU_THEN_WRITE(0,(uint64_t)(a),1);                            \
                                } while (0)

#define WRITE_16(a, r)          do {                                    \
                                       (*(volatile uint16_t *)DEVICE_ADDRESS(a) = (*(uint16_t *)&(r))); \
                                       IF_EMU_THEN_WRITE(0,(uint64_t)(a),2);     \
                                } while (0)

#define WRITE_64(a, r)          do {                                    \
        (*(volatile uint64_t *)(void *)DEVICE_ADDRESS(a) = (*(uint64_t *)&(r))); \
                                       IF_EMU_THEN_WRITE(0,(uint64_t)(a),8);     \
                                } while (0)

#define READ_I_8(a, i, r)       READ_8((uint8_t *)(a) + (i),r)
#define READ_I_16(a, i, r)      READ_16((uint16_t *)(a) + (i),r)
#define READ_I_32(a, i, r)      READ_32((uint32_t *)(a) + (i),r)

#define WRITE_I_8(a, i, r)      WRITE_8((uint8_t *)(a) + (i),r)
#define WRITE_I_16(a, i, r)     WRITE_16((uint16_t *)(a) + (i),r)
#define WRITE_I_32(a, i, r)     WRITE_32((uint32_t *)(a) + (i),r)

#define do_div(x,y)             (x = (x)/(y));


#define MEMCPY_FROM_DDR(d, s, sz) memcpy(d, s, sz)
#define MEMCPY_TO_DDR(d, s, sz) memcpy(d, s, sz)

#if (CHIP_VER < RDP_GEN_100)
#define MREAD_BLK_8(d, s, sz) memcpy(d, s, sz)
#define MREAD_BLK_16(d, s, sz) memcpy(d, s, sz)
#define MREAD_BLK_32(d, s, sz) memcpy(d, s, sz)

#define MWRITE_BLK_8(d, s, sz) memcpy(d, s, sz)

#else

#define MREAD_BLK_8(d, s, sz) \
     do { \
         uint32_t i; \
         uint8_t val;                \
        for (i = 0; i < (sz); i++) { \
            MREAD_I_8(s, i, val); \
            *((volatile uint8_t *)(d) + (i)) = val; \
        } \
    } while (0)

#define MREAD_BLK_16(d, s, sz) \
     do { \
         uint32_t i; \
         uint16_t val;                \
        for (i = 0; i < (sz)/2; i++) { \
            MREAD_I_16(s, i, val); \
            *((volatile uint16_t *)(d) + (i)) = val; \
        } \
    } while (0)

#define MREAD_BLK_32(d, s, sz) \
    do { \
        uint32_t i, val; \
        for (i = 0; i < (sz)/4; i++) { \
            MREAD_I_32(s, i, val); \
            *((volatile uint32_t *)(d) + (i)) = val; \
        } \
    } while (0)

#define MWRITE_BLK_8(d, s, sz) \
    do { \
        uint32_t i;                  \
        uint8_t val;                 \
        for (i = 0; i < (sz); i++) { \
            val = *((volatile uint8_t *)(s) + (i)); \
            MWRITE_I_8(d, i, val); \
        } \
    } while (0)

#endif

#define configure_ubus_biu_fpm_decode() do {} while(0)
void drv_sbpm_default_val_init(void);
#define sim_wait(x) bdmf_usleep(x)
#define RDPA_EPON_CONTROL_QUEUE_ID             121
#endif /* ACCESS_MACROS_SIM */
