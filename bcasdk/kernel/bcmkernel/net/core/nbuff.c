/*
 * <:copyright-BRCM:2009:GPL/GPL:standard
 * 
 *    Copyright (c) 2009 Broadcom 
 *    All Rights Reserved
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License, version 2, as published by
 * the Free Software Foundation (the "GPL").
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * 
 * A copy of the GPL is available at http://www.broadcom.com/licenses/GPLv2.php, or by
 * writing to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 * 
 * :>
*/

#define FKB_IMPLEMENTATION_FILE

#include <linux/init.h>
#include <linux/slab.h>
#include <linux/nbuff.h>
#include <linux/export.h>
#if IS_ENABLED(CONFIG_BCM_BPM)
#include <linux/gbpm.h>
#endif
#if defined(CONFIG_BCM_WKB)
#include <bcm_prefetch.h>
#include <linux/bcm_skb_defines.h>
#endif

#if defined(BCMCOLOR)
#define CLRN                CLRnl                   /* normal newline */
#else /* ! BCMCOLOR */
#ifdef CC_CONFIG_FKB_COLOR
#define COLOR(clr_code)     clr_code
#else
#define COLOR(clr_code)
#endif
#define CLRb                COLOR("\e[0;34m")       /* blue */
#define CLRc                COLOR("\e[0;36m")       /* cyan */
#define CLRn                COLOR("\e[0m")          /* normal */
#define CLRerr              COLOR("\e[0;33;41m")    /* yellow on red */
#define CLRN                CLRn"\n"                /* normal newline */
#endif /* ! BCMCOLOR */

int nbuff_dbg = 0;

bcm_recycle_key_t nbuff_fkbM_recycle_key = BCM_NULL_RECYCLE_KEY;

/* Prototype for missing-prototype warning */   
void fkbC_recycle(FkBuff_t * fkbC_p);

