/*
 * <:copyright-BRCM:2019:DUAL/GPL:standard
 * 
 *    Copyright (c) 2019 Broadcom 
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 */

#ifndef _BDMF_SYSTEM_H_
#define _BDMF_SYSTEM_H_

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define BDMFSYS_STDIO
#include <assert.h>
#include <stdint.h>
#include <ctype.h>
#include <stddef.h>
#include <signal.h>
#include <net/if.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/mman.h>
#include <sys/stat.h>        /* For mode constants */
#include <fcntl.h>           /* For O_* constants */
#include <unistd.h>
#include <errno.h>
#include <netinet/in.h> /* to get htonl, ntohl */
#include <arpa/inet.h>  /* to get inet_aton and friends */
#include <pthread.h>
#include <semaphore.h>

#include <bdmf_errno.h>
#include <bdmf_buf.h>
#include <bdmf_data_types.h>

#include "rdd_fw_defs.h"

#if defined(__KERNEL__)
#error "This file must not be used for Kernel Mode code"
#endif

#define BUG()           assert(0)
#define BUG_ON(_f)      assert(!(_f))
#define WARN_ON(_f)     (unlikely(_f) ? (printf("WARNING at %s:%d\n", __FILE__, __LINE__), 1) : 0)

#ifndef IS_ENABLED
/*
 * Getting something that works in C and CPP for an arg that may or may
 * not be defined is tricky.  Here, if we have "#define CONFIG_BOOGER 1"
 * we match on the placeholder define, insert the "0," for arg1 and generate
 * the triplet (0, 1, 0).  Then the last step cherry picks the 2nd arg (a one).
 * When CONFIG_BOOGER is not defined, we generate a (... 1, 0) pair, and when
 * the last step cherry picks the 2nd arg, we get a zero.
 */
#define __ARG_PLACEHOLDER_1 0,
#define config_enabled(cfg) _config_enabled(cfg)
#define _config_enabled(value) __config_enabled(__ARG_PLACEHOLDER_##value)
#define __config_enabled(arg1_or_junk) ___config_enabled(arg1_or_junk 1, 0)
#define ___config_enabled(__ignored, val, ...) val
#define IS_ENABLED(option) (config_enabled(option) || config_enabled(option##_MODULE))
#endif

#define bdmf_sort(base, num, size, cmp_func, swap_func) \
    qsort(base, num, size, cmp_func)

#define BDMF_RX_CSUM_VERIFIED_MASK   0x01
#define BDMF_RX_CSUM_VERIFIED_SHIFT  0
#define SECONDS_TO_USEC 1000000

extern uint32_t jiffies;

/* runner reserved ddr tables */
#if !defined(BCM63158)
#define NATC_DDR_SEGMENT_SIZE   (8*1024*1024) /* 8MB */
#else
#define NATC_DDR_SEGMENT_SIZE   (13*1024*1024) /* 11MB */
#endif


#if CHIP_VER > RDP_GEN_60
#define FPM_DDR_SEGMENT_SIZE    (128*1024*1024) /* 128MB */
#define DDR_RSRVED_SEGMENT_SIZE (256*1024*1024) /* 256MB */
/* extended sizes are used when the sim build is being used together withthe
 * emulator */
#define EXTENDED_FPM_DDR_SEGMENT_SIZE    (256*1024*1024) /* 256MB */
#define EXTENDED_DDR_RSRVED_SEGMENT_SIZE (128*1024*1024 + EXTENDED_FPM_DDR_SEGMENT_SIZE) /* 384MB */
#elif CHIP_VER == RDP_GEN_60
#define FPM_DDR_SEGMENT_SIZE    (82*1024*1024) /* 82MB = 640*128K tokens*/
#define DDR_RSRVED_SEGMENT_SIZE (128*1024*1024) /* 128MB */
#else
#define FPM_DDR_SEGMENT_SIZE    (32*1024*1024) /* 32MB = 512*64K tokens*/
#define DDR_RSRVED_SEGMENT_SIZE (64*1024*1024) /* 128MB */
#endif

#define RUNNER_TABLES_BASE_ADDR  0x200000
#define RUNNER_TABLES_BASE_ADDR_EMU_SIM  0x40000000

#define __exit_refok
#define __init

