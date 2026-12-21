/*
    <:copyright-BRCM:2011:proprietary:standard
    
       Copyright (c) 2011 Broadcom 
       All Rights Reserved
    
     This program is the proprietary software of Broadcom and/or its
     licensors, and may only be used, duplicated, modified or distributed pursuant
     to the terms and conditions of a separate, written license agreement executed
     between you and Broadcom (an "Authorized License").  Except as set forth in
     an Authorized License, Broadcom grants no license (express or implied), right
     to use, or waiver of any kind with respect to the Software, and Broadcom
     expressly reserves all rights in and to the Software and all intellectual
     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
    
     Except as expressly set forth in the Authorized License,
    
     1. This program, including its structure, sequence and organization,
        constitutes the valuable trade secrets of Broadcom, and you shall use
        all reasonable efforts to protect the confidentiality thereof, and to
        use this information only in connection with your use of Broadcom
        integrated circuit products.
    
     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
        PERFORMANCE OF THE SOFTWARE.
    
     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
        LIMITED REMEDY.
    :>    


*/
/***************************************************************************
 * File Name  : xtmoslinux.c (impl2)
 *
 * Description: This file contains Linux operation system function calls.
 *              All operating system specific functions are isolated to a
 *              source file named XtmOs"xxx" where "xxx" is the operating
 *              system name.
 ***************************************************************************/


/* Includes. */
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/timer.h>
#if (LINUX_VERSION_CODE > KERNEL_VERSION(6,15,0))
#include <linux/container_of.h>
#endif
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/interrupt.h>
#include <linux/semaphore.h>
#include <linux/types.h>
#include <linux/bcm_log.h>
#include <asm/io.h>
#include <bcmtypes.h>
#include <shared_utils.h>
#include <atmosservices.h>
#include <board.h>
#include <bcmnetlink.h>
#include <bcmxtmrt.h>


#define XTM_EVT_TRAFFIC_TYPE_MISMATCH              1   /* Also duplicated in xtmcfgimpl.h */
#define XTM_EVT_TRAFFIC_TYPE_MISMATCH_AND_RESTART  2   /* Also duplicated in xtmcfgimpl.h */

#define XTM_EVT_BONDING_GROUP_ID_MISMATCH          5   /* Also duplicated in xtmcfgimpl.c */


/* typedefs. */
typedef struct
{
    UINT32 ulInUse;
    UINT32 ulTimeout;
    struct tasklet_struct Task;
    struct timer_list TimerList;
} DEFERRED_INFO, *PDEFERRED_INFO;

typedef struct
{
#if defined(CONFIG_ARM64)
    uintptr_t ulBase;
#else
    UINT32 ulBase;
#endif
    UINT32 ulOrder;
} PAGE_ALLOC_INFO, *PPAGE_ALLOC_INFO;

typedef struct {
   struct timer_list to_timer;
   unsigned long semid;
}sema_timer_list;


/* Defines. */
#define MAX_SEMS            50
#define MAX_LOCKS           50
#define MAX_PAGE_ALLOCS     50
#define MAX_INT_DATA_TIMERS 8

#if defined(CONFIG_BCM963158) || defined(CONFIG_BCM963146)
#define index_of( array, elem )     ({                      \
                                        int i;              \
                                        i = (elem) >= (array) ? (INT32)((char *)(elem)-(char *)(array)) / sizeof((array)[0]) : -1;            \
                                        i = (i!=-1) && (((INT32)((char *)(elem) - (char *)(array)) - sizeof((array)[0]) * i) == 0) ? i : -1; \
                                        i; \
                                    })
#else
#define index_of( array, elem )     ({                      \
                                        int i;              \
                                        i = (elem) >= (array) ? (long int)((char *)(elem)-(char *)(array)) / sizeof((array)[0]) : -1;            \
                                        i = (i!=-1) && (((long)((char *)(elem) - (char *)(array)) - sizeof((array)[0]) * i) == 0) ? i : -1; \
                                        i; \
                                    })
#endif


/* Globals. */
typedef struct _XtmOsTimer {
   struct timer_list Timer;
   void (*TimerHdlr)(unsigned long arg);
   unsigned long TimerHdlrArg;
   int TimerShutDown;
}XtmOsTimer;