#if defined(CC_CONFIG_FKB_DEBUG)
#define fkb_print(fmt, arg...)                                          \
    printk( CLRc "FKB %s :" fmt CLRN, __FUNCTION__, ##arg )
#define fkb_assertv(cond)                                               \
    if ( !cond ) {                                                      \
        printk( CLRerr "FKB ASSERT %s : " #cond CLRN, __FUNCTION__ );   \
        return;                                                         \
    }
#define fkb_assertr(cond, rtn)                                          \
    if ( !cond ) {                                                      \
        printk( CLRerr "FKB ASSERT %s : " #cond CLRN, __FUNCTION__ );   \
        return rtn;                                                     \
    }
#else
#define fkb_print(fmt, arg...)  NULL_STMT
#define fkb_assertv(cond)       NULL_STMT
#define fkb_assertr(cond, rtn)  NULL_STMT
#endif

/*
 *------------------------------------------------------------------------------
 * Test whether an FKB may be translated onto a skb.
 *------------------------------------------------------------------------------
 */
int fkb_in_skb_test(int fkb_offset, int word0_offset, int blog_p_offset,
		    int data_offset, int len_word_offset, int queue_offset,
		    int priority_offset, int recycle_key_offset,
		    int recycle_context_offset)
{
#undef OFFSETOF
#define OFFSETOF(stype, member)	((size_t)&((struct stype *)0)->member)       
#define FKBOFFSETOF(member)	(member##_offset)
#define SKBOFFSETOF(member)	(((size_t)&((struct sk_buff *)0)->member)-fkb_offset)
#define FKBSIZEOF(member)	(sizeof(((struct fkbuff *)0)->member))
#define SKBSIZEOF(member)	(sizeof(((struct sk_buff *)0)->member))
#define FKBINSKB_TEST(member)	((FKBOFFSETOF(member) == SKBOFFSETOF(member)) \
		 		  && (FKBSIZEOF(member) == SKBSIZEOF(member)))

	if (OFFSETOF(sk_buff, fkbInSkb) != fkb_offset)
		return 0;

	if (!FKBINSKB_TEST(word0))
		return 0;

	if (!FKBINSKB_TEST(blog_p))
		return 0;

	if (!FKBINSKB_TEST(data))
		return 0;

	if (!FKBINSKB_TEST(len_word))
		return 0;

	if (!FKBINSKB_TEST(queue))
		return 0;

	if (!FKBINSKB_TEST(priority))
		return 0;

	if (!FKBINSKB_TEST(recycle_key))
		return 0;

	if (!FKBINSKB_TEST(recycle_context))
		return 0;

	/* to ensure that fkbuff is not larger than 2 cache lines */
	if (sizeof(struct fkbuff) > (2 * cache_line_size()))
		return 0;

	/* this is to ensure fkb is not placed across different cache line
	 * in 32 bit architecture (ARM and MIPS), we have 16, 32, and 64
	 * byte cache line sizes.  In 64 bit architecture, we have 64 byte
	 * cache line sizes. The following will ensure fkb_offset is at
	 * 32 byte aligned for 32 bit system, and 64 byte aligned for
	 * 64 bit system. */
	if ((fkb_offset & (sizeof(unsigned long) * 8 - 1)) != 0)
		return 0;

	return 1;
}

/*
 *------------------------------------------------------------------------------
 * Object detailing info related to both Master and cloned type FkbObjs.
 * If CONFIG_BCM_NBUFF_FKB_POOL is enabled then it will maintain a
 * pre-allocated Pool of Cloned and Master FkBuff_t objects.
 *------------------------------------------------------------------------------ */

typedef struct fkbObjInfo {
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
    FkBuff_t  * freelist_p;         /* List of free objects                   */
    uint32_t    extends;            /* Number of pool extensions performed    */

    /* Pool dimensioning parameters */
    uint32_t    pool_size;          /* Startup default pool size              */
    uint32_t    extend_size;        /* Number of objects per extension        */
    uint32_t    extend_max;         /* Maximum number of extensions permitted */
#endif   //CONFIG_BCM_NBUFF_FKB_POOL
    uint32_t    object_size;        /* Size of each object in the pool        */
    char        name[8];

#if defined(CC_CONFIG_FKB_STATS)
    int         cnt_free;           /* Number of free objects in pool / total freed so far    */
    int         cnt_used;           /* Number of in use objects / total used so far           */
    int         cnt_failed;         /* Failure due to out of memory                           */
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
    int         cnt_hwm;            /* In use high water mark for engineering                 */
#endif   //CONFIG_BCM_NBUFF_FKB_POOL
#endif
} FkbObjInfo_t;

/*
 *------------------------------------------------------------------------------
 * Global fkbObjInfo for Cloned and Master FKB Objects. 
 *------------------------------------------------------------------------------
 */
FkbObjInfo_t fkb_obj_g[ FkbMaxType_e ] = {
    {
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
        .freelist_p     = FKB_NULL,
        .extends        = 0,
        .pool_size      = FKBM_POOL_SIZE_ENGG,
        .extend_size    = FKBM_EXTEND_SIZE_ENGG,
        .extend_max     = FKBM_EXTEND_MAX_ENGG,
#endif
        .object_size    = BCM_PKTBUF_SIZE,     /* Rx Buffer wth in place FKB */
        .name           = "Master",
#if defined(CC_CONFIG_FKB_STATS)
        .cnt_free = 0, .cnt_used = 0, .cnt_failed = 0,
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
        .cnt_hwm = 0, 
#endif
#endif
    }
    ,
    {
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
        .freelist_p     = FKB_NULL,
        .extends        = 0,
        .pool_size      = FKBC_POOL_SIZE_ENGG,
        .extend_size    = FKBC_EXTEND_SIZE_ENGG,
        .extend_max     = FKBC_EXTEND_MAX_ENGG,
#endif
        .object_size    = sizeof(FkBuff_t),     /* Only FKB object */
        .name           = "Cloned",
#if defined(CC_CONFIG_FKB_STATS)
        .cnt_free = 0, .cnt_used = 0, .cnt_failed = 0,
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
        .cnt_hwm = 0,
#endif
#endif
    }
};

/*
 *------------------------------------------------------------------------------
 * Statistics collection for engineering free pool parameters.
 *------------------------------------------------------------------------------
 */
void fkb_stats(void)
{
    int pool;
    FkbObjInfo_t *objinfo_p;
    for (pool = 0; pool < FkbMaxType_e; pool++ )
    {
        objinfo_p = &fkb_obj_g[pool];
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
        printk("FKB %s Pool: extends<%u>\n", objinfo_p->name, objinfo_p->extends );

        FKB_STATS(
            printk("\t free<%d> used<%d> HWM<%d> failed<%d>\n",
                   objinfo_p->cnt_free,
                   objinfo_p->cnt_used, objinfo_p->cnt_hwm, objinfo_p->cnt_failed ); );
#else
        printk("FKB %s \n", objinfo_p->name );

        FKB_STATS(
            printk("\t free<%d> used<%d> failed<%d>\n",
                   objinfo_p->cnt_free,
                   objinfo_p->cnt_used, objinfo_p->cnt_failed ); );
#endif
    }
}

#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
#if defined(CC_CONFIG_FKB_STATS) || defined(CONFIG_BCM_NBUFF_FKB_POOL) 
#include "linux/spinlock.h"
static DEFINE_SPINLOCK(fkb_pool_lock_g);   /* FkBuff packet flow */
#define FKB_POOL_LOCK()     spin_lock_irqsave(&fkb_pool_lock_g, lock_flags)
#define FKB_POOL_UNLOCK()   spin_unlock_irqrestore(&fkb_pool_lock_g, lock_flags)
#endif
#else
#define FKB_POOL_LOCK()     local_irq_disable()
#define FKB_POOL_UNLOCK()   local_irq_enable()
#endif

#if defined(CC_CONFIG_FKB_AUDIT)
void fkb_audit(const char * function, int line)
{ /* place any audits here */ }
EXPORT_SYMBOL(fkb_audit);
#define FKB_AUDIT_RUN()     fkb_audit(__FUNCTION__,__LINE__)  
#else
#define FKB_AUDIT_RUN()     NULL_STMT
#endif

#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
static uint32_t fkb_extend(uint32_t num, FkbObject_t object);

static void release_fkb(FkBuff_t *fkb_p, FkbObject_t object, FkbObjInfo_t *objinfo_p)
{
#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
    unsigned long lock_flags;
#endif

    FKB_POOL_LOCK();

    FKB_STATS( objinfo_p->cnt_used--; objinfo_p->cnt_free++; );

    fkb_p->list = objinfo_p->freelist_p;  /* resets master_p */
    objinfo_p->freelist_p = fkb_p;        /* link into Cloned free pool */

    FKB_POOL_UNLOCK();
}

static FkBuff_t *allocate_fkb(FkbObject_t object, FkbObjInfo_t *objinfo_p)
{
    register FkBuff_t *fkb_p;
#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
    unsigned long lock_flags;
#endif

    FKB_POOL_LOCK();    /* DO NOT USE fkb_assertr() until FKB_POOL_UNLOCK() */

    if ( unlikely(objinfo_p->freelist_p == FKB_NULL) )
    {
#ifdef SUPPORT_FKB_EXTEND
        /* Try extending free pool */
        if ( (objinfo_p->extends >= objinfo_p->extend_max)
          || (fkb_extend( objinfo_p->extend_size, object ) != objinfo_p->extend_size))
        {
            fkb_print( "WARNING: FKB Pool %s exhausted", objinfo_p->name );
        }
#else
        if ( fkb_extend( objinfo_p->extend_size, object ) == 0 )
        {
            fkb_print( "WARNING: FKB Pool %s out of memory", objinfo_p->name );
        }
#endif
        if (objinfo_p->freelist_p == FKB_NULL)
        {
            fkb_p = FKB_NULL;
            goto fkb_alloc_return;
        }
    }

    FKB_STATS(
        objinfo_p->cnt_free--;
        if ( ++objinfo_p->cnt_used > objinfo_p->cnt_hwm )
            objinfo_p->cnt_hwm = objinfo_p->cnt_used;
        );

    /* Delete an FkBuff from the pool */
    fkb_p = objinfo_p->freelist_p;
    objinfo_p->freelist_p = objinfo_p->freelist_p->list;

    // fkb_set_ref(fkb_p, 0);
    fkb_p->list = FKB_NULL;   /* resets list, master_p to NULL , users to 0 */
fkb_alloc_return:

    FKB_POOL_UNLOCK();  /* May use kb_assertr() now onwards */
    return fkb_p;
}
#else
void fkbM_recycle(pNBuff_t pNBuff, unsigned long context, unsigned flags);

static void release_fkb(FkBuff_t *fkb_p, FkbObject_t object, FkbObjInfo_t *objinfo_p)
{
#if (defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)) && defined(CC_CONFIG_FKB_STATS)
    unsigned long lock_flags;
#endif

    if ( object == FkbMaster_e )
    {
#if IS_ENABLED(CONFIG_BCM_BPM)
        gbpm_free_buf(BCM_PFKBUFF_TO_PDATA(fkb_p));
#else
        kfree(BCM_PFKBUFF_TO_PSTART(fkb_p));
#endif
    }
    else if (object == FkbCloned_e)
    {
        kfree(fkb_p);
    }
    else
    {
        printk("Invalid object type\n");
    }

#if defined(CC_CONFIG_FKB_STATS)
    FKB_POOL_LOCK();

    FKB_STATS( objinfo_p->cnt_free++; );

    FKB_POOL_UNLOCK();
#endif
}

static FkBuff_t *allocate_fkb(FkbObject_t object, FkbObjInfo_t *objinfo_p)
{
    register FkBuff_t *fkb_p = FKB_NULL;
#if (defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)) && defined(CC_CONFIG_FKB_STATS)
    unsigned long lock_flags;
#endif

    if ( object == FkbMaster_e )
    {
        register void * buf;
#if IS_ENABLED(CONFIG_BCM_BPM)
        /* buf points to pData */
        buf = gbpm_alloc_buf();
        if ( buf != NULL )
            fkb_p = (FkBuff_t *)BCM_PDATA_TO_PFKBUFF(buf);
        else
            printk("failed to allocate buffer from BPM\n");
#else /* ! CONFIG_BCM_BPM */

        /* buf points to pStart */
        buf = kmalloc(objinfo_p->object_size, GFP_ATOMIC);
        if ( buf != NULL )
            fkb_p = (FkBuff_t *)BCM_PSTART_TO_PFKBUFF(buf);
        else
            printk("failed to allocate buffer from kmem cache\n");
#endif /* ! CONFIG_BCM_BPM */

        if ( fkb_p != NULL )
        {
            bcm_set_recycle_key(fkb_p, nbuff_fkbM_recycle_key);
            fkb_p->recycle_context = (unsigned long)objinfo_p;
            fkb_p->list = FKB_NULL;
        }
        else
            printk("Failed to allocate Master FKB\n");
    }
    else if (object == FkbCloned_e)
    {
        fkb_p = (FkBuff_t *)kmalloc(objinfo_p->object_size,GFP_ATOMIC);
        if ( fkb_p != NULL )
        {
            bcm_set_recycle_key(fkb_p, BCM_NULL_RECYCLE_KEY);
            fkb_p->recycle_context = (unsigned long)objinfo_p;
            fkb_p->list = FKB_NULL;
        }
        else
            printk("Failed to allocate clone FKB\n");
    }
    else
    {
        fkb_p = NULL;
        printk("Invalid object type\n");
    }

#if defined(CC_CONFIG_FKB_STATS)
    FKB_POOL_LOCK();    /* DO NOT USE fkb_assertr() until FKB_POOL_UNLOCK() */

    FKB_STATS(
        if ( fkb_p != NULL )  
            objinfo_p->cnt_used++;
        else
            objinfo_p->cnt_failed++;
        );

    FKB_POOL_UNLOCK();  /* May use kb_assertr() now onwards */
#endif
    return fkb_p;
}
#endif
/*
 *------------------------------------------------------------------------------
 * Function   : fkbM_recycle
 * Description: Recycling a Master FKB that was allocated from Master FKB Pool.
 * Parameters :
 *   pNBuff   : pointer to a network buffer
 *   context  : registered context argument with network buffer.
 *   flags    : unused by fkb recycling.
 *------------------------------------------------------------------------------
 */
void fkbM_recycle(pNBuff_t pNBuff, unsigned long context, unsigned flags)
{
    register FkBuff_t  * fkbM_p;
    register FkbObjInfo_t * objinfo_p = (FkbObjInfo_t *)((unsigned long)context);

    fkb_assertv( (objinfo_p == &fkb_obj_g[FkbMaster_e]) ); 

    if ( IS_SKBUFF_PTR(pNBuff) )
    {
        struct sk_buff * skb_p = (struct sk_buff *)PNBUFF_2_SKBUFF(pNBuff);
        fkb_assertv( (flags & SKB_DATA_RECYCLE) );
        fkbM_p = BCM_PHEAD_TO_PFKBUFF(skb_p->head);
    }
    /* else if IS_WKBUFF_PTR, else if IS_TGBUFF_PTR */
    else
        fkbM_p = PNBUFF_2_FKBUFF(pNBuff);

    fkb_dbg(1, "fkbM_p<%px>", fkbM_p);

    FKB_AUDIT(
        if ( fkbM_p->list != NULL )
            printk("FKB ASSERT cpu<%u> %s(%px) list<%px> recycle<%pS>\n",
                   smp_processor_id(), __FUNCTION__,
                   fkbM_p, fkbM_p->list, bcm_get_recycle_func_from_key(fkbM_p->recycle_key));
        if ( !bcm_compare_recycle_key(fkbM_p, nbuff_fkbM_recycle_key) )
            printk("FKB ASSERT cpu<%u> %s <%px>.recycle<%pS>\n",
                   smp_processor_id(), __FUNCTION__,
                   fkbM_p, bcm_get_recycle_func_from_key(fkbM_p->recycle_key)); );
            
    FKB_AUDIT_RUN();

    release_fkb(fkbM_p, FkbMaster_e, objinfo_p);

    FKB_AUDIT_RUN();
}

/*
 *------------------------------------------------------------------------------
 * Function   : fkbC_recycle
 * Description: Recycling a Cloned FKB back to the Cloned FKB Pool or kernel.
 * Parameters :
 *   fkbC_p   : Pointer to a Cloned FKB Object.
 *------------------------------------------------------------------------------
 */
void fkbC_recycle(FkBuff_t * fkbC_p)
{
    register FkbObjInfo_t * objinfo_p;

    objinfo_p = &fkb_obj_g[ FkbCloned_e ];

    fkb_dbg(2, "fkb_p<%px>", fkbC_p);

    FKB_AUDIT(
        if ( bcm_is_recycle_key_valid(bcm_get_recycle_key(fkbC_p)) )
            printk("FKB ASSERT cpu<%u> %s <0x%08x>.recycle<%pS>\n",
                   smp_processor_id(), __FUNCTION__,
                   (int)fkbC_p, bcm_get_recycle_func_from_key(fkbC_p->recycle_key)); );

    FKB_AUDIT_RUN();

    release_fkb(fkbC_p, FkbCloned_e, objinfo_p);

    FKB_AUDIT_RUN();
}

#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
/*
 *------------------------------------------------------------------------------
 * Function   : fkb_extend
 * Description: Create a pool of FKB objects. When a pool is exhausted
 *              this function may be invoked to extend the pool.
 *              All objects in the pool are chained in a single linked list.
 * Parameters :
 *   num      : Number of FKB objects to be allocated.
 *   object   : Object type to locate pool
 * Returns    : Number of FKB objects allocated.
 *------------------------------------------------------------------------------
 */
static uint32_t fkb_extend(uint32_t num, FkbObject_t object)
{
    register int i;
    register FkBuff_t  * list_p, * fkb_p, * fkbNext_p;
    register FkbObjInfo_t *objinfo_p;

    fkb_assertr( (object < FkbMaxType_e), 0 );

    objinfo_p = &fkb_obj_g[object];

    if ( object == FkbCloned_e ) {
        list_p = (FkBuff_t *) kmalloc( num * objinfo_p->object_size, GFP_ATOMIC);
    } else {
        register void * pStart;

        pStart = kmalloc( num * objinfo_p->object_size, GFP_ATOMIC);
        if ( unlikely(pStart != NULL) ) {
            list_p = BCM_PSTART_TO_PFKBUFF(pStart);
        }
    }

    fkb_print( "fkb_extend %u FKB %s objects <%px> .. <%px>",
               num, objinfo_p->name, list_p,
               (FkBuff_t*)((uintptr_t)list_p + ((num-1) * objinfo_p->object_size)));
 
    if ( unlikely(list_p == FKB_NULL) )   /* may fail if in_interrupt or oom */
    {
        FKB_STATS( objinfo_p->cnt_failed++; );
        fkb_print( "WARNING: Failure to initialize %d FKB %s objects",
                    num, objinfo_p->name );
        return 0;
    }
    objinfo_p->extends++;
 
    /* memset( (void *)list, 0, ( num * objinfo_p->object_size ) ); */
 
    /* Link all allocated objects together */
    fkb_p = FKB_NULL;
    fkbNext_p = list_p;
    for ( i = 0; i < num; i++ )
    {
        fkb_p = fkbNext_p;
 
        if ( object == FkbCloned_e )
        {
            fkbNext_p = (FkBuff_t *)( (uintptr_t)fkb_p + objinfo_p->object_size );
            bcm_set_recycle_key(fkb_p, BCM_NULL_RECYCLE_KEY);
            fkb_p->recycle_context = (unsigned long)&fkb_obj_g[FkbCloned_e];
        }
        else
        {
            register void * pStart_Next;

            pStart_Next = BCM_PFKBUFF_TO_PSTART(fkb_p) + objinfo_p->object_size;
            fkbNext_p = BCM_PSTART_TO_PFKBUFF(pStart_Next);
            // fkb_set_ref(fkb_p, 0);   ... see fkb_p->list
            bcm_set_recycle_key(fkb_p, nbuff_fkbM_recycle_key);
            fkb_p->recycle_context = (unsigned long)&fkb_obj_g[FkbMaster_e];
        }
 
        fkb_p->list = fkbNext_p;        /* link each FkBuff */
    }
 
    FKB_STATS( objinfo_p->cnt_free += num; );
 
    /* link allocated list into FKB free pool */
    fkb_p->list = objinfo_p->freelist_p;  /* chain last FKB object */
    objinfo_p->freelist_p = list_p;       /* head of allocated list */
    return num;
}
#endif

/*
 *------------------------------------------------------------------------------
 * Function     : fkb_construct
 * Description  : Incarnates the FKB system pools during kernel/module init
 *------------------------------------------------------------------------------
 */
int fkb_construct(int fkb_in_skb_offset)
{
#if (defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)) && defined(CONFIG_BCM_NBUFF_FKB_POOL)
    unsigned long lock_flags;
#endif
#undef FKBOFFSETOF
#define FKBOFFSETOF(member)   ((size_t)&((struct fkbuff*)0)->member)
    if ( fkb_in_skb_test(fkb_in_skb_offset,
                FKBOFFSETOF(word0), FKBOFFSETOF(blog_p), FKBOFFSETOF(data),
                FKBOFFSETOF(len_word), FKBOFFSETOF(mark), FKBOFFSETOF(priority),
                FKBOFFSETOF(recycle_key), FKBOFFSETOF(recycle_context)) == 0 )
        return -1;
    else
        FKB_DBG( printk(CLRb "FKB compatible with SKB" CLRN); );

    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, fkbM_recycle, &nbuff_fkbM_recycle_key);
#if defined(CONFIG_BCM_NBUFF_FKB_POOL)
    FKB_POOL_LOCK();

    /* Prepare a free pool for Cloned FkBuffs */
    fkb_extend( fkb_obj_g[FkbCloned_e].pool_size, FkbCloned_e );

    /* Prepare a free pool for Master FkBuffs */
    fkb_extend( fkb_obj_g[FkbMaster_e].pool_size, FkbMaster_e );

    FKB_POOL_UNLOCK();

    FKB_AUDIT_RUN();

    FKB_DBG( printk(CLRb "NBUFF nbuff_dbg<%px> = %d\n"
                         "\t Pool FkBuff %s size<%u> num<%u>\n"
                         "\t Pool FkBuff %s size<%u> num<%u>" CLRN,
                         &nbuff_dbg, nbuff_dbg,
                         fkb_obj_g[FkbCloned_e].name,
                         fkb_obj_g[FkbCloned_e].object_size,
                         fkb_obj_g[FkbCloned_e].pool_size,
                         fkb_obj_g[FkbMaster_e].name,
                         fkb_obj_g[FkbMaster_e].object_size,
                         fkb_obj_g[FkbMaster_e].pool_size );
           );
#endif
    printk( CLRb "NBUFF %s Initialized" CLRN, NBUFF_VERSION );

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function     : fkb_alloc
 * Description  : Allocate an FKB from one of the pools
 *  object      : Type of FkbObject, to identify Free Pool
 * Returns      : Pointer to an FKB, or NULL on pool depletion.
 *------------------------------------------------------------------------------
 */
FkBuff_t * fkb_alloc( FkbObject_t object )
{
    FkBuff_t  * fkb_p;
    FkbObjInfo_t * objinfo_p;

    fkb_assertr( (object < FkbMaxType_e), FKB_NULL );

    FKB_AUDIT(
        if ( smp_processor_id() )
            printk("FKB ASSERT %s not supported on CP 1\n", __FUNCTION__); );

    FKB_AUDIT_RUN();

    objinfo_p = &fkb_obj_g[object];

    fkb_dbg(2, "%s", objinfo_p->name);
    
    fkb_p = allocate_fkb(object, objinfo_p);

    FKB_AUDIT_RUN();

    fkb_dbg(1, "fkb_p<%px>", fkb_p);

    return fkb_p;
}
/*
 *------------------------------------------------------------------------------
 * Function     : fkb_free
 * Description  : Free an FKB and associated buffer if reference count of the
 *                buffer is 0. 
 *                All cloned fkb's are freed to the global Cloned free pool or
 *                kernel depending on CONFIG_BCM_NBUFF_FKB_POOL
 *                Master FKBs will be recycled into the appropriate network
 *                device driver's rx pool or the MasterFkb recycle handler.
 * Parameters   :
 *   fkb_p      : Pointer to a FKB to be freed.
 *------------------------------------------------------------------------------
 */
void fkb_free(FkBuff_t * fkb_p)
{
    register FkBuff_t  * fkbM_p;

    FKB_AUDIT_RUN();

    fkb_assertv( (fkb_p!=FKB_NULL) );
    fkb_dbg(1, "fkb_p<%px>", fkb_p);

    /* FKB should never point to a Blog, so no need to free fkb_p->blog_p */
    fkb_assertv( (fkb_p!=FKB_NULL) );

    /* Implementation Note: list_p, master_p and users union.
       If it is a cloned fkb, then fkb_p->master_p is a KPTR. If a double free
       is invoked on the same fkb_p, then list_p will also be a KPTR! */

    if ( _is_fkb_cloned_pool_(fkb_p) )
    {
        bool data_hw_recycle_done = fkb_p->data_hw_recycle_done;
        fkbM_p = fkb_p->master_p;
        fkbC_recycle(fkb_p);
        if(data_hw_recycle_done)
            return;
    }
    else
    {
        fkbM_p = fkb_p;
        if(fkbM_p->data_hw_recycle_done)
            return;
    }

    fkb_assertv( (_get_master_users_(fkbM_p) > 0) );

    /* API atomic_dec_and_test: After decrement, return true if result is 0 */
    if ( likely(atomic_long_dec_and_test(&fkbM_p->users)) )
    {

#if IS_ENABLED(CONFIG_BCM_BPM)
        if(fkbM_p->data_hw_recycle_capable)
        {
            gbpm_recycle_hw_buf(BCM_PFKBUFF_TO_PSTART(fkbM_p),
                                fkbM_p->recycle_context);
            return;
        }
#endif

        /* No fkbs are referring to master, so master and buffer recyclable */
        bcm_packet_recycle(FKBUFF_2_PNBUFF(fkbM_p),
                           fkbM_p->recycle_key, fkbM_p->recycle_context, 0);
    }

    FKB_AUDIT_RUN();

    fkb_dbg(2, "fkbM_p<%px>", fkbM_p);
}
/*
 *------------------------------------------------------------------------------
 * Function   : fkb_unshare
 * Description: Returns a pointer to a Master FKB with a single reference to the
 *              packet. A Cloned FKB with a single reference will result in the
 *              Clone's Master FKB being returned, and the Cloned FKB Object is
 *              recycled.
 *------------------------------------------------------------------------------
 */
FkBuff_t * fkb_unshare(FkBuff_t * fkb_p)
{
    register FkBuff_t * fkbM_p;
    uint8_t * dirty_p;

    FKB_AUDIT(
        if ( smp_processor_id() )
            printk("FKB ASSERT %s not supported on CP 1\n", __FUNCTION__); );

    FKB_AUDIT_RUN();

    if ( unlikely(_is_fkb_cloned_pool_(fkb_p)) )     /* Cloned FKB */
    {
        /* If master is also referenced by other FkBuffs */
        if ( _get_master_users_(fkb_p->master_p) > 1 )
        {
            /* Real unsharing, by allocating new master FkBuff */
            fkbM_p = fkb_alloc( FkbMaster_e );
            if (fkbM_p == FKB_NULL)
            {
                fkb_dbg(1, "fkb_unshare Cloned FKB fkb_alloc failure");
                return FKB_NULL;
            }
            fkb_set_ref(fkbM_p, 1);

            /* Setup FkBuff context */
            fkbM_p->data = (uint8_t*)(fkbM_p)
                         + ((uintptr_t)fkb_p->data - (uintptr_t)fkb_p->master_p);
            fkbM_p->len_word = fkb_p->len_word;
#if IS_ENABLED(CONFIG_BCM_BPM)
            fkbM_p->data_hw_recycle_capable =
                gbpm_is_buf_hw_recycle_capable(BCM_PFKBUFF_TO_PSTART(fkbM_p));
#endif
            fkbM_p->mark = fkb_p->mark;
            fkbM_p->bcmmark = fkb_p->bcmmark;
            fkbM_p->priority = fkb_p->priority;

            fkbM_p->dirty_p = _to_dptr_from_kptr_(fkbM_p->data + fkbM_p->len);

            /* Copy from original clone FkBuff */
            memcpy(fkbM_p->data, fkb_p->data, fkb_p->len);

            dirty_p = _to_dptr_from_kptr_(fkb_p->data  + fkb_p->len);
            if ( fkb_p->master_p->dirty_p < dirty_p )
                fkb_p->master_p->dirty_p = dirty_p;

            fkb_dec_ref(fkb_p->master_p); /* decrement masters user count */
            fkb_dbg(1, "cloned fkb_p with multiple ref master");
        }
        else
        {
            fkb_dbg(1, "cloned fkb_p with single ref master");
            fkbM_p = fkb_p->master_p;

            // Move clone context to master and return master
            fkbM_p->data = fkb_p->data;
            fkbM_p->len_word = fkb_p->len_word;
            fkbM_p->mark = fkb_p->mark;
            fkbM_p->bcmmark = fkb_p->bcmmark;
            fkbM_p->priority = fkb_p->priority;

            if ( fkbM_p->dirty_p < fkb_p->dirty_p )
                fkbM_p->dirty_p = fkb_p->dirty_p;
        }

        fkb_dbg(2, "fkbM_p<%px> fkbM_data<%px> dirty_p<%px> len<%d>",
            fkbM_p, fkbM_p->data, fkbM_p->dirty_p, fkbM_p->len);
        fkb_dbg(2, "fkb_p<%px> fkb_data<%px> dirty_p<%px> len<%d>",
            fkb_p, fkb_p->data, fkb_p->dirty_p, fkb_p->len);
        fkbC_recycle(fkb_p);    /* always recycle original clone fkb */
        return fkbM_p;  /* return new allocate master FkBuff */
    }
    else    /* Original is a Master */
    {
        /* Single reference, no need to unshare */
        if ( _get_master_users_(fkb_p) == 1 )
        {
            fkb_dbg(1, "master fkb_p with single ref ");
            fkb_dbg(2, "fkb_p<%px> fkb_data<%px> dirty_p<%px> len<%d>",
                fkb_p, fkb_p->data, fkb_p->dirty_p, fkb_p->len);
            return fkb_p;
        }

        /* Allocate a master FkBuff with associated data buffer */
        fkbM_p = fkb_alloc( FkbMaster_e );
        if (fkbM_p == FKB_NULL)
        {
            fkb_dbg(1, "fkb_unshare Master Fkb fkb_alloc failure");
            return FKB_NULL;
        }
        fkb_set_ref(fkbM_p, 1);

        /* Setup FkBuff context */
        fkbM_p->data = (uint8_t*)(fkbM_p)
                       + ((uintptr_t)fkb_p->data - (uintptr_t)fkb_p);
        fkbM_p->len_word = fkb_p->len_word;
#if IS_ENABLED(CONFIG_BCM_BPM)
        fkbM_p->data_hw_recycle_capable =
            gbpm_is_buf_hw_recycle_capable(BCM_PFKBUFF_TO_PSTART(fkbM_p));
#endif
        fkbM_p->mark = fkb_p->mark;
        fkbM_p->bcmmark = fkb_p->bcmmark;
        fkbM_p->priority = fkb_p->priority;

        fkbM_p->dirty_p = _to_dptr_from_kptr_(fkbM_p->data + fkbM_p->len);

        /* Copy original FkBuff's data into new allocated master FkBuff */
        memcpy(fkbM_p->data, fkb_p->data, fkb_p->len);

        dirty_p = _to_dptr_from_kptr_(fkb_p->data  + fkb_p->len);
        if ( fkb_p->dirty_p < dirty_p )
            fkb_p->dirty_p = dirty_p;

        /* unshare by decrementing reference count */
        fkb_dec_ref(fkb_p);

        fkb_dbg(1, "master fkb_p with multiple ref");
        fkb_dbg(2, "fkbM_p<%px> fkbM_data<%px> dirty_p<%px> len<%d>",
            fkbM_p, fkbM_p->data, fkbM_p->dirty_p, fkbM_p->len);
        fkb_dbg(2, "fkb_p<%px> fkb_data<%px> dirty_p<%px> len<%d>",
            fkb_p, fkb_p->data, fkb_p->dirty_p, fkb_p->len);
        return fkbM_p;  /* return new allocate master FkBuff */
    }
}

/*
 *------------------------------------------------------------------------------
 * Function   : fkbM_borrow
 * Description: Fetch a Master FKB from the Master FKB pool. A Master FKB Object
 *              Pool can serve as a network device driver's preallocated buffer
 *              pool overflow.
 *------------------------------------------------------------------------------
 */
FkBuff_t * fkbM_borrow(void)
{
    FkBuff_t * fkbM_p;

    fkbM_p = fkb_alloc( FkbMaster_e );

    fkb_dbg(1, "fkbM_p<%px>", fkbM_p);
    return fkbM_p;
}

/*
 *------------------------------------------------------------------------------
 * Function   : fkb_preinit
 * Description: A network device driver may use this function to place a
 * FKB object into rx buffers, when they are created. FKB objects preceeds
 * the reserved headroom.
 *------------------------------------------------------------------------------
 */
void fkb_preinit(uint8_t * pBuf, bcm_recycle_key_t recycle_key,
                 unsigned long recycle_context)
{
    FkBuff_t *fkb_p = (FkBuff_t *)pBuf;
    fkb_p->recycle_key = recycle_key;         /* never modified */
    fkb_p->recycle_context = recycle_context;   /* never modified */

    fkb_p->ptr = NULL;                  /* resets dirty_p, blog_p */
    fkb_p->data = NULL;
    fkb_p->len_word = 0;
#if IS_ENABLED(CONFIG_BCM_BPM)
    fkb_p->data_hw_recycle_capable =
        gbpm_is_buf_hw_recycle_capable(BCM_PFKBUFF_TO_PSTART(fkb_p));
#endif
    fkb_p->mark = 0;
    fkb_p->bcmmark = 0;
    fkb_p->priority = 0;
    fkb_set_ref(fkb_p, 0);
}

/*
 *------------------------------------------------------------------------------
 * Function   : fkb_init
 * Description: Initialize the FKB context for a received packet. Invoked by a
 * network device on extract the packet from a buffer descriptor and associating
 * a FKB context to the received packet.
 *------------------------------------------------------------------------------
 */
FkBuff_t * _fkb_init(uint8_t * pBuf, uint32_t headroom,
                     uint8_t * data, uint32_t len)
{
    FkBuff_t * fkb_p = PDATA_TO_PFKBUFF(pBuf, headroom);
    fkb_dbg( 1, "fkb_p<%px> pBuf<%px> headroom<%u> pData<%px> len<%d>",
              fkb_p, pBuf, (int)headroom, pData, len );

#if defined(CC_FKB_HEADROOM_AUDIT)
    if ( headroom < BCM_PKT_HEADROOM )
        printk("NBUFF: Insufficient headroom <%u>, need <%u> %-10s\n",
               headroom, BCM_PKT_HEADROOM, __FUNCTION__);
#endif

    fkb_p->data = data;
    fkb_p->len_word = 0;/*clear flags */
#if IS_ENABLED(CONFIG_BCM_BPM)
    fkb_p->data_hw_recycle_capable =
        gbpm_is_buf_hw_recycle_capable(BCM_PFKBUFF_TO_PSTART(fkb_p));
#endif
    fkb_p->len  = len;
    fkb_p->ptr  = (void*)NULL;   /* resets dirty_p, blog_p */
    fkb_p->queue = NULL; /* mark = 0; */
    fkb_p->bcmmark = 0;
    fkb_p->priority = 0;
    
    fkb_set_ref( fkb_p, 1 );

    return fkb_p;
}

/*
 *------------------------------------------------------------------------------
 * Function   : fkb_xlate
 * Description: Translates an FKB to an SKB allocated from kernel SKB cache.
 *              If the FKB is refering to a packet with multiple FKB references
 *              to it then it will be first unshared, before it is translated
 *              to a SKB. Unsharing is done by allocating a Master FKB from the
 *              Master FKB Pool.
 *------------------------------------------------------------------------------
 */
extern struct sk_buff * skb_xlate_dp(FkBuff_t * fkb_p, uint8_t *dirty_p);

struct sk_buff * fkb_xlate(FkBuff_t * fkb_p)
{
    struct sk_buff * skb_p;
    uint8_t *dirty_p;

    FKB_AUDIT(
        if ( smp_processor_id() )
            printk("FKB ASSERT %s not supported on CP 1\n", __FUNCTION__); );

    FKB_AUDIT_RUN();

    if ( unlikely(fkb_p == FKB_NULL) )
        return (struct sk_buff *)NULL;

    fkb_assertr( (!_IS_BPTR_(fkb_p->ptr)), (struct sk_buff *)NULL );

        /* Ensure that only a single reference exists to the FKB */
    fkb_p = fkb_unshare(fkb_p);
    if ( unlikely(fkb_p == FKB_NULL) )
        goto clone_fail;

    /* carry the dirty_p to the skb */
    dirty_p = (is_dptr_tag_(fkb_p->dirty_p)) ?
               _to_kptr_from_dptr_(fkb_p->dirty_p) : NULL;

        /* Now translate the fkb_p to a skb_p */
    skb_p = skb_xlate_dp(fkb_p, dirty_p);

    if ( unlikely(skb_p == (struct sk_buff *)NULL) )
        goto clone_fail;

        /* pNBuff may not be used henceforth */
    return skb_p;

clone_fail:
    return (struct sk_buff *)NULL;
}


/*
 *------------------------------------------------------------------------------
 * Function     : nbuff_align_data
 * Description  : Aligns NBUFF data to a byte boundary defined by alignMask
 *                This function can be called ONLY by driver Transmit functions
 *------------------------------------------------------------------------------
 */
pNBuff_t nbuff_align_data(pNBuff_t pNBuff, uint8_t **data_pp,
                          uint32_t len, unsigned long alignMask)
{
    fkb_dbg(1, "pNBuff<%px>", pNBuff);

    FKB_AUDIT(
        if ( smp_processor_id() )
            printk("FKB ASSERT %s not supported on CP 1\n", __FUNCTION__); );

    FKB_AUDIT_RUN();

    if ( IS_SKBUFF_PTR(pNBuff) )
    {
        struct sk_buff * skb_p = PNBUFF_2_SKBUFF(pNBuff);
        uint32_t headroom;
        uint8_t *skb_data_p;

        headroom = (uintptr_t)(skb_p->data) & alignMask;

        if(headroom == 0)
        {
            /* data is already aligned */
            goto out;
        }

        if(skb_cow(skb_p, headroom) < 0)
        {
            kfree_skb(skb_p);

            pNBuff = NULL;
            goto out;
        }

        skb_data_p = (uint8_t *)((uintptr_t)(skb_p->data) & ~alignMask);

        memcpy(skb_data_p, skb_p->data, len);

        skb_p->data = skb_data_p;
        *data_pp = skb_data_p;
    }
    /* else if IS_WKBUFF_PTR, else if IS_TGBUFF_PTR */
    else
    {
        FkBuff_t * fkb_p = (FkBuff_t *)PNBUFF_2_PBUF(pNBuff);
        FkBuff_t * fkb2_p;
        uint32_t headroom;
        uint8_t *fkb_data_p;

        headroom = (uintptr_t)(fkb_p->data) & alignMask;

        if(headroom == 0)
        {
            /* data is already aligned */
            goto out;
        }

        if(fkb_headroom(fkb_p) < headroom)
        {
            fkb_dbg(1, "FKB has no headroom  "
                       "(fkb_p<%px>, fkb_p->data<%px>)",
                       fkb_p, fkb_p->data);

            goto out;
        }

        fkb2_p = fkb_unshare(fkb_p);
        if (fkb2_p == FKB_NULL)
        {
            fkb_free(fkb_p);
            pNBuff = NULL;
            goto out;
        }
        pNBuff = FKBUFF_2_PNBUFF(fkb2_p);

        fkb_data_p = (uint8_t *)((uintptr_t)(fkb2_p->data) & ~alignMask);

        memcpy(fkb_data_p, fkb2_p->data, len);

        fkb2_p->data = fkb_data_p;
        *data_pp = fkb_data_p;

    }

    fkb_dbg(2, "<<");

out:
    FKB_AUDIT_RUN();

    return pNBuff;
}

/*
 * Function   : nbuff_flush
 * Description: Flush (Hit_Writeback_Inv_D) a network buffer's packet data.
 */
void nbuff_flush(pNBuff_t pNBuff, uint8_t * data, int len)
{
    fkb_dbg(1, "pNBuff<%p> data<%p> len<%d>",
            pNBuff, data, len);
    if ( IS_SKBUFF_PTR(pNBuff) )
    {
#if !defined(CONFIG_BCM_GLB_COHERENCY)
/* Optimized flush for BPM buffers */
#if IS_ENABLED(CONFIG_BCM_BPM)
        struct sk_buff *skb = (struct sk_buff *)pNBuff;
        /* Use the  dirty pointer cache flush optimization when the BPM is in
           PRISTINE state which means the BPM is allocated by WFD/WLAN */
        if (skb->recycle_flags & SKB_BPM_PRISTINE) {
            uint8_t *dirty_p = (uint8_t*)skb_shinfo(skb)->dirty_p;
            if ((dirty_p != NULL) && (dirty_p > (uint8_t *)data))
            {
                len = (uint8_t *)(dirty_p) - (uint8_t *)data;
                len = len > BCM_MAX_PKT_LEN ? BCM_MAX_PKT_LEN : len;
            }
        }
#endif /* CONFIG_BCM_BPM || CONFIG_BCM_BPM_MODULE */
        if (len > 0) {
            cache_flush_len(data, len);
        }
#endif /* !CONFIG_BCM_GLB_COHERENCY */
    }
    else
    {
        FkBuff_t * fkb_p = (FkBuff_t *)PNBUFF_2_PBUF(pNBuff);
        fkb_flush(fkb_p, data, len, FKB_CACHE_FLUSH); 
    }
    fkb_dbg(2, "<<");
}

/*
 * Function   : nbuff_free
 * Description: Free/recycle a network buffer and associated data
 *
 * Freeing may involve a recyling of the network buffer into its respective
 * pool (per network device driver pool, kernel cache or FKB pool). Likewise
 * the associated buffer may be recycled if there are no other network buffers
 * referencing it.
 */
void nbuff_free_ex(pNBuff_t pNBuff, int in_thread)
{
    void * pBuf = PNBUFF_2_PBUF(pNBuff);
    fkb_dbg(1, "pNBuff<%px> pBuf<%px>", pNBuff, pBuf);
    if ( IS_SKBUFF_PTR(pNBuff) )
    {
#ifdef CONFIG_BCM_SKB_FREE_THREAD
        if(in_thread)
            dev_kfree_skb_thread((struct sk_buff *)pBuf);
        else
#endif
            dev_kfree_skb_any((struct sk_buff *)pBuf);
    }
#if defined(CONFIG_BCM_WKB)
    else if ( IS_WKBUFF_PTR(pNBuff) )
    {
#ifdef CONFIG_BCM_SKB_FREE_THREAD
        if(in_thread)
            dev_kfree_wkb_thread(PNBUFF_2_WKBUFF(pNBuff));
        else
#endif
            wkb_free(PNBUFF_2_WKBUFF(pNBuff));
    }
#endif /* CONFIG_BCM_WKB */
    /* else if IS_TGBUFF_PTR */
    else
        fkb_free(pBuf);
    fkb_dbg(2, "<<");
}

/*
 * Function   : nbuff_free_pktlist (pktfwd pktlist_t)
 * Description: Free/recycle a list of network buffer and associated data
 *
 * list is based on sk_buff_t::prev or wkbuff_t::link (PKTLIST_PKT_SLL)
 */
void nbuff_free_pktlist(pNBuff_t head, pNBuff_t tail, uint32_t len)
{
    if (IS_SKBUFF_PTR(head)) {
        struct sk_buff *skb;

        while (head) {
            skb = PNBUFF_2_SKBUFF(head);
            head = PNBUFF_2_SKBUFF(head)->prev;
            skb->prev = NULL;

            BUG_ON(skb->next);

#ifdef CONFIG_BCM_SKB_FREE_THREAD
            dev_kfree_skb_thread(skb);
#else /* ! CONFIG_BCM_SKB_FREE_THREAD */
            dev_kfree_skb_any(skb);
#endif /* ! CONFIG_BCM_SKB_FREE_THREAD */
        }
#if defined(CONFIG_BCM_WKB)
    } else if (IS_WKBUFF_PTR(head)) {
            dev_kfree_wkb_thread_bulk(PNBUFF_2_WKBUFF(head),
                    PNBUFF_2_WKBUFF(tail), len);
#endif /* CONFIG_BCM_WKB */
    } else {
        printk("[%s] Bulk Free not supported\n", __FUNCTION__);
    }
}

/*
 * Function   : nbuff_flushfree
 * Description: Flush (Hit_Writeback_Inv_D) and free/recycle a network buffer.
 * If the data buffer was referenced by a single network buffer, then the data
 * buffer will also be freed/recycled. 
 */
static inline void nbuff_flushfree_ex(pNBuff_t pNBuff, int in_thread)
{
    void * pBuf = PNBUFF_2_PBUF(pNBuff);
    fkb_dbg(1, "pNBuff<%px> pBuf<%px>", pNBuff, pBuf);
    if ( IS_SKBUFF_PTR(pNBuff) )
    {
        cache_flush_len(((struct sk_buff *)pBuf)->data, ((struct sk_buff *)pBuf)->len);
#ifdef CONFIG_BCM_SKB_FREE_THREAD
        if(in_thread)
            dev_kfree_skb_thread((struct sk_buff *)pBuf);
        else
#endif
            dev_kfree_skb_irq((struct sk_buff *)pBuf);
    }
    /* else if IS_WKBUFF_PTR, else if IS_TGBUFF_PTR */
    else
    {
        FkBuff_t * fkb_p = (FkBuff_t *)pBuf;
        fkb_flush(fkb_p, fkb_p->data, fkb_p->len, FKB_CACHE_FLUSH);
        fkb_free(fkb_p);
    }
    fkb_dbg(2, "<<");
}


/*
 * Function   : nbuff_invalidatefree
 * Description: Invalidate and free/recycle a network buffer.
 * If the data buffer was referenced by a single network buffer, then the data
 * buffer will also be freed/recycled. 
 * For SKBs, the invalidate is performed by the recycle function. 
 * Assumption: The nbuff ref count/users is 1 and is not shared as the invalidate 
 * can reload the data from DDR. 
 */
static inline void nbuff_invalidatefree_ex(pNBuff_t pNBuff, int in_thread)
{
    void * pBuf = PNBUFF_2_PBUF(pNBuff);
    fkb_dbg(1, "pNBuff<%px> pBuf<%px>", pNBuff, pBuf);
    if ( IS_SKBUFF_PTR(pNBuff) )
    {
#ifdef CONFIG_BCM_SKB_FREE_THREAD
        if(in_thread)
            dev_kfree_skb_thread((struct sk_buff *)pBuf);
        else
#endif
            dev_kfree_skb_irq((struct sk_buff *)pBuf);
    }
    /* else if IS_WKBUFF_PTR, else if IS_TGBUFF_PTR */
    else
    {
        FkBuff_t * fkb_p = (FkBuff_t *)pBuf;
        fkb_flush(fkb_p, fkb_p->data, fkb_p->len, FKB_CACHE_INV);
        fkb_free(fkb_p);
    }
    fkb_dbg(2, "<<");
}


void nbuff_flushfree(pNBuff_t pNBuff)
{
    nbuff_flushfree_ex(pNBuff, 1);
}

void nbuff_invalidatefree(pNBuff_t pNBuff)
{
    nbuff_invalidatefree_ex(pNBuff, 1);
}

/*
 * Function   : fkb_clone
 * Description: Allocate a FKB from the Cloned Pool and make it reference the
 * same packet. fkbInSkb case allocates a new master FKB and copy the data
 * (basically a FKB copy).
 *
 */
FkBuff_t * _fkb_clone(FkBuff_t *fkb_p)
{
    FkBuff_t *fkbM_p;

    FKB_AUDIT( 
        if ( smp_processor_id() )
            printk("FKB ASSERT %s not supported on CP 1\n", __FUNCTION__); );

    if ( !is_dptr_tag_(fkb_p->dirty_p ) && _is_in_skb_tag_(fkb_p->ptr, fkb_p->flags) )
    {
        /* FKB Alloc and copy */
        fkbM_p = fkb_alloc( FkbMaster_e );
        if (fkbM_p == FKB_NULL)
        {
            fkb_dbg(1, "fkb_clone FKB fkb_alloc failure");
            return FKB_NULL;
        }
        fkb_set_ref(fkbM_p, 1);

        fkbM_p->data = BCM_PFKBUFF_TO_PDATA(fkbM_p);

        fkbM_p->len_word = fkb_p->len_word;
#if IS_ENABLED(CONFIG_BCM_BPM)
        fkbM_p->data_hw_recycle_capable =
            gbpm_is_buf_hw_recycle_capable(BCM_PFKBUFF_TO_PSTART(fkbM_p));
#endif
        fkbM_p->mark = fkb_p->mark;
        fkbM_p->bcmmark = fkb_p->bcmmark;
        fkbM_p->priority = fkb_p->priority;
        fkbM_p->dirty_p = _to_dptr_from_kptr_(fkbM_p->data + fkbM_p->len);

        memcpy(fkbM_p->data, fkb_p->data, fkb_p->len);

        fkb_dbg(1, "fkbM_p<%p> ---> fkb_p<%p>", fkbM_p, fkb_p );

        return fkbM_p;
    }
    else
    {
        FkBuff_t *fkbC_p = fkb_alloc( FkbCloned_e );  /* Allocate FKB from Cloned pool */

        /* Fetch a pointer to the Master FKB */
        fkbM_p = _get_fkb_master_ptr_( fkb_p );
        if ( unlikely(fkbC_p != FKB_NULL) )
        {
            fkb_inc_ref( fkbM_p );
            fkbC_p->master_p   = fkbM_p;
            fkbC_p->ptr   = fkbM_p->ptr;

            fkbC_p->data       = fkbM_p->data;
            fkbC_p->len_word   = fkbM_p->len_word;
            fkbC_p->mark       = fkbM_p->mark;
            fkbC_p->bcmmark    = fkbM_p->bcmmark;
            fkbC_p->priority   = fkbM_p->priority;
        }

        fkb_dbg(1, "fkbC_p<%p> ---> fkbM_p<%p>", fkbC_p, fkbM_p );

        return fkbC_p;       /* May be null */
    }
}

/*
 * Function   : fkb_flush
 * Description: Flush a FKB from current data or received packet data upto
 * the dirty_p. When Flush Optimization is disabled, the entire length.
 */
void fkb_flush(FkBuff_t * fkb_p, uint8_t * data_p, int len, int cache_op)
{
    uint8_t * fkb_data_p;

    if ( _is_fkb_cloned_pool_(fkb_p) )
        fkb_data_p = BCM_PFKBUFF_TO_PDATA(fkb_p->master_p);
    else
        fkb_data_p = BCM_PFKBUFF_TO_PDATA(fkb_p);

    /* headers may have been popped */
    if ( (uintptr_t)data_p < (uintptr_t)fkb_data_p )
        fkb_data_p = data_p;

    {
        uint32_t data_offset;
        data_offset = (uintptr_t)data_p - (uintptr_t)fkb_data_p;

        fkb_dbg(1, "fkb_p<%p> fkb_data<%p> data_offset<%d> len<%d>",
                fkb_p, fkb_data_p, data_offset, len);

        if (cache_op == FKB_CACHE_FLUSH) {
            cache_flush_len(fkb_data_p, data_offset + len);
        } else {
            cache_invalidate_len(fkb_data_p, data_offset + len);
        }
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: cache_flush_data_len
 * Description  : Flush Cache
 *------------------------------------------------------------------------------
 */
void cache_flush_data_len(void *addr, int len)
{
    cache_flush_len(addr, len);
}

/*
 *------------------------------------------------------------------------------
 * SECTION: nbuff_xlate: Translation of nbuff_type for data packets
 *------------------------------------------------------------------------------
 */


#if defined(CONFIG_BCM_WKB)
/* Attach a BPM SKB to BPM Data buffer
 * data_offset: Offset of data pointer from pData (Might be -ve)
 */
static inline void
nbuff_attach_skb(struct sk_buff *skb, void *pdata, int data_offset, uint32_t len)
{
    gbpm_attach_skb(skb, pdata, (data_offset + len));

    if (data_offset) {
        if (data_offset > 0) {
            /* Pull out the data_offset */
            skb_pull(skb, data_offset);
        } else {
            skb_push(skb, -data_offset);
        }
    }

    skb_cb_zero(skb);

} /* nbuff_attach_skb */


/*
 * Function   : wkb_xlate_to_fkb
 * Description: Translate a WKB to FKB
 *
 * If WKB is an SPC then translate all frags to FKBs and prepare an FKB list
 *
 * Returns FKB of LDR frag
 */
static FkBuff_t *
wkb_xlate_to_fkb(wkbuff_t * wkb)
{
    wkbuff_t    wkb_copy;
    wkbuff_t  * next;
    FkBuff_t  * fkb_head = NULL;
    FkBuff_t  * fkb_prev = NULL;
    FkBuff_t  * fkb = NULL;
    uint8_t   * data;
    uint8_t   * pHead;
    wlFlowInf_t wlFlowInf;
    uint32_t    poison_len = 0;
    uint32_t    len;
    uint32_t    data_offset;
    uint16_t    frag_idx;

    /* No SKB should be attached to the WKB */
    WKB_ASSERT(!wkb_has_lnx_db(wkb));
    WKB_ASSERT(wkb_link(wkb) == NULL);

    wlFlowInf = wkb->wl;

    /* Check run-time debug control for WKB poison bytes */
#if defined(CC_WKB_DEBUG)
    if ((__wkb_dbg) >= 2)
        poison_len = WKB_CTXT_BYTES;
    else if ((__wkb_dbg) == 1)
        poison_len = WKB_CTRLSW_BYTES;
#endif /* CC_WKB_DEBUG */

    while (wkb)
    {
        next = PNBUFF_2_WKBUFF(wkb_next(wkb));
        /* wkb_set_next(wkb, NULL); */

        pHead = wkb_head(wkb);
        /* WKB and FKB overlap so make a copy of the WKB */
        memcpy(&wkb_copy, wkb, sizeof(wkbuff_t));

        /* Poison CTRLSW section of the original WKB for debug builds */
        if (poison_len) {
            memset(wkb, 0xDE, poison_len);
        }

        wkb = &wkb_copy;

        /* Prefetch the FKB region of WKB frags */
        for (frag_idx = 1; frag_idx < wkb->frag_num; frag_idx++)
        {
            bcm_prefetch(BCM_PSTART_TO_PFKBUFF(wkb_frag_db_addr(wkb, frag_idx)));
        }

        /* Translate WKB databuffer */
        if (wkb_len(wkb))
        {
            data    = wkb_data(wkb);
            len     = wkb_len(wkb);
            data_offset = (int)(uintptr_t)(data - pHead);

            fkb = fkb_init(data, data_offset, data, len);
            /* Set recycle hook */
            fkb->recycle_key = wkb_frag_recycle_key(wkb, 0);
            fkb->wl = wlFlowInf;

            if (fkb_prev == NULL)
                fkb_head = fkb;
            else
                fkb_prev->queue = FKBUFF_2_PNBUFF(fkb);

            fkb_prev = fkb;
        }

        /* frag_data[0] is used only by WLAN and HWSPC for SplitRx Mode
         * and other Network Device drivers (XBOW/WFD/ENET) doesn't use it
         */
        WKB_ASSERT((wkb_frag_data(wkb, 0) == NULL) &&
            (wkb_frag_len(wkb, 0) == 0));

        /* Translate WKB fragments */
        for (frag_idx = 1; frag_idx < wkb->frag_num; frag_idx++)
        {
            data    = wkb_frag_data(wkb, frag_idx);
            len     = wkb_frag_len(wkb, frag_idx);

            if (len == 0) continue;

            data_offset = wkb_frag_headroom(wkb, frag_idx);

            fkb = fkb_init(data, data_offset, data, len);
            /* Set recycle hook */
            fkb->recycle_key = wkb_frag_recycle_key(wkb, frag_idx);
            fkb->wl = wlFlowInf;

            if (fkb_prev == NULL)
                fkb_head = fkb;
            else
                fkb_prev->queue = FKBUFF_2_PNBUFF(fkb);

            fkb_prev = fkb;
        }

        wkb = next;
    }

    return fkb_head;

} /* wkb_xlate_to_fkb() */

extern struct sk_buff * skb_xlate_wkb(struct wkbuff *wkb);
/*
 * Function   : wkb_xlate_to_skb
 * Description: Translate a WKB to SKB
 */
static struct sk_buff *
wkb_xlate_to_skb(wkbuff_t * wkb)
{
    struct sk_buff * skb;
    uint8_t     * data;
    uint16_t    len;

    WKB_PTRACE("WKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d prio %d\n"
        "\tFrag: num %d flags %x tot_len %d wlFlowInf %x\n",
        WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(wkb_data(wkb)), wkb_len(wkb), wkb_prio(wkb),
        wkb->frag_num, wkb->frag_flags, wkb_ldr_totlen(wkb), wkb->wl.u32);

    /* XXX: SPC is not supported for WKB => SKB xlate */
    WKB_ASSERT(!WKB_IS_SPC(wkb));
    WKB_ASSERT(wkb_link(wkb) == NULL);
    WKB_ASSERT(wkb_next(wkb) == NULL);

    data    = wkb_data(wkb);
    len     = wkb_len(wkb);
    skb     = (struct sk_buff *)(wkb_has_lnx_db(wkb) ? wkb_lnx_pnbuff(wkb) : NULL);

    /* Check if an SKB is already associated with WKB */
    if (skb != NULL) {
        skb->data = data;
        __pskb_trim(skb, len);

        skb_bcmmark_set_q_prio(skb, wkb_prio(wkb));
        skb->wl = wkb->wl;

        /* Reset SKB reference and free up WKB */
        wkb_release_lnx_db(wkb);
        nbuff_free(WKBUFF_2_PNBUFF(wkb));

        /* Return the SKB linked to WKB */
        goto done;
    }

    WKB_ASSERT(wkb->frag_num == 1);

    skb = skb_xlate_wkb(wkb);
    if (skb == NULL) {
        return NULL;
    }

done:

    WKB_PTRACE("SKB " WKB_ADDR_FMT " head " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d\n"
        "SPC %d nr_frags %d spc_tot_len %d\n",
        WKB_ADDR_VAL(skb), WKB_ADDR_VAL(skb->head), WKB_ADDR_VAL(skb->data), skb->len,
        skb->is_spc, skb_shinfo(skb)->nr_frags, skb->spc_tot_len);

    WKB_ASSERT(skb->data == data);
    WKB_ASSERT(skb->len == len);

    return skb;
} /* wkb_xlate_to_skb */

/*
 * Function   : skb_xlate_to_wkb
 * Description: Translate an SKB to WKB
 *
 * - Allocates a new databuffer from LCL pool for wkbuff_t
 * - WKB carries SKB data buffer in frag_idx "1" and skb pointer is saved in wkbuff_t::pkt_ref.
 * - Based on the headroom requirement, WLAN Network driver might use both data buffers
 *   refer to wkb_realloc_headroom()
 *   - WKB data buffer at wkb::frag_idx[0] for WLAN headers
 *   - SKB data databuffer at wkb::frag_idx[1] for Payload
 *   - wkbuff_t::data will always point to header region, But it could be frag[0] or frag[1]
 *     depending on the headroom requirement.
 */
static wkbuff_t *
skb_xlate_to_wkb(struct sk_buff  *skb)
{
    wkbuff_t    * wkb;
    uint32_t    prio;
    wlFlowInf_t	wlFlowInf;
    wkb_db_pool_t db_pool;

    WKB_ASSERT(!skb->is_spc);
    prio = skb_bcmmark_get_q_prio(skb);
    wlFlowInf = skb->wl;

    WKB_PTRACE("SKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d prio %d\n",
        WKB_ADDR_VAL(skb), WKB_ADDR_VAL(skb->data), skb->len, prio);

    /* Allocate a databuffer for WKB */
    wkb = wkb_alloc(BCM_MAX_PKT_LEN, WKB_SE_LX);
    if (wkb == NULL) {
        return NULL;
    }

    wkb_set_prio(wkb, prio);

    /* Fill SKB buffer to Linux frag_idx.
     * And only WKB should carry data buffer so reset frag data, len and SKB data, len.
     *
     * SKB databuffer might be from MPM/FPM region so set db_pool
     * acoordingly to apply pvmap translation
     *
     */
    db_pool = wkb_db_is_hpm(skb->head) ? WKB_DB_HPM : WKB_DB_SPM;
    wkb_frag_fill_item(wkb, skb->head, NULL, 0, db_pool, false);

    /* WKB should point to SKB data buffer */
    wkb_set_data(wkb, skb->data);
    wkb_set_len(wkb, skb->len);

    /* Reset SKB data params */
    skb->data = NULL;
    __pskb_trim(skb, 0);

    /* Save SKB pointer in WKB */
    wkb_set_lnx_pnbuff(wkb, skb);
    wkb->wl = wlFlowInf;

    WKB_PTRACE("WKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d prio %d\n"
        "\tFrag: num %d flags %x tot_len %d wlFlowInf %x\n",
        WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(wkb_data(wkb)), wkb_len(wkb), wkb_prio(wkb),
        wkb->frag_num, wkb->frag_flags, wkb_ldr_totlen(wkb), wkb->wl.u32);

    return WKBUFF_2_PNBUFF(wkb);
} /* skb_xlate_to_wkb */

/*
 * Function   : fkb_xlate_to_wkb
 * Description: Translate a FKB to WKB
 */
static wkbuff_t *
fkb_xlate_to_wkb(FkBuff_t *fkb_p)
{
    FkBuff_t    fkb_copy;
    wkbuff_t    * wkb;
    void        * pStart;
    uint32_t    prio;
    wkb_db_pool_t db_pool;

    /* XXX: TODO: Support for FKB-in-SKB */
    BUG_ON(_is_in_skb_tag_(fkb_p->ptr, fkb_p->flags));

    pStart = BCM_PFKBUFF_TO_PSTART(fkb_p);
    prio = fkb_p->wl.ucast.dhd.wl_prio;

    /* WKB and FKB overlap so make a copy of the FKB */
    memcpy(&fkb_copy, fkb_p, sizeof(FkBuff_t));
    fkb_p = &fkb_copy;

    db_pool = wkb_db_is_hpm(pStart) ? WKB_DB_HPM : WKB_DB_SPM;

    WKB_PTRACE("FKB" WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d prio %d\n",
        WKB_ADDR_VAL(fkb_p), WKB_ADDR_VAL(fkb_p->data), fkb_p->len, prio);

    wkb = wkb_init(pStart, fkb_p->data, fkb_p->len, prio,
            db_pool, WKB_SE_LX, true);

    WKB_ASSERT(wkb != NULL);
    wkb->wl = fkb_p->wl;

    wkb_set_frag_recycle_key(wkb, 0, fkb_p->recycle_key);

    return wkb;
}

/*
 * Function   : nbuff_xlate_to_wkb
 * Description: Translate a pNBuff (SKB|FKB) to WKB
 */
pNBuff_t
nbuff_xlate_to_wkb(pNBuff_t pNBuff)
{
    wkbuff_t * wkb;

    if (IS_SKBUFF_PTR(pNBuff)) {
        /* Translate SKB to WKB */
        wkb = skb_xlate_to_wkb(PNBUFF_2_SKBUFF(pNBuff));
    } else if (IS_FKBUFF_PTR(pNBuff)) {
        /* Translate FKB to WKB */
        wkb = fkb_xlate_to_wkb(PNBUFF_2_FKBUFF(pNBuff));
    } else {
        wkb = PNBUFF_2_WKBUFF(pNBuff);
    }

    return wkb ? WKBUFF_2_PNBUFF(wkb) : NULL;

} /* nbuff_xlate_to_wkb() */

EXPORT_SYMBOL(nbuff_xlate_to_wkb);
#endif /* CONFIG_BCM_WKB */

/*
 * Function   : nbuff_xlate_to_fkb
 * Description: Translate a pNBuff (SKB|WKB) to FKB
 *
 * If a pNBuff is an SPC then FKB will be prepared all frags and FKBs will be
 * linked using FkBuff_t::queue
 *
 * Returns FKB of LDR frag
 */
pNBuff_t
nbuff_xlate_to_fkb(pNBuff_t pNBuff)
{
    FkBuff_t *fkb_p = NULL;

#if defined(CONFIG_BCM_WKB)
    if (IS_WKBUFF_PTR(pNBuff)) {
        /* Translate WKB to FKB */
        fkb_p = wkb_xlate_to_fkb(PNBUFF_2_WKBUFF(pNBuff));
    } else
#endif /* CONFIG_BCM_WKB */
    {
        /* TODO: SKB => FKB. Supports only WKB to FKB now */
        BUG_ON(!IS_WKBUFF_PTR(pNBuff));
    }

    return fkb_p ? FKBUFF_2_PNBUFF(fkb_p) : NULL;

} /* nbuff_xlate_to_fkb() */

EXPORT_SYMBOL(nbuff_xlate_to_fkb);

/*
 * Function   : nbuff_xlate_to_skb
 * Description: Translate a pNBuff (FKB|WKB) to SKB
 */
pNBuff_t
nbuff_xlate_to_skb(pNBuff_t pNBuff)
{
    struct sk_buff *skb;

    if (IS_FKBUFF_PTR(pNBuff)) {
        /* Translate FKB to SKB */
        skb = skb_xlate_dp(PNBUFF_2_FKBUFF(pNBuff), NULL);
#if defined(CONFIG_BCM_WKB)
    } else if (IS_WKBUFF_PTR(pNBuff)) {
        /* Translate WKB to SKB */
        skb = wkb_xlate_to_skb(PNBUFF_2_WKBUFF(pNBuff));
#endif /* CONFIG_BCM_WKB */
    } else {
        skb = PNBUFF_2_SKBUFF(pNBuff);
    }

    return skb ? SKBUFF_2_PNBUFF(skb) : NULL;
} /* nbuff_xlate_to_skb */

EXPORT_SYMBOL(nbuff_xlate_to_skb);


EXPORT_SYMBOL(nbuff_dbg);
EXPORT_SYMBOL(fkb_in_skb_test);
EXPORT_SYMBOL(fkb_construct);
EXPORT_SYMBOL(fkb_stats);

EXPORT_SYMBOL(fkb_alloc);
EXPORT_SYMBOL(fkb_free);

EXPORT_SYMBOL(fkb_unshare);

EXPORT_SYMBOL(fkbM_borrow);
EXPORT_SYMBOL(fkb_preinit);
EXPORT_SYMBOL(_fkb_init);

EXPORT_SYMBOL(fkb_xlate);
EXPORT_SYMBOL(nbuff_align_data);
EXPORT_SYMBOL(nbuff_flush);
EXPORT_SYMBOL(nbuff_free_ex);
EXPORT_SYMBOL(nbuff_free_pktlist);
EXPORT_SYMBOL(nbuff_flushfree);
EXPORT_SYMBOL(nbuff_invalidatefree);
EXPORT_SYMBOL(_fkb_clone);
EXPORT_SYMBOL(fkb_flush);
EXPORT_SYMBOL(cache_flush_data_len);

/*
 *------------------------------------------------------------------------------
 * SECTION: Telemetry BCM_SCORE
 *------------------------------------------------------------------------------
 */
int default_wlan_nic_set_egress_ts(void *sob)
{
    printk(KERN_EMERG "%s() no host timer handler!!\n", __FUNCTION__);
    return 0;
}
EXPORT_SYMBOL(bcm_score_qstat_wlan_nic_set_egress_ts);

bcm_score_qstat_wlan_func_t bcm_score_qstat_wlan_nic_set_egress_ts = default_wlan_nic_set_egress_ts;
EXPORT_SYMBOL(default_wlan_nic_set_egress_ts);

bcm_score_qstat_wlan_func_t bcm_score_qstat_wlan_nic_func = NULL;
EXPORT_SYMBOL(bcm_score_qstat_wlan_nic_func);