/* Allocate/release memory */
bdmf_phys_addr_t rsv_virt_to_phys(volatile void *vir_addr);
void *rsv_phys_to_virt(bdmf_phys_addr_t phys_addr);
void *bdmf_alloc_rsv(int size, bdmf_phys_addr_t *phys_addr);
struct kmem_cache
{
    void *data;
};
void *kmem_cache_alloc(struct kmem_cache *cachep, uint32_t flags);


int sim_mem_init(uint32_t rsv_total_size);
void sim_mem_destroy(void);

static inline void *bdmf_alloc(size_t size)
{
    return malloc(size);
}

static inline void *bdmf_calloc(size_t size)
{
    void *p = bdmf_alloc(size);
    if (p)
        memset(p, 0, size);
    return p;
}

/** get time since epoch in usec (micro second)
 * \returns usec time since epoc
 */
static inline uint64_t bdmf_time_since_epoch_usec(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * SECONDS_TO_USEC + tv.tv_usec;
}

static inline void bdmf_free(void *p)
{
    free(p);
}

static inline char *bdmf_strscpy(char *dst, const char *src, uint32_t dst_size)
{
    if (!dst_size)
        return dst;
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
    return dst;
}

void *bdmf_ioremap(bdmf_phys_addr_t phys_addr, size_t size __attribute__((unused)));

#define bdmf_alloc_uncached(size, phys_addr_p)  bdmf_alloc_rsv(size, phys_addr_p)
#define bdmf_free_uncached(_virt_p, _phys_addr, _size)   do { } while(0)



/* Input/Output */
#define bdmf_print(format,args...)             printf(format, ## args)
#define bdmf_vprint(format,ap)                 vprintf(format, ap)
#define bdmf_print_error(format,args...)       bdmf_print("***Error in %s:%d>"format, __FUNCTION__, __LINE__, ## args)

/* Binary mutex
 * Task that attempts to take mutex that is already taken blocks,
 * regardless on who holds the mutex.
 */
typedef sem_t bdmf_mutex;
#define bdmf_mutex_init(pmutex)        sem_init(pmutex, 0, 1)
#define bdmf_mutex_lock(pmutex)        ((sem_wait(pmutex) == -1) ? BDMF_ERR_INTR : 0)
#define bdmf_mutex_unlock(pmutex)      sem_post(pmutex)
#define bdmf_mutex_delete(pmutex)


/* Task-aware (recursive) mutex
 * The same task can take the same mutex multiple times.
 * However, if task B attempts to take mutex that is already taken by task A,
 * it will block
 */
typedef struct { int initialized; char b[128]; } bdmf_ta_mutex;
void bdmf_ta_mutex_init(bdmf_ta_mutex *pmutex);
int  bdmf_ta_mutex_lock(bdmf_ta_mutex *pmutex);
void bdmf_ta_mutex_unlock(bdmf_ta_mutex *pmutex);
void bdmf_ta_mutex_delete(bdmf_ta_mutex *pmutex);

#define __BDMF_TA_MUTEX_INITIALIZER(lock) {.initialized = 0}

typedef bdmf_ta_mutex bdmf_reent_fastlock;
#define bdmf_reent_fastlock_init(plock)  bdmf_ta_mutex_init(plock)
#define bdmf_reent_fastlock_lock(plock)  bdmf_ta_mutex_lock(plock)
#define bdmf_reent_fastlock_unlock(plock) bdmf_ta_mutex_unlock(plock)

typedef struct { int initialized; int locked; } bdmf_simple_mutex;
static inline void bdmf_simple_mutex_init(bdmf_simple_mutex *pmutex)
{
    pmutex->locked = 0;
    pmutex->initialized = 1;    
}

static inline int bdmf_simple_mutex_lock(const char *func, int line, bdmf_simple_mutex *pmutex)
{
    if (!pmutex->initialized)
        bdmf_simple_mutex_init(pmutex);
    if (pmutex->locked)
        bdmf_print("%s:%d> LOCK APPLIED WHEN INTERRUPTS LOCKED (expect re-entrant?)!!!\n", func, line);

    pmutex->locked = 1;

    return 0;
}

static inline void bdmf_simple_mutex_unlock(const char *func, int line, bdmf_simple_mutex *pmutex)
{
    if (!pmutex->initialized)
        bdmf_simple_mutex_init(pmutex);

    if (!pmutex->locked)
        bdmf_print("%s:%d> UNLOCK APPLIED WHEN INTERRUPTS UNLOCKED!!!\n", func, line);

    pmutex->locked = 0;
}