static struct InternalData
{
    struct semaphore Sems[MAX_SEMS];
    int    isSemTaken[MAX_SEMS];
    spinlock_t Locks[MAX_LOCKS];
    int    isLockTaken[MAX_LOCKS];
    DEFERRED_INFO DeferredInfo;
    PAGE_ALLOC_INFO PageAllocInfo[MAX_PAGE_ALLOCS];
    int nDisabledBh;
    int nRequestCount;
    XtmOsTimer IntDataTimer[MAX_INT_DATA_TIMERS];
    spinlock_t timerlock;
    
} InternalData;

static struct InternalData *g_pData = &InternalData;

UINT32 XtmOsTickGet( void );
void XtmOsInitialize( void );
char *XtmOsAlloc( UINT32 ulSize );
void XtmOsFree( char *pBuf );
void *XtmOsMemSet( void *buf, int c, unsigned int size);
void *XtmOsMemCpy( void *dest, const void *src, unsigned int size);
void *XtmOsCreateSem( UINT32 ulInitialState );
void *XtmOsCreateLock(void);
void XtmOsDeleteSem( void *ulSem );
void XtmOsDeleteLock( unsigned long pLock );
void XtmOsRequestSemTo( struct timer_list *timer);
int XtmOsRequestSem( unsigned long ulSem, UINT32 ulTimeout );
void XtmOsReleaseSem( unsigned long ulSem );
void XtmOsRequestLock(unsigned long pLock);
void XtmOsReleaseLock(unsigned long pLock);
void XtmOsRequestLockIrq(unsigned long pLock, unsigned long *pFlags);
void XtmOsReleaseLockIrq(unsigned long pLock, unsigned long flags);
unsigned long XtmOsDisableInts( void );
void XtmOsEnableInts( unsigned long flags );
void XtmOsDelay( UINT32 ulTimeout );
UINT32 XtmOsTickCheck( unsigned long ulWaitBase, unsigned long ulMsToWait );
void XtmOsDeferredTo( struct timer_list *timer );
unsigned long XtmOsInitDeferredHandler( void *pFnEntry, uintptr_t ulFnParm,
    UINT32 ulTimeout );
void XtmOsScheduleDeferred( void *ulHandle );
void XtmOsUninitDeferredHandler( unsigned long ulHandle );
void XtmOsTimerCb(struct timer_list *timer);
UINT32 XtmOsStartTimer( void *pFnEntry, unsigned long ulFnParm, UINT32 ulTimeout );
int XtmOsStopTimer( void *pFnEntry );
void DummyXtmOsPrintf( char *pFmt, ... );
void XtmOsPrintf(Xtm_LogLevel loglevel, char *pFmt, ... );
UINT32 XtmOsChipRev( void );
void XtmOsGetTimeOfDay(UINT8 *vp, void *dummy);
void XtmOsAddTimeOfDay(UINT8 *vp, UINT32 sec);
UINT32 XtmOsGetTimeStamp(void);
UINT32 XtmOsGetTimeStampMs(void);
BOOL XtmOsIsTimerGreater(UINT8 *ap, UINT8 *bp);
UINT32 XtmOsTimeInUsecs (UINT8 *vp);
void XtmOsSendSysEvent (int EventId);


/***************************************************************************
 * Function Name: XtmOsInitialize
 * Description  : Operating system specific function initialization.
 * Returns      : RTN_SUCCESS if successful or error status.
 ***************************************************************************/
void XtmOsInitialize( void )
{
    int i;

    memset( g_pData, 0x00, sizeof(struct InternalData) );

    for (i = 0; i < MAX_SEMS; i++)
        sema_init(&g_pData->Sems[i], 1);

    for (i = 0; i < MAX_LOCKS; i++)
        spin_lock_init(&g_pData->Locks[i]);
    memset( &g_pData->DeferredInfo, 0x00, sizeof(g_pData->DeferredInfo) );
    memset( g_pData->PageAllocInfo, 0x00, sizeof(g_pData->PageAllocInfo) );
    g_pData->nDisabledBh = 0;
    g_pData->nRequestCount = 0;
    spin_lock_init(&g_pData->timerlock);

} /* XtmOsInitialize */


/***************************************************************************
 * Function Name: XtmOsAlloc
 * Description  : Allocates kernel memory.
 * Returns      : Address of allocated memory of NULL.
 ***************************************************************************/
