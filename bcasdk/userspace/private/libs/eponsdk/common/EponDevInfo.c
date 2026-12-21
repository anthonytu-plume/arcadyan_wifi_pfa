/*
* <:copyright-BRCM:2013:proprietary:epon
* 
*    Copyright (c) 2013 Broadcom 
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

////////////////////////////////////////////////////////////////////////////////
/// \file EponDevInfo.c
/// \brief Contains configuration access for "personality" info
///
/// The "personality" information configures various options of the oam stack
/// that allow the same library to behave in different manners.
/// Personality information is calculated by user space process with data from
/// board parameter, or simply put a default value for the OAM stack usage.
///
////////////////////////////////////////////////////////////////////////////////

#include "Build.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <assert.h>
#include "bcm_ethswutils.h"
#include "EponDevInfo.h"
#include "bcmnet.h"
#include "eponctl_api.h"
#include "TkMsgProcess.h"

// Broadcom specific libraries
#include "cms_boardioctl.h"
#include "bcm_boardctl.h"
#include "bcm_flashutil.h"
#include "TkOs.h"
#include "cms.h"
#include "cms_psp.h"
#include "CmsWrapper.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#if defined(DPOE_OAM_BUILD)
#include "OamDpoeMgmt.h"
#include "DpoeDm.h"
#include "RdkEponDm.h"
#endif
#else
#include "EponDevInfoUtil.h"
#endif
#include "bcm_epon_cfg.h"
#include "OamProcessInit.h"
#include "Laser.h"
#include "Stream.h"
#include "ethswctl_api.h"
#include "user_api.h"
#include "OamCmdsPro.h"

#define TodLenIeee1588 (10)

#if defined(DPOE_OAM_BUILD)
#define DpoeSfuBridgeName "br0"
#define DpoeHguBridgeName "eponbr"
#define DpoePortIfPrefix "uni"
#endif

EponDevInfo eponDevInfo;

static void fill_dev_extendedId(EponDevInfo *devInfo)
{
    char vendor_id[4] = {'B', 'R', 'C', 'M'};
    char hardware_version[8];
    char software_version[16];
    char ext_onu_model[BUFLEN_64] = {0}; //refer to BCMBCA_BOARDID_MAXSIZE in uboot
    unsigned int chip_id;
    int boot_partition, partition;
    unsigned int firmware_version = 0x0;
    CmsRet ret = CMSRET_SUCCESS;

    U8 *vendor = (U8 *)&(devInfo->extendedId);

    memcpy(&vendor[CtcOamVendorIdIndex], vendor_id, sizeof(vendor_id));

    memset(hardware_version, 0, sizeof(hardware_version));
    if ((ret = devCtl_boardIoctl(BOARD_IOCTL_GET_CHIP_ID, 0, NULL, 0, 0, &chip_id)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("Could not get Chip Id");
    }
    else
    {
        snprintf(hardware_version, sizeof(hardware_version), "%x", chip_id);

        memcpy(&vendor[CtcOamHardwareVerIndex], hardware_version, sizeof(hardware_version));
    }

    /* ChipModel field is defined in CTC3.0 spec, the length is 4 bytes */
    memcpy(&vendor[CtcOamOnuModelIndex], hardware_version, 4);
    if ((ret = devCtl_boardIoctl(BOARD_IOCTL_GET_ID, 0, ext_onu_model, sizeof(ext_onu_model), 0,
                                 NULL)) != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get Board Id");
    }
    else
    {
        memcpy(&vendor[CtcOamOnuExtOnuModel], ext_onu_model, 16); //copy first 16 bytes
    }

    boot_partition = devCtl_getBootedImagePartition();
    switch (boot_partition)
    {
        case BOOTED_PART1_IMAGE:
            partition = 1;
            break;

        case BOOTED_PART2_IMAGE:
            partition = 2;
            break;

        default:
            partition = 0;
            break;
    }

    if (partition > 0)
    {
        if (0 != devCtl_getImageVersion(partition, software_version, sizeof(software_version)))
        {
            memcpy(&vendor[CtcOamSoftwareVerIndex], software_version, sizeof(software_version));

            firmware_version = strtol(software_version, NULL, 10);
            devInfo->firmwareVer = firmware_version & 0xFFFF;
        }
        else
        {
            EponSdkError("failed to get sw version using devCtl");
        }
    }
}

static void fill_dev_chipId(EponDevInfo *devInfo)
{
    devInfo->chipId.vendorId = 0x00BF;
    unsigned int chip_id, rev_id;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = devCtl_boardIoctl(BOARD_IOCTL_GET_CHIP_ID, 0, NULL, 0, 0, &chip_id)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("Could not get Chip Id");
    }
    else
    {
        devInfo->chipId.chipModel = chip_id & 0xFFFF;
    }

    if ((ret = devCtl_boardIoctl(BOARD_IOCTL_GET_CHIP_REV, 0, NULL, 0, 0, &rev_id)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("Could not get Rev Id");
    }
    else
    {
        devInfo->chipId.revision = (rev_id & 0xf) << 24;
    }
    devInfo->chipId.revision |= 0x0D040F;
}