static inline void bdmf_simple_mutex_delete(bdmf_simple_mutex *pmutex)
{
    pmutex->locked = 0;
    pmutex->initialized = 0; 
}

#define __BDMF_SIMPLE_MUTEX_INITIALIZER(lock) {.initialized = 0}

/* Fast lock/unlock */
typedef bdmf_simple_mutex bdmf_fastlock;
#define DEFINE_RWLOCK(x) bdmf_fastlock x = __BDMF_SIMPLE_MUTEX_INITIALIZER(x)
#define write_lock(plock)  bdmf_simple_mutex_lock(__FUNCTION__, __LINE__, plock)
#define write_unlock(plock)  bdmf_simple_mutex_unlock(__FUNCTION__, __LINE__, plock)
#define write_lock_bh(plock)  bdmf_simple_mutex_lock(__FUNCTION__, __LINE__, plock)
#define write_unlock_bh(plock)  bdmf_simple_mutex_unlock(__FUNCTION__, __LINE__, plock)
#define DEFINE_BDMF_FASTLOCK(lock) bdmf_fastlock lock = __BDMF_SIMPLE_MUTEX_INITIALIZER(lock)
#define bdmf_fastlock_init(plock)  bdmf_simple_mutex_init(plock)
#define bdmf_fastlock_lock(plock)  bdmf_simple_mutex_lock(__FUNCTION__, __LINE__, plock)
#define bdmf_fastlock_unlock(plock) bdmf_simple_mutex_unlock(__FUNCTION__, __LINE__, plock)
#define bdmf_fastlock_lock_irq(plock, flags) \
    do { \
        bdmf_simple_mutex_lock(__FUNCTION__, __LINE__, plock); \
        flags = 0; \
    } while (flags)
#define bdmf_fastlock_unlock_irq(plock, flags)  bdmf_simple_mutex_unlock(__FUNCTION__, __LINE__, plock)

/* Tasks */
typedef pthread_t bdmf_task;
int bdmf_task_create(const char *name, int priority, int stack,
                int (*handler)(void *arg), void *arg, bdmf_task *ptask);
#define BDMFSYS_DEFAULT_TASK_PRIORITY     (-1)
#define BDMFSYS_DEFAULT_TASK_STACK        (-1)
int bdmf_task_destroy(bdmf_task task);
#define bdmf_task_wait(kick)   bdmf_mutex_lock(kick)
#define bdmf_task_kick(kick)   bdmf_mutex_unlock(kick)
#define bdmf_usleep(_us)       usleep(_us)
/* no msleep for userspace (simulator)*/
#define bdmf_msleep(_ms)       usleep(_ms*1000)

#define likely(x) (x)
#define unlikely(x) (x)
#define in_irq() (0)

/* File IO */
typedef int bdmf_file;
#define BDMF_FMODE_RDONLY   (O_RDONLY)
#define BDMF_FMODE_WRONLY   (O_WRONLY)
#define BDMF_FMODE_RDWR     (O_RDWR)
#define BDMF_FMODE_CREATE   (O_CREAT)
#define BDMF_FMODE_APPEND   (O_APPEND)
#define BDMF_FMODE_TRUNCATE (O_TRUNC)
#define BDMF_FMODE_SYNC     (O_SYNC)
static inline bdmf_file bdmf_file_open(const char *fname, int flags)
{
    mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
    /* call to bdmf_file_open() is supposed to be followed by bdmf_file_close() when appropriate.
       Coverity cannot verify this.
       Coverity complains that a file handle is leaked if open() returns zero.
       It is legal for a file descritor (fd) to be equal zero. That will happen if stdin is closed
       before calling open(). That never happens in simulation environment.
       Caller of bdmf_file_open() treat zero return value as an error, because in non simulation
       environment bdmf_file is defined as a pointer. Changing this convention for simulation
       environment does not worth the effort.
       */
    /* coverity[off_by_one:SUPPRESS] */
    /* coverity[remediation:SUPPRESS] */
    /* coverity[leaked_handle:SUPPRESS] */
    int fd = open(fname, flags, mode);

    /* coverity[off_by_one:SUPPRESS] */
    /* coverity[remediation:SUPPRESS] */
    /* coverity[leaked_handle:SUPPRESS] */
    return (fd > 0) ? fd : 0;
}
static inline void bdmf_file_close(bdmf_file fd)
{
    close(fd);
}
static inline int bdmf_file_read(bdmf_file fd, void *buf, uint32_t size)
{
    int rc = read(fd, buf, size);
    return (rc >= 0) ? rc : BDMF_ERR_IO;
}
static inline int bdmf_file_write(bdmf_file fd, const void *buf, uint32_t size)
{
    int rc = write(fd, buf, size);
    return (rc >= 0) ? rc : BDMF_ERR_IO;
}

