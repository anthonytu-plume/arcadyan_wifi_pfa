/*
* <:copyright-BRCM:2007:proprietary:gpon
*
*    Copyright (c) 2007 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/


#include "bcm_ploam.h"
#include "bcm_ploamCounterMon.h"
#include "bcm_ploamAlarm.h"
#include <rdpa_ag_gpon.h>
#include <rdpa_ag_port.h>
#include "board.h"
#include "bcm_dgasp.h"
#include "gpon_defs.h"
#include "rdpa_gpon_misc.h"

extern bdmf_object_handle *rdpa_port_obj;
#define PLOAM_DRIVER_VERSION     "0.8"
#define PLOAM_DRIVER_VER_STR     "v" PLOAM_DRIVER_VERSION

/**
 * Module Parameters
 **/

int KEEP_CONFIG = 1;

#define GPON_IFNAME "gpon0"

#define SN_LEN 13
static char DEFAULT_SN[SN_LEN] = "BRCM12345678";
static char *SN = DEFAULT_SN;
module_param(SN, charp, S_IRUSR | S_IWUSR);
MODULE_PARM_DESC(SN, "ONU Serial Number");

#define PW_INITIALIZER { [ 0 ... BCM_PLOAM_PASSWORD_SIZE_BYTES-1 ] = '\0' }
static char PW[BCM_PLOAM_PASSWORD_SIZE_BYTES+1] = PW_INITIALIZER ;
module_param_string(PW, PW, BCM_PLOAM_PASSWORD_SIZE_BYTES, S_IRUSR | S_IWUSR);
MODULE_PARM_DESC(PW, "ONU Password");

/**
 * Local variables
 **/
static PloamState ploamState;

static PloamState* statep = &ploamState; /*internal shortcut*/

bdmf_object_handle gponObj = NULL;
static rdpa_port_type wanType = rdpa_port_type_none;

/* MAC layer error counter simulation */
#define getPower(val)           ((val) & 0xFFFF)
#define getCoefficient(val)     (((val) >> 16) & 0xFFFF)
#define getPowerOf(n) \
        (((n) > PLOAM_MAX_POWER_OF_10) ?  1 : gs_10_to_the_power_of[(n)])
#define simErrRateMappingInit() \
        memset(simErrRateMapping, 0x0, sizeof(simErrRateMapping))
#define getSimErrRate(c) (simErrRateMapping[c])
#define isSimErrRateMappingEnabled() (simErrEnabled)

static UINT32 gs_10_to_the_power_of[PLOAM_MAX_POWER_OF_10 + 1] =
        {1, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9};
static UINT32 simErrRateMapping[BCM_MACSTAT_MAX];
static UINT8 simErrEnabled = FALSE;

static int parseSNPW(OUT BCM_Ploam_SerialPasswdInfo* serialPasswd)
{
    const char UNINIT_PW[BCM_PLOAM_PASSWORD_SIZE_BYTES+1] = PW_INITIALIZER ;
    int i;
    char *snPtr=SN;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_FSM,"");
    BCM_ASSERT(serialPasswd);

#if defined(BCM_GPON_USE_NVRAM)
    /* If not supplied as module parameter, attempt to get serial number from NVRAM */
    if (strncmp(SN, DEFAULT_SN, SN_LEN)==0) {
        BCM_ASSERT(NVRAM_GPON_SERIAL_NUMBER_LEN == SN_LEN);
        kerSysGetGponSerialNumber(SN);
    }

    /* If supplied as module param use it.  else get it from NVRAM (or default) */
    if ( strncmp(PW, UNINIT_PW, BCM_PLOAM_PASSWORD_SIZE_BYTES) == 0 ) {
            memcpy( PW, UNINIT_PW, sizeof(PW) );
            kerSysGetGponPassword(PW);
    }