static void fill_dev_base_mac(EponDevInfo *devInfo)
{
    unsigned char i, pMACAddr[6];
    CmsRet ret;
    UINT32 numMacs = 0;

    if ((OAM_DPOE_SUPPORT == (devInfo->oamsel & OAM_DPOE_SUPPORT)) ||
        (OAM_BCM_SUPPORT == (devInfo->oamsel & OAM_BCM_SUPPORT)))
    {
        /* Get MAC addresses for all 8 links*/
        U8 upRate = EponDevGetUpPonRate();
        
        if (upRate == LaserRate10G
#ifdef EPON_NX25G_SUPPORT
            || upRate == LaserRate25G || upRate == LaserRate50G
#endif
           )
            devInfo->eponMacNum = DPOE_MAX_RX_ONLY_LINK_NUM_10G;
        else
            devInfo->eponMacNum = DPOE_MAX_RX_ONLY_LINK_NUM_1G;
    }
    else
    {
        /* Get the MAC address for one link*/
        devInfo->eponMacNum = 1;
    }

    ret = devCtl_getBaseMacAddress(pMACAddr);

    if (ret == CMSRET_SUCCESS)
        numMacs = devCtl_getNumMacAddresses();

    if (ret != CMSRET_SUCCESS || (numMacs < devInfo->eponMacNum))
    {
        EponSdkError("Unable to allocate %d MAC address for EPON MAC (Base Mac is %s/Pool size %d is %s)",
                    devInfo->eponMacNum,
                    (ret != CMSRET_SUCCESS) ? "NOK" : "OK", numMacs,
                    (numMacs < devInfo->eponMacNum) ? "too small" : "OK");
        devInfo->resbaseEponMac.u8[0] = 0x00;
        devInfo->resbaseEponMac.u8[1] = 0x10;
        devInfo->resbaseEponMac.u8[2] = 0x18;
        devInfo->resbaseEponMac.u8[3] = 0x00;
        devInfo->resbaseEponMac.u8[4] = 0x00;
        devInfo->resbaseEponMac.u8[5] = 0x00;
        devInfo->eponMacNum = 1;
    }
    else
    {
        for (i = 0; i < 6; i++)
        {
            devInfo->resbaseEponMac.u8[i] = pMACAddr[i];
        }
    }

    EponSdkNotice("baseEponMac is %x:%x:%x:%x:%x:%x", devInfo->resbaseEponMac.u8[0],
                  devInfo->resbaseEponMac.u8[1], devInfo->resbaseEponMac.u8[2],
                  devInfo->resbaseEponMac.u8[3], devInfo->resbaseEponMac.u8[4],
                  devInfo->resbaseEponMac.u8[5]);
}

static void fill_dev_uni_port_param(EponDevInfo *devInfo)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    int fe_ports = 0, ge_ports = 0, uni_ports = 0;
    unsigned int voip_ports = 0, uniPortIdx = 0;
    U8 *vendor = (U8 *)&(devInfo->extendedId);
    U16 local_cap, ad_cap;
    U8 autoneg;
    char lanPortList[MAX_SYS_ETH_PORT * IFNAMESIZ] = {0};
    char *curIfName, *savePtr;

#ifdef DMP_TAENDPOINT_1
    CmsRet ret;
#endif

    if (bcm_enet_driver_getLANEthPortIfNameList(lanPortList, sizeof(lanPortList), &uni_ports))
    {
        EponSdkError("failed to get LAN ports!!");
        return;
    }

    if (!uni_ports || (uni_ports > MAX_SYS_ETH_PORT))
    {
        EponSdkError("wrong uni port count!!");
        return;
    }

    devInfo->uniPortIf = (EponUniRealIf_t *)calloc(uni_ports, sizeof(EponUniRealIf_t));
    if (!devInfo->uniPortIf)
    {
        EponSdkError("failed to allocate memory port structure ");
        return;
    }

    for (curIfName = strtok_r(lanPortList, ",", &savePtr), uniPortIdx = 0;
         curIfName != NULL && uniPortIdx < uni_ports;
         curIfName = strtok_r(NULL, ",", &savePtr), uniPortIdx++)
    {
        devInfo->uniPortIf[uniPortIdx].portcapability = 0;
        devInfo->uniPortIf[uniPortIdx].portConfig |= TkOnuEthPortCfgEnable;
        strlcpy(devInfo->uniPortIf[uniPortIdx].ifName, curIfName, IFNAMESIZ);

        if (bcm_phy_autoneg_info_get_by_name(curIfName, &autoneg, &local_cap, &ad_cap, 0) == 0)
        {
            if (local_cap & (AN_10M_HALF | AN_10M_FULL))
                devInfo->uniPortIf[uniPortIdx].portcapability |= EthPort10Speed;

            if (local_cap & (AN_100M_HALF | AN_100M_FULL))
                devInfo->uniPortIf[uniPortIdx].portcapability |= EthPort100Speed;

            if (local_cap & (AN_1000M_HALF | AN_1000M_FULL))
                devInfo->uniPortIf[uniPortIdx].portcapability |= EthPort1GSpeed;

            if (local_cap & AN_10000)
                devInfo->uniPortIf[uniPortIdx].portcapability |= EthPort10GSpeed;

            if (devInfo->uniPortIf[uniPortIdx].portcapability >= EthPort1GSpeed)
                ge_ports++;
            else
                fe_ports++;
        }
    }

#ifdef DMP_TAENDPOINT_1
    if ((ret = dmWrapperGetVoiceCapMaxLineCount(&voip_ports)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not voice capability, ret=%d", ret);
    }
#endif

    devInfo->fePortNum = fe_ports;
    devInfo->gePortNum = ge_ports;
    devInfo->uniPortNum = uni_ports;
    devInfo->voipPortNum = voip_ports;

    /*vendor extended ID needs information of ports, so put it here*/
    vendor[CtcOamE1PortCountIndex] = 0x00;
    vendor[CtcOamPotsPortCountIndex] = voip_ports;

#else
    int i = 0;

    devInfo->uniPortIf = (EponUniRealIf_t *)calloc(4, sizeof(EponUniRealIf_t));
    if (!devInfo->uniPortIf)
    {
        EponSdkError("failed to allocate memory port structure ");
        return;
    }

    devInfo->fePortNum = 0;
    devInfo->gePortNum = 4;
    devInfo->uniPortNum = 4;
    devInfo->voipPortNum = 1;

    for (i = 0; i < 4; i++)
    {
        devInfo->uniPortIf[i].portConfig |= TkOnuEthPortCfgEnable;
        devInfo->uniPortIf[i].portcapability |= EthPort1GSpeed;
    }
#endif
}