/* mmap shared area */
void *bdmf_mmap(const char *fname, uint32_t size);

/* IRQ handling */
typedef int (*f_bdmf_irq_cb)(int irq, void *data);
#define BDMFSYS_IRQ__NUM_OF   64
int bdmf_irq_connect(int irq, f_bdmf_irq_cb cb, void *data);
int bdmf_irq_free(int irq, f_bdmf_irq_cb cb, void *data);
void bdmf_irq_raise(int irq);

/*
 * dcache
 */

static inline void bdmf_dcache_flush(unsigned long addr __attribute__((unused)), unsigned long size __attribute__((unused)))
{
}

static inline void bdmf_dcache_inv(unsigned long addr __attribute__((unused)), unsigned long size __attribute__((unused)))
{
}

/*
 * System buffer support
 */

/** System buffer type */
typedef enum
{
    bdmf_sysb_skb,          /**< sk_buff */
    bdmf_sysb_fkb,          /**< fkbuff */

    bdmf_sysb_type__num_of
} bdmf_sysb_type;

/** System buffer */
typedef void *bdmf_sysb;

/** Get sysb type
 * \param[in]   sysb        System buffer
 * \return system buffer type
 */
static inline bdmf_sysb_type bdmf_sysb_typeof(bdmf_sysb sysb __attribute__((unused)))
{
    return bdmf_sysb_skb;
}

#define bdmf_sysb_free_direct bdmf_sysb_free

/** Release system buffer.
 * \param[in]   sysb        System buffer
 */
static inline void bdmf_sysb_free(bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    dev_kfree_skb((struct sk_buff *)sysb);
}

/** Get sysb data pointer
 * \param[in]   sysb        System buffer
 * \return data pointer
 */
static inline void *bdmf_sysb_data(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return ((struct sk_buff *)sysb)->data;
}

/** Mark skb orphan partial
 * \param[in]   sysb        System buffer
 * \return void
 */
static inline void bdmf_sysb_orphan_partial(const bdmf_sysb sysb __attribute__((unused)))
{
    return;
}

/** Get sysb data length
 * \param[in]   sysb        System buffer
 * \return data length
 */
static inline uint32_t bdmf_sysb_length(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return ((struct sk_buff *)sysb)->len;
}

static inline void *bdmf_sysb_head(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    
    return ((struct sk_buff *)sysb)->data;
}

/** Get FPM buffer number. Only if system buffer was allocated from FPM pool
 * \param[in]   sysb        System buffer
 * \return FPM buffer number
 */
static inline uint32_t bdmf_sysb_fpm_num(const bdmf_sysb sysb __attribute__((unused)))
{
    BUG(); /* not implemented for simulator */
    return 0;
}

/** Set sysb data length
 * \param[in]   sysb        System buffer
 * \param[in]   len         data length
 * \return void
 */
static inline void bdmf_sysb_length_set(const bdmf_sysb sysb, uint32_t len)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    ((struct sk_buff *)sysb)->len = len;
}

/** Get sysb data length
 * \param[in]   sysb        System buffer
 * \return data length
 */
static inline uint32_t bdmf_sysb_data_length(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return ((struct sk_buff *)sysb)->len;
}

static inline void *bdmf_sysb_to_pktbuf(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    
    return (void *)((uint8_t *)(((struct sk_buff *)sysb)->data) - BCM_PKT_HEADROOM);  
}


/** Check whether the sysb is shared (users count > 1)
 * \param[in]   sysb        System buffer
 * \return 1 is shared, 0 otherwise
 */
static inline int bdmf_sysb_shared(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return 0; /* In simulator we don't support skb cloning */
}

/** Check whether the sysb->data can be recyled by HW
 *  and if yes free the sysb strcuture 
 * \param[in]   sysb        System buffer
 * \return 1 sysb is freed and sysb->data will be freed by HW
 * \flase :0 both sysb & data willb e freed later
 */
static inline int bdmf_sysb_data_hw_recycle_prep(const bdmf_sysb sysb)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return 0; /*recycle flags not supported */
}