char *XtmOsAlloc( UINT32 ulSize )
{
    char *pRet = NULL;
    int nGfpDma = GFP_DMA;

    /* The largest block that kmalloc can allocate is 128K.  If the size is
     * greater than 128K, allocate memory pages.
     */
    if( ulSize < (1024 * 128)  )
    {
        if( in_softirq() || in_hardirq() )
            pRet = (char *) kmalloc(ulSize, GFP_ATOMIC);
        else
            pRet = (char *) kmalloc(ulSize, GFP_KERNEL);
    }
    else
    {
        /* Memory pages need to be allocated.  The number of pages must be an
         * exponent of 2
         */
        PPAGE_ALLOC_INFO pPai;
        UINT32 i;
        for(i=0, pPai=g_pData->PageAllocInfo; i < MAX_PAGE_ALLOCS; i++, pPai++)
        {
            if( pPai->ulBase == 0 )
            {
                pPai->ulOrder = 0;
                while( ulSize > (PAGE_SIZE * (1 << pPai->ulOrder)))
                    pPai->ulOrder++;
                pPai->ulBase = __get_free_pages(GFP_KERNEL | nGfpDma,
                    pPai->ulOrder);
                pRet = (char *) pPai->ulBase;
                break;
            }
        }
    }

    return( pRet );
} /* XtmOsAlloc */


/***************************************************************************
 * Function Name: XtmOsFree
 * Description  : Frees memory.
 * Returns      : None.
 ***************************************************************************/
void XtmOsFree( char *pBuf )
{
    PPAGE_ALLOC_INFO pPai;
    UINT32 i;

    if( pBuf )
    {
        for(i=0, pPai=g_pData->PageAllocInfo; i < MAX_PAGE_ALLOCS; i++, pPai++)
        {
            if( pPai->ulBase == (uintptr_t) pBuf )
            {
                free_pages( pPai->ulBase, pPai->ulOrder );
                pPai->ulBase = (uintptr_t)NULL;
                pPai->ulOrder = 0;
                break;
            }
        }

        if( i == MAX_PAGE_ALLOCS )
            kfree( pBuf );
    }
}

void *XtmOsMemSet( void *buf, int c, unsigned int size)
{
    return memset(buf, c, (size_t)size);
}

void *XtmOsMemCpy( void *dest, const void *src, unsigned int size)
{
   return memcpy(dest, src, (size_t)size);
}

/***************************************************************************
 * Function Name: XtmOsCreateSem
 * Description  : Finds an unused semaphore and initializes it.
 * Returns      : Semaphore handle if successful or NULL.
 ***************************************************************************/
void *XtmOsCreateSem( UINT32 ulInitialState )
{
    int i;
    struct semaphore *pSem = NULL;
    
    for (i = 0; i < MAX_SEMS; i++)
    {
        if (g_pData->isSemTaken[i] == 0) // quick test outside of the lock to prevent unnecessary locking
        {
            pSem = &g_pData->Sems[i];
            // we're going to lock the actual semaphore to take it:
            if (down_trylock( pSem ) != 0)
                continue; //grabbing semaphore was unsuccesful -- go to next semaphore
            else
            {
                // Semaphore is locked.  We have to check taken again now that we're locked
                if ( unlikely(g_pData->isSemTaken[i] == 1))
                {
                    // semaphore already taken, move to next:
                    up(pSem);
                    continue;
                }
                else
                {
                    g_pData->isSemTaken[i] = 1;
                    // up(pSem); don't have to do this because of the sema_init
                    /* Note, no one else can take this semaphore at this point, so we're free to
                       reinitialize it */
                    sema_init(pSem, ulInitialState) ;                   
                    return pSem;
                }
            }
        }
    }

    // no free semaphores -- failing:
    return NULL;
}

/***************************************************************************
 * Function Name: XtmOsCreateLock
 * Description  : Finds an unused spin_lock and initializes it.
 * Returns      : spin_lock handle if successful or NULL.
 ***************************************************************************/
void *XtmOsCreateLock(void)
{
    int i;
    spinlock_t *pLock = NULL;
    
    for (i = 0; i < MAX_LOCKS; i++)
    {
        if (g_pData->isLockTaken[i] == 0) // quick test outside of the lock to prevent unnecessary locking
        {
            pLock = &g_pData->Locks[i];
            // we're going to lock the actual spinlock to take it:
            if(spin_trylock(pLock) != 1) 
                continue; //grabbing spinlock was unsuccesful -- go to next semaphore
            else
            {
                // spinlock is locked.  
                if ( unlikely(g_pData->isLockTaken[i] == 1))
                {
                    spin_unlock(pLock);
                    continue;
                }
                else
                {
                    g_pData->isLockTaken[i] = 1;
                    spin_unlock(pLock);
                    goto _End;
                }
            }
        } /* if (g_pData) */
    } /* for (i) */

_End:

    //printk("Lockindex :%d  Lock :0x%lx  %s\n\n\n", i, (unsigned long) pLock, __func__);
    return (void *)pLock;
}

