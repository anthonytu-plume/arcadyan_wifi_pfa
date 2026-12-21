/***********************************************************************
<:copyright-BRCM:2012:proprietary:standard 

   Copyright (c) 2012 Broadcom 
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

/** command driven bcmcli code goes into this file */

#ifdef SUPPORT_BRCM_LASER

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/stat.h>

#define BP_OPTICAL_PARAMS_LEN 48
#include "cms_log.h"
#include "cms_util.h"
#include "cms_boardcmds.h"
#include "laser.h"

#define base(x) ((x >= '0' && x <= '9') ? '0' : \
    (x >= 'a' && x <= 'f') ? 'a' - 10 : \
    (x >= 'A' && x <= 'F') ? 'A' - 10 : \
    '\255')

#define TOHEX(x) (x - base(x))


#define MAX_OPTS 8

/* Kernel Driver Interface Function Prototypes */
static int devLaser_Read_Optical_Params_From_Optics(
    unsigned char *pOpticalParams, short len);
static int devLaser_Write_Optical_Params_To_Optics(
    unsigned char *pOpticalParams, short len);
static int devLaser_Read(unsigned long ioctl_cmd, unsigned long *value, int *err);


/*****************************************************************************
*
*  FUNCTION     :   cmdLaserHelp
*  DESCRIPTION  :   Prints help information about the Laser commands.
*  PARAMETERS   :   None
*  RETURNS      :   0 on success
*
*****************************************************************************/
/* If you want to stringify the result of expansion of a macro argument, you have to use two levels of macros. */
#if !defined(STRINGIFY)
#define STRINGIFY(s) #s
#endif
#if !defined(DEF2STR)
#define DEF2STR(s) STRINGIFY(s)
#endif
static void cmdLaserHelp(char *help)
{
    static const char laserusage[] = "\nUsage:\n"
        "        laser            [--help [<command>]]\n";
    static const char laserload[] =
        "        laser param       --load <filename>\n";
    static const char laserdump[] =
        "        laser param       --dump current\n";
        /*"        laser param       --dump default | current\n"; 'default' is not supported*/
    static const char laserlos[] =
        "        laser los         --read\n";
    static const char laserpower[] =
        "        laser power\n";
    static const char laserpowerrxread[] =
        "        laser power       --rxread\n";
    static const char laserpowertxread[] =
        "        laser power       --txread\n";
    static const char lasertxbiasread[] =
        "        laser txbias      --read\n";
    static const char lasertxmodread[] =
        "        laser txmod       --read\n";
    static const char lasertempread[] =
        "        laser temperature --read\n";
    static const char laservoltageread[] =
        "        laser voltage     --read\n";
    static const char laserGeneralSet[] =
        "        laser general     --set   <client{0-REG,1-IRAM,2-DRAM}> <offset> <len{decimal}> <data>\n";
    static const char laserGeneralGet[] =
        "        laser general     --get   <client{0-REG,1-IRAM,2-DRAM}> <offset> <len{decimal}>\n";
    static const char laserCalSet[] =
        "        laser calibration --set   <parameter{decimal}> <value{hexadecimal}>\n";
    static const char laserCalGet[] =
        "        laser calibration --get   <parameter{decimal}> [<index{hexadecimal}>]\n";
    static const char laserCalPmdParams[] =
        "        laser calibration ?\n";
    static const char laserCalPmdRst[] =
        "        laser calibration --pmdreset {clears the calibration file and enters into pre-calibration mode}\n";
    static const char laserMsgSet[] =
        "        laser msg         --set   <msg_id> <len{decimal number of bytes}> <data>\n";
    static const char laserMsgGet[] =
        "        laser msg         --get   <msg_id> <len{decimal}>\n";
    static const char laserRssiCal[] =
        "        laser rssi cal set <rssi> <optic_power>\n";
    static const char laserTempToApdMap[] =
        "        laser temp2apd    --set   <list of " DEF2STR(APD_TEMP_TABLE_SIZE) " decimal parameters delimited by "
        "',' or ';'>\n";
    static const char laserDumpData[] =
        "        laser dumpdata   [--show]\n";
    static const char laserResToTempMap[] =
        "        laser res2temp    --set   <list of " DEF2STR(TEMP_TABLE_SIZE) " decimal parameters delimited by ',' or"
        " ';'>\n";

    if (!help || !strcasecmp(help, "--help"))
    {
        printf("%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s\n", laserusage, laserload, laserdump, laserlos,
            laserpower, laserpowerrxread, laserpowertxread, lasertxbiasread, lasertxmodread, lasertempread,
            laservoltageread, laserGeneralSet, laserGeneralGet, laserCalSet, laserCalGet, laserCalPmdParams,
            laserCalPmdRst, laserMsgSet, laserMsgGet, laserRssiCal, laserTempToApdMap, laserDumpData, laserResToTempMap);
    }
    else if (!strcasecmp(help, "param"))
    {
        printf("%s%s%s", laserusage, laserload, laserdump);
    }
    else if (!strcasecmp(help, "dump"))
    {
        printf("%s%s", laserusage, laserdump);
    }
    else if (!strcasecmp(help, "los"))
    {
        printf("%s%s", laserusage, laserlos);
    }
    else if (!strcasecmp(help, "load"))
    {
        printf("%s%s", laserusage, laserload);
    }
    else if (!strcasecmp(help, "power"))
    {
        printf("%s%s%s", laserusage, laserpowerrxread, laserpowertxread);
    }
    else if (!strcasecmp(help, "txbias"))
    {
        printf("%s%s", laserusage, lasertxbiasread);
    }
    else if (!strcasecmp(help, "txmod"))
    {
        printf("%s%s", laserusage, lasertxmodread);
    }
    else if (!strcasecmp(help, "temperature"))
    {
        printf("%s%s", laserusage, lasertempread);
    }
    else if (!strcasecmp(help, "voltage"))
    {
        printf("%s%s", laserusage, laservoltageread);
    }
    else if (!strcasecmp(help, "general"))
    {
        printf("%s%s%s", laserusage, laserGeneralSet, laserGeneralGet);
    }
    else if (!strcasecmp(help, "generalset"))
    {
        printf("%s%s", laserusage, laserGeneralSet);
    }
    else if (!strcasecmp(help, "generalget"))
    {
        printf("%s%s", laserusage, laserGeneralGet);
    }
    else if (!strcasecmp(help, "msg"))
    {
        printf("%s%s%s", laserusage, laserMsgSet, laserMsgGet);
    }
    else if (!strcasecmp(help, "msgset"))
    {
        printf("%s%s", laserusage, laserMsgSet);
    }
    else if (!strcasecmp(help, "msgget"))
    {
        printf("%s%s", laserusage, laserMsgGet);
    }
    else if (!strcasecmp(help, "calibration"))
    {
        printf("%s%s%s%s%s", laserusage, laserCalSet, laserCalGet, laserCalPmdParams, laserCalPmdRst);
    }
    else if (!strcasecmp(help, "calibrationset"))
    {
        printf("%s%s", laserusage, laserCalSet);
    }
    else if (!strcasecmp(help, "calibrationget"))
    {
        printf("%s%s", laserusage, laserCalGet);
    }
    else if (!strcasecmp(help, "rssi"))
    {
        printf("%s%s", laserusage, laserRssiCal);
    }
    else if (!strcasecmp(help, "temp2apd"))
    {
        printf("%s%s", laserusage, laserTempToApdMap);
    }
    else if (!strcasecmp(help, "dumpdata"))
    {
        printf("%s%s", laserusage, laserDumpData);
    }
    else if (!strcasecmp(help, "res2temp"))
    {
        printf("%s%s", laserusage, laserResToTempMap);
    }
    else
    {
        cmdLaserHelp(NULL);
    }
}


