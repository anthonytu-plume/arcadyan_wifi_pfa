/****************************************************************************
 *
 * <:copyright-BRCM:2014:proprietary:voice
 * 
 *    Copyright (c) 2014 Broadcom 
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
 *
 ****************************************************************************
 *    Description:
 *
 *      This file contains functions related to the timer interface for
 *      proslic api
 *
 ****************************************************************************/


#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include <bcmspivoice.h>

#include <slicslac_silabs.h>
#include <slicslac_private.h>
#include <si_voice_datatypes.h>

/* Constants */
#define SPI_BRDCST_CMD        0x80
#define SPI_READ_CMD          0x40
#define SPI_WRITE_CMD         0x00
#define SPI_REG_CMD           0x20
#define SPI_RAM_CMD           0x00
#define SPI_CID_MSK           0x1F
/* Indirect register access */
#define RAM_ADDR_HI_MSK       0x0700
#define RAM_ADDR_LO_MSK       0x00FF
#define RAM_ADDR_10_MSK       0x80
#define RAM_ADDR_HI_SHFT      8
#define RAM_DATA_B0_RD_MSK    0xF8
#define RAM_DATA_B0_WR_MSK    0x0000001F
#define RAM_DATA_B1_WR_MSK    0x00001FE0
#define RAM_DATA_B2_WR_MSK    0x001FE000
#define RAM_DATA_B3_WR_MSK    0x1FE00000
#define REG_RAMSTAT           0x04
#define REG_RAM_ADDR_HI       0x05
#define REG_RAM_ADDR_LO       0x0A
#define REG_RAM_DATA_B0       0x06
#define REG_RAM_DATA_B1       0x07
#define REG_RAM_DATA_B2       0x08
#define REG_RAM_DATA_B3       0x09


/* Local Variables */
DEFINE_MUTEX(spiSiMutex);

#define CHANNELS_PER_DEVICE 2

/* Local Functions */
static int  mspi_read(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr);
static void mspi_write(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr, unsigned int data);
static int  mspi_indirect_read(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr);
static void mspi_indirect_write(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr, unsigned int data);
static unsigned int cnum_to_cid_quad(unsigned int channel);


/*****************************************************************************
** FUNCTION:    siReadRegister
**
** PURPOSE:     Reads a single ProSLIC Register location
**
** PARAMETERS: *pDev    - pointer to struct si_slic_device_drv
**              channel - channel for multi channel slics
**              regAddr - address of the control register
**
** RETURNS:     Register data
**
****************************************************************************/
uInt8 siReadRegister(void *pDev, uInt8 channel, uInt8 regAddr)
{
   unsigned int readValue;

   mutex_lock(&spiSiMutex);
   readValue = mspi_read((struct si_slic_device_drv*)pDev, channel, regAddr);
   mutex_unlock(&spiSiMutex);

   return readValue;
}


/*****************************************************************************
** FUNCTION:    siWriteRegister
**
** PURPOSE:     writes a single ProSLIC Register location
**
** PARAMETERS: *pDev    - pointer to struct si_slic_device_drv
**              channel - channel for multi channel slics
**              regAddr - address of the control register
**              data    - Data to write
**
** RETURNS:     0 on success, -1 otherwise
**
****************************************************************************/
int siWriteRegister(void *pDev, uInt8 channel, uInt8 regAddr, uInt8 data)
{
   mutex_lock(&spiSiMutex);
   mspi_write((struct si_slic_device_drv*)pDev, channel, regAddr, data);
   mutex_unlock(&spiSiMutex);
   return 0;
}


/*****************************************************************************
** FUNCTION:    siReadRAM
**
** PURPOSE:     Reads a single ProSLIC RAM location
**
** PARAMETERS: *pDev    - pointer to struct si_slic_device_drv
**              channel - channel for multi channel slics
**              ramAddr - address of the control register
**
** RETURNS:     register data
**
****************************************************************************/
uInt32 siReadRAM(void *pDev, uInt8 channel, uInt16 ramAddr)
{
   int readValue;

   mutex_lock(&spiSiMutex);
   readValue = mspi_indirect_read((struct si_slic_device_drv*)pDev, channel, ramAddr);
   mutex_unlock(&spiSiMutex);

   return readValue;
}