#if defined(DPOE_OAM_BUILD)
/*
1, When system does not support pspctl to read dpoe port type configuration or
2, When this is a SFU device and dpoe port type is not written to pspctl pad,
DPoE port can be initialized according to uni port information.
But for HGU, pspctl stored dpoe port type is mandantory for dpoe support.
3, In SFU DPOE, if voice macro enabled, there is an virtual interface for eMTAs
*/
static int fill_dpoe_port_according_to_uni_port(EponDevInfo *devInfo, int pspPortCount)
{
#ifdef BRCM_PKTCBL_SUPPORT
    int emtaNum;
#endif
#if defined(DMP_X_BROADCOM_COM_SPDSVC_1)
    int eptaNum;
#endif

    U8 loop;

    devInfo->dpoePortNum = devInfo->uniPortNum;

#ifdef BRCM_PKTCBL_SUPPORT
    emtaNum = devInfo->dpoePortNum;
    devInfo->dpoePortNum++;
#endif
#if defined(DMP_X_BROADCOM_COM_SPDSVC_1)
    eptaNum = devInfo->dpoePortNum;
    devInfo->dpoePortNum++;
#endif

    devInfo->dpoePortNum += pspPortCount;

    devInfo->dpoePortIf = (EponDpoePortIf_t *)calloc(devInfo->dpoePortNum, sizeof(EponDpoePortIf_t));
    if (!devInfo->dpoePortIf)
    {
        EponSdkError("failed to allocate memory port structure ");
        return -1;
    }

    for (loop = 0; loop < devInfo->uniPortNum; loop++)
    {
        devInfo->dpoePortIf[loop].portType = DpoePortTypeUnspecified;
        devInfo->dpoePortIf[loop].isPhysicalPort = TRUE;
    }

#ifdef BRCM_PKTCBL_SUPPORT
    devInfo->dpoePortIf[emtaNum].portType = DpoePortTypeEMTA;
#endif

#if defined(DMP_X_BROADCOM_COM_SPDSVC_1)
    devInfo->dpoePortIf[eptaNum].portType = DpoePortTypeEPTA;
#endif

    return 0;
}

static void fill_dpoe_bridge(EponDevInfo *devInfo)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        strlcpy(devInfo->dpoeBridgeName, DpoeSfuBridgeName, sizeof(devInfo->dpoeBridgeName));
    }
    else
    {
        strlcpy(devInfo->dpoeBridgeName, DpoeHguBridgeName, sizeof(devInfo->dpoeBridgeName));
    }
}

/*
According to DPoE OAM 2.0 9.1.15.
The DPoE port information is stored in scratch pad and can be accessed by pspctl.
# pspctl dump DpoePortType
0406010602
The format is defined like: 0406010602, which means there are 4 DPoE ports on current profile.
The port type is respectively 0x06(eRouter), 0x01(eMTA), 0x06(eRouter) and 0x02(eSTB-IP).
*/
static void fill_dpoe_port(EponDevInfo *devInfo)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#define DPOE_PORT_TYPE_PSP_KEY "DpoePortType"
#define DPOE_PORT_TYPE_BUF_LEN 64

    U8 loop;
    char *p = NULL;
    char dpoePortTypeBuf[DPOE_PORT_TYPE_BUF_LEN] = {0};
    char dpoePortNumBuf[DPOE_PORT_NUM_LEN + 1] = {0};
    char dpoeSinglePortTypeBuf[DPOE_PORT_TYPE_LEN + 1] = {0};
    U8 dpoePortNum = 0xFF;
    U8 dpoePortType = 0xFF;
    int ret = 0;
    int sfuPspPortSet = 0;
    SINT32 count;

    devInfo->dpoePortNum = 0;
    count = cmsPsp_get(DPOE_PORT_TYPE_PSP_KEY, dpoePortTypeBuf, DPOE_PORT_TYPE_BUF_LEN);
    EponSdkDebug("read buffer count %d, buffer %s\n", count, dpoePortTypeBuf);

    p = dpoePortTypeBuf;

    if (EponDevGetOnuType() == EponOnuSfu)
    {
        // Mark '+' ahead of the value of dpoePortType, means appending pspctl pad configured port(s) behind of the initialized uni ports.
        // if no mark '+', fill the ports according to pspctl pad configured only.
        if (count == 0)
        {
            /*  if no pspctl pad configured, no need to continue.
             *  allocate memory for devInfo->dpoePortIf 
             *  and fill the info by fill_dpoe_port_according_to_uni_port
            */
            ret = fill_dpoe_port_according_to_uni_port(devInfo, 0);
            if (ret < 0)
            {
                EponSdkError("failed to fill dpoe port according to uni port");
            }

            return;
        }

        //skip '+'
        if (*p == '+')
        {
            p++;
            count--;
            sfuPspPortSet = 1;
        }
    }

    //check if port number has been read
    if (count >= DPOE_PORT_NUM_LEN)
    {
        memcpy(dpoePortNumBuf, p, DPOE_PORT_NUM_LEN);
        dpoePortNum = atoi(dpoePortNumBuf);
    }

    //check if all port types are read
    if ((count < DPOE_PORT_NUM_LEN) ||
        (count < (DPOE_PORT_NUM_LEN + dpoePortNum * DPOE_PORT_TYPE_LEN)))
    {
        EponSdkError("read %s fail(count=%d) or dpoePortNum(%d) not in range\n",
                     DPOE_PORT_TYPE_PSP_KEY, count, dpoePortNum);
        return;
    }

    /* allocate memory for devInfo->dpoePortIf */
    if (sfuPspPortSet)
    {
        /*  sfu with '+' ahead of the value of dpoePortType
         *  fill_dpoe_port_according_to_uni_port() will allocate memory for devInfo->dpoePortIf 
         *  and fill the info by fill_dpoe_port_according_to_uni_port
         */
        ret = fill_dpoe_port_according_to_uni_port(devInfo, dpoePortNum);
        if (ret < 0)
        {
            EponSdkError("failed to fill dpoe port according to uni port");
            return;
        }
    }
    else
    {
        devInfo->dpoePortIf = (EponDpoePortIf_t *)calloc(dpoePortNum, sizeof(EponDpoePortIf_t));
        if (!devInfo->uniPortIf)
        {
            EponSdkError("failed to allocate memory port structure ");
            return;
        }
    }

    EponSdkDebug("dpoePortNum %d\n", dpoePortNum);
    p += DPOE_PORT_NUM_LEN;
    for (loop = 0; loop < dpoePortNum; loop++)
    {
        strlcpy(dpoeSinglePortTypeBuf, p, sizeof(dpoeSinglePortTypeBuf));

        dpoePortType = atoi(dpoeSinglePortTypeBuf);
        devInfo->dpoePortNum++;
        devInfo->dpoePortIf[devInfo->dpoePortNum - 1].portType = (DpoePortType)dpoePortType;
        snprintf(devInfo->dpoePortIf[devInfo->dpoePortNum - 1].ifName, IFNAMESIZ, "%s%d",
                 DpoePortIfPrefix, loop);
        devInfo->dpoePortIf[devInfo->dpoePortNum - 1].ifName[IFNAMESIZ - 1] = '\0';

        EponSdkDebug("port %s dpoePortType %s\n",
                     devInfo->dpoePortIf[devInfo->dpoePortNum - 1].ifName, dpoeSinglePortTypeBuf);

        p += DPOE_PORT_TYPE_LEN;
    }