/***************************************************************************
 * Function Name: XtmOsDeleteSem
 * Description  : Makes semaphore available.
 * Returns      : None.
 ***************************************************************************/
void XtmOsDeleteSem( void *ulSem )
{
    /* Mark semaphore unused. */
    int i;
    i = index_of(g_pData->Sems, (struct semaphore *) ulSem);
    
    if (i == -1 || i > MAX_SEMS)
    {
        printk("ERROR %s\n\n\n", __func__); // make sure someone notices!!
        return; // bad sem Id;
    }

    sema_init((struct semaphore *) ulSem, 1);
    g_pData->isSemTaken[i] = 0;

} /* XtmOsDeleteSem */

/***************************************************************************
 * Function Name: XtmOsDeleteLock
 * Description  : Makes spinlock available.
 * Returns      : None.
 ***************************************************************************/
void XtmOsDeleteLock( unsigned long pLock )
{
    /* Mark spinlock unused. */
    int i;
    i = index_of(g_pData->Locks, (spinlock_t *) pLock);
    
    //printk("Lockindex :%d  Lock :0x%lx  %s\n\n\n", i, (unsigned long) pLock, __func__);

    if (i == -1 || i > MAX_LOCKS)
    {
        printk("ERROR Lockindex :%d  Lock :0x%lx  %s\n\n\n", i, (unsigned long) pLock, __func__); // make sure someone notices!!
        return; // bad lock Id;
    }

    spin_lock_init((spinlock_t *)pLock);
    g_pData->isLockTaken[i] = 0;

} /* XtmOsDeleteLock */

/***************************************************************************
 * Function Name: XtmOsRequestSemTo
 * Description  : Timeout handler for XtmOsRequestSem
 * Returns      : 0 if successful.
 ***************************************************************************/
void XtmOsRequestSemTo( struct timer_list *timer)
{
   sema_timer_list *sema_to_timer;
   unsigned long ulSem;
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(6,15,0))
   sema_to_timer = from_timer(sema_to_timer,timer,to_timer);
#else
   sema_to_timer = container_of(timer, sema_timer_list, to_timer);
#endif
   ulSem = (sema_to_timer->semid);
   up( (struct semaphore *) ulSem );
} /* XtmOsRequestSemTo */


/***************************************************************************
 * Function Name: XtmOsRequestSem
 * Description  : Requests ownership of the semaphore. ulTimeout is in ms.
 * Returns      : 0 if successful.
 ***************************************************************************/
int XtmOsRequestSem( unsigned long ulSem, UINT32 ulTimeout )
{
    int nRet = 0;

    g_pData->nRequestCount++;
    /* If the timeout is big, no need to start timer. */
    if( ulTimeout > 0x80000000 )
    {
        if (down_interruptible((struct semaphore *)ulSem) != 0)
            nRet = -1;
    }
    else
    {
        sema_timer_list Timer;

        /* Convert ms to jiffies.  If the timeout is less than the
         * granularity of the system clock, wait one jiffy.
         */
        if( (ulTimeout = (ulTimeout * HZ) / 1000) == 0 )
            ulTimeout = 1;

        Timer.semid = ulSem;
        timer_setup(&Timer.to_timer, XtmOsRequestSemTo, 0);
        Timer.to_timer.expires = jiffies + ulTimeout;

        add_timer (&Timer.to_timer);
        if (down_interruptible( (struct semaphore *) ulSem ) != 0)
        {
            /* Error on event */
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,15,0))
            timer_delete_sync(&Timer.to_timer);
#else
            del_timer_sync(&Timer.to_timer);
#endif
            nRet = -1;
        }
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,15,0))
        else if (!timer_delete_sync(&Timer.to_timer))
#else
        else if (!del_timer_sync(&Timer.to_timer))
#endif
        {
            /* Timer already expired, no Active Timer*/
            nRet = -1;
        }
    }

    return( nRet );
} /* XtmOsRequestSem */


/***************************************************************************
 * Function Name: XtmOsReleaseSem
 * Description  : Releases ownership of the semaphore.
 * Returns      : None.
 ***************************************************************************/
void XtmOsReleaseSem( unsigned long ulSem )
{
    --g_pData->nRequestCount;
    up( (struct semaphore *) ulSem );
} /* XtmOsReleaseSem */

void XtmOsRequestLock(unsigned long pLock)
{
   spin_lock_bh((spinlock_t *)pLock);
}

