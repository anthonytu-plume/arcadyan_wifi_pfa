/***********************************************************************
*
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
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
 *
************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bcm_ulog.h"
#include "CuTest.h"
#include "ccsp_hal_ethsw.h"



/** Verify init functionality.
 */
void initHal(CuTest *tc)
{
   int rc;

   bcmuLog_notice("starting...");

   rc = CcspHalEthSwInit();
   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("passed.");
}

static int ethwan_linkup_detected;
static int ethwan_linkdown_detected;

void ethwan_linkup_func()
{
   bcmuLog_notice("linkup callback entered!");
   ethwan_linkup_detected = 1;
}

void ethwan_linkdown_func()
{
   bcmuLog_notice("linkdown callback entered!");
   ethwan_linkdown_detected = 1;
}

/** Verify WAN eth link up detection.
 */
void detectWanEthLinkUp(CuTest *tc)
{
   int i=10;
   UINT port;
   appCallBack ethWanCallbacks;

   bcmuLog_notice("starting...");
   ethwan_linkup_detected = 0;
   ethWanCallbacks.pGWP_act_EthWanLinkUP = ethwan_linkup_func;
   ethWanCallbacks.pGWP_act_EthWanLinkDown = ethwan_linkdown_func;
   GWP_RegisterEthWan_Callback(&ethWanCallbacks);

   CcspHalExtSw_getEthWanPort(&port);
   printf("=== This test (detectWanEthLinkUp) requires human interaction ===\n");
   printf("...Ethwan is port %d, which should be currently unplugged.\n", port);
   printf("...Please plug in the EthWan port now\n");
   fflush(stdout);
   while (i >= 0 && ethwan_linkup_detected == 0)
   {
      sleep(5);
      printf("...still waiting (count=%d)\n", i);
      fflush(stdout);
      i--;
   }

   if (ethwan_linkup_detected == 0)
      printf("ethwan_linkup event not detected!\n");

   CuAssertTrue(tc, (ethwan_linkup_detected == 1));

   bcmuLog_notice("passed.");
}


/** Verify WAN eth link down detection.
 */
void detectWanEthLinkDown(CuTest *tc)
{
   int i=10;
   UINT port;
   appCallBack ethWanCallbacks;

   bcmuLog_notice("starting...");
   ethwan_linkdown_detected = 0;
   ethWanCallbacks.pGWP_act_EthWanLinkUP = ethwan_linkup_func;
   ethWanCallbacks.pGWP_act_EthWanLinkDown = ethwan_linkdown_func;
   GWP_RegisterEthWan_Callback(&ethWanCallbacks);

   CcspHalExtSw_getEthWanPort(&port);
   printf("=== This test (detectWanEthLinkDown)requires human interaction ===\n");
   printf("...Ethwan is port %d, which should be currently plugged in.\n", port);
   printf("...Please unplug the EthWan port now\n");
   fflush(stdout);
   while (i >= 0 && ethwan_linkdown_detected == 0)
   {
      sleep(5);
      printf("...still waiting (count=%d)\n", i);
      fflush(stdout);
      i--;
   }

   if (ethwan_linkdown_detected == 0)
      printf("ethwan linkdown event not detected!\n");

   CuAssertTrue(tc, (ethwan_linkdown_detected == 1));

   bcmuLog_notice("passed.");
}


static UINT savedPort = CCSP_HAL_ETHSW_PortMax;

void getEthWanPort(CuTest *tc)
{
    int rc;
    UINT port=CCSP_HAL_ETHSW_PortMax;

    bcmuLog_notice("getEthWanPort starting...");
    rc = CcspHalExtSw_getEthWanPort(&port);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (port == savedPort));

    bcmuLog_notice("EthWAN is port %d : passed\n", port);
}