#else
    fill_dpoe_port_according_to_uni_port(devInfo, 0);
#endif

    return;
}
#endif

static void fill_dev_info_def_value(EponDevInfo *devInfo)
{
#if defined(EPON_HGU)
#define RDPA_ONU_TYPE_PSP_KEY "OnuType"
    char OnuTypeBuf[8] = {0};
    int count;

    count = cmsPsp_get(RDPA_ONU_TYPE_PSP_KEY, OnuTypeBuf, sizeof(OnuTypeBuf));

    if ((count > 0) && (strcasecmp(OnuTypeBuf, "sfu") == 0))
    {
        devInfo->onuType = EponOnuSfu;
    }
    else
    {
        devInfo->onuType = EponOnuHgu;
    }
#else
    devInfo->onuType = EponOnuSfu;
#endif

    strlcpy((char *)devInfo->vendorName, "BRCM", sizeof(devInfo->vendorName));

    strlcpy((char *)devInfo->modelName, "68x8SFU", sizeof(devInfo->modelName));

    strlcpy((char *)devInfo->ctcAuthId, "Admin", sizeof(devInfo->ctcAuthId));

    strlcpy((char *)devInfo->ctcAuthPass, "Admin", sizeof(devInfo->ctcAuthPass));

    devInfo->numLinks = 1;
    devInfo->oamsel = OAM_CTC_SUPPORT; // CTC
    devInfo->eponMacNum = 1;
}

static void fill_dev_info_rate_value(EponDevInfo *devInfo)
{
    U8 dnRate = 0xFF;
    U8 upRate = 0xFF;
    char eponRateBuf[PSP_BUFLEN_16] = {0};
    SINT32 count;

#define RATE_STR_LEN 2
#define PSP_RATE_STR_LEN 4
    count = cmsPsp_get(RDPA_WAN_RATE_PSP_KEY, eponRateBuf, sizeof(eponRateBuf));
    if (count >= PSP_RATE_STR_LEN)
    {
#ifdef EPON_NX25G_SUPPORT
        if (!strncasecmp(eponRateBuf, RDPA_WAN_RATE_50G, RATE_STR_LEN))
        {
            dnRate = LaserRate50G;
        }
        else if (!strncasecmp(eponRateBuf, RDPA_WAN_RATE_25G, RATE_STR_LEN))
        {
            dnRate = LaserRate25G;
        }
        else
#endif
        if (!strncasecmp(eponRateBuf, RDPA_WAN_RATE_10G, RATE_STR_LEN))
        {
            dnRate = LaserRate10G;
        }
        else if (!strncasecmp(eponRateBuf, RDPA_WAN_RATE_2G, RATE_STR_LEN))
        {
            dnRate = LaserRate2G;
        }
        else if (!strncasecmp(eponRateBuf, RDPA_WAN_RATE_1G, RATE_STR_LEN))
        {
            dnRate = LaserRate1G;
        }

#ifdef EPON_NX25G_SUPPORT
        if (!strncasecmp(&eponRateBuf[RATE_STR_LEN], RDPA_WAN_RATE_50G, RATE_STR_LEN))
        {
            upRate = LaserRate50G;
        }
        else if (!strncasecmp(&eponRateBuf[RATE_STR_LEN], RDPA_WAN_RATE_25G, RATE_STR_LEN))
        {
            upRate = LaserRate25G;
        }
        else
#endif
        if (!strncasecmp(&eponRateBuf[RATE_STR_LEN], RDPA_WAN_RATE_10G, RATE_STR_LEN))
        {
            upRate = LaserRate10G;
        }
        else if (!strncasecmp(&eponRateBuf[RATE_STR_LEN], RDPA_WAN_RATE_1G, RATE_STR_LEN))
        {
            upRate = LaserRate1G;
        }
    }
    else
    {
        count = cmsPsp_get(RDPA_EPON_SPEED_PSP_KEY, eponRateBuf, sizeof(eponRateBuf));
        if (count > 0)
        {
            upRate = LaserRate1G;
            if (!strcasecmp(eponRateBuf, EPON_SPEED_TURBO))
            {
                dnRate = LaserRate2G;
            }
            else
            {
                dnRate = LaserRate1G;
            }
        }
    }

    eponDevInfo.dnPonRate = (dnRate != 0xFF) ? dnRate : LaserRate1G;
    eponDevInfo.upPonRate = (upRate != 0xFF) ? upRate : LaserRate1G;
}