void XtmOsReleaseLock(unsigned long pLock)
{
   spin_unlock_bh((spinlock_t *)pLock);
}

void XtmOsRequestLockIrq(unsigned long pLock, unsigned long *pFlags)
{
   spin_lock_irqsave((spinlock_t *)pLock, *pFlags );
}

void XtmOsReleaseLockIrq(unsigned long pLock, unsigned long flags)
{
   spin_unlock_irqrestore((spinlock_t *)pLock, flags);
}

/***************************************************************************
 * Function Name: XtmOsDisableInts
 * Description  : Disables interrupts.
 * Returns      : 1 for compatibility
 ***************************************************************************/
unsigned long XtmOsDisableInts( void )
{
    unsigned long flags;

    local_save_flags(flags);
    local_irq_disable();
    return( flags );
} /* XtmOsDisableInts */


/***************************************************************************
 * Function Name: XtmOsEnableInts
 * Description  : Enables interrupts.
 * Returns      : None.
 ***************************************************************************/
void XtmOsEnableInts( unsigned long flags )
{
    local_irq_restore(flags);
} /* XtmOsEnableInts */


/***************************************************************************
 * Function Name: XtmOsDelay
 * Description  : Delays a specified number of milliseconds.
 * Returns      : None.
 ***************************************************************************/
void XtmOsDelay( UINT32 ulTimeout )
{
    if( !in_interrupt() )
    {
        wait_queue_head_t wait;

        /* Convert ms to jiffies.  If the timeout is less than the granularity of
         * the system clock, wait one jiffy.
         */

        if( (ulTimeout = (ulTimeout * HZ) / 1000) == 0 )
            ulTimeout = 1;

        init_waitqueue_head(&wait);
        wait_event_interruptible_timeout(wait, 1 == 0, ulTimeout); 

    }
    else {

       unsigned long	tick0, tick1;

       tick0 = XtmOsTickGet() ;

       do {
          tick1 = XtmOsTickGet() ;
          tick1 = (tick1 - tick0) ;
       } while (tick1 < ulTimeout);
    }

} /* XtmOsDelay */


/***************************************************************************
 * Function Name: XtmOsTickGet
 * Description  : Returns the current number of milliseconds since the board
 *                was booted.
 * Returns      : Current number of milliesconds.
 ***************************************************************************/
UINT32 XtmOsTickGet( void )
{
    return( jiffies * (1000 / HZ) );
} /* XtmOsTickGet */


#if !defined(CONFIG_BCM963158)
/***************************************************************************
 * Function Name: XtmOsTickCheck
 * Description  : Calculates if the number of milliseconds has expired.
 * Returns      : 1 if the number of milliseconds has expired, 0 if not.
 ***************************************************************************/
UINT32 XtmOsTickCheck( unsigned long ulWaitBase, unsigned long ulMsToWait )
{
    return( time_before(jiffies, ((HZ * (ulWaitBase + ulMsToWait)) / 1000))
        ? 0 : 1 );
} /* XtmOsTickCheck */
#endif	//Needs check

/***************************************************************************
 * Function Name: XtmOsDeferredTo
 * Description  : Timeout handler for XtmOsInitDeferredHandler.
 * Returns      : 0 if successful.
 ***************************************************************************/
void XtmOsDeferredTo( struct timer_list *timer )
{
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(6,15,0))
    DEFERRED_INFO *pDeferredInfo = from_timer(pDeferredInfo,timer,TimerList);
#else
    DEFERRED_INFO *pDeferredInfo = container_of(timer, DEFERRED_INFO, TimerList);
#endif
    if( pDeferredInfo->ulInUse == 1 )
    {
        /* Schedule the bottom half. */
        tasklet_schedule(&pDeferredInfo->Task);

        /* Restart the timer. */
        pDeferredInfo->TimerList.expires = jiffies + pDeferredInfo->ulTimeout;
        add_timer ( &pDeferredInfo->TimerList );
    }
} /* XtmOsDeferredTo */


/***************************************************************************
 * Function Name: XtmOsInitDeferredHandler
 * Description  : Sets up a function for post ISR processing.
 * Returns      : handle that is used in subsequent calls or 0.
 ***************************************************************************/