void setEthWanPort(CuTest *tc)
{
    int rc;
    UINT port=CCSP_HAL_ETHSW_PortMax;

    bcmuLog_notice("setEthWanPort starting...");

    bcmuLog_notice("try to auto-detect which port can be used as ethWAN...");
    for (port=0; port < 5; port++)
    {
       rc = CcspHalExtSw_setEthWanPort(port);
       if (rc == RETURN_OK)
       {
           printf("setEthWanport on port %d succeeded!!\n", port);
           savedPort = port;
           break;
       }
    }

    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (savedPort != CCSP_HAL_ETHSW_PortMax));

    printf("port %d has been set as the ethWan port : passed\n", port);
}


// convenience function in ethsw_hal.c
extern const char *ethsw_hal_port_id_to_name(CCSP_HAL_ETHSW_PORT portId);

void getEthWanInterfaceName(CuTest *tc)
{
    int rc, cmp;
    char intfBuf[16]={0};
    const char *savedWanIntfName=NULL;

    bcmuLog_notice("getEthWanInterfaceName starting...");
    rc = GWP_GetEthWanInterfaceName((unsigned char *) intfBuf, sizeof(intfBuf));
    CuAssertTrue(tc, (rc == RETURN_OK));

    savedWanIntfName = ethsw_hal_port_id_to_name(savedPort+1);
    CuAssertTrue(tc, (savedWanIntfName != NULL));

    cmp = strcmp(savedWanIntfName, intfBuf);
    CuAssertTrue(tc, cmp == 0);

    bcmuLog_notice("EthWAN interface is %s : passed\n", intfBuf);
}

void getEthWanEnable(CuTest *tc)
{
    int rc;
    BOOLEAN flag;

    bcmuLog_notice("starting... expect to find ethWan enabled");
    rc = CcspHalExtSw_getEthWanEnable(&flag);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (flag == TRUE));

    bcmuLog_notice("EthWAN enable = %d : passed", flag);
}

void getEthWanDisable(CuTest *tc)
{
    int rc;
    BOOLEAN flag;

    bcmuLog_notice("starting... expect to find ethWan disabled");
    rc = CcspHalExtSw_getEthWanEnable(&flag);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (flag == FALSE));

    bcmuLog_notice("EthWAN enable = %d : passed", flag);
}

void setEthWanEnable(CuTest *tc)
{
    int rc;

    bcmuLog_notice("setEthWanEnable starting...");
    rc = CcspHalExtSw_setEthWanEnable(1);
    CuAssertTrue(tc, (rc == RETURN_OK));
    
    bcmuLog_notice("EthWAN is enabled : passed");
}

void setEthWanDisable(CuTest *tc)
{
    int rc;

    bcmuLog_notice("setEthWanDisable starting...");
    rc = CcspHalExtSw_setEthWanEnable(0);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("EthWAN is disabled : passed");
}

void getPortStatus(CuTest *tc)
{
    int rc;
    UINT port;
    CCSP_HAL_ETHSW_LINK_RATE   speed;
    CCSP_HAL_ETHSW_DUPLEX_MODE duplex;
    CCSP_HAL_ETHSW_LINK_STATUS link_status;

    bcmuLog_notice("speed -- 1:10Mbps / 2:100Mbps / 3:1Gbps / 4:10Gbps / 5:Auto");
    bcmuLog_notice("duplex -- 0: Auto / 1:Half duplex / 2:Full duplex");
    bcmuLog_notice("link_status -- 0: Up / 1: Down");
    for(port = 1; port <= 5; port++) {
        rc = CcspHalEthSwGetPortStatus(port, &speed, &duplex, &link_status);
        CuAssertTrue(tc, (rc == RETURN_OK));

        bcmuLog_notice("port %d : current speed=%d duplex=%d link_status=%d: passed", port, speed, duplex, link_status);
    }
    bcmuLog_notice("getPortStatus : passed");
}

