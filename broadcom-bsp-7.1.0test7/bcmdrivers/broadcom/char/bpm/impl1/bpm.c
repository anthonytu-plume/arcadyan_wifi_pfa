/*
<:copyright-BRCM:2009:proprietary:standard

   Copyright (c) 2009 Broadcom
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

/*
 *******************************************************************************
 * File Name  : bpm.c
 *
 *******************************************************************************
 */
/* -----------------------------------------------------------------------------
 *                      Buffer Pool Manager Driver (BPM)
 * -----------------------------------------------------------------------------
 * This file contains the common driver portion of BPM, which includes ioctl
 * and module init and exit.  All the different types of Buffer Pool Managers
 * have their own implementations which are enabled by compilation flags.
 *
 * Note: API prototypes are given in gbpm.h file.
 */
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/module.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/fs.h>
#include <bcmtypes.h>
#include <linux/bcm_log_mod.h>
#include <linux/bcm_log.h>
#include <linux/export.h>
#include <board.h>
#include <linux/gbpm.h>
#include <bcm_pkt_lengths.h>
#include <bcmPktDma_defines.h>
#include <bpm.h>
#include "bcm_prefetch.h"
#include <linux/kthread.h>
#include "bpm_common.h"
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
#include "bpm_track.h"
#endif

/*----- Globals -----*/
extern gbpm_t gbpm_g;

#define GBPM_NOOP()                 do { /* noop */ } while (0)

/* GBPM USER Hook Invocations by BPM */