/*
******************************************************************************
** FUNCTION:    siWriteRAM
**
** PURPOSE:     Writes a single ProSLIC RAM location
**
** PARAMETERS: *pDev    - pointer to struct si_slic_device_drv
**              channel - channel for multi channel slics
**              ramAddr - address of the control register
**              data    - data to write to RAM location
**
** RETURNS:     0 on success, -1 otherwise
**
*****************************************************************************
*/
int siWriteRAM(void *pDev, uInt8 channel, uInt16 ramAddr, ramData data)
{
   mutex_lock(&spiSiMutex);
   mspi_indirect_write((struct si_slic_device_drv*)pDev, channel, ramAddr, data);
   mutex_unlock(&spiSiMutex);

   return 0;
}

/*****************************************************************************
** FUNCTION:   mspi_read
**
** PURPOSE:    Read from a memory address via MSPI
**
** PARAMETERS: pDev     - pointer to slic device
**             channel  - channel for multi channel slics
**             addr     - address of the control register
**
** RETURNS:    data     - 8-bit data for the control register
**
****************************************************************************/
static int mspi_read(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr)
{
   unsigned char txBuffer[3] = { 0, 0, 0 };
   unsigned char rxBuffer[3] = { 0, 0, 0 };
   unsigned int  i;

   if( pDev->daisychain )
      channel = pDev->deviceId * CHANNELS_PER_DEVICE + channel;

   txBuffer[0]  = SPI_READ_CMD | SPI_REG_CMD;
   txBuffer[0] |= cnum_to_cid_quad(channel);

   txBuffer[1]  = addr;

   /* Write to the MSPI. Controller does not support one byte mode */
   for(i = 0; i < 3; i++)
   {
      if(bcm_spi_voice_trans(&txBuffer[i], &rxBuffer[i], 0, 1, MSPI_BUS_ID, pDev->mspiDevId))
         SSLOG_ERR("%s: Error while transferring data.\n", __FUNCTION__);
   }

   return rxBuffer[2];
}

/****************************************************************************
** FUNCTION:   mspi_write
**
** PURPOSE:    Write to a memory address via MSPI
**
** PARAMETERS: pDev     - pointer to slic device
**             channel  - channel for multi channel slics
**             addr     - address of the control register
**             data     - 8-bit data to be written
**
** RETURNS:    Nothing
**
****************************************************************************/
static void mspi_write(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr, unsigned int data)
{
   unsigned char txBuffer[3] = {0, 0, 0};
   unsigned char rxBuffer = 0;
   unsigned int  i;

   if( pDev->daisychain )
      channel = pDev->deviceId * CHANNELS_PER_DEVICE + channel;

   txBuffer[0]  = cnum_to_cid_quad(channel);
   txBuffer[0] |= SPI_WRITE_CMD | SPI_REG_CMD;
   if(channel == 0xFF)
   {
      txBuffer[0] |= SPI_BRDCST_CMD;
   }

   /* Place the command/address and data into the lower byte of each txBuffer */
   txBuffer[1] = addr;
   txBuffer[2] = data;

   /* Write to the MSPI. Controller does not support one byte mode */
   for(i = 0; i < 3; i++)
   {
      if(bcm_spi_voice_trans(&txBuffer[i], &rxBuffer, 0, 1, MSPI_BUS_ID, pDev->mspiDevId))
         SSLOG_ERR("%s: Error while transferring data.\n", __FUNCTION__);
   }
}