void setPortCfg(CuTest *tc)
{
    int rc;

    bcmuLog_notice("setPortCfg starting...");

    // port 1 : 1000M FD
    rc = CcspHalEthSwSetPortCfg(1, 3, 2);
    CuAssertTrue(tc, (rc == RETURN_OK));
    bcmuLog_notice("port 1 : set 1000FD ~ speed=3 duplex=2");
    // port 2 : 100M FD
    rc = CcspHalEthSwSetPortCfg(2, 2, 2);
    CuAssertTrue(tc, (rc == RETURN_OK));
    bcmuLog_notice("port 2 : set 100FD ~ speed=2 duplex=2");
    // port 3 : 10M FD
    rc = CcspHalEthSwSetPortCfg(3, 1, 2);
    CuAssertTrue(tc, (rc == RETURN_OK));
    bcmuLog_notice("port 3 : set 10FD ~ speed=1 duplex=2");
    /* 6858 1G UNI PHY does not support 100M/10M half-duplex */
#if !defined(CONFIG_BCM96858)
    // port 4 : 100M HD
    rc = CcspHalEthSwSetPortCfg(4, 2, 1);
    CuAssertTrue(tc, (rc == RETURN_OK));
    bcmuLog_notice("port 4 : set 100HD ~ speed=2 duplex=1");
#endif

    bcmuLog_notice("setPortCfg : passed");
}

void getPortCfg(CuTest *tc)
{
    int rc;
    UINT                       port=CCSP_HAL_ETHSW_PortMax;
    CCSP_HAL_ETHSW_LINK_RATE   speed=0;
    CCSP_HAL_ETHSW_DUPLEX_MODE duplex=0;

    bcmuLog_notice("getPortCfg starting...");
    bcmuLog_notice("speed -- 1:10Mbps / 2:100Mbps / 3:1Gbps / 4:10Gbps / 5:Auto");
    bcmuLog_notice("duplex -- 0: Auto / 1:Half duplex / 2:Full duplex");

    // Use our ethWan port
    rc = CcspHalExtSw_getEthWanPort(&port);
    CuAssertTrue(tc, (rc == RETURN_OK));

    rc = CcspHalEthSwGetPortCfg(port+1, &speed, &duplex);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (speed > 0));
    bcmuLog_notice("port %d : configured speed=%d duplex=%d", port, speed, duplex);

    // Try some LAN ports
    port = CCSP_HAL_ETHSW_EthPort2;
    rc = CcspHalEthSwGetPortCfg(port, &speed, &duplex);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (speed > 0));
    bcmuLog_notice("port %d : configured speed=%d duplex=%d", port, speed, duplex);

    port = CCSP_HAL_ETHSW_EthPort3;
    rc = CcspHalEthSwGetPortCfg(port, &speed, &duplex);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (speed > 0));
    bcmuLog_notice("port %d : configured speed=%d duplex=%d", port, speed, duplex);

    bcmuLog_notice("getPortCfg : passed");
}

void setAgingSpeed(CuTest *tc)
{
    int rc, aging_time=30; //default aging time is 300sec

    rc = CcspHalEthSwSetAgingSpeed(1, aging_time);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("SetAgingSpeed to %d: passed", aging_time);
}


static unsigned char savedMac[6];
static BOOLEAN assocState;

void locatePortByMacAddress(CuTest *tc)
{
    int rc;
    INT port=CCSP_HAL_ETHSW_PortMax;
    char buf[64]={0};

    printf("\nThis test requires additional human manual setup:\n");
    printf("  Plug in ethernet cable to one of the LAN side ports and ping\n");
    printf("  the gateway from the LAN side client\n");

    // If not running BDK, you need to do manual setup:
    // brctl addbr br0
    // brctl addif br0 eth2
    // ifconfig eth2 up
    // ifconfig br0 192.168.1.1 netmask 255.255.255.0
    // from lan side client, ping 192.168.1.1
    printf("\n\nPlease type y and enter when you have done the above...\n");
    scanf("%s", buf);

    // savedMac must be set before we get here, done in registerAssocEthDevCallback
    rc = CcspHalEthSwLocatePortByMacAddress(savedMac, &port);
    CuAssertTrue(tc, (rc == RETURN_OK));
    CuAssertTrue(tc, (port != CCSP_HAL_ETHSW_PortMax));

    bcmuLog_notice("MAC: %02x:%02x:%02x:%02x:%02x:%02x is on port %d",
                   savedMac[0], savedMac[1], savedMac[2],
                   savedMac[3], savedMac[4], savedMac[5], port);

    bcmuLog_notice("passed");
}