static void fill_dev_info_system_resource(EponDevInfo *devInfo)
{
    int rc;
    rdpa_qm_cfg_t qm_cfg;
    bdmf_object_handle system_obj = 0;

    rc = rdpa_system_get(&system_obj);
    if (rc)
    {
        EponSdkError("%s %s Failed to get RDPA System object rc(%d)\n", __FILE__, __FUNCTION__, rc);
        goto Exit;
    }

    rc = rdpa_system_qm_cfg_get(system_obj, &qm_cfg);
    if (rc)
    {
        EponSdkError("Failed to getting RDPA System init cfg\n");
        goto Exit;
    }

    devInfo->systemResource.dsQueuesNum = qm_cfg.number_of_ds_queues;
    devInfo->systemResource.usQueuesNum = qm_cfg.number_of_us_queues;

Exit:
    if (system_obj)
        bdmf_put(system_obj);
}

void fill_dev_info_from_mdm(EponDevInfo *devInfo)
{
    dmWrapperFillDevInfoFromRemoteObj(devInfo);
    dmWrapperFillDevInfoFromLocalObj(devInfo);
}

static void save_dev_info_to_mdm()
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    dmWrapperSaveDevInfoToMdm(&eponDevInfo);
#endif
}

static void outputHexStr(char *buf, int maxStrLen, int lineCount, U8 *data, int dataLen)
{
    int i;
    char localBuf[8] = {0};

    if (!buf || maxStrLen < 4)
        return;

    for (i = 0; i < dataLen; i++)
    {
        // Check if we have free space first
        if ((maxStrLen - strlen(buf)) <= 4)
            break;

        if (i > 0)
            strcat(buf, " ");

        if (lineCount && (i % lineCount) == 0)
            strcat(buf, "\n");

        sprintf(localBuf, "%02x", data[i]);
        strcat(buf, localBuf);
    }
    return;
}

void printfDevInfo(cJSON *jsonObj)
{
    int i;
    char dataBuf[512] = {0};
    char locBuf[32] = {0};
    OamCmdOutData data = {0};

    data.dig = eponDevInfo.oamsel;
    OamCmdOutputData(jsonObj, "OamSelection", NULL, 'i', 'd', data);
    data.dig = eponDevInfo.schMode;
    OamCmdOutputData(jsonObj, "SchMode", NULL, 'i', 'd', data);
    data.dig = eponDevInfo.idleTimeOffset;
    OamCmdOutputData(jsonObj, "IdleTimeOffset", NULL, 'i', 'd', data);
    data.dig = eponDevInfo.numLinks;
    OamCmdOutputData(jsonObj, "MaxLinks", NULL, 'i', 'd', data);
    data.strP = (char *)eponDevInfo.ctcAuthId;
    OamCmdOutputData(jsonObj, "CtcAuthId", NULL, 'i', 's', data);
    data.strP = (char *)eponDevInfo.ctcAuthPass;
    OamCmdOutputData(jsonObj, "CtcAuthPass", NULL, 'i', 's', data);
    data.strP = (char *)eponDevInfo.dpoeFileName;
    OamCmdOutputData(jsonObj, "DpoeFileName", NULL, 'i', 's', data);
    if (eponDevInfo.onuType == EponOnuSfu)
        sprintf(dataBuf, "sfu");
    else
        sprintf(dataBuf, "hgu");
    data.strP = dataBuf;
    OamCmdOutputData(jsonObj, "OnuType", NULL, 'i', 's', data);
    memset(dataBuf, 0, sizeof(dataBuf));

    outputHexStr(dataBuf, sizeof(dataBuf), 0, &eponDevInfo.date[0], 4);
    data.strP = dataBuf;
    OamCmdOutputData(jsonObj, "Date", NULL, 'i', 's', data);
    memset(dataBuf, 0, sizeof(dataBuf));
    if (!jsonObj)
        EponSdkPrint("\n\n");

    outputHexStr(dataBuf, sizeof(dataBuf), jsonObj ? 0 : DpoeTimeVaryCtrlLen / 2,
                 &eponDevInfo.dpoeMfgTime[0], DpoeTimeVaryCtrlLen);
    data.strP = dataBuf;
    OamCmdOutputData(jsonObj, "DpoeMfgTime", NULL, 'i', 's', data);
    memset(dataBuf, 0, sizeof(dataBuf));
    if (!jsonObj)
        EponSdkPrint("\n\n");

    outputHexStr(dataBuf, sizeof(dataBuf), jsonObj ? 0 : 16, &eponDevInfo.dpoeVendor[0],
                 DpoeVendorInfoLen);
    data.strP = dataBuf;
    OamCmdOutputData(jsonObj, "Vendor", NULL, 'i', 's', data);
    memset(dataBuf, 0, sizeof(dataBuf));
    if (!jsonObj)
        EponSdkPrint("\n\n");

    data.dig = EponDevGePortNum;
    OamCmdOutputData(jsonObj, "GePorts", NULL, 'i', 'd', data);
    data.dig = EponDevFePortNum;
    OamCmdOutputData(jsonObj, "FePorts", NULL, 'i', 'd', data);
    data.dig = EponDevUniPortNum;
    OamCmdOutputData(jsonObj, "UniPorts", NULL, 'i', 'd', data);

    for (i = 0; i < EponDevUniPortNum; i++)
    {
        sprintf(locBuf, "Port %d(%s)", i, eponDevInfo.uniPortIf[i].ifName);
        sprintf(dataBuf, "cap 0x%x, cfg 0x%x", eponDevInfo.uniPortIf[i].portcapability,
                eponDevInfo.uniPortIf[i].portConfig);
        data.strP = dataBuf;
        OamCmdOutputData(jsonObj, locBuf, NULL, 'i', 's', data);
    }

    data.strP = EponDevDpoeBridgeName;
    OamCmdOutputData(jsonObj, "DpoeBridge", NULL, 'i', 's', data);
    data.dig = EponDevDpoePortNum;
    OamCmdOutputData(jsonObj, "DpoePorts", NULL, 'i', 'd', data);

    for (i = 0; i < EponDevDpoePortNum; i++)
    {
        sprintf(locBuf, "DpoePort %d(%s)", i, eponDevInfo.dpoePortIf[i].ifName);
        sprintf(dataBuf, "portType %d", eponDevInfo.dpoePortIf[i].portType);
        data.strP = dataBuf;
        OamCmdOutputData(jsonObj, locBuf, NULL, 'i', 's', data);
    }

    data.strP = EponGetEponRealIfName();
    OamCmdOutputData(jsonObj, "EPON Interface Name", NULL, 'i', 's', data);
    data.strP = eponVlanIfname;
    OamCmdOutputData(jsonObj, "EPON VLAN Interface Name", NULL, 'i', 's', data);
}