/*****************************************************************************
*
*  FUNCTION     :   cmdLaserLoad
*  DESCRIPTION  :   laser load [<filenamearg>]
*               :   Causes optical parameters to be loaded onto BOSA optics 
*               :   device, if present.  Default is to load params from NVRAM
*               :   source, but options can cause loading from external file.
*  PARAMETERS   :
*  RETURNS      :   0 on success
*
*****************************************************************************/
static CmsRet cmdLaserLoad(char *pFileNameArg)
{
    CmsRet Ret = CMSRET_SUCCESS;
    unsigned char ucOpticalParams[BP_OPTICAL_PARAMS_LEN];

    if (!pFileNameArg)
    {
        printf("Cannot read default optical parameters.\n");
        Ret = CMSRET_INVALID_ARGUMENTS;
        cmdLaserHelp("load");
    }
    else
    {
        /* Read the default optical parameters from a file.  The file format is
         * <hex_offset_0x00_0x2f> <hex_value_0x00_0xff>
         */
        FILE *fp = fopen(pFileNameArg, "r");

        if (fp)
        {
            char buf[16];
            char *p;
            long idx;

            printf("Loading parameters from file %s into laser driver chip.\n",
                pFileNameArg);
            while( fgets(buf, sizeof(buf), fp) )
            {
                p = NULL;
                idx = strtol(buf, &p, 16);
                if (p && idx < sizeof(ucOpticalParams))
                    ucOpticalParams[idx] = strtol(p, NULL, 16) & 0xff;
            }

            fclose( fp );
        }
        else
        {
            printf("Cannot open parameters file %s\n", pFileNameArg);
            Ret = CMSRET_INVALID_ARGUMENTS;
        }
    }

    if (Ret == CMSRET_SUCCESS)
    {
        if (devLaser_Write_Optical_Params_To_Optics(ucOpticalParams, sizeof(ucOpticalParams)))
        {
            printf("Cannot write optical parameters to laser device.\n");
            Ret = CMSRET_INTERNAL_ERROR;
        }
    }

    return Ret;
}