unsigned long XtmOsInitDeferredHandler( void *pFnEntry, uintptr_t ulFnParm,
    UINT32 ulTimeout )
{
    unsigned long ulHandle = 0;

    if( g_pData->DeferredInfo.ulInUse == 0 )
    {
        g_pData->DeferredInfo.ulInUse = 1;

        /* Initialize a tasklet. */
        tasklet_init(&(g_pData->DeferredInfo.Task), (void *) pFnEntry, (unsigned long) ulFnParm);

        /* Start a timer.  Convert ms to jiffies.  If the timeout is less than
         * the granularity of the system clock, wait one jiffy.
         */
        if( (ulTimeout = (ulTimeout * HZ) / 1000) == 0 )
            g_pData->DeferredInfo.ulTimeout = 1;
        else
            g_pData->DeferredInfo.ulTimeout = ulTimeout;

        timer_setup(&g_pData->DeferredInfo.TimerList, XtmOsDeferredTo, 0);
        g_pData->DeferredInfo.TimerList.expires = jiffies + g_pData->DeferredInfo.ulTimeout;
        add_timer( &g_pData->DeferredInfo.TimerList);

        ulHandle = (unsigned long) &g_pData->DeferredInfo;
    }
    return( ulHandle );
} /* XtmOsInitDeferredHandler */


/***************************************************************************
 * Function Name: XtmOsScheduleDeferred
 * Description  : Schedules the deferred processing function to run.
 * Returns      : None.
 ***************************************************************************/
void XtmOsScheduleDeferred( void *ulHandle )
{
    PDEFERRED_INFO pDeferredInfo = (PDEFERRED_INFO) ulHandle;

    if( pDeferredInfo->ulInUse == 1 )
    {
        tasklet_schedule(&pDeferredInfo->Task);
    }
} /* XtmOsScheduleDeferred */


/***************************************************************************
 * Function Name: XtmOsUninitDeferredHandler
 * Description  : Uninitializes the deferred handler resources.
 * Returns      : handle that is used in subsequent calls or 0.
 ***************************************************************************/
void XtmOsUninitDeferredHandler( unsigned long ulHandle )
{
    PDEFERRED_INFO pDeferredInfo = (PDEFERRED_INFO) ulHandle;

    if( pDeferredInfo->ulInUse == 1 )
    {
        pDeferredInfo->ulInUse = 2;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,15,0))
        timer_delete( &pDeferredInfo->TimerList );
#else
        del_timer( &pDeferredInfo->TimerList );
#endif
        pDeferredInfo->ulInUse = 0;
    }
} /* XtmOsUninitDeferredHandler */


void XtmOsTimerCb(struct timer_list *timer)
{
   XtmOsTimer *pXtmOsTimer;
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(6,15,0))
   pXtmOsTimer = (XtmOsTimer *)from_timer(pXtmOsTimer,timer,Timer);
#else
   pXtmOsTimer = container_of(timer, XtmOsTimer, Timer);
#endif
   if(pXtmOsTimer != NULL)
   {
      pXtmOsTimer->TimerHdlr(pXtmOsTimer->TimerHdlrArg);
   }
}
/***************************************************************************
 * Function Name: XtmOsStartTimer
 * Description  : Starts a timer.
 * Returns      : 0 if successful, -1 if not
 ***************************************************************************/
UINT32 XtmOsStartTimer( void *pFnEntry, unsigned long ulFnParm, UINT32 ulTimeout )
{
    UINT32 ulRet = (UINT32) -1;
    XtmOsTimer *pTimer;
    int i;

    /* Lock critical section to access the timer array*/
    spin_lock_bh(&g_pData->timerlock);
   
    /* Loop through timers to find if the timer is set for deletion, in which
    ** case, no need to start.
    **/
    for( i = 0, pTimer = &g_pData->IntDataTimer[0]; i < MAX_INT_DATA_TIMERS;
        i++, pTimer++ )
    {
       if (pTimer->TimerHdlr == pFnEntry) {

          if (pTimer->TimerShutDown)
             goto _unlock_exit ;
       }
    }

    for( i = 0, pTimer = &g_pData->IntDataTimer[0]; i < MAX_INT_DATA_TIMERS;
        i++, pTimer++ )
        {
    /* Loop through timers to find the timer or a free one for (Re)start.  */
       if ((pTimer->TimerHdlr == NULL) || (pTimer->TimerHdlr == pFnEntry)) {

        if( !timer_pending( &pTimer->Timer ) )
        {
            /* Start a timer.  Convert ms to jiffies.  If the timeout is less than
             * the granularity of the system clock, wait one jiffy.
             */
            if( (ulTimeout = (ulTimeout * HZ) / 1000) == 0 )
                ulTimeout = 1;

            timer_setup(&pTimer->Timer, XtmOsTimerCb, 0);
            pTimer->TimerHdlr = pFnEntry;
            pTimer->TimerHdlrArg = ulFnParm;
            pTimer->Timer.expires = jiffies + ulTimeout;
            add_timer( &pTimer->Timer ) ;
            pTimer->TimerShutDown = 0 ;
            ulRet = 0;
            goto _unlock_exit;
    }
       } /* if */
    } /* for (i) */


_unlock_exit :
    /* Unlock critical section */
    spin_unlock_bh(&g_pData->timerlock);

    /* Did we find an open timer entry? */
    if(i>=MAX_INT_DATA_TIMERS) {
        int j;  /* Counter variable for use in tiemr dump */

        /* No.  Flag an error */
        printk("ERROR(%s): Unable to schedule a timer event for routine %pS."
               "  Too many timers already allocated.\n", __func__, pFnEntry);

        /* Dump the already allocated timers */
        for( j = 0, pTimer = &g_pData->IntDataTimer[0]; j < MAX_INT_DATA_TIMERS;
            j++, pTimer++ ) {
            printk("    timer %d, pending=%c, expires=%lu, function=%pS\n", 
                   j, (timer_pending( &pTimer->Timer ) ? 'Y' : 'N'), pTimer->Timer.expires, pTimer->TimerHdlr);
        }
    }

    return( ulRet );
} /* XtmOsStartTimer */