void getEthWanLinkStatus_up(CuTest *tc)
{
    int rc;

    bcmuLog_notice("Entered... expecting link status to be up");
    rc = GWP_GetEthWanLinkStatus();

    if (rc != 1)
       printf("EthWan link status should be up, but rc=%d\n", rc);

    CuAssertTrue(tc, (rc == 1));

    bcmuLog_notice("passed");
}

void getEthWanLinkStatus_down(CuTest *tc)
{
    int rc;

    bcmuLog_notice("Entered... expecting link status to be down");
    rc = GWP_GetEthWanLinkStatus();
    CuAssertTrue(tc, (rc == 0));

    bcmuLog_notice("passed");
}

void getPortAdminStatus(CuTest *tc)
{
    int rc;
    CCSP_HAL_ETHSW_ADMIN_STATUS status;

    bcmuLog_notice("Get port admin status");
    rc = CcspHalEthSwGetPortAdminStatus(2, &status);
    CuAssertTrue(tc, (rc == RETURN_OK));
    if (status == CCSP_HAL_ETHSW_AdminUp)
    {
        bcmuLog_notice("Get port 2 admin status = CCSP_HAL_ETHSW_AdminUp");
    }
    else if (status == CCSP_HAL_ETHSW_AdminDown)
    {
        bcmuLog_notice("Get port 2 admin status = CCSP_HAL_ETHSW_AdminDown");
    }    

    bcmuLog_notice("passed");
}

void setPortAdminStatusUp(CuTest *tc)
{
    int rc;
    CCSP_HAL_ETHSW_ADMIN_STATUS status = CCSP_HAL_ETHSW_AdminUp;

    bcmuLog_notice("Set port 2 admin status up");
    rc = CcspHalEthSwSetPortAdminStatus(2, status);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("passed");
}

void setPortAdminStatusDown(CuTest *tc)
{
    int rc;
    CCSP_HAL_ETHSW_ADMIN_STATUS status = CCSP_HAL_ETHSW_AdminDown;

    bcmuLog_notice("Set port 2 admin status down");
    rc = CcspHalEthSwSetPortAdminStatus(2, status);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("passed");
}

void getAssociatedDevice(CuTest *tc)
{
    int i, rc;
    ULONG output_array_size = 0;
    eth_device_t *output_struct = NULL; 
    eth_device_t *pDev;

    bcmuLog_notice("Entered:");
    rc = CcspHalExtSw_getAssociatedDevice(&output_array_size, &output_struct);
    CuAssertTrue(tc, (rc == RETURN_OK));

    // Since this test is run right after locatePortByMacAddress, there
    // should be at least 1 port plugged in.
    CuAssertTrue(tc, (output_array_size > 0));

    printf("getAssociatedDevice returned:\n");
    for (i = 0; i < output_array_size; i++)
    {
        pDev = &(output_struct[i]);
        printf("  [%d] port=%d MAC=%02x:%02x:%02x:%02x:%02x:%02x\n",
               i, pDev->eth_port,
               pDev->eth_devMacAddress[0], pDev->eth_devMacAddress[1],
               pDev->eth_devMacAddress[2], pDev->eth_devMacAddress[3],
               pDev->eth_devMacAddress[4], pDev->eth_devMacAddress[5]);
    }

    bcmuLog_notice("Total %d Eth Associated Device(s)", output_array_size);
    free(output_struct);

    bcmuLog_notice("passed");
}