BOOL isPortVirtualInterface(U8 port)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        if (EponDevDpoePortType(port) == DpoePortTypeEMTA ||
            EponDevDpoePortType(port) == DpoePortTypeEPTA)
        {
            return TRUE;
        }
        return FALSE;
    }
    else
    {
        return FALSE;
    }
}

BOOL EponDevSetMfgTime(U8 *data, U16 len)
{
    if (len > DpoeTimeVaryCtrlLen)
    {
        return FALSE;
    }

    memcpy(eponDevInfo.dpoeMfgTime, data, len);

    save_dev_info_to_mdm();

    return TRUE;
}

U16 EponDevGetMfgTime(U8 *data, U16 maxLen)
{
    U16 len;

    len = (maxLen > DpoeTimeVaryCtrlLen) ? DpoeTimeVaryCtrlLen : maxLen;

    memcpy(data, eponDevInfo.dpoeMfgTime, len);
    return len;
}

void EponDevSetFileName(U8 *data, U16 len)
{
    U16 maxLen;

    maxLen = (len > DpoeFileNameLen) ? DpoeFileNameLen : len;
    memset(eponDevInfo.dpoeFileName, 0, DpoeFileNameLen + 1);
    memcpy(eponDevInfo.dpoeFileName, data, maxLen);

    save_dev_info_to_mdm();
    return;
}

U16 EponDevGetFileName(U8 *data, U16 maxLen)
{
    U16 len = strlen((char *)eponDevInfo.dpoeFileName);

    if (len != 0)
    {
        len = (maxLen > len) ? len : maxLen;
        memcpy(data, eponDevInfo.dpoeFileName, len);
    }

    return len;
}

char *EponDevGetUniRealIfName(U16 port)
{
    if (port >= eponDevInfo.uniPortNum)
        return "NULL";

    return eponDevInfo.uniPortIf[port].ifName;
}

U16 EponDevGetPortConfig(U16 port)
{
    if (port >= eponDevInfo.uniPortNum)
        return 0;

    return eponDevInfo.uniPortIf[port].portConfig;
}

void EponDevSetPortConfig(U16 port, U16 portConfig)
{
    if (port >= eponDevInfo.uniPortNum)
        return;

    eponDevInfo.uniPortIf[port].portConfig = portConfig;
}

U16 EponDevGetPortCapability(U16 port)
{
    if (port >= eponDevInfo.uniPortNum)
        return 0;

    return eponDevInfo.uniPortIf[port].portConfig;
}

int EponDevDpoePortType(U16 port)
{
    if (port >= eponDevInfo.dpoePortNum)
        return -1;

    return eponDevInfo.dpoePortIf[port].portType;
}

char *EponDevGetDpoePortIfName(U16 port)
{
    if (port >= eponDevInfo.dpoePortNum)
        return "NULL";

    return eponDevInfo.dpoePortIf[port].ifName;
}

void EponDevGetOamUniIfName(U16 port, char *ifName, int len)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        snprintf(ifName, len, "%s", EponGetUniRealIfName(port));
    }
    else
    {
#if defined(DPOE_OAM_BUILD)
        if (EponDevGetOamSel() == OAM_DPOE_SUPPORT)
        {
            snprintf(ifName, len, "%s", EponDevGetDpoePortIfName(port));
        }
        else
#endif
        {
            snprintf(ifName, len, "%s", EponGetUniRealIfName(port));
        }
    }

    ifName[len - 1] = '\0';
}

void EponDevGetOamPonIfName(char *ifName, int len)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        snprintf(ifName, len, "%s", eponVlanIfname);
    }
    else
    {
        snprintf(ifName, len, "%s", eponRealIfname);
    }

    ifName[len - 1] = '\0';
}

int EponDevGetUniPortIdByIfName(const char *ifName)
{
    int maxPort = MAX_UNI_PORTS;
    int portId = MAX_UNI_PORTS;
    char uniName[IFNAMSIZ] = {0};
    int i = 0;
    int nameLen = strlen(ifName);

    if (EponDevGetOamSel() == OAM_DPOE_SUPPORT)
    {
        maxPort = eponDevInfo.dpoePortNum;
    }
    else
    {
        maxPort = eponDevInfo.uniPortNum;
    }

    for (i = 0; i < maxPort; i++)
    {
        EponDevGetOamUniIfName(i, uniName, sizeof(uniName));
        if (nameLen > strlen(uniName))
        {
            nameLen = strlen(uniName);
        }

        if (!strncmp(ifName, uniName, nameLen))
        {
            portId = i;
            break;
        }
    }

    return portId;
}

/* Ensure the port is a physical UNI port */
int EponDevIsPhysicalPort(U16 port)
{
    if (eponDevInfo.dpoePortNum != 0) {
        if (port >= eponDevInfo.dpoePortNum)
        {
            return 0;
        }
        
        return eponDevInfo.dpoePortIf[port].isPhysicalPort;
    }
    else if (port >= eponDevInfo.uniPortNum)
    {
        return 0;
    }

    return 1;
}

char *EponDevGetIfName(U8 port)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        if (port == 0)
            return EponGetEponRealIfName();
#if defined(DPOE_OAM_BUILD)
        else if (EponDevDpoePortType(port - 1) == DpoePortTypeEMTA)
            return eponSfuEmtaIfname;
        else if (EponDevDpoePortType(port - 1) == DpoePortTypeEPTA)
            return eponSfuEptaIfname;