/*****************************************************************************
*
*  FUNCTION     :   cmdLaserDump
*  DESCRIPTION  :   laser param --dump [r|n]
*               :   Causes optical parameters to be dumped to the console.
*  PARAMETERS   :
*  RETURNS      :   0 on success
*
*****************************************************************************/
static CmsRet cmdLaserDump(char *pDumpArg)
{
    CmsRet Ret = CMSRET_INVALID_ARGUMENTS;
    unsigned char ucOpticalParams[LASER_TOTAL_OPTICAL_PARAMS_LEN];
    int len;

    if (!pDumpArg)
    {
        cmdLaserHelp("dump");
        return CMSRET_SUCCESS;
    }

    /* if (!strcmp(pDumpArg, "default"))
    {
        / * not implemented * /
    }
    else */
    if (!strcmp(pDumpArg, "current"))
    {
        /* Read all (R/W and R only) optical parameters from the laser driver
        * chip.
        */
        len = LASER_TOTAL_OPTICAL_PARAMS_LEN;
        if (!devLaser_Read_Optical_Params_From_Optics(ucOpticalParams, sizeof(ucOpticalParams)))
        {
            Ret = CMSRET_SUCCESS;
        }
    }
    else
    {
        cmdLaserHelp("dump");
        return CMSRET_SUCCESS;
    }

    if (Ret == CMSRET_SUCCESS)
    {
        int i;
        for(i = 0; i < len; i++)
            printf("0x%2.2x 0x%2.2x\n", i, ucOpticalParams[i]);
    }
    else
    {
        cmsLog_error("Invalid arguments\n");
    }

    return Ret;
}

/*****************************************************************************
*
*  FUNCTION     :   cmdLaserPowerRead
*  DESCRIPTION  :   Sends a command to the laser driver to read and calculate
*               :   the current Rx or Tx power in micro-watts.
*  PARAMETERS   :
*  RETURNS      :   0 on success
*
*****************************************************************************/
static CmsRet cmdLaserPowerRead(int ioctl_cmd, unsigned long *pPower)
{
    CmsRet Ret = CMSRET_SUCCESS;
    int err;

    if (devLaser_Read(ioctl_cmd, pPower, &err))
    {
        Ret = CMSRET_INVALID_ARGUMENTS;
        cmsLog_error("Power not read\n");
    }

    return Ret;
}



/*****************************************************************************
*
*  FUNCTION     :   cmdLaserRead
*  DESCRIPTION  :   Sends a command to the laser driver to read
*               :   the current Tx Bias / Temperature / Voltage.
*  PARAMETERS   :
*  RETURNS      :   0 on success
*
*****************************************************************************/
static CmsRet cmdLaserRead(int ioctl_cmd, unsigned long *pRead)
{
    CmsRet Ret = CMSRET_SUCCESS;
    int err;

    if (devLaser_Read(ioctl_cmd, pRead, &err))
        Ret = CMSRET_INVALID_ARGUMENTS;

    if (Ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Current status not %s\n", err == EOPNOTSUPP ? "supported" : "read");
    }

    return Ret;
}