INT assocEthDevCbFunc(eth_device_t *eth_dev)
{
    printf("Got Assoc Device callback: active=%d port=%d mac=%02x:%02x:%02x:%02x:%02x:%02x\n",
           eth_dev->eth_Active, eth_dev->eth_port,
           eth_dev->eth_devMacAddress[0], eth_dev->eth_devMacAddress[1],
           eth_dev->eth_devMacAddress[2], eth_dev->eth_devMacAddress[3],
           eth_dev->eth_devMacAddress[4], eth_dev->eth_devMacAddress[5]);
           
    if ((eth_dev->eth_devMacAddress[0] == savedMac[0]) &&
        (eth_dev->eth_devMacAddress[1] == savedMac[1]) &&
        (eth_dev->eth_devMacAddress[2] == savedMac[2]) &&
        (eth_dev->eth_devMacAddress[3] == savedMac[3]) &&
        (eth_dev->eth_devMacAddress[4] == savedMac[4]) &&
        (eth_dev->eth_devMacAddress[5] == savedMac[5]))
    {
        assocState = eth_dev->eth_Active;
        printf("matched savedMac, saving assocState=%d\n", assocState);
    }
    return 0;
}

void registerAssocEthDevCallback(CuTest *tc)
{
    int ints[6]={0};
    int i;

    bcmuLog_notice("Entered:");

    // init to known state
    memset(savedMac, 0, sizeof(savedMac));
    assocState = FALSE;

    // Must get savedMac from user now because as soon as we set the
    // callback pointer, we might get a callback.
    printf("\n\nPlease input MAC address of LAN side client xx:xx:xx:xx:xx:xx\n");
    scanf("%02x:%02x:%02x:%02x:%02x:%02x",
          &ints[0],&ints[1],&ints[2], &ints[3],&ints[4],&ints[5]);

    for (i=0; i < 6; i++)
        savedMac[i] = (unsigned char) ints[i];

    printf("Got mac: %02x:%02x:%02x:%02x:%02x:%02x\n",
           savedMac[0], savedMac[1], savedMac[2],
           savedMac[3], savedMac[4], savedMac[5]);

    // register our callback func
    CcspHalExtSw_ethAssociatedDevice_callback_register(assocEthDevCbFunc);
    bcmuLog_notice("passed");
}

static int isUp;
static unsigned char itfName[16] = {0};
static int linkEventDetect = 0;
INT linkEventCbFunc(char *ifname, char *state)
{
    bcmuLog_notice("Link event callback: ifname=%s state=%s\n",
        ifname, state);
    bcmuLog_notice("What have been stored: ifname=%s state=%s\n",
        itfName, isUp?UP:DOWN);

    if (!strcmp(ifname, (const char *)itfName) &&
        ((!strncmp(state, UP, sizeof(UP)) && isUp) ||
        (!strncmp(state, DOWN, sizeof(DOWN)) && !isUp)))
    {
        linkEventDetect = 1;
    }
    return 0;
}

void registerLinkEventCallback(CuTest *tc)
{
    // first input the expect interface name(eth0, eth1, ...)
    printf("\n\nTesting link status callback: please input interface name of port to test (e.g. eth0, eth1, eth2, etc...)\n");
    scanf("%s",itfName);
    // then input the expected link event(0 for down, 1 for up)
    printf("\n\n    please input expected new event status (0 for down, 1 for up)\n");
    scanf("%d",&isUp);

    // register our callback func
    CcspHalEthSw_RegisterLinkEventCallback(linkEventCbFunc);

    bcmuLog_notice("passed");
}