#define GBPM_USER_INVOKE( HOOKNAME, ARG... )                                   \
({                                                                             \
    if (likely(gbpm_g.HOOKNAME != (gbpm_ ## HOOKNAME ## _hook_t)NULL) )        \
        (gbpm_g.HOOKNAME)( ARG );                                              \
})

#define GBPM_USER_ENET_STATUS()         GBPM_USER_INVOKE(enet_status)

#define GBPM_USER_ENET_THRESH()         GBPM_NOOP()

#if defined(GBPM_XTM_SUPPORT)
#define GBPM_USER_XTM_STATUS()          GBPM_USER_INVOKE(xtm_status)
#define GBPM_USER_XTM_THRESH()          GBPM_USER_INVOKE(xtm_thresh)
#else  /* ! GBPM_XTM_SUPPORT */
#define GBPM_USER_XTM_STATUS()          GBPM_NOOP()
#define GBPM_USER_XTM_THRESH()          GBPM_NOOP()
#endif /* ! GBPM_XTM_SUPPORT */

#define GBPM_USER_STATUS()                                                     \
({ GBPM_USER_ENET_STATUS(); GBPM_USER_XTM_STATUS(); })

#define GBPM_USER_THRESH()                                                     \
({ GBPM_USER_XTM_THRESH(); })

#undef BPM_DECL
#define BPM_DECL(x) #x,

const char *bpmctl_ioctl_name[] =
{
    BPM_DECL(BPMCTL_IOCTL_SYS)
    BPM_DECL(BPMCTL_IOCTL_MAX)
};

const char *bpmctl_subsys_name[] =
{
    BPM_DECL(BPMCTL_SUBSYS_STATUS)
    BPM_DECL(BPMCTL_SUBSYS_THRESH)
    BPM_DECL(BPMCTL_SUBSYS_BUFFERS)
    BPM_DECL(BPMCTL_SUBSYS_SKBUFFS)
    BPM_DECL(BPMCTL_SUBSYS_UT)
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
    BPM_DECL(BPMCTL_SUBSYS_TRACK)
#endif
    BPM_DECL(BPMCTL_SUBSYS_MAX)
};

const char *bpmctl_op_name[] =
{
    BPM_DECL(BPMCTL_OP_SET)
    BPM_DECL(BPMCTL_OP_GET)
    BPM_DECL(BPMCTL_OP_ADD)
    BPM_DECL(BPMCTL_OP_REM)
    BPM_DECL(BPMCTL_OP_DUMP)
    BPM_DECL(BPMCTL_OP_MAX)
};

static int __bpm_read_status(bpm_status_t *pusr_status)
{
    int ret = BPM_SUCCESS;
    int not_copied;
    bpm_status_t *pstatus = (bpm_status_t *)kmalloc(sizeof(bpm_status_t), GFP_KERNEL);
    if (pstatus != NULL)
    {
        bpm_read_status(pstatus);
        /* copy_to_user return 0 on successfull copy
         * or returns a value that is not copied */
        not_copied = copy_to_user(pusr_status,pstatus,sizeof(bpm_status_t));
        if (not_copied != 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Failed to copy %d bytes",not_copied);
            ret = BPM_ERROR;
        }
        GBPM_USER_STATUS();
        kfree(pstatus);
    }
    else
    {
        BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Failed to allocated memory for status read");
        ret = BPM_ERROR;
    }
    return ret;
}

static int __bpm_get_stats_cor(bpmctl_cor_t *pcor_state)
{
    int ret = BPM_SUCCESS;
    int not_copied;
    bpmctl_cor_t stat_cor;
    bpm_get_stats_cor(&stat_cor);
    /* copy_to_user return 0 on successfull copy
     * or returns a value that is not copied */
    not_copied = copy_to_user(pcor_state,&stat_cor,sizeof(bpmctl_cor_t));
    if (not_copied != 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Failed to copy %d bytes",not_copied);
        ret = BPM_ERROR;
    }
    return ret;
}

static int __bpm_set_stats_cor(bpmctl_cor_t *pcor_state)
{
    bpmctl_cor_t stat_cor;
    if (copy_from_user(&stat_cor,pcor_state,sizeof(bpmctl_cor_t)))
        return BPM_ERROR;
    bpm_update_stats_cor(&stat_cor);
    return BPM_SUCCESS;
}

static void __bpm_reset_status(void)
{
    bpm_reset_status();
}

static void __bpm_drop_expn_pool(void)
{
    bpm_release_expn_pool_buffers();
}


static void __bpm_dump_thresh(void)
{
    bpm_dump_thresh();

    printk("\n---------------------------------------\n");
    printk("        dev  txq loThr hiThr    dropped\n");
    printk("------ ---- ---- ----- ----- ----------\n");

    GBPM_USER_THRESH();
    GBPM_USER_ENET_THRESH();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: bpm_drv_ioctl
 * Description  : Main entry point to handle user applications IOCTL requests
 *                from BPM Control Utility.
 * Returns      : 0 - success or error
 *------------------------------------------------------------------------------
 */
static int bpm_drv_ioctl(struct inode *inode, struct file *filep,
                         unsigned int command, unsigned long arg)
{
    bpmctl_ioctl_t cmd;
    bpmctl_data_t bpm;
    bpmctl_data_t *bpm_p = &bpm;
    int ret = BPM_SUCCESS;

    if ((command > BPMCTL_IOCTL_MAX) || (command < BPMCTL_IOCTL_SYS))
        cmd = BPMCTL_IOCTL_MAX;
    else
        cmd = (bpmctl_ioctl_t)command;

    /* Coverity[tainted_argument]*/
    if (copy_from_user(bpm_p, (bpmctl_data_t *)arg, sizeof(bpm)))
        return BPM_ERROR;

    if ((bpm_p->subsys > BPMCTL_SUBSYS_MAX) || (bpm_p->subsys < BPMCTL_SUBSYS_STATUS))
        bpm_p->subsys = BPMCTL_SUBSYS_MAX;

    if ((bpm_p->op > BPMCTL_OP_MAX) || (bpm_p->op < BPMCTL_OP_GET))
        bpm_p->op = BPMCTL_OP_MAX;

    BCM_LOG_DEBUG(BCM_LOG_ID_BPM,
                  "cmd<%d> %s subsys<%d> %s op<%d> %s arg<0x%lx>",
                  cmd, bpmctl_ioctl_name[cmd - BPMCTL_IOCTL_SYS],
                  bpm_p->subsys, bpmctl_subsys_name[bpm_p->subsys],
                  bpm_p->op, bpmctl_op_name[bpm_p->op], arg);

    switch (cmd) {
        case BPMCTL_IOCTL_SYS:
            switch (bpm_p->subsys) {
                case BPMCTL_SUBSYS_STATUS:
#if defined(CONFIG_COMPAT)
                    BCM_IOC_PTR_ZERO_EXT(bpm_p->ioctl_data);
#endif	//CONFIG_COMPAT
                    switch (bpm_p->op) {
                        case BPMCTL_OP_GET_COR:
                            ret = __bpm_get_stats_cor(bpm_p->ioctl_data);
                            break;
                        case BPMCTL_OP_SET_COR:
                            ret = __bpm_set_stats_cor(bpm_p->ioctl_data);
                            break;
                        case BPMCTL_OP_DUMP:
                            ret = __bpm_read_status(bpm_p->ioctl_data);
                            break;
                        case BPMCTL_OP_RESET:
                            ret = __bpm_read_status(bpm_p->ioctl_data);
                            __bpm_reset_status();
                            break;
                        default:
                            ret = BPM_ERROR;
                            BCM_LOG_ERROR(BCM_LOG_ID_BPM, "Invalid op[%u]", bpm_p->op);
                    }
                    break;

                case BPMCTL_SUBSYS_THRESH:
                    switch (bpm_p->op) {
                        case BPMCTL_OP_DUMP:
                            __bpm_dump_thresh();
                            break;

                        default:
                            BCM_LOG_ERROR(BCM_LOG_ID_BPM, "Invalid op[%u]", bpm_p->op);
                    }
                    break;

                case BPMCTL_SUBSYS_BUFFERS:
                    switch (bpm_p->op) {
                        case BPMCTL_OP_DUMP:
                            bpm_dump_buffers();
                            break;
                        case BPMCTL_OP_DROP_DYNBUF:
                            __bpm_drop_expn_pool();
                            break;

                        default:
                            BCM_LOG_ERROR(BCM_LOG_ID_BPM, "Invalid op[%u]", bpm_p->op);
                    }
                    break;

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
                case BPMCTL_SUBSYS_TRACK:
                    ret = bpm_track_ioctl(&(bpm_p->track));
                    break;
#endif

                case BPMCTL_SUBSYS_SKBUFFS:
                    switch (bpm_p->op) {
                        case BPMCTL_OP_DUMP:
                            bpm_dump_skbuffs();
                            break;

                        default:
                            BCM_LOG_ERROR(BCM_LOG_ID_BPM, "Invalid op[%u]", bpm_p->op);
                    }
                    break;

                case BPMCTL_SUBSYS_UT:
                        bpm_ut_run(&bpm_p->ut);
                    break;

                default:
                    BCM_LOG_ERROR(BCM_LOG_ID_BPM, "Invalid subsys[%u]", bpm_p->subsys);
                    break;
            }
            break;
        default:
            BCM_LOG_ERROR(BCM_LOG_ID_BPM, "Invalid cmd[%u]", command );
            ret = BPM_ERROR;
    }

    return ret;
} /* bpm_drv_ioctl */


static DEFINE_MUTEX(bpmIoctlMutex);

static long bpm_drv_unlocked_ioctl(struct file *filep,
    unsigned int cmd, unsigned long arg)
{
    struct inode *inode;
    long rt;

    inode = file_inode(filep);

    mutex_lock(&bpmIoctlMutex);
    rt = bpm_drv_ioctl( inode, filep, cmd, arg );
    mutex_unlock(&bpmIoctlMutex);

    return rt;
}


/*
 *------------------------------------------------------------------------------
 * Function Name: bpm_drv_open
 * Description  : Called when a user application opens this device.
 * Returns      : 0 - success
 *------------------------------------------------------------------------------
 */
static int bpm_drv_open(struct inode *inode, struct file *filp)
{
    BCM_LOG_DEBUG( BCM_LOG_ID_BPM, "Access BPM Char Device" );
    return BPM_SUCCESS;
} /* bpm_drv_open */


/* Global file ops */
static struct file_operations bpm_fops =
{
    .unlocked_ioctl = bpm_drv_unlocked_ioctl,
#if defined(CONFIG_COMPAT)
    .compat_ioctl = bpm_drv_unlocked_ioctl,
#endif
    .open   = bpm_drv_open,
};


/*
 *------------------------------------------------------------------------------
 * Function Name: bpm_drv_construct
 * Description  : Initial function that is called at system startup that
 *                registers this device.
 * Returns      : BPM_ERROR or BPM_DRV_MAJOR.
 *------------------------------------------------------------------------------
 */
static int bpm_drv_construct(void)
{
    if ( register_chrdev( BPM_DRV_MAJOR, BPM_DRV_NAME, &bpm_fops ) )
    {
        BCM_LOG_ERROR( BCM_LOG_ID_BPM,
                "%s Unable to get major number <%d>" CLRnl,
                  __FUNCTION__, BPM_DRV_MAJOR);
        return BPM_ERROR;
    }

    printk( BPM_MODNAME " Char Driver " BPM_VER_STR " Registered<%d>"
                                                    CLRnl, BPM_DRV_MAJOR );

    return BPM_DRV_MAJOR;
}

static int __init bpm_module_init( void )
{
    bcmLog_setLogLevel(BCM_LOG_ID_BPM, BCM_LOG_LEVEL_NOTICE);

    bpm_drv_construct();

#if 0
    BCM_LOG_DEBUG( BCM_LOG_ID_BPM, "%s: bpm_pg<0x%px>", __FUNCTION__,
            bpm_pg );
#endif

    if (bpm_pool_manager_init())
        return BPM_ERROR;

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
    /* TODO! see how to revert the initialization when fail, (if it is needed) */
    if (bpm_track_init())
        return BPM_ERROR;
#endif

    return 0;
}

module_init( bpm_module_init );
MODULE_LICENSE("Proprietary");
MODULE_DESCRIPTION("Broadcom packet buffer pool management module");

#if 0
/*
 *------------------------------------------------------------------------------
 * Function Name: bpm_drv_destruct
 * Description  : Final function that is called when the module is unloaded.
 * Returns      : None.
 *------------------------------------------------------------------------------
 */
static void bpm_drv_destruct(void)
{
    unregister_chrdev( BPM_DRV_MAJOR, BPM_DRV_NAME );

    printk( BPM_MODNAME " Char Driver " BPM_VER_STR " Unregistered<%d>"
                                                    CLRnl, BPM_DRV_MAJOR);
}


/*
 * Cannot remove BPM module because buffers allocated by BPM are already
 * in use with all the RX rings.
 */
static void bpm_module_exit( void )
{
    BCM_LOG_ERROR( BCM_LOG_ID_BPM, "Cannot remove BPM Module !!!" );

    gbpm_unbind();
    BCM_LOG_NOTICE( BCM_LOG_ID_BPM, "BPM Module Exit" );
    bpm_drv_destruct();
}
module_exit( bpm_module_exit );
#endif