#endif

    if (strnlen(snPtr, SN_LEN) != SN_LEN-1) {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM,"Invalid SN Number (1) ([A-Z]4[0-9a-fA-F]8). Given: %s", SN);
        return -EINVAL;
    }

    /*copy the 1st four characters*/
    memcpy(serialPasswd->serialNumber, snPtr, 4);
    snPtr +=4;

    /*Convert the rest, matching each pair of digits as a hex byte*/
    for (i=4; i<BCM_PLOAM_SERIAL_NUMBER_SIZE_BYTES; i++) {
        uint32_t val;
        char tmpStr[3]="  ";
        memcpy(tmpStr, snPtr, 2);
        snPtr +=2;
        if (sscanf(tmpStr, "%x", &val) !=1 ) {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "Invalid SN Number (2) ([A-Z]4[0-9a-fA-F]8). Given:%s", SN);
            return -EINVAL ;
        }
        serialPasswd->serialNumber[i] = (uint8_t)val;
    }

    memcpy(serialPasswd->password, PW, BCM_PLOAM_PASSWORD_SIZE_BYTES);
    if ((wanType != rdpa_port_gpon) && (wanType != rdpa_port_xgpon) && wanType != rdpa_port_hsp)
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "Unexpected wanType %d", wanType);

    return 0;
}


static void printSerialPasswd(IN BCM_Ploam_SerialPasswdInfo* serialPasswd)
{
    uint8_t* sn;
    uint8_t* pw;

    BCM_ASSERT(serialPasswd);

    sn = serialPasswd->serialNumber;
    pw = serialPasswd->password;

    BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM_FSM, "SN=%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x",
                 sn[0], sn[1], sn[2], sn[3], sn[4], sn[5], sn[6], sn[7]);
    if (wanType == rdpa_port_gpon) {
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM_FSM, "PW=%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x",
                 pw[0], pw[1], pw[2], pw[3], pw[4], pw[5], pw[6], pw[7], pw[8], pw[9]);
    } else {
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM_FSM, "PW=%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x",
                 pw[ 0], pw[ 1], pw[ 2], pw[ 3], pw[ 4], pw[ 5], pw[ 6], pw[ 7], pw[ 8], pw[ 9],
                 pw[10], pw[11], pw[12], pw[13], pw[14], pw[15], pw[16], pw[17], pw[18], pw[19],
                 pw[20], pw[21], pw[22], pw[23], pw[24], pw[25], pw[26], pw[27], pw[28], pw[29],
                 pw[30], pw[31], pw[32], pw[33], pw[34], pw[35]);
    }
}


/* Debug function to simulate TC layer errors */
static UINT64 getCounterRate(UINT64 cnt, UINT32 rate)
{
    UINT64 cntRate;

    cntRate = getCoefficient(rate) * cnt;
    do_div(cntRate, getPowerOf(getPower(rate)));
    return cntRate;
}

static void ploamGetSimErrStats(rdpa_gpon_stat_t *link_stat,
                     BCM_Ploam_ds_const_counters *constFrameCnt, uint64_t dsFecCw)
{
    UINT32 rate;

    rate = getSimErrRate(BCM_MACSTAT_BIPERR);
    link_stat->bip_errors += getCounterRate(constFrameCnt->ds_FS_bytes, rate);

    rate = getSimErrRate(BCM_MACSTAT_PSBDHECERR);
    link_stat->psbd_hec_errors += getCounterRate(constFrameCnt->ds_PSBd_frames, rate);

    rate = getSimErrRate(BCM_MACSTAT_XGTCHECERR);
    link_stat->fs_hec_errors += getCounterRate(constFrameCnt->ds_gtc_frames, rate);

    rate = getSimErrRate(BCM_MACSTAT_XGEMHECERR);
    link_stat->xgem_hec_errors += getCounterRate(link_stat->del_pass_pkt_counter, rate);

    rate = getSimErrRate(BCM_MACSTAT_FECCCCW);
    link_stat->fec_corrected_bits += getCounterRate(dsFecCw, rate);

    rate = getSimErrRate(BCM_MACSTAT_FECUCCW);
    link_stat->fec_uncorr_cw += getCounterRate(dsFecCw, rate);
}


/**
 * Public Functions:
 **/