#endif
        else
            return EponDevGetUniRealIfName(port - 1);
    }
    else
    {
        if (port == 0)
            return EponGetEponRealIfName();
#if defined(DPOE_OAM_BUILD)
        else if (EponDevGetOamSel() == OAM_DPOE_SUPPORT)
            return EponDevGetDpoePortIfName(port - 1);
#endif
        else
            return EponDevGetUniRealIfName(port - 1);
    }
}

int EponDevSetBcmHooKSkip(char *devName, U32 isBcmHookSkip)
{
    bcmnet_info_t info;
    int ret = 0;
    int fd;

    if (devName == NULL)
    {
        return -1;
    }

    fd = open(BCMNET_DRV_DEVICE_NAME, O_RDWR);
    if (fd < 0)
    {
        EponSdkPrint("set netdevwan open failed.\n");
        return fd;
    }

    strlcpy(info.if_name, devName, sizeof(info.if_name));
    info.if_name[sizeof(info.if_name) - 1] = '\0';
    info.bcm_hook_skip = isBcmHookSkip;

    ret = ioctl(fd, BCMNET_IOCTL_BCM_HOOK_SKIP, &info);
    if (ret)
    {
        ret = errno;
        EponSdkPrint("ioctl command return error %d!\n", ret);
    }

    close(fd);
    return ret;
}

int EponDevInheritlowerDevFlags(char const *devName, char const *lowerDevName)
{
    bcmnet_info_t info;
    int ret = 0;
    int fd;

    if ((devName == NULL) || (lowerDevName == NULL))
    {
        return -1;
    }

    fd = open(BCMNET_DRV_DEVICE_NAME, O_RDWR);
    if (fd < 0)
    {
        return -1;
    }

    strlcpy(info.if_name, devName, sizeof(info.if_name));
    info.if_name[sizeof(info.if_name) - 1] = '\0';

    strlcpy(info.st_inherit_dev_flags.lower_dev_name, lowerDevName,
            sizeof(info.st_inherit_dev_flags.lower_dev_name));
    info.st_inherit_dev_flags.lower_dev_name[sizeof(info.st_inherit_dev_flags.lower_dev_name)-1] = '\0';

    ret = ioctl(fd, BCMNET_IOCTL_INHERIT_DEV_FLAGS, &info);
    if (ret)
    {
        ret = errno;
        EponSdkPrint("ioctl command return error %d!\n", ret);
    }

    close(fd);
    return ret;
}

int EponDevGetPortMtu(U8 port, U16 *mtu)
{
    struct ifreq ifr;
    int sockfd = 0;
    int err = 0;

    if (port >= eponDevInfo.dpoePortNum)
        return -1;

    if ((sockfd = socket(PF_INET, SOCK_DGRAM, 0)) < 0)
    {
        return -1;
    }

    strlcpy(ifr.ifr_name, EponDevGetIfName(port), sizeof(ifr.ifr_name));
    ifr.ifr_name[sizeof(ifr.ifr_name) - 1] = '\0';

    err = ioctl(sockfd, SIOCGIFMTU, (void *)&ifr);
    close(sockfd);

    if (err == -1)
    {
        return -1;
    }

    *mtu = ifr.ifr_mtu;

    return 0;
}

U8 EponDevGetOnuType(void)
{
    return eponDevInfo.onuType;
}

U8 EponDevGetOamSel(void)
{
    return eponDevInfo.oamsel;
}

U8 EponDevGetEponMacNum(void)
{
    return eponDevInfo.eponMacNum;
}

void EponDevSetSchMode(U8 mode)
{
    eponDevInfo.schMode = mode;
    save_dev_info_to_mdm();
    return;
}

U8 EponDevGetSchMode(void)
{
    return eponDevInfo.schMode;
}

void EponDevSetIdleTimeOffset(U8 offset)
{
    eponDevInfo.idleTimeOffset = offset;
    save_dev_info_to_mdm();
    return;
}

U8 EponDevGetIdleTimeOffset(void)
{
    return eponDevInfo.idleTimeOffset;
}

void EponDevSetTxLaserPowerOff(Bool powerOff)
{
    eponDevInfo.txLaserPowerOff = powerOff;
    save_dev_info_to_mdm();
    return;
}

Bool EponDevGetTxLaserPowerOff(void)
{
    return eponDevInfo.txLaserPowerOff;
}

void EponDevSetFailSafe(Bool enable)
{
    eponDevInfo.failSafe = enable;
    save_dev_info_to_mdm();
    return;
}

void EponDevSetTxPowerDisableTime(U16 disableTime)
{
    eponDevInfo.txPowerDisableTime = disableTime;
    if (eponDevInfo.txPowerTimeValidAfterReboot)
        save_dev_info_to_mdm();
    return;
}

U16 EponDevGetTxPowerDisableTime(void)
{
    if (!eponDevInfo.txPowerTimeValidAfterReboot)
        return 0;

    return eponDevInfo.txPowerDisableTime;
}

Bool EponDevGetTxPowerTimeValidAfterReboot(void)
{
    return eponDevInfo.txPowerTimeValidAfterReboot;
}

U8 EponDevGetDnPonRate(void)
{
    return eponDevInfo.dnPonRate;
}

U8 EponDevGetUpPonRate(void)
{
    return eponDevInfo.upPonRate;
}

U16 EponDevGetUsQueuesNum(void)
{
    return eponDevInfo.systemResource.usQueuesNum;
}

U16 EponDevGetDsQueuesNum(void)
{
    return eponDevInfo.systemResource.dsQueuesNum;
}

int EponDevGetTrxInfo(TRX_INFOMATION *trx_info)
{
    int ret;
    int fd;

    fd = open(OPTDETECT_IOC_DEV, O_RDWR);
    if (fd < 0)
    {
        EponSdkError("open %s fail", OPTDETECT_IOC_DEV);
        return -1;
    }

    ret = ioctl(fd, OPTDETECT_IOCTL_GET_TRX_INFO, trx_info);
    close(fd);
    if (0 != ret)
    {
        EponSdkError("ioctl failed, Errno[%s] ret=%d\n", strerror(errno), ret);
        return -1;
    }

    return 0;
}

