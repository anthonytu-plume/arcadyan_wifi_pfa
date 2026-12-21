/*
* <:copyright-BRCM:2012:proprietary:epon
* 
*    Copyright (c) 2012 Broadcom 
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
#if !defined(EponDevInfo_h)
#define EponDevInfo_h
////////////////////////////////////////////////////////////////////////////////
/// \file Personality.h
/// \brief Contains configuration access for "personality" info
///
/// The "personality" information configures various options of the firmware
/// that allow the same firmware load to behave in a different manner in
/// different ONTs.  Most personality information is stored in flash.  Some
/// is provided by other input means such as DIP switched attached to GPIO
/// pins.  See the TK3701 Host Interface Spec for details of the personality
/// configuration required from the surrounding system.
///
////////////////////////////////////////////////////////////////////////////////

#if defined(__cplusplus)
extern "C"
{
#endif
#include "Teknovus.h"
#include "Ethernet.h"
#include "Polarity.h"
#include "Oam.h"
#include "CtcOam.h"
#include "opticaldet_ioctl.h"

#define EponDevCtcPonIfNum() 1
#define DPOE_MAX_RX_ONLY_LINK_NUM_1G 8
#define DPOE_MAX_RX_ONLY_LINK_NUM_10G 16

#define DPOE_PORT_NUM_LEN 2
#define DPOE_PORT_TYPE_LEN 2

#define EponDevExtendedIdLen 80

#define EponDevCtcAuthIdLen 24
#define EponDevCtcAuthPassLen 12

// Vendor ID division in Epon Device Info
#define CtcOamE1PortCountIndex 30
#define CtcOamPotsPortCountIndex 31
#define CtcOamHardwareVerIndex 32
#define CtcOamHardwareVerLen 8
#define CtcOamSoftwareVerIndex 40
#define CtcOamVendorIdIndex 56
#define CtcOamOnuModelIndex 60
#define CtcOamOnuExtOnuModel 64

#define DateInfoLen 4 // Date of Manufacture YYYYMMDD
#define DpoeVendorInfoLen 64
#define DevModelNameLen 32
#define DevVendorNameLen 32
#define DpoeTimeVaryCtrlLen 26
#define DevHwVerLen 32
#define DevSwVerLen 64
#define DpoeFileNameLen 128

// Mirror OamPortCapability
typedef enum
{
    EthPortHalfDuplex = 0x0001UL,
    EthPortFullDuplex = 0x0002UL,
    EthPort10Speed = 0x0004UL,
    EthPort100Speed = 0x0008UL,
    EthPort1GSpeed = 0x0010UL,
    EthPort10GSpeed = 0x0020UL,
    EthPortFlowControl = 0x0040UL,
    EthPortAutoMDIMDIX = 0x0080UL,
    EthPort02GSpeed = 0x0100UL, // DPoE2.0 I15 for 2.5 Gbps
    EthPort05GSpeed = 0x0200UL, // DPoE2.0 I15 for 5 Gbps
    EthPortUndefined = 0x0400UL,
    EthPortMaxCap = 0x7FFFUL
} EthPortCapability;

#define EthPortCapDuplexMask EthPortHalfDuplex | EthPortFullDuplex
#define EthPortCapSpeedMask EthPort10Speed | EthPort100Speed | EthPort1GSpeed | EthPort10GSpeed

typedef enum
{
    TkOnuEthPortDisabled = 0x00,

    TkOnuEthPortForceHalf = 0x00,
    TkOnuEthPortForceFull = 0x01,

    TkOnuEthPortForce10Mbps = 0x00,
    TkOnuEthPortForce100Mbps = 0x02,
    TkOnuEthPortForce1Gbps = 0x04,
    TkOnuEthPortSpeedMask = 0x06,
    TkOnuEthPortSpeedShft = 1,

    TkOnuEthPortSpeedDuplex =
        TkOnuEthPortForce1Gbps | TkOnuEthPortForce100Mbps | TkOnuEthPortForceFull,

    // if auto negotiation enabled, speed settings are ignored

    TkOnuEthPortFlowCtrlEn = 0x08,

    TkOnuEthPortNegotiable = TkOnuEthPortSpeedDuplex | TkOnuEthPortFlowCtrlEn,

    TkOnuEthPortMdi = 0x10,
    TkOnuEthPortGpioCfg = 0x20,

    TkOnuEthPortAutoEnable = 0x40,

    TkOnuEthPortCfgEnable = 0x80
} PACK TkOnuEthPortCfg;

typedef struct
{
    U16 vendorId;
    U16 chipModel;
    U32 revision;
} PACK EponChipId;

typedef enum
{
    DpoePortTypeUnspecified = 0x00,
    DpoePortTypeEMTA = 0x01,
    DpoePortTypeSTBIP = 0x02,
    DpoePortTypeSTBDSG = 0x03,
    DpoePortTypeTEA = 0x04,
    DpoePortTypeSG = 0x05,
    DpoePortTypeRouter = 0x06,
    DpoePortTypeDVA = 0x07,
    DpoePortTypeSEBSTBIP = 0x08,
    DpoePortTypeCMCI = 0x09,
    DpoePortTypeMU = 0x0A,
    DpoePortTypeMI = 0x0B,
    DpoePortTypeOther = 0x0C,
    DpoePortTypeEPTA = 0x0D,
    DpoePortTypeReserved = 0x0E
} DpoePortType;

typedef struct
{
    char ifName[IFNAMESIZ];
    DpoePortType portType;
    U8 isPhysicalPort;
} EponDpoePortIf_t;

typedef struct
{
    char ifName[IFNAMESIZ];
    U16 portcapability;
    TkOnuEthPortCfg portConfig;
} EponUniRealIf_t;

typedef struct
{
    U16 dsQueuesNum; /**< the number of queue for DS queues */
    U16 usQueuesNum; /**< the number of queue for US queues */
} EponSystemResource;