/***************************************************************************
 * Function Name: processLaserCmd
 * Description  : Parses CMF commands
 ***************************************************************************/
void processLaserCmd(int main_argc, char *main_argv[])
{
    SINT32 argc = 0;
    char *argv[MAX_OPTS]={NULL};
    CmsRet ret = CMSRET_SUCCESS;

    argc = main_argc - 2;
    for(int i = 0; i < argc; i++)
    {
        argv[i] = main_argv[i+2];
    }

    if (!argv[0])
    {
        cmdLaserHelp(NULL);
    }
    else if (!strcasecmp(argv[0], "--help"))
    {
        cmdLaserHelp(argv[1]);
    }
    else if (!strcasecmp(argv[0], "param"))
    {
        if (argv[1])
        {
            if (!strcasecmp(argv[1], "--load"))
            {
                ret = cmdLaserLoad(argv[2]);
            }
            else if (!strcasecmp(argv[1], "--dump"))
            {
                ret = cmdLaserDump(argv[2]);
            }
            else
            {
                cmsLog_error("Invalid Laser Command\n");
                cmdLaserHelp(argv[0]);
            } 
            if (ret != CMSRET_SUCCESS)
            {
                cmsLog_error("Unknown Error\n");
            }
        }
        else
        {
            cmsLog_error("Invalid Laser Command\n");
            cmdLaserHelp(argv[0]);
        }
    }
    else if (!strcasecmp(argv[0], "power"))
    {
        unsigned long power;

        printf("\n");
        if (!argv[1])
        {
            ret = cmdLaserPowerRead(LASER_IOCTL_GET_RX_PWR, &power);
            if (ret == CMSRET_SUCCESS)
                printf("Rx Laser Power           = %lu uW\n", power / 10);

            ret = cmdLaserPowerRead(LASER_IOCTL_GET_TX_PWR, &power);
            if (ret == CMSRET_SUCCESS)
                printf("Tx Laser Power           = %lu uW\n", power / 10);
        }
        else if (!strcasecmp(argv[1], "--rxread"))
        {
            ret = cmdLaserPowerRead(LASER_IOCTL_GET_RX_PWR, &power);
            if (ret == CMSRET_SUCCESS)
            {
                printf("Rx Laser Power           = %f uW\n", power / 10.0);
                printf("                         = %f dBm\n", 10 * log10(power / 10000.0));
            }
        }
        else if (!strcasecmp(argv[1], "--txread"))
        {
            ret = cmdLaserPowerRead(LASER_IOCTL_GET_TX_PWR, &power);
            if (ret == CMSRET_SUCCESS)
            {
                printf("Tx Laser Power           = %f uW\n", power / 10.0);
                printf("                         = %f dBm\n", 10 * log10(power / 10000.0));
            }
        }
        else
        {
            cmsLog_error("Invalid Laser Command\n");
            cmdLaserHelp(argv[0]);
        }
        printf("\n");
    }
    else if (!strcasecmp(argv[0], "txbias"))
    {
        unsigned long bias;

        if (argv[1])
        {
            if (!strcasecmp(argv[1], "--read"))
            {
                ret = cmdLaserRead(LASER_IOCTL_GET_BIAS_CURRENT, &bias);
                if (ret == CMSRET_SUCCESS)
                    printf("Tx Bias Current          = %ld uA\n", bias*2);
            }
            else
            {
                cmsLog_error("Invalid Laser Command\n");
                cmdLaserHelp(argv[0]);
            }
        }
        else
        {
            cmsLog_error("Invalid Laser Command\n");
            cmdLaserHelp(argv[0]);
        }
    }
    else if (!strcasecmp(argv[0], "voltage"))
    {
        unsigned long voltage;

        if (argv[1])
        {
            if (!strcasecmp(argv[1], "--read"))
            {
                ret = cmdLaserRead(LASER_IOCTL_GET_VOLTAGE, &voltage);
                if (ret == CMSRET_SUCCESS)
                {
                    if (voltage >> 16)
                    {
                        printf("PMD Voltage 3.3V         = %ld mV\n", (voltage & 0xffff) / 10);
                        printf("PMD Voltage 1.0V         = %ld mV\n", (voltage >> 16) / 10);
                    }
                    else
                    {
                        printf("Voltage                  = %ld mV\n", voltage / 10);
                    }
                }
            }
            else
            {
                cmsLog_error("Invalid Laser Command\n");
                cmdLaserHelp(argv[0]);
            }
        }
        else
        {
            cmsLog_error("Invalid Laser Command\n");
            cmdLaserHelp(argv[0]);
        }
    }
    else if (!strcasecmp(argv[0], "temperature"))
    {
        unsigned long temp;

        if (argv[1])
        {
            if (!strcasecmp(argv[1], "--read"))
            {
                ret = cmdLaserRead(LASER_IOCTL_GET_TEMPTURE, &temp);
                if (ret == CMSRET_SUCCESS)
                {
                    int8_t celsius = (temp >> 8) & 0xff;
                    printf("Temperature              = %d c\n", celsius);
                }
            }
            else
            {
                cmsLog_error("Invalid Laser Command\n");
                cmdLaserHelp(argv[0]);
            }
        }
        else
        {
            cmsLog_error("Invalid Laser Command\n");
            cmdLaserHelp(argv[0]);
        }
    }
    else
    {
        cmsLog_error("Invalid Laser Command\n");
        cmdLaserHelp(NULL);
    }
}