/****************************************************************************
** FUNCTION:  mspi_indirect_read
**
** PURPOSE:   Reads indirect registers via MSPI
**
** PARAMETERS: pDev     - pointer to slic device
**             channel  - channel for multi channel slics
**             addr     - address of the indirect register
**
** RETURNS:    data     - 16-bit data from the indirect register
**
****************************************************************************/
static int mspi_indirect_read(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr)
{
   unsigned char hi_addr, lo_addr;
   unsigned int  data;

   /* Save high address bits */
   hi_addr = ((addr & RAM_ADDR_HI_MSK) >> 3);   /* grab bits 10:8 and shift them to 7:5 */
   lo_addr = (addr & RAM_ADDR_LO_MSK);

   /* Program RAM_ADDR_HI register and RAM_ADDR_LO register */
   mspi_write(pDev, channel, REG_RAM_ADDR_HI, hi_addr);
   mspi_write(pDev, channel, REG_RAM_ADDR_LO, lo_addr);

   /* Wait for RAMSTAT bit */
   while(mspi_read(pDev, channel, REG_RAMSTAT) & 0x1);

   /* Check RAM_ADDR_HI[10] bit to see if it needs to be cleared. If not, we
    * can save byte transfers by not setting User Access Mode. Note that we can
    * do this here since the actual data has already been retrieved by the SLAC */
   if(hi_addr & RAM_ADDR_10_MSK)
   {
      /* Clear RAM_ADDR_HI [10] bit */
      mspi_write(pDev, channel, REG_RAM_ADDR_HI, ~RAM_ADDR_10_MSK & hi_addr);
   }

   /* Read RAM_DATA_B0 to RAM_DATA_B3 */
   data  = (mspi_read(pDev, channel, REG_RAM_DATA_B0) & RAM_DATA_B0_RD_MSK) >> 3;
   data |= (mspi_read(pDev, channel, REG_RAM_DATA_B1) << 5);
   data |= (mspi_read(pDev, channel, REG_RAM_DATA_B2) << 13);
   data |= (mspi_read(pDev, channel, REG_RAM_DATA_B3) << 21);

   return data;
}

/****************************************************************************
** FUNCTION:  mspi_indirect_write
**
** PURPOSE:   Writes to indirect registers via MSPI
**
** PARAMETERS: pDev     - pointer to slic device
**             channel  - channel for multi channel slics
**             data     - 16-bit data for the indirect register
**             addr     - address of the indirect register
**
** RETURNS:    Nothing
**
****************************************************************************/
static void mspi_indirect_write(struct si_slic_device_drv *pDev, unsigned int channel, unsigned int addr, unsigned int data)
{
   unsigned char hi_addr, lo_addr;

   /* Save high address bits */
   hi_addr = ((addr & RAM_ADDR_HI_MSK) >> 3);   /* grab bits 10:8 and shift them to 7:5 */
   lo_addr = (addr & RAM_ADDR_LO_MSK);

   /* Program RAM_ADDR_HI register */
   mspi_write(pDev, channel, REG_RAM_ADDR_HI, hi_addr);

   /* Write RAM_DATA_B0 through RAM_DATA_B3 */ 
   mspi_write(pDev, channel, REG_RAM_DATA_B0, (unsigned char)((data & RAM_DATA_B0_WR_MSK) << 3)  & 0xFF);
   mspi_write(pDev, channel, REG_RAM_DATA_B1, (unsigned char)((data & RAM_DATA_B1_WR_MSK) >> 5)  & 0xFF);
   mspi_write(pDev, channel, REG_RAM_DATA_B2, (unsigned char)((data & RAM_DATA_B2_WR_MSK) >> 13) & 0xFF);
   mspi_write(pDev, channel, REG_RAM_DATA_B3, (unsigned char)((data & RAM_DATA_B3_WR_MSK) >> 21) & 0xFF);

   /* Program RAM_ADDR_LO register. This comes after data and kicks off the
    * actual write on the SLAC. */
   mspi_write(pDev, channel, REG_RAM_ADDR_LO, lo_addr);

   /* Wait for RAMSTAT bit */
   while(mspi_read(pDev, channel, REG_RAMSTAT) & 0x1);

   /* Check RAM_ADDR_HI[10] bit to see if it needs to be cleared. If not, we
    * can save byte transfers by not setting User Access Mode */
   if(hi_addr & RAM_ADDR_10_MSK)
   {
      /* Clear RAM_ADDR_HI [10] bit */
      mspi_write(pDev, channel, REG_RAM_ADDR_HI, ~RAM_ADDR_10_MSK & hi_addr);
   }
}

static unsigned int cnum_to_cid_quad(unsigned int channel)
{
   unsigned int ret;
   ret  = (channel << 4) & 0x10;
   ret |= (channel << 2) & 0x08;
   ret |= (channel >> 2) & 0x02;
   ret |= (channel >> 4) & 0x01;
   ret |= channel & 0x04;
   return ret;
}