EponDevInfo *EponDevInfoInit(void)
{
    memset(&eponDevInfo, 0, sizeof(eponDevInfo));
    fill_dev_info_def_value(&eponDevInfo);
    fill_dev_info_rate_value(&eponDevInfo);
    fill_dev_info_from_mdm(&eponDevInfo);
    fill_dev_extendedId(&eponDevInfo);
    fill_dev_chipId(&eponDevInfo);
    fill_dev_base_mac(&eponDevInfo);
    fill_dev_uni_port_param(&eponDevInfo);
    fill_dev_info_system_resource(&eponDevInfo);

#if defined(DPOE_OAM_BUILD)
    if ((EponDevGetOamSel() == OAM_DPOE_SUPPORT))
    {
        fill_dpoe_bridge(&eponDevInfo);
        fill_dpoe_port(&eponDevInfo);

        if (EponDevGetOnuType() == EponOnuHgu)
        {
            dmDpoe_initDataModel(&eponDevInfo);
            dmRdkEpon_initDataModel(&eponDevInfo);
        }
    }
#endif

    return &eponDevInfo;
}

void EponDevInfoUnInit(void)
{
    if (eponDevInfo.uniPortIf)
        free(eponDevInfo.uniPortIf);

    if (eponDevInfo.dpoePortIf)
        free(eponDevInfo.dpoePortIf);
}

////////////////////////////////////////////////////////////////////////////////
/// PersInit:       Initialize MPCP stack for OAM stack
///
/// Parameters:
///
/// \return
/// TRUE on sucess
/// FALSE on failure
//
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL EponDevInit(void)
{
    EponCfgParam eponcfgparm;
    U16 portIdx = 0;
    Bool failSafe;

    memset(&eponcfgparm, 0, sizeof(eponcfgparm));
    eponcfgparm.index = EponCfgItemPonMac;
    memcpy(&eponcfgparm.eponparm.ponMac, &eponDevInfo.resbaseEponMac, sizeof(MacAddr));
    eponStack_CtlCfgEponCfg(EponSetOpe, &eponcfgparm);

    memset(&eponcfgparm, 0, sizeof(eponcfgparm));
    eponcfgparm.index = EponCfgItemOamSel;
    memcpy(&eponcfgparm.eponparm.oamsel, &eponDevInfo.oamsel, sizeof(eponDevInfo.oamsel));
    eponStack_CtlCfgEponCfg(EponSetOpe, &eponcfgparm);

    /* if now additional set, pass 0xFF to driver to use default rate that get from chip type. */
    memset(&eponcfgparm, 0, sizeof(eponcfgparm));
    eponcfgparm.index = EponCfgItemPortDnRate;
    memcpy(&eponcfgparm.eponparm.dnRate, &eponDevInfo.dnPonRate, sizeof(eponDevInfo.dnPonRate));
    eponStack_CtlCfgEponCfg(EponSetOpe, &eponcfgparm);

    memset(&eponcfgparm, 0, sizeof(eponcfgparm));
    eponcfgparm.index = EponCfgItemPortUpRate;
    memcpy(&eponcfgparm.eponparm.upRate, &eponDevInfo.upPonRate, sizeof(eponDevInfo.upPonRate));
    eponStack_CtlCfgEponCfg(EponSetOpe, &eponcfgparm);

    memset(&eponcfgparm, 0, sizeof(eponcfgparm));
    eponcfgparm.index = EponCfgItemSchMode;
    memcpy(&eponcfgparm.eponparm.schMode, &eponDevInfo.schMode, sizeof(eponDevInfo.schMode));
    eponStack_CtlCfgEponCfg(EponSetOpe, &eponcfgparm);

    memset(&eponcfgparm, 0, sizeof(eponcfgparm));
    eponcfgparm.index = EponCfgItemIdileTimOffset;
    memcpy(&eponcfgparm.eponparm.idleTimeOffset, &eponDevInfo.idleTimeOffset,
           sizeof(eponDevInfo.idleTimeOffset));
    eponStack_CtlCfgEponCfg(EponSetOpe, &eponcfgparm);

    failSafe = eponDevInfo.failSafe;
    eponStack_CtlCfgFailSafe(EponSetOpe, &failSafe);

    eponStack_CtlUniPortNumSync(eponDevInfo.uniPortNum);

    for (portIdx = 0; portIdx < eponDevInfo.uniPortNum; portIdx++)
    {
        eponStack_CtlUniPortNameSync(portIdx, EponDevGetUniRealIfName(portIdx));
    }

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/// EponDevInfoExtendedId: get extended ID information
///
/// The extended ID is a 64-byte section of user-defined memory intended
/// to hold information such as a serial number, product code, date of
/// manufacture, etc.
///
// Parameters:
/// \param None
///
/// \return
/// Pointer to where the extended ID information is stored
////////////////////////////////////////////////////////////////////////////////
//extern
U8 const *EponDevInfoExtendedId(void)
{
    return eponDevInfo.extendedId;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set ToD string to local time.
///
/// \param  todStr:   tod string pointer. Follow the timestamp format of [IEEE 1588], clause 5.3.3.
///             todLen:  tod string len,

/// \return
/// 0: succ, others: fail.
////////////////////////////////////////////////////////////////////////////////
int ClkSetToDToLocal(U8 *todStr, int todLen)
{
    struct timespec ts;
    U8 tod[TodLenIeee1588 + 2];
    Stream s;

    /* todStr follows the timestamp format of [IEEE 1588], clause 5.3.3 */
    if (todLen != TodLenIeee1588)
    {
        EponSdkPrint("invalid todLen=%d", todLen);
        return -1;
    }

    memset(tod, 0, sizeof(tod));
    memcpy(&tod[2], todStr, todLen); /* keep first 2 bytes as 0 */

    StreamInit(&s, tod);
    ts.tv_sec = StreamReadU64(&s);
    ts.tv_nsec = StreamReadU32(&s);

    clock_settime(CLOCK_REALTIME, &ts);

    return 0;
}

// end of Personality.c