typedef struct
{
    U8 extendedId[EponDevExtendedIdLen + 1];
    U16 firmwareVer;
    EponChipId chipId;
    OamId id802;

    MacAddr resbaseEponMac;
    U8 eponMacNum;

    U8 fePortNum;
    U8 gePortNum;
    U8 uniPortNum;
    EponUniRealIf_t *uniPortIf;
    U8 voipPortNum;

    U8 dpoePortNum;
    EponDpoePortIf_t *dpoePortIf;
    char dpoeBridgeName[IFNAMESIZ];

    U8 numLinks;
    U16 maxFrameSize;
    U32 interop;

    EponOnuType onuType;
    U8 ctcAuthId[EponDevCtcAuthIdLen + 1];
    U8 ctcAuthPass[EponDevCtcAuthPassLen + 1];
    U8 ctcProtectionType;
    U8 powerFailOpts;
    U8 fecFrameAbort;
    U8 txFecEnable;
    U8 rxFecEnable;
    U8 holdoverTime;
    U8 holdoverFlags;
    U8 ctcLlidNumber;
    U8 dnPonRate;
    U8 upPonRate;

    /* Get from obj XponObject */
    U8 oamsel;
    U8 date[DateInfoLen];
    U8 dpoeMfgTime[DpoeTimeVaryCtrlLen];
    U8 dpoeFileName[DpoeFileNameLen + 1];
    U32 imageCrc;
    U32 imageCrcBeforeCommit;
    U8 schMode;
    U8 idleTimeOffset;

    Bool txLaserPowerOff;
    Bool failSafe;
    U16 txPowerDisableTime;
    Bool txPowerTimeValidAfterReboot;

    /* Get from obj IGDDeviceInfoObject */
    U8 dpoeVendor[DpoeVendorInfoLen + 1];
    U8 modelName[DevModelNameLen];
    U8 vendorName[DevVendorNameLen];
    U8 devHwVer[DevHwVerLen];
    U8 devSwVer[DevSwVerLen];
    EponSystemResource systemResource;
} PACK EponDevInfo;

extern EponDevInfo eponDevInfo;

#define EponDevBaseMacAddr (eponDevInfo.resbaseEponMac)
#define EponDevExtendedId (eponDevInfo.extendedId)
#define EponDevGePortNum (eponDevInfo.gePortNum)
#define EponDevFePortNum (eponDevInfo.fePortNum)
#define EponDevUniPortNum (eponDevInfo.uniPortNum)
#define EponDevDpoePortNum (eponDevInfo.dpoePortNum)
#define EponDevDpoeBridgeName (eponDevInfo.dpoeBridgeName)