static int XtmOsTryToDelTimerSync(struct timer_list *timer)
{
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(6,15,0))
    return try_to_del_timer_sync(timer);
#else
    return timer_delete_sync_try(timer);
#endif
}

/***************************************************************************
 * Function Name: XtmOsStopTimer
 * Description  : Stop all pending timers for a given function.
 * Returns      : Number of timers stopped, 0 if no timers stopped
 ***************************************************************************/
int XtmOsStopTimer( void *pFnEntry )
{
    int iRet = -1;
    XtmOsTimer *pTimer;
    int i;

    /* Lock critical section to access the timer array*/
    spin_lock_bh(&g_pData->timerlock);
   
    /* Loop through timers to see which ones need to be deleted */
    for( i = 0, pTimer = &g_pData->IntDataTimer[0]; i < MAX_INT_DATA_TIMERS;
        i++, pTimer++ )
    {
        /* Is it a pending timer? */
        if( timer_pending( &pTimer->Timer ) )
        {
            /* Yes.  Does the function match the passed parameter? */
            if(pTimer->TimerHdlr == pFnEntry) {
                int try = 3, delay ;
                /* Delete the timer */
                pTimer->TimerShutDown = 1 ;
                spin_unlock_bh(&g_pData->timerlock);
                while (((iRet = XtmOsTryToDelTimerSync(&pTimer->Timer)) <= 0)
                       &&
                       (try!=0)) {
                   try-- ;
                   for (delay=200; delay > 0; delay--)
                      ;
                }
                spin_lock_bh(&g_pData->timerlock);
                pTimer->TimerShutDown = 0 ;
                if (iRet <= 0)
                   break ;
                pTimer->TimerHdlr = NULL ;
            }
        }
    }

    /* Unlock critical section */
    spin_unlock_bh(&g_pData->timerlock);

    return( iRet );
} /* XtmOsStopTimer */

void DummyXtmOsPrintf( char *pFmt, ... )
{
} /* XtmOsPrintf */

/***************************************************************************
 * Function Name: XtmOsPrintf
 * Description  : Outputs text to the console.
 * Returns      : None.
 ***************************************************************************/
void XtmOsPrintf(Xtm_LogLevel loglevel, char *pFmt, ... )
{
    va_list args;
    char buf[256];

    va_start(args, pFmt);
    vsnprintf(buf, sizeof(buf), pFmt, args);
    va_end(args);
#if defined(CONFIG_BCM_KF_LOG) || defined(CONFIG_BCM_LOG)
    {
        char *mod_name  = bcmLog_getModName(BCM_LOG_ID_XTM);

        if (likely(loglevel != XTM_LOG_CMD)) {
            bcmLogLevel_t bcmlevel = bcmLog_getLogLevel(BCM_LOG_ID_XTM);
            if(((unsigned int)bcmlevel >= (unsigned int)loglevel))
            {
                switch(loglevel)
                {
                    case XTM_LOG_ERR:
                        bcm_printk(CLRerr "[ERROR " "%s" "] %s"CLRnl,mod_name,buf);
                        break;
                    case XTM_LOG_NOT:
                        bcm_printk(CLRb "[NTC " "%s" "] %s"CLRnl,mod_name,buf);
                        break;
                    case XTM_LOG_INF:
                        bcm_printk(CLRg "[INF " "%s" "] %s"CLRnl,mod_name,buf);
                        break;
                    case XTM_LOG_DBG:
                        bcm_printk(CLRm "[DBG " "%s" "] %s"CLRnl,mod_name,buf);
                        break;
                    default:
                        break;
                }
            }
        } /* if (loglevel != CMD) */
        else {
            bcm_printk(CLRc "[CMD " "%s" "] %s"CLRnl,mod_name,buf);
        }
    }
#else
    printk(buf);
#endif
} /* XtmOsPrintf */
/***************************************************************************
 * Function Name: XtmOsChipRev
 * Description  : Returns the DSL chip revision.
 * Returns      : None.
 ***************************************************************************/