void detectLinkEvent(CuTest *tc)
{
    int i = 10;
    bcmuLog_notice("Entered:");
    linkEventDetect = 0;

    printf("=== This test (detectLinkEvent) requires human interaction ===\n");
    printf("...Please plug or unplug...\n");
    printf("Note: testing interface %s, expected new event status %s:\n", 
        itfName, isUp?UP:DOWN);
    fflush(stdout);
    while (i >= 0 && linkEventDetect == 0)
    {
        sleep(5);
        printf("...still waiting (count=%d)\n", i);
        fflush(stdout);
        i--;
    }

    if (linkEventDetect == 0)
       printf("link event not detected!\n");

    CuAssertTrue(tc, (linkEventDetect == 1));

    bcmuLog_notice("passed");
}

void detectAssocEthDevActive(CuTest *tc)
{
    int i;

    bcmuLog_notice("Entered:");

    // Even though the previous tests required the LAN eth port to be plugged
    // in, there is still a small delay for the ethsw HAL to detect the
    // assocState.
    for (i = 0; (i < 30) && (assocState == FALSE); i++)
    {
        sleep(1);
    }

    CuAssertTrue(tc, (assocState == TRUE));
    bcmuLog_notice("passed");
}

void detectAssocEthDevInactive(CuTest *tc)
{
   int i;

   printf("\n===This test requires additional human manual interaction:\n");
   printf("...Please unplug LAN side ethernet now.\n");
   fflush(stdout);

   for (i = 0; (i < 30) && (assocState == TRUE); i++)
   {
       sleep(1);
   }

   CuAssertTrue(tc, (assocState == FALSE));
   bcmuLog_notice("passed");
}

void getEthPortStats(CuTest *tc)
{
    int rc;
    CCSP_HAL_ETH_STATS s;

    bcmuLog_notice("Entered:");
    bcmuLog_notice("get port 2 stats");
    rc = CcspHalEthSwGetEthPortStats(2, &s);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("\n=========================================\n"
        "BytesSent: %ld\n"
        "BytesReceived: %ld\n"
        "PacketsSent: %ld\n"
        "PacketsReceived: %ld\n"
        "ErrorsSent: %ld\n"
        "ErrorsReceived: %ld\n"
        "UnicastPacketsSent: %ld\n"
        "UnicastPacketsReceived: %ld\n"
        "DiscardPacketsSent: %ld\n"
        "DiscardPacketsReceived: %ld\n"
        "MulticastPacketsSent: %ld\n"
        "MulticastPacketsReceived: %ld\n"
        "BroadcastPacketsSent: %ld\n"
        "BroadcastPacketsReceived: %ld\n"
        "UnknownProtoPacketsReceived: %ld\n"
        "========================================\n",
        s.BytesSent,
        s.BytesReceived,
        s.PacketsSent,
        s.PacketsReceived,
        s.ErrorsSent,
        s.ErrorsReceived,
        s.UnicastPacketsSent,
        s.UnicastPacketsReceived,
        s.DiscardPacketsSent,
        s.DiscardPacketsReceived,
        s.MulticastPacketsSent,
        s.MulticastPacketsReceived,
        s.BroadcastPacketsSent,
        s.BroadcastPacketsReceived,
        s.UnknownProtoPacketsReceived);

    bcmuLog_notice("passed");
}

void getPortEEEsetting(CuTest *tc)
{
    int rc;
    BOOLEAN enable;

    bcmuLog_notice("Entered:");
    rc = CcspHalEthSwGetEEEPortEnable(2, &enable);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("Get port 2 EEE setting: %s = %d : passed", enable? "Enabled":"Disabled");
}

void enablePortEEE(CuTest *tc)
{
    int rc;
    BOOLEAN enable = TRUE;

    bcmuLog_notice("Enable port 2 EEE starting...");
    rc = CcspHalEthSwSetEEEPortEnable(2, enable);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("passed");
}