void bcm_ploamSetSerialPasswd(IN BCM_Ploam_SerialPasswdInfo *serialPasswdInfo) {

    rdpa_onu_password_t password ;
    rdpa_onu_sn_t sn;
    bdmf_error_t rc;
    int i;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

    /* Serial number */
    for ( i = 0 ; i < sizeof(sn.vendor_id); i ++ )
    {
        sn.vendor_id [i] = serialPasswdInfo->serialNumber [i] ;
    }

    for ( i = 0 ; i <  sizeof(sn.vendor_specific); i ++ )
    {
        sn.vendor_specific [i] = serialPasswdInfo->serialNumber [ i + sizeof(sn.vendor_id) ] ;
    }

    bdmf_lock();
    rc = rdpa_gpon_onu_sn_set(gponObj, &sn);

    /* Password */
    for ( i = 0 ; i < BCM_PLOAM_PASSWORD_SIZE_BYTES ; i ++ )
    {
        password.password [i] = serialPasswdInfo->password [i] ;
    }

    rc = rc ? rc : rdpa_gpon_password_set(gponObj, &password, sizeof(rdpa_onu_password_t));
    bdmf_unlock();

    if (rc)
        BCM_LOG_ERROR( BCM_LOG_ID_PLOAM,"bcm_ploamSetSerialPasswd: error = %d", rc);

    printSerialPasswd(serialPasswdInfo);
}

void bcm_ploamGetSerialPasswd(OUT BCM_Ploam_SerialPasswdInfo *serialPasswdInfo)
{
    int i;
    rdpa_onu_sn_t sn;
    rdpa_onu_password_t password;
    bdmf_error_t rc;

    memset ( serialPasswdInfo, 0, sizeof ( BCM_Ploam_SerialPasswdInfo ) ) ;

    /* Serial Number */
    rc = rdpa_gpon_onu_sn_get(gponObj, &sn);
    for ( i = 0 ; i < sizeof(sn.vendor_id) ; i ++ )
       serialPasswdInfo->serialNumber [ i ] = sn.vendor_id [ i ] ;
    for ( i = 0 ; i < sizeof(sn.vendor_specific) ; i ++ )
       serialPasswdInfo->serialNumber [ i + sizeof(sn.vendor_id) ] =  sn.vendor_specific [ i ] ;

    /* Password */
    rc = rc ? rc : rdpa_gpon_password_get (gponObj, &password, sizeof(password));
    for ( i = 0 ; i < BCM_PLOAM_PASSWORD_SIZE_BYTES ; i ++ )
        serialPasswdInfo->password [ i ]  = password.password [ i ] ;

    if (rc < 0)
        BCM_LOG_ERROR( BCM_LOG_ID_PLOAM,"bcm_ploamGetSerialPasswd: error = %d", rc);
}

void bcm_ploamLoadNewSerialPasswd(void) {

     bcm_ploamSetSerialPasswd( &statep->newSerialPasswd );
}

void bcm_ploamSetNewSerialPasswd(BCM_Ploam_SerialPasswdInfo* serialPasswdInfop) {

     memcpy( &statep->newSerialPasswd.serialNumber,
             serialPasswdInfop->serialNumber,
             BCM_PLOAM_SERIAL_NUMBER_SIZE_BYTES );
     memcpy( &statep->newSerialPasswd.password,
             serialPasswdInfop->password,
             BCM_PLOAM_PASSWORD_SIZE_BYTES );
}