/*****************************************************************************
 * Kernel Driver Interface Functions
 *****************************************************************************/


/*****************************************************************************
*
*  FUNCTION     :   devLaser_Read_Optical_Params_From_Optics
*
*  DESCRIPTION  :   This routine is used to retreive a copy of the optical
*                   parameters from the registers of the BOSA optics device.
*
*  PARAMETERS   :   OUT: pOpticalParams contains the address of char array of
*                   params read from the BOSA optics.
*
*  RETURNS      :   0 on success
*
*****************************************************************************/
static int devLaser_Read_Optical_Params_From_Optics(
    unsigned char *pOpticalParams, short len)
{
    int ret = -1;
    int LaserDevFd = open(LASER_DEV, O_RDWR);

    if (LaserDevFd >= 0)
    {
        LASER_OPTICAL_PARAMS lop = {len, {pOpticalParams}};
        ret = ioctl(LaserDevFd, LASER_IOCTL_GET_OPTICAL_PARAMS, &lop);
        close(LaserDevFd);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION     :   devLaser_Write_Optical_Params_To_Optics
*               :
*  DESCRIPTION  :   This routine is used to write the contents of the optical
*               :   parameter DB to registers in the optics device
*               :
*  PARAMETERS   :   IN: pOpticalParams contains address of char array of params
*               :   to be written to NVRAM.
*               :
*  RETURNS      :   0 on success
*****************************************************************************/
static int devLaser_Write_Optical_Params_To_Optics(
    unsigned char *pOpticalParams, short len)
{
    int ret = -1;
    int LaserDevFd = open(LASER_DEV, O_RDWR);

    if (LaserDevFd >= 0)
    {
        LASER_OPTICAL_PARAMS lop = {len, {pOpticalParams}};
        ret = ioctl(LaserDevFd, LASER_IOCTL_SET_OPTICAL_PARAMS, &lop);
        close(LaserDevFd);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION     :   devLaser_Read
*               :
*  DESCRIPTION  :   This routine is used to read the current Rx or Tx power
*               :   value.
*               :
*  PARAMETERS   :   IN: IOCTL command (Rx or Tx) and pointer to a word to
*               :   hold the return value
*               :
*  RETURNS      :   0 on success
*****************************************************************************/
static int devLaser_Read(unsigned long ioctl_cmd, unsigned long *value, int *err)
{
    int ret = -1;
    int LaserDevFd = open(LASER_DEV, O_RDWR);

    if (LaserDevFd >= 0)
    {
        uint32_t val32 = 0;
        ret = ioctl(LaserDevFd, ioctl_cmd, &val32);
        if (ret)
        {
            *err = errno;
        }
        else
        {
            *value = val32;
        }
        close(LaserDevFd);
    }
    else
    {
        *err = errno;
    }

    return ret;
}


#endif /* SUPPORT_BRCM_LASER */