UINT32 XtmOsChipRev( void )
{
    return UtilGetChipRev();
} /* XtmOsChipRev */


void XtmOsGetTimeOfDay(UINT8 *vp, void *dummy)
{
    struct timespec64 *tvp = (struct timespec64 *) vp ;
    ktime_get_real_ts64(tvp);
}

void XtmOsAddTimeOfDay(UINT8 *vp, UINT32 sec) 
{
    struct timespec64 *tvp = (struct timespec64 *) vp ;
    tvp->tv_sec += sec ;
}

UINT32 XtmOsGetTimeStamp(void)
{
    struct timespec64 tv;

    XtmOsGetTimeOfDay((UINT8 *) &tv, NULL);
    return (tv.tv_sec * 1000000 + tv.tv_nsec/1000);
}

UINT32 XtmOsGetTimeStampMs(void)
{
    struct timespec64 tv;
    UINT32 msec;

    XtmOsGetTimeOfDay((UINT8 *) &tv, NULL);
    msec = (tv.tv_nsec != 0) ? tv.tv_nsec/1000000 : 0 ;
    return ((tv.tv_sec*1000) + msec);
}
//#define XtmOsCompareTimer(ap,bp,compare)  (((struct timeval*) (ap))->tv_sec != ((struct timeval*) (bp))->tv_sec ? ((struct timeval*) (ap))->tv_sec compare ((struct timeval*) (bp))->tv_sec : ((struct timeval*) (ap))->tv_usec compare ((struct timeval*) (bp))->tv_usec)
BOOL XtmOsIsTimerGreater(UINT8 *ap, UINT8 *bp)
{
    struct timespec64*  tvp1 = (struct timespec64*) ap;
    struct timespec64*  tvp2 = (struct timespec64*) bp;

    if( tvp1->tv_sec != tvp2->tv_sec && tvp1->tv_sec > tvp2->tv_sec &&
        tvp1->tv_nsec > tvp2->tv_nsec )
    {
        return TRUE;
    }

    return FALSE;
}

UINT32 XtmOsTimeInUsecs (UINT8 *vp)
{
    struct timespec64 *tvp = (struct timespec64 *) vp ;
    return (tvp->tv_sec*1000000+tvp->tv_nsec*1000) ;
}

/* This function can be used to invoke monitor task, through XTM events */
void XtmOsSendSysEvent (int EventId)
{
   UINT32  msgData ;

   switch(EventId)
   {
   case XTM_EVT_TRAFFIC_TYPE_MISMATCH:
       msgData = 0x0 ;
       kerSysSendtoMonitorTask (MSG_NETLINK_BRCM_LINK_TRAFFIC_TYPE_MISMATCH,(UINT8 *) &msgData,
                sizeof (msgData)) ;
       break;

   case XTM_EVT_TRAFFIC_TYPE_MISMATCH_AND_RESTART:
       msgData = EventId ;
       kerSysSendtoMonitorTask (MSG_NETLINK_BRCM_LINK_TRAFFIC_TYPE_MISMATCH,(UINT8 *) &msgData,
				sizeof (msgData)) ;
       break;

   case XTM_EVT_BONDING_GROUP_ID_MISMATCH:
       msgData = 0x0 ;
       kerSysSendtoMonitorTask (MSG_NETLINK_BRCM_XTM_BNDGRP_ID_MISMATCH ,(UINT8 *) &msgData,
				sizeof (msgData)) ;
       break;

   default:
       /* No such event.  Flag an error */
       printk("ERROR(%s): Unable to invoke XTM monitor task %d.", 
              __func__, EventId);
   }

   return;
}