void bcm_ploamGetStats(OUT BCM_Ploam_StatCounters* statCounters)
{
    bdmf_error_t rc;
    rdpa_gpon_stat_t link_stat;
    BCM_Ploam_ds_const_counters constFrameCnt;
    uint64_t dsFecCw;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_FSM,"bcm_ploamGetStats");
    BCM_ASSERT(statCounters);
    BCM_ASSERT(gponObj);

    rc = rdpa_gpon_link_stat_get(gponObj, &link_stat);

    /* even reset, need to update the read timestamp */
    bcm_ploamGetDsFramesCounters(&constFrameCnt);
    dsFecCw = bcm_ploamCounterDsFecCodewords(); /* emulated by driver */

    if (statCounters->reset)
    {
        memset(&statep->stats, 0, sizeof(BCM_Ploam_StatCounters));
    }
    else
    {
        if (isSimErrRateMappingEnabled() == TRUE)
        {
            ploamGetSimErrStats(&link_stat, &constFrameCnt, dsFecCw);
        }

        statep->stats.bipErr            += link_stat.bip_errors;
        statep->stats.psbdHecErr        += link_stat.psbd_hec_errors;
        statep->stats.fsHecErr          += link_stat.fs_hec_errors;
        statep->stats.fsHecFixedErr  += link_stat.fs_fixed_hec_errors;
        statep->stats.bwmapHecErr       += link_stat.bwmap_hec_errors;
        statep->stats.bwmapHecFixedErr  += link_stat.bwmap_fixed_hec_errors;
        statep->stats.gemKeyErr         += link_stat.xgem_key_errors;
        statep->stats.gemHecErr         += link_stat.xgem_hec_errors;
        statep->stats.fecCorrectedBits  += link_stat.fec_corrected_bits;
        statep->stats.fecCorrectedSym   += link_stat.fec_corrected_sym;
        statep->stats.fecCorrectedCw    += link_stat.fec_corrected_cw;
        statep->stats.fecTotalCw        += dsFecCw;
        statep->stats.fecUcCw           += link_stat.fec_uncorr_cw;
        statep->stats.xgemFramesOnPonLink += link_stat.del_pass_pkt_counter;

        statep->stats.crcErr            += link_stat.crc_errors;
        statep->stats.rxOnuId           += link_stat.rx_onu_id;
        statep->stats.rxBroadcast       += link_stat.rx_broadcast;
        statep->stats.rxUnknown         += link_stat.rx_unknown;
        statep->stats.rxPloam           += link_stat.rx_ploam;
        statep->stats.rxProfiles        += link_stat.rx_profiles;
        statep->stats.rxRanging         += link_stat.rx_ranging;
        statep->stats.rxRangingInO5     += link_stat.rx_ranging_in_o5;
        statep->stats.rxRangingAdj      += link_stat.rx_ranging_adj;
        statep->stats.rxDeactivate      += link_stat.rx_deactivate;
        statep->stats.rxDisable         += link_stat.rx_disable;
        statep->stats.rxRegReq          += link_stat.rx_reg_req;
        statep->stats.rxAllocId         += link_stat.rx_alloc_id;
        statep->stats.rxKeyCntrl        += link_stat.rx_key_cntrl;
        statep->stats.rxSleep           += link_stat.rx_sleep;

        statep->stats.txIllegalAccess   += link_stat.tx_illegal_access;
        statep->stats.txPloam           += link_stat.tx_ploam;
        statep->stats.txReg             += link_stat.tx_reg;
        statep->stats.txAck             += link_stat.tx_ack;
        statep->stats.txKeyRep          += link_stat.tx_key_rep;
        statep->stats.txIdle            += link_stat.tx_idle;
        statep->stats.txSleepRequest    += link_stat.tx_sleep_request;
        /*
         * "success_act" counter is not clear-on-read
         */
        statep->stats.successAct        = link_stat.success_act;

        statep->stats.dsFSbytes         += constFrameCnt.ds_FS_bytes;
        statep->stats.dsPSBdFrames      += constFrameCnt.ds_PSBd_frames;
        statep->stats.dsGtcFrames       += constFrameCnt.ds_gtc_frames;

        statep->stats.rogueOnuCnt       = link_stat.rogue_onu_counter;

        memcpy (statCounters, &(statep->stats), sizeof(BCM_Ploam_StatCounters));
    }
}