/** Invalidate headroom and Flush sysb data
 * \param[in]   sysb        System buffer
 * \param[in]   data        valid data start location
 * \param[in]   len         valid data length
 * \return data pointer
 */ 
static inline void bdmf_sysb_inv_headroom_data_flush(const bdmf_sysb sysb __attribute__((unused)), 
    void *data __attribute__((unused)), uint32_t len __attribute__((unused)))
{
    /*not implemented for simulator */
    return;  
}

static inline void bdmf_sysb_data_flush(const bdmf_sysb sysb, void *data __attribute__((unused)), uint32_t len __attribute__((unused)))
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    bdmf_dcache_flush((unsigned long)data, len);
}

/** convert sysb to skb or fkb
 * \param[in]   sysb        System buffer
 * \return skb or fkb
 */
static inline void *bdmf_sysb_2_fkb_or_skb( bdmf_sysb sysb )
{
    /*currently only skb is supported*/
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return ((struct sk_buff *)sysb);
}

/** Reserve headroom
 *
 * The function will assert if called for sysb containing data
 *
 * \param[in]   sysb        System buffer
 * \param[in]   bytes       Bytes to reserve
 */
static inline void bdmf_sysb_reserve(const bdmf_sysb sysb, uint32_t bytes)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    skb_reserve((struct sk_buff *)sysb, bytes);
}

/** Allocate system buffer header i.e skb or fkb structure
 *  and initilize it with the provided len & data buffer 
 * \param[in]   sysb_type   System buffer type
 * \param[in]   len         Data length
 * \return system buffer pointer.
 * If the function returns NULL, caller is responsible for "data" deallocation
 */
static inline bdmf_sysb bdmf_sysb_header_alloc(bdmf_sysb_type sysb_type, void* datap, uint32_t data_offset __attribute__((unused)), uint32_t len,
    uint32_t context __attribute__((unused)), uint32_t flags __attribute__((unused)))
{
    BUG_ON(sysb_type != bdmf_sysb_skb);

    /* skb is part of data pointer */ 
    struct sk_buff *skb = (struct sk_buff*)datap - (sizeof(struct sk_buff) + SKB_RESERVE);
    memset(skb, 0, sizeof(struct sk_buff));

    skb->magic = SKB_MAGIC;
    skb->data = (uint8_t *)skb + sizeof(struct sk_buff) + SKB_RESERVE;
    skb->tail = skb->data;
    skb->len = len;
    skb->end = (uint8_t *)skb + SKB_ALLOC_LEN;
    return skb;
}


/** Allocate data buffers.
 * \param[out]  bufp        Array to hold allocated data buffers   
 * \param[in]   num_buffs   number of buffers to allocate 
 * \param[in]   context     currently unused
 * \returns     number of buffers allocated.
 */
static inline uint32_t bdmf_sysb_databuf_alloc(void **bufp, uint32_t num_buffs __attribute__((unused)), uint32_t prio __attribute__((unused)), uint32_t context __attribute__((unused)))
{
    /* TODO fix this with proper len */
    struct sk_buff *skb = dev_alloc_skb(SKB_RESERVE);
    if (!skb)
        return 0;

    /* align allocated buffers to 64 bytes */
    bufp[0] = (void *)((((uintptr_t)skb->data + 63) >> 6) << 6);
    return 1;
}

/** Free the datap poniter actual pointer allocated(before headroom) and
 then recyle
 * \param[in]   sysb        System buffer
 * \param[in]   context     unused 
 */
static inline void bdmf_sysb_databuf_free(void *datap, uint32_t context __attribute__((unused)))
{
    dev_kfree_skb_data((uint8_t*)datap);
}

/** Add data to sysb
 *
 * The function will is similar to skb_put()
 *
 * \param[in]   sysb        System buffer
 * \param[in]   bytes       Bytes to add
 * \returns added block pointer
 */
static inline void *bdmf_sysb_put(const bdmf_sysb sysb, uint32_t bytes)
{
    BUG_ON(bdmf_sysb_typeof(sysb) != bdmf_sysb_skb);
    return skb_put((struct sk_buff *)sysb, bytes);
}

/*-----------------------------------------------------------------------
 * Timers
 * todo: add "real" timer mapping
 *----------------------------------------------------------------------*/

/** timer handle */
typedef struct bdmf_timer bdmf_timer_t;