void disablePortEEE(CuTest *tc)
{
    int rc;
    BOOLEAN enable = FALSE;

    bcmuLog_notice("Disable port 2 EEE starting...");
    rc = CcspHalEthSwSetEEEPortEnable(2, enable);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("passed");
}

void getPortEntry(CuTest *tc)
{
    int rc;
    CCSP_HAL_ETH_FULL_CFG cfg;

    bcmuLog_notice("getPortEntry starting...");
    bcmuLog_notice("admin_status -- 0: Up / 1: Down");
    bcmuLog_notice("duplex_mode -- 0: Auto / 1:Half duplex / 2:Full duplex");
    bcmuLog_notice("maxBitRate/currLinkRate -- 1:10Mbps / 2:100Mbps / 3:1Gbps / 4:2.5Gbps / 5:5Gbps / 6:10Gbps / 7:Auto");
    bcmuLog_notice("link_status -- 0: Up / 1: Down");
    bcmuLog_notice("eee_enable -- 0: Enable / 1: Disable");

    rc = CcspHalEthSwGetPortEntry(2, &cfg);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("port 2 : admin_status=%d duplex_mode=%d maxBitRate:%d link_status=%d currLinkRate=%d eee_enable:%d : passed",
                    cfg.adminStatus, cfg.duplexMode,  cfg.maxBitRate, cfg.linkStatus, cfg.currLinkRate, cfg.bEEEPortEnable);

    bcmuLog_notice("passed");
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *ethswGetSuite()
{
   CuSuite *suite = CuSuiteNew("ethsw");

   // The sequence of these tests are very important.  If you comment any of
   // them out, it might cause downstream tests to fail.
   SUITE_ADD_TEST(suite, initHal);

   SUITE_ADD_TEST(suite, setEthWanPort);
   SUITE_ADD_TEST(suite, getEthWanPort);
   SUITE_ADD_TEST(suite, getEthWanInterfaceName);

   SUITE_ADD_TEST(suite, detectWanEthLinkDown);
   SUITE_ADD_TEST(suite, getEthWanLinkStatus_down);
   SUITE_ADD_TEST(suite, detectWanEthLinkUp);
   SUITE_ADD_TEST(suite, getEthWanLinkStatus_up);
   SUITE_ADD_TEST(suite, setPortCfg);
   SUITE_ADD_TEST(suite, getPortCfg);
   SUITE_ADD_TEST(suite, getPortStatus);
   SUITE_ADD_TEST(suite, setAgingSpeed);

   SUITE_ADD_TEST(suite, registerAssocEthDevCallback);
   SUITE_ADD_TEST(suite, locatePortByMacAddress);
   SUITE_ADD_TEST(suite, getAssociatedDevice);
   SUITE_ADD_TEST(suite, detectAssocEthDevActive);
   SUITE_ADD_TEST(suite, detectAssocEthDevInactive);

   SUITE_ADD_TEST(suite, getPortAdminStatus);
   SUITE_ADD_TEST(suite, setPortAdminStatusDown);
   SUITE_ADD_TEST(suite, getPortAdminStatus);
   SUITE_ADD_TEST(suite, setPortAdminStatusUp);

   SUITE_ADD_TEST(suite, registerLinkEventCallback);
   SUITE_ADD_TEST(suite, detectLinkEvent);

   SUITE_ADD_TEST(suite, getEthPortStats);
   SUITE_ADD_TEST(suite, disablePortEEE);
   SUITE_ADD_TEST(suite, getPortEEEsetting);
   SUITE_ADD_TEST(suite, enablePortEEE);
   SUITE_ADD_TEST(suite, getPortEEEsetting);
   SUITE_ADD_TEST(suite, getPortEntry);

   SUITE_ADD_TEST(suite, setEthWanDisable);
   SUITE_ADD_TEST(suite, getEthWanDisable);

   SUITE_ADD_TEST(suite, setEthWanEnable);
   SUITE_ADD_TEST(suite, getEthWanEnable);

   return suite;
}