void bcm_ploamGetCounters(OUT BCM_PloamSwCounters* ploamCounters, int reset)
{
    bdmf_error_t rc;
    rdpa_gpon_stat_t link_stat;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_FSM,"");
    BCM_ASSERT(statep->initialized);
    BCM_ASSERT(ploamCounters);

    rc = rdpa_gpon_link_stat_get(gponObj, &link_stat);

    ploamCounters->rxPloamsUcast = link_stat.rx_onu_id;
    ploamCounters->rxPloamsBcast = link_stat.rx_broadcast;
    ploamCounters->rxPloamsNonStd = link_stat.rx_unknown;
    ploamCounters->rxPloamsTotal = ploamCounters->rxPloamsUcast + ploamCounters->rxPloamsBcast;
    ploamCounters->txPloams = link_stat.tx_idle + link_stat.tx_ploam;

    /* counters we don't support */
    ploamCounters->txPloamsNonStd = 0;
    ploamCounters->rxPloamsDiscarded = 0;

    statep->swCounters.rxPloamsUcast    += ploamCounters->rxPloamsUcast;
    statep->swCounters.rxPloamsBcast    += ploamCounters->rxPloamsBcast;
    statep->swCounters.rxPloamsNonStd   += ploamCounters->rxPloamsNonStd;
    statep->swCounters.rxPloamsTotal    += ploamCounters->rxPloamsTotal;
    statep->swCounters.rxPloamsDiscarded+= ploamCounters->rxPloamsDiscarded;
    statep->swCounters.txPloams         += ploamCounters->txPloams;
    statep->swCounters.txPloamsNonStd   += ploamCounters->txPloamsNonStd;

    ploamCounters->rxPloamsUcast     = statep->swCounters.rxPloamsUcast;
    ploamCounters->rxPloamsBcast     = statep->swCounters.rxPloamsBcast;
    ploamCounters->rxPloamsNonStd    = statep->swCounters.rxPloamsNonStd ;
    ploamCounters->rxPloamsTotal     = statep->swCounters.rxPloamsTotal;
    ploamCounters->rxPloamsDiscarded = statep->swCounters.rxPloamsDiscarded;
    ploamCounters->txPloams          = statep->swCounters.txPloams;
    ploamCounters->txPloamsNonStd    = statep->swCounters.txPloamsNonStd;

    if (reset)
        memset(&statep->swCounters, 0, sizeof(BCM_PloamSwCounters));

    if (rc)
        BCM_LOG_ERROR( BCM_LOG_ID_PLOAM,"bcm_ploamGetCounters: error = %d", rc);
}


static void bcm_ploamDyingGaspHandler(void *ctxt, int evt)
{
    if (evt != DGASP_EVT_SENDMSG)
        return;
    bcm_omciSendDyingGasp();
    bcm_ploamSendDyingGasp();
}

static void bcm_ploamDyingGaspHandlerPoll(void *ctxt, int evt)
{
    if (evt != DGASP_EVT_SENDMSG)
        return;
    bcm_ploamSendDyingGaspPoll();
}

static int bcm_gpon_cpu_port(void)
{
    int rc;
    bdmf_object_handle rdpa_cpu_port_obj = NULL;
    bdmf_object_handle cpu = NULL;
    BDMF_MATTR_ALLOC(rdpa_port_attrs, rdpa_port_drv());
    
    rc = rdpa_cpu_get(rdpa_cpu_pon, &cpu);
    if (rc < 0)
    {
        BDMF_TRACE_ERR("Failed to get cpu object\n");
        goto exit;
    }

    rdpa_port_name_set(rdpa_port_attrs, "pon");
    rdpa_port_type_set(rdpa_port_attrs, rdpa_port_cpu);
    rdpa_port_index_set(rdpa_port_attrs, rdpa_cpu_pon);
    rdpa_port_is_wan_set(rdpa_port_attrs, 0);
    rdpa_port_handle_set(rdpa_port_attrs, PORT_HANDLE_SELECT(rdpa_cpu_pon, 0));

    rc = bdmf_new_and_set(rdpa_port_drv(), NULL, rdpa_port_attrs, &rdpa_cpu_port_obj);
    rc = rc ? rc : rdpa_port_cpu_obj_set(rdpa_cpu_port_obj, cpu);
    if (rc < 0)
    {
        if (rdpa_cpu_port_obj)
        {
            bdmf_destroy(rdpa_cpu_port_obj);
        }
        BDMF_TRACE_ERR("Failed to create cpu cntrl port object\n");
        goto exit;
    }

exit:
    BDMF_MATTR_FREE(rdpa_port_attrs);
    if (cpu)
        bdmf_put(cpu);

    return rc;
}

static void  bcm_gpon_init_cpu_host_cfg(void)
{
    int rc = 0;
    BDMF_MATTR_ALLOC(cpu_attrs, rdpa_cpu_drv());
    bdmf_object_handle cpu;

    rdpa_cpu_index_set(cpu_attrs, rdpa_cpu_pon);
    rdpa_cpu_num_queues_set(cpu_attrs, 2);
    rc = bdmf_new_and_set(rdpa_cpu_drv(), NULL, cpu_attrs, &cpu);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "Configure CPU_CNTRL PORT failed: rc = %d.", rc);
        goto exit;
    }

exit:
    BDMF_MATTR_FREE(cpu_attrs);
    
}