#define EponDevFirmwareVer (eponDevInfo.firmwareVer)
#define EponDevChipId (eponDevInfo.chipId)
#define EponDevOnuType (eponDevInfo.onuType)
#define EponDevNumLinks (eponDevInfo.numLinks)
#define EponDevHwVer (eponDevInfo.devHwVer)
#define EponDevSwVer (eponDevInfo.devSwVer)
#define EponDevVendorInfo (eponDevInfo.dpoeVendor)
#define EponDevModelName (eponDevInfo.modelName)
#define EponDevVendorName (eponDevInfo.vendorName)
#define EponDevDate (eponDevInfo.date)
#define EponDevVendorTime (eponDevInfo.dpoeMfgTime)
#define EponDevDefMTU EponMaxFrameSize

////////////////////////////////////////////////////////////////////////////////
/// PersInit:       Initialize ramPers for OAM stack
///
/// Parameters:
/// \param pers     pointer to the buffer where the personality locates
///
/// \return
/// TRUE on sucess
/// FALSE on failure
//
////////////////////////////////////////////////////////////////////////////////
extern BOOL EponDevInit(void);

extern EponDevInfo *EponDevInfoInit(void);

extern void EponDevInfoUnInit(void);

////////////////////////////////////////////////////////////////////////////////
/// PersExtendedId: get extended ID information
///
/// The extended ID is a 64-byte section of user-defined memory intended
/// to hold information such as a serial number, product code, date of
/// manufacture, etc.
///
// Parameters:
/// \param paramName Description
///
/// \return
/// Description of return value
////////////////////////////////////////////////////////////////////////////////
extern U8 const *EponDevInfoExtendedId(void);

extern int EponDevDpoePortType(U16 port);

extern BOOL EponDevSetMfgTime(U8 *data, U16 len);

extern U16 EponDevGetMfgTime(U8 *data, U16 maxLen);

extern void EponDevSetFileName(U8 *data, U16 len);

extern U16 EponDevGetFileName(U8 *data, U16 maxLen);

extern char *EponDevGetIfName(U8 port);

extern char *EponDevGetUniRealIfName(U16 port);

extern int EponDevIsPhysicalPort(U16 port);

extern U16 EponDevGetPortConfig(U16 port);

extern void EponDevSetPortConfig(U16 port, U16 portConfig);

extern U16 EponDevGetPortCapability(U16 port);

extern U8 EponDevGetOnuType(void);

extern U8 EponDevGetOamSel(void);

extern U8 EponDevGetEponMacNum(void);

extern void EponDevSetSchMode(U8 mode);

extern U8 EponDevGetSchMode(void);

extern void EponDevSetIdleTimeOffset(U8 offset);

extern U8 EponDevGetIdleTimeOffset(void);

extern void EponDevSetTxLaserPowerOff(Bool powerOff);

extern Bool EponDevGetTxLaserPowerOff(void);

extern void EponDevSetTxPowerDisableTime(U16 disableTime);

extern U16 EponDevGetTxPowerDisableTime(void);

extern Bool EponDevGetTxPowerTimeValidAfterReboot(void);

extern void EponDevSetFailSafe(Bool enable);

extern U8 EponDevGetDnPonRate(void);

extern U8 EponDevGetUpPonRate(void);

extern int ClkSetToDToLocal(U8 *todStr, int todLen);

extern int EponDevGetTrxInfo(TRX_INFOMATION *trx_info);

extern void EponDevGetVirtualUniName(U16 port, char *vUniName, int len);

extern BOOL isPortVirtualInterface(U8 port);

extern int EponDevSetBcmHooKSkip(char *devName, U32 isBcmHookSkip);

extern int EponDevInheritlowerDevFlags(char const *devName, char const *lowerDevName);

extern int EponDevGetPortMtu(U8 port, U16 *mtu);

extern char *EponDevGetDpoePortIfName(U16 port);

extern void EponDevGetOamUniIfName(U16 port, char *ifName, int len);

extern void EponDevGetOamPonIfName(char *ifName, int len);

extern int EponDevGetUniPortIdByIfName(const char *ifName);

extern U16 EponDevGetUsQueuesNum(void);

extern U16 EponDevGetDsQueuesNum(void);

#if defined(__cplusplus)
}
#endif

#endif // EponDevInfo.h