/** timer callback function
 * \param[in]   timer   timer that has expired
 * \param[in]   priv    private cookie passed in bdmf_timer_init()
 */
typedef void (*bdmf_timer_cb_t)(bdmf_timer_t *timer, unsigned long priv);

struct bdmf_timer
{
    unsigned long priv;
    bdmf_timer_cb_t cb;
};

/** Initialize timer
 * \param[in]   timer   timer handle
 * \param[in]   cb      callback to be called upon expiration
 * \param[in]   priv    private cooke to be passed to cb()
 */
void bdmf_timer_init(bdmf_timer_t *timer, bdmf_timer_cb_t cb, unsigned long priv);

/** Start timer
 * \param[in]   timer   timer handle that has been initialized using bdmf_timer_init()
 * \param[in]   ticks   number of ticks from now to expiration
 * \returns 0=OK or error code <0
 */
int bdmf_timer_start(bdmf_timer_t *timer, uint32_t ticks);

/** stop timer
 * \param[in]   timer   timer to be stopped
 * The function is safe to call even if timer is not running
 */
void bdmf_timer_stop(bdmf_timer_t *timer);

/** Delete timer
 * \param[in]   timer   timer to be deleted
 * The timer is stopped if running
 */
void bdmf_timer_delete(bdmf_timer_t *timer);

/** Convert ms to ticks
 * \param[in]   ms  ms
 * \returns timer ticks
 */
uint32_t bdmf_ms_to_ticks(uint32_t ms);



#define BDMF_IRQ_NONE       0           /**< IRQ is not from this device */
#define BDMF_IRQ_HANDLED    1           /**< IRQ has been handled */

#define BDMF_IRQF_DISABLED  1           /**< Interrupt is disabled after connect */

typedef int (*int_cb_t)(int irq, void *priv);
typedef struct
{
    int irq;
    int_cb_t int_cb;
    void *priv;
} bdmf_int_parm_t;

#define MAX_INT_NUM  32

/** Connect system interrupt
 * \param[in]   irq     IRQ number
 * \param[in]   cpu     CPU number (for SMP)
 * \param[in]   flags   IRQ flags
 * \param[in]   isr     ISR
 * \param[in]   name    device name
 * \param[in]   priv    Private cookie
 * \returns 0=OK, <0- error
 */
int bdmf_int_connect(int irq, int cpu, int flags,
    int (*isr)(int irq, void *priv), const char *name, void *priv);

/** Disconnect system interrupt
 * \param[in]   irq     IRQ number
 * \param[in]   priv    Private cookie passed in bdmf_int_connect()
 * \returns 0=OK, <0- error
 */
void bdmf_int_disconnect(int irq, void *priv);

/** Get rdpa IRQ
 * \param[in]   name: interrupt name
 * \returns mapped IRQ
 */
static inline int rdpa_irq_get_byname(const char *name)
{
    (void)name;
    return 0;
}

/** Get rdpa IRQ
 * \param[in]   name: interrupt name
 * \param[in]   index name sequence number
 * \returns mapped IRQ
 */
static inline int rdpa_irq_get_byname_index(const char *name, int index)
{
    (void)name;
    return index;
}

/*-----------------------------------------------------------------------
 * Endian-related macros and constants.
 *
 *  __BYTE_ORDER define is set by GCC compilation environment.
 *  No need to do anything here.
 *  The following must be defined:
 *  __BYTE_ORDER
 *  __LITTLE_ENDIAN
 *  __BIG_ENDIAN
 *  __bswap_16(x)
 *  __bswap_32(x)
 *
 *----------------------------------------------------------------------*/

/*-----------------------------------------------------------------------
 * A few defines to make porting of linux drivers into BDMF smoother
 *----------------------------------------------------------------------*/
struct module;
#define __user
#define __init
#define __exit
#define EXPORT_SYMBOL(x)
#define MODULE_AUTHOR(x)
#define MODULE_DESCRIPTION(x)
#define MODULE_LICENSE(x)
#define module_init(x)
#define module_exit(x)

/* Read character from STDIN */
static inline int bdmf_getchar(void)
{
    return getchar();
}

/* Write character to STDOUT */
static inline void bdmf_putchar(int c)
{
    putchar(c);
}

/** Return 16 bit random number
 * \return random number
 */
static inline uint16_t bdmf_rand16(void)
{
    return rand() & 0xFFFF;
}

#endif /* _BDMF_SYSTEM_H_ */