static int bcm_createGponObj(void)
{
    BDMF_MATTR_ALLOC(gpon_attrs, rdpa_gpon_drv());
    bdmf_object_handle cpu_obj = NULL;
    int rc;

    /* Register indication callback function. */
    rdpa_gpon_user_ic_set(gpon_attrs, bcm_ploamIndicationCallback);

    rdpa_port_type_get(*rdpa_port_obj, &wanType);

    bcm_gpon_init_cpu_host_cfg();
    bcm_gpon_cpu_port();

    rc = bdmf_new_and_set(rdpa_gpon_drv(), NULL, gpon_attrs, &gponObj);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "Failed to create GPON object, rc %d\n", rc);
        goto exit;
    }

    {
        bcmFun_t *pfb_wan_config_fn = bcmFun_get(BCM_FUN_ID_WAN_PFB_CONFIG);
        if (pfb_wan_config_fn)
        {
            pfb_wan_config_fn((void *)(long)wanType);
        }
    }

    rc = rdpa_cpu_get(rdpa_cpu_host, &cpu_obj);
    rc = rc ? rc : rdpa_port_cpu_obj_set(*rdpa_port_obj, cpu_obj);

    if (rc)
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "Failed to set CPU object for WAN port, error %d\n", rc);

    if (cpu_obj)
        bdmf_put(cpu_obj);

exit:
    BDMF_MATTR_FREE(gpon_attrs);
    return rc;
}


static void bcm_destroyCpuAndPort(void)
{
    bdmf_object_handle rdpa_cpu_obj;
    bdmf_object_handle rdpa_port_obj;
    if (!rdpa_port_get("pon", &rdpa_port_obj))
    {
        bdmf_put(rdpa_port_obj);
        bdmf_destroy(rdpa_port_obj);
    }
    if (!rdpa_cpu_get(rdpa_cpu_pon, &rdpa_cpu_obj))
    {
        bdmf_put(rdpa_cpu_obj);
        bdmf_destroy(rdpa_cpu_obj);
    }
}

static void bcm_destroyGponObj(void)
{
    if (gponObj)
    {
        bdmf_destroy(gponObj);
        gponObj = NULL;
    }
    bcm_destroyCpuAndPort();
}

int bcm_ploamCreate()
{
    int ret;

    ret = bcm_createGponObj();
    if (ret < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "Failed to create GPON object.");
        return ret;
    }

    /* Retrieve serial and password from module params or NVRAM */
    ret = parseSNPW(&statep->newSerialPasswd);
    if (ret)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "parseSNPW failed.");
        return ret;
    }

    printSerialPasswd (&statep->newSerialPasswd);

    ret = bcm_ploamUsrCreate();
    if (ret)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "ploamUsrCreate failed.");
        return ret;
    }

    kerSysRegisterDyingGaspHandlerV2(GPON_IFNAME, bcm_ploamDyingGaspHandler, 0);
    kerSysRegisterDyingGaspHandlerV2("dgpoll", bcm_ploamDyingGaspHandlerPoll, 0);

    statep->created = 1;
    BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM_FSM, "ploam driver created.");

    return ret;
}

static void ploamInitCfg(bool keepConfig)
{
    bcm_ploamPortCtrlInit(1, &statep->usrEventObj);
}

void bcm_ploamInit(bool keepConfig)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    BCM_LOG_INFO(BCM_LOG_ID_PLOAM_FSM,"");

    bcm_ploamEventInit(&statep->usrEventObj);
    bcm_ploamAlarmInit(&statep->usrEventObj);
    bcm_ploamUsrInit(&statep->usrEventObj);

    ploamInitCfg(keepConfig);

    rc = rdpa_gpon_onu_sn_set(gponObj,
      (rdpa_onu_sn_t *)&statep->newSerialPasswd.serialNumber);
    rc = rc ? rc : rdpa_gpon_password_set(gponObj,
      (rdpa_onu_password_t *)&statep->newSerialPasswd.password,
      sizeof(statep->newSerialPasswd.password));
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON,
          "Failed to configure serial number and/or password, rc %d\n", rc);
    }

    printSerialPasswd(&statep->newSerialPasswd);

    bcm_omciInit();

    statep->initialized = 1;

    bcm_ploamCounterMonInit();

    simErrRateMappingInit();

    BCM_LOG_INFO(BCM_LOG_ID_PLOAM_FSM, "ploam driver initialized.");
}

