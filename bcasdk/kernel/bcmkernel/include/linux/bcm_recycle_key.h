#ifndef _BCM_RECYCLE_KEY_H
#define _BCM_RECYCLE_KEY_H

#include <linux/types.h>
#include <asm/barrier.h>

struct fkbuff;
struct sk_buff;

typedef void (*RecycleFuncP)(void *nbuff_p, unsigned long context, uint32_t flags);

/* Buffer Layout Types */
typedef enum bcm_buf_layout {
    BCM_BUF_LAYOUT_NONE = 0,      /* No Layout (Kernel SKB) */
    BCM_BUF_LAYOUT_BCM_PKTBUF,    /* BCM_PKTBUF_LAYOUT */
    BCM_BUF_LAYOUT_MAX
} bcm_buf_layout_t;


#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
/* The properties registered by each packet/buffer sources */
struct bcm_buffer_ctxt {
    void (*recycle_func)(void *nbuff_p, unsigned long context, uint32_t flags);
    bcm_buf_layout_t layout;
    void *buf_metadata_p;
    void (*buf_metadata_display)(void *buf_metadata_p);
    uint8_t              is_valid;
};

/* bcm_recycle_key_t and subsequent macro/inline functions should never be
 * called from any red files, only the common API can be called from any red
 * files */

#define BCM_MAX_BUFFER_CONTEXT 128
typedef union bcm_recycle_key {
    uint32_t key_val;
    struct {
        uint32_t key_idx:8;
        uint32_t layout_type:1;
        uint32_t rsvd:7;
        uint32_t per_pkt_info:16;
    } __packed;
} bcm_recycle_key_t;

/* Ensure bcm_recycle_key_t never exceeds the size of a standard uint32_t */
static_assert(sizeof(bcm_recycle_key_t) == sizeof(uint32_t), "bcm_recycle_key_t must be exactly 32 bits");

#define BCM_NULL_RECYCLE_KEY (bcm_recycle_key_t){ .key_val = 0 }

/* Inline helpers for bcm_recycle_key_t */
static inline void bcm_recycle_key_set_idx(bcm_recycle_key_t *key, uint8_t idx)
{
    key->key_idx = idx;
}

static inline uint8_t bcm_recycle_key_get_idx(bcm_recycle_key_t key)
{
    return key.key_idx;
}

static inline void bcm_recycle_key_set_layout(bcm_recycle_key_t *key, uint8_t layout)
{
    key->layout_type = layout;
}

static inline uint8_t bcm_recycle_key_get_layout(bcm_recycle_key_t key)
{
    return key.layout_type;
}

static inline void bcm_recycle_key_set_per_pkt_info(bcm_recycle_key_t *key, uint16_t info)
{
    key->per_pkt_info = info;
}

static inline uint16_t bcm_recycle_key_get_per_pkt_info(bcm_recycle_key_t key)
{
    return key.per_pkt_info;
}
#define bcm_get_recycle_key(buf) ((buf)->recycle_key)
#define bcm_set_recycle_key(buf, key)  ((buf)->recycle_key = (key))
#define bcm_compare_recycle_key(buf, key)   ((buf)->recycle_key.key_val == (key).key_val)
#define bcm_is_recycle_key_valid(key) (bcm_recycle_key_get_idx(key) != 0)
RecycleFuncP bcm_get_recycle_func_from_key(bcm_recycle_key_t key);
#define bcm_set_recycle_key_val(key, val) ((key).key_val = (uint32_t)(val))
#define bcm_get_recycle_key_val(key) ((key).key_val)

extern struct bcm_buffer_ctxt bcm_buffer_registry[BCM_MAX_BUFFER_CONTEXT];
void bcm_unregister_buff_ctxt(bcm_recycle_key_t key);

static inline void bcm_packet_recycle(void *buf, bcm_recycle_key_t key, unsigned long context, uint32_t flags)
{
    uint8_t key_idx = bcm_recycle_key_get_idx(key);

    if (likely(key_idx != 0 && key_idx < BCM_MAX_BUFFER_CONTEXT)) {
        /* READ_ONCE ok: only the pointer is consumed, not the release-ordered fields */
        RecycleFuncP func = READ_ONCE(bcm_buffer_registry[key_idx].recycle_func);

        if (likely(func))
            func(buf, context, flags);
    }
}
#else
/* Make the key transparently act as a function pointer */
typedef RecycleFuncP bcm_recycle_key_t;

#define BCM_NULL_RECYCLE_KEY (bcm_recycle_key_t)NULL
#define bcm_get_recycle_key(buf) ((buf)->recycle_key)
#define bcm_set_recycle_key(buf, key)  ((buf)->recycle_key = (key))
#define bcm_compare_recycle_key(buf, key)   ((buf)->recycle_key == (key))
#define bcm_has_recycle_key(buf) ((buf)->recycle_key != NULL)
#define bcm_is_recycle_key_valid(key) ((key) != NULL)
#define bcm_get_recycle_func_from_key(key) ((RecycleFuncP)key)
#define bcm_set_recycle_key_val(key, val) ((key) = (bcm_recycle_key_t)(val))
#define bcm_get_recycle_key_val(key) ((key))

static inline void bcm_unregister_buff_ctxt(bcm_recycle_key_t key) {}

#define bcm_packet_recycle(buf, hook_ptr, context, flags) \
    do { \
            (hook_ptr)((buf), (context), (flags)); \
    } while (0)
#endif

/* Common API — identical regardless of CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
void bcm_register_buff_ctxt(bcm_buf_layout_t layout,
                             void *buf_metadata_p,
                             void (*buf_metadata_display)(void *),
                             void (*hook)(void *, unsigned long, uint32_t),
                             void *key_ptr);
void bcm_set_fkb_recycle_key(struct fkbuff *fkbp, void *key_ptr);
void bcm_set_skb_recycle_key(struct sk_buff *skbp, void *key_ptr);
void bcm_reset_fkb_recycle_key(struct fkbuff *fkbp);
void bcm_reset_skb_recycle_key(struct sk_buff *skbp);

#endif  /* _BCM_RECYCLE_KEY_H */