int bcm_ploamSendDyingGasp(void)
{
    rdpa_send_ploam_params_t send_ploam = {};

    send_ploam.ploam_type = gpon_ploam_type_dgasp;
    return (rdpa_gpon_send_ploam_set(gponObj, &send_ploam));
}

int bcm_ploamSendDyingGaspPoll(void)
{
    rdpa_send_ploam_params_t send_ploam = {};

    send_ploam.ploam_type = gpon_ploam_type_poll;
    return (rdpa_gpon_send_ploam_set(gponObj, &send_ploam));
}

void bcm_ploamDelete(void)
{
    kerSysDeregisterDyingGaspHandler(GPON_IFNAME);
    kerSysDeregisterDyingGaspHandler("dgpoll");

    bcm_ploamUsrDelete();

    bcm_destroyGponObj();

    statep->created = 0;
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_FSM, "ploam driver deleted.");
}


int bcm_ploamStart(BCM_Ploam_OperState initOperState)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_link_activate_t initial_state = rdpa_link_activate_O1;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    BCM_LOG_INFO(BCM_LOG_ID_PLOAM_FSM, "initOperState = %d\n", initOperState );

    if(initOperState != BCM_PLOAM_OSTATE_INITIAL_O1 &&
        initOperState != BCM_PLOAM_OSTATE_EMERGENCY_STOP_O7) {
        return -EINVAL_PLOAM_INIT_OPER_STATE;
    }

    /* Support starting from "Emergency Stop" state */
    if ( initOperState == BCM_PLOAM_OSTATE_EMERGENCY_STOP_O7 ) {
        initial_state = rdpa_link_activate_O7;
    }

    rc = rdpa_gpon_link_activate_set(gponObj, initial_state);
    if (rc < 0)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_GPON, "Failed to activate GPON link, rc %d\n", rc);
        return rc;
    }

    statep->adminState = BCM_PLOAM_ASTATE_ON;

    return rc;
}


int get_gem_flow_id_by_gem_port(bdmf_number gemPortID, UINT16 *gemPortIdx)
{
    bdmf_object_handle gem = NULL;
    bdmf_number foundGemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;
    bdmf_number gemPortIndex;

    while((gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)))
    {
        rdpa_gem_gem_port_get(gem, &foundGemPortID);
        if (gemPortID == foundGemPortID)
            break;
    }
    if (!gem)
        return -ENOENT;

    rdpa_gem_index_get(gem, &gemPortIndex);
    *gemPortIdx = (UINT16)gemPortIndex;

    bdmf_put(gem);

    return 0;
}


int bcm_ploamSetStatsSimRate(BCM_Ploam_ErrStatsSimInfo *info)
{
    static const UINT32 simErrRateZero[BCM_MACSTAT_MAX] = {0};
    BCM_Ploam_StatCounters statCounters;

    /* before changing rate, read and clear old counters with old rate, so that
    ** the new counters are aligned with new rate.
    */
    memset(&statCounters, 0x0, sizeof(statCounters));
    bcm_ploamGetStats(&statCounters);

    if (info->reset == 1)
    {
        simErrRateMappingInit();
        goto out;
    }

    if (info->counterType >= BCM_MACSTAT_MAX)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "Invalid counter type %u, max %u\n",
                    info->counterType, (BCM_MACSTAT_MAX - 1));
        return -EINVAL_PLOAM_ARG;
    }

    if (getPower(info->rate) > PLOAM_MAX_POWER_OF_10)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "Invalid rate power %u, max %u\n",
                    getPower(info->rate), PLOAM_MAX_POWER_OF_10);
        return -EINVAL_PLOAM_ARG;
    }

    simErrRateMapping[info->counterType] = info->rate;

out:
    simErrEnabled = (memcmp(simErrRateMapping, simErrRateZero,
                    sizeof(simErrRateZero))) ? TRUE : FALSE;
    return 0;
}

int bcm_ploamGetStatsSimRate(BCM_Ploam_ErrStatsSimInfo *info)
{
    if (info->counterType >= BCM_MACSTAT_MAX)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM, "Invalid counter type %u, max %u\n",
                    info->counterType, (BCM_MACSTAT_MAX - 1));
        return -EINVAL_PLOAM_ARG;
    }

    info->rate = simErrRateMapping[info->counterType];
    return 0;
}
