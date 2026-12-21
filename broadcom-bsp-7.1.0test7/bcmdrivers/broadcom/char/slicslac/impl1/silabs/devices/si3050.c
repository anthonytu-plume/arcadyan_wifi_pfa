/****************************************************************************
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
 ****************************************************************************
 *    Description:
 *
 *      This file contains functions related to the control of the
 *      SiLabs Si3050 Data Access Arrangement circuit (DAA).
 *
 ****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <slicslac_private.h>
#include <si3050.h>


#define DAA_DEBUG    0

/* Helper macros */
#define EPT_TO_PDEV(ept)              &devices[endpoints[ept].device].dev.si
#define daaWriteReg(pDev, reg, val)   siWriteRegister(pDev, 0, GET_REG_ADDR(reg), (val) & GET_RESV_MASK(reg))
#define daaReadReg(pDev, reg)         siReadRegister(pDev, 0, GET_REG_ADDR(reg))


/* ---- Private Function Prototypes -------------------------- */
static void daaWriteField(struct si_slic_device_drv* pDev, unsigned short reg, unsigned char field, unsigned char val);
static unsigned char daaReadField(struct si_slic_device_drv* pDev, unsigned short reg, unsigned char field);
#if DAA_DEBUG
static void DaaDumpRegisters(struct si_slic_device_drv* pDev);
#endif


/****************************************************************************
 * FUNCTION:   daaSi3050Init
 *
 * PURPOSE:    Initialize and open the Si3050 DAA
 *
 * PARAMETERS: pDev      - pointer to the Si3050 DAA info structure
 *
 * RETURNS:    0 on success, -1 otherwise.
 *
 ***************************************************************************/
int daaSi3050Init(struct si_slic_device_drv* pDev)
{
   const SI3050_LOCALE *pLocaleData = NULL;
   unsigned char lineDevType;
   unsigned int i = 0;
   unsigned int counter = 0;

   /* Reset the chip's internal registers. Wait for the bit to get set to 0 again automatically */
   daaWriteReg(pDev, REG_CONTROL1, FIELD_SR);
   msleep(10);

   while(daaReadReg( pDev, REG_CONTROL1 ) && counter < MAX_RESET_WAIT_PERIOD)
   {
      counter++;
      msleep(10);
   }
   if(counter >= MAX_RESET_WAIT_PERIOD)
   {
      SSLOG_ERR("%s: Error while resetting device.\n", __FUNCTION__);
      return -1;
   }


   /* Setup the PCM/SPI mode & timing */
   switch(pDev->daaChannel[0].pcmMode)
   {
      case SI_PCM_LINEAR: pDev->daaChannel[0].devPcmMode = SI3050_LINEAR; break;
      case SI_PCM_ULAW:   pDev->daaChannel[0].devPcmMode = SI3050_ULAW;   break;
      case SI_PCM_ALAW:   pDev->daaChannel[0].devPcmMode = SI3050_ALAW;   break;
      default:
         SSLOG_ERR("%s: Invalid pcm mode 0x%X\n", __FUNCTION__, pDev->daaChannel[0].pcmMode);
         return -1;
   }
   /* Instead of timeslots, the 3050 uses the offset of PCM clock cycles from
    * the framesync. Since we at this point have timeslot values in 16-bit
    * timeslot ids, we need to multiply by 16 to get to the right offset. In
    * addition, we need to account for the 1 cycle delay after the framesync.
    */
   daaWriteReg( pDev, REG_PCMTRANSSTARTLOW, pDev->daaChannel[0].txTimeSlot * 16 + 1 );
   daaWriteReg( pDev, REG_PCMRECVSTARTLOW,  pDev->daaChannel[0].rxTimeSlot * 16 + 1 );
   daaWriteReg( pDev, REG_PCMSPIMODE,       pDev->daaChannel[0].devPcmMode );

   /* Write Register 6 (00h) -- Normal operation for the line side device
    * activates the ISOCap. Wait before ISOCap link acquires lock */
   daaWriteField( pDev, REG_DAACONTROL2, FIELD_PDL, 0 );
   msleep(10);

   counter = 0;
   while(!daaReadField( pDev, REG_LINEDEVSTAT, FIELD_FDT ) && counter < MAX_LOCK_WAIT_PERIOD)
   {
      counter++;
      msleep(10);
   }
   if(counter == MAX_LOCK_WAIT_PERIOD)
   {
      SSLOG_ERR("%s: ISOCAP lock failed.\n", __FUNCTION__);
   }
   else
   {
      SSLOG_DEBUG("%s: ISOCAP locked after %d\n", __FUNCTION__, counter);
   }

   /* Other needed control setup for FXO interface.  */
   daaWriteField( pDev, REG_DCTERMCONTROL, FIELD_DCV, 3 );
   daaWriteField( pDev, REG_CONTROL2, FIELD_RDI, 1 );
   daaWriteReg( pDev, REG_RINGVAL2, REG_RINGVAL2_DEFAULT );
   daaWriteField( pDev, REG_IRQMASK, FIELD_RDTM, 1 );

   /* Set needed locale information */
   pLocaleData = si3050_locales[pDev->locale];
   for(i = 0; i < ARRAY_SIZE(si3050_locales[pDev->locale]) && pLocaleData[i].reg; i++)
   {
      daaWriteField( pDev, pLocaleData[i].reg, pLocaleData[i].field, pLocaleData[i].val );
   }

   /* Read system/line side device revision */
   lineDevType = daaReadField( pDev, REG_SYSDEVREV, FIELD_LSID );
   SSLOG_INFO("%s: Si3050 SLAC Initialised, Line side device = Si%s (0x%x)\n",
         __FUNCTION__,
         (lineDevType == LSID_SI3018) ? "3018" :
         (lineDevType == LSID_SI3019) ? "3019" : "Unknown",
         lineDevType);
   SSLOG_DEBUG("System dev rev: 0x%x, Line dev rev: 0x%x\n", 
         daaReadField( pDev, REG_SYSDEVREV, FIELD_REVA ),
         daaReadField( pDev, REG_LINEDEVREV, FIELD_REVB ));
   SSLOG_DEBUG("Line dev status: FDT:0x%x, LCS: 0x%x\n",
         daaReadField( pDev, REG_LINEDEVSTAT, FIELD_FDT ),
         daaReadField( pDev, REG_LINEDEVSTAT, FIELD_LSC ));
   SSLOG_DEBUG("DAA initialized with country code %d\n", pDev->locale);

   /* Reset all interrupts on start to prevent false positive. */
   daaWriteReg( pDev, REG_IRQSOURCE, 0 );

#if DAA_DEBUG
   DaaDumpRegisters(pDev);
#endif

   SSLOG_INFO("%s: DAA Device Init completed.\n", __FUNCTION__);
   return 0;
}


/****************************************************************************
 * FUNCTION:   daaSi3050IsOffhook
 *
 * PURPOSE:    Determine if a channel is on or off hook
 *
 * PARAMETERS: ept_id - endpoint id of device
 *
 * RETURNS:    1 if offhook, 0 if onhook
 *
 ***************************************************************************/
int daaSi3050IsOffhook(unsigned int ept_id)
{
   unsigned char loopCurrent = 0;

   loopCurrent = daaReadReg(EPT_TO_PDEV(ept_id), REG_LINEDEVSTAT) & FIELD_LSC;
   if(loopCurrent == OFFHLCMAX)
   {
      /* loop current > 127 mA--overload may exist */
      SSLOG_WARNING("%s: loop current > 127 mA -- overload may exist\n", __FUNCTION__);
   }

   return (loopCurrent >= OFFHLCMIN);
}

/****************************************************************************
 * FUNCTION:   daaSi3050IsRingActive
 *
 * PURPOSE:    Determine if a channel's ring signal is active
 *
 * PARAMETERS: ept_id - endpoint id of device
 *
 * RETURNS:    1 if ring active, 0 otherwise
 *
 ***************************************************************************/
int daaSi3050IsRingActive(unsigned int ept_id)
{
   unsigned char rdt, rdtp, rdtn;

   /* We are using the second method available on the Si3050/Si3019 to detect
    * ring, this method requires validation of the RDTP, RDTN, RDT and RDTI
    * bits. */
   rdt  = daaReadField( EPT_TO_PDEV(ept_id), REG_DAACONTROL1, FIELD_RDT );
   rdtp = daaReadField( EPT_TO_PDEV(ept_id), REG_DAACONTROL1, FIELD_RDTP );
   rdtn = daaReadField( EPT_TO_PDEV(ept_id), REG_DAACONTROL1, FIELD_RDTN );

   return (rdt && (rdtp || rdtn));
}

/****************************************************************************
 * FUNCTION:   daaSi3050GetLoopCurrent
 *
 * PURPOSE:    Determine the state of a channel's loop current
 *
 * PARAMETERS: ept_id - endpoint id
 *
 * RETURNS:    DAA_LOOP_OPEN if there is no loop current detected
 *             DAA_LOOP_CLOSED if loop current is detected
 *
 * NOTE:       No polarity reversal detection is implemented
 *
 ***************************************************************************/
enum ss_daa_loop daaSi3050GetLoopCurrent(unsigned int ept_id)
{
   unsigned char loopCurrent = daaReadReg( EPT_TO_PDEV(ept_id), REG_LINEDEVSTAT ) & FIELD_LSC;

   if(loopCurrent < OFFHLCMIN)
   {
      return DAA_LOOP_OPEN;
   }
   if(loopCurrent == OFFHLCMAX)
   {
      /* loop current > 127 mA--overload may exist */
      SSLOG_WARNING("%s: loop current > 127 mA--overload may exist\n", __FUNCTION__);
   }

   return DAA_LOOP_CLOSED;
}


/*****************************************************************************
 *
 * FUNCTION:   daaSi3050ModeControl
 *
 * PURPOSE:    Sets the DAA into one of the defined modes
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             mode    - mode to switch into
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
void daaSi3050ModeControl(unsigned int ept_id, unsigned int mode)
{
   switch(mode)
   {
      /* Put device into on-hook - release line */
      case DAA_MODE_ONHOOK:
      {
         SSLOG_DEBUG("%s: Going OnHook\n", __FUNCTION__);
         daaWriteField(EPT_TO_PDEV(ept_id), REG_DAACONTROL1, FIELD_OH, 0);
      }
      /* Pass through so that it will be ready to detect CLID RX for next incoming call */

      /*  Caller ID receive mode, enable onhook data reception  */
      case DAA_MODE_ONHOOK_DATA:
      {
         SSLOG_DEBUG("%s: Enable on-hook Caller ID receive.\n", __FUNCTION__);
         daaWriteField(EPT_TO_PDEV(ept_id), REG_DAACONTROL1, FIELD_ONHM, 1);
      }
      break;

      /* Put device into off-hook - seize line */
      case DAA_MODE_OFFHOOK:
      {
         SSLOG_DEBUG("%s: Going OffHook\n", __FUNCTION__);
         daaWriteField(EPT_TO_PDEV(ept_id), REG_DAACONTROL1, FIELD_OH, 1);
      }
      break;

      /* Enable ring validation mode */
      case DAA_MODE_RING_VALID_ON:
      {
         SSLOG_DEBUG("%s: Enable ring validation\n", __FUNCTION__);
         daaWriteField(EPT_TO_PDEV(ept_id), REG_RINGVAL3, FIELD_RNGV, 1);
      }
      break;

      /* Disables ring validation mode */
      case DAA_MODE_RING_VALID_OFF:
      {
         SSLOG_DEBUG("%s: Disable ring validation\n", __FUNCTION__);
         daaWriteField(EPT_TO_PDEV(ept_id), REG_RINGVAL3, FIELD_RNGV, 0);
      }
      break;

      default:
         SSLOG_ERR("%s: unrecognized DAA mode %d\n", __FUNCTION__, mode);
         break;
   }
}

/************************************************************************
 *
 * FUNCTION:   daaWriteField
 *
 * PURPOSE:    Write a field of a register to the DAA
 *
 * PARAMETERS: pDev - pointer to device struct
 *             reg  - LSB is reg address byte, MSB is reserved bitmask
 *
 * RETURNS:    Nothing.
 *
 ***********************************************************************/
static void daaWriteField(struct si_slic_device_drv* pDev, unsigned short reg, unsigned char field, unsigned char val)
{
    unsigned char temp = field;
    if(!field)
    {
       SSLOG_ERR("%s: attempt to write invalid field to reg 0x%X\n", __FUNCTION__, reg);
       return;
    }

    /* Move val from LSB to correct bit position */
    while(!(temp & 0x01))
    {
       temp >>= 1;
       val <<= 1;
    }
    val &= field; /* Make sure val fits in the field mask */

    daaWriteReg(pDev, reg, ((daaReadReg(pDev, reg) & ~field) | val) );
}

/************************************************************************
 *
 * FUNCTION:   daaReadField
 *
 * PURPOSE:    Read a field of a register from the DAA
 *
 * PARAMETERS: pDev - pointer to device struct
 *             reg  - LSB is reg address byte, MSB is reserved bitmask
 *             field - field bitmask
 *
 * RETURNS:    value in field, in LSB
 *
 ***********************************************************************/
static unsigned char daaReadField(struct si_slic_device_drv* pDev, unsigned short reg, unsigned char field)
{
    unsigned char val = daaReadReg(pDev, reg) & field;
    if(!field)
    {
       SSLOG_ERR("%s: attempt to read invalid field from reg 0x%X\n", __FUNCTION__, reg);
       return 0;
    }

    /* shift to LSB */
    while(!(field & 0x01))
    {
       field >>= 1;
       val >>= 1;
    }

    return val;
}

#if DAA_DEBUG
/************************************************************************
 *
 * FUNCTION:   DaaDumpRegisters
 *
 * PURPOSE:    Dumps the registers of the DAA
 *
 * PARAMETERS: pDev - pointer to device struct
 *
 * RETURNS:    Nothing.
 *
 ***********************************************************************/
static void DaaDumpRegisters(struct si_slic_device_drv* pDev)
{
#define GET_REG_PARMS(reg)    GET_REG_ADDR(reg), daaReadReg(pDev, reg), GET_RESV_MASK(reg)
   SSLOG_DEBUG("Si3050 Registers Values\n");
   SSLOG_DEBUG("\tReg 0x%x. Control 1  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_CONTROL1));
   SSLOG_DEBUG("\tReg 0x%x. Control 2  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_CONTROL2));
   SSLOG_DEBUG("\tReg 0x%x. Int Mask   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_IRQMASK));
   SSLOG_DEBUG("\tReg 0x%x. Int Source - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_IRQSOURCE));
   SSLOG_DEBUG("\tReg 0x%x. DAA Ctrl 1 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_DAACONTROL1));
   SSLOG_DEBUG("\tReg 0x%x. DAA Ctrl 2 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_DAACONTROL2));
   SSLOG_DEBUG("\tReg 0x%x. Smp Rate   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_SAMPRATE));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x08));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x09));
   SSLOG_DEBUG("\tReg 0x%x. DAA Ctrl 3 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_DAACONTROL3));
   SSLOG_DEBUG("\tReg 0x%x. S/LSD Rev  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_SYSDEVREV));
   SSLOG_DEBUG("\tReg 0x%x. LSD Status - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_LINEDEVSTAT));
   SSLOG_DEBUG("\tReg 0x%x. LSD Rev    - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_LINEDEVREV));
   SSLOG_DEBUG("\tReg 0x%x. DAA Ctrl 4 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_DAACONTROL4));
   SSLOG_DEBUG("\tReg 0x%x. T/R Gain 1 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_TXRXGAIN1));
   SSLOG_DEBUG("\tReg 0x%x. Int Ctrl 1 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_INTERNAT1));
   SSLOG_DEBUG("\tReg 0x%x. Int Ctrl 2 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_INTERNAT2));
   SSLOG_DEBUG("\tReg 0x%x. Int Ctrl 3 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_INTERNAT3));
   SSLOG_DEBUG("\tReg 0x%x. Int Ctrl 4 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_INTERNAT4));
   SSLOG_DEBUG("\tReg 0x%x. CP Rx Atte - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_CALLPROGRESSRXATT));
   SSLOG_DEBUG("\tReg 0x%x. CP Tx Atte - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_CALLPROGRESSTXATT));
   SSLOG_DEBUG("\tReg 0x%x. Rg Ctrl 1  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_RINGVAL1));
   SSLOG_DEBUG("\tReg 0x%x. Rg Ctrl 2  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_RINGVAL2));
   SSLOG_DEBUG("\tReg 0x%x. Rg Ctrl 3  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_RINGVAL3));
   SSLOG_DEBUG("\tReg 0x%x. Res Calib  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_RESCALIBRATION));
   SSLOG_DEBUG("\tReg 0x%x. DC Ctrl    - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_DCTERMCONTROL));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x1B));
   SSLOG_DEBUG("\tReg 0x%x. Loop Sta   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_LOOPCURRENTSTATUS));
   SSLOG_DEBUG("\tReg 0x%x. Line V Sta - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_LINEVOLTAGESTATUS));
   SSLOG_DEBUG("\tReg 0x%x. AC Ctrl    - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_ACTERMCONTROL));
   SSLOG_DEBUG("\tReg 0x%x. DAA Ctrl 5 - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_DAACONTROL5));
   SSLOG_DEBUG("\tReg 0x%x. Gd Sta Ctl - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_GROUNDSTARTCONTROL));
   SSLOG_DEBUG("\tReg 0x%x. PCM/SPI Md - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PCMSPIMODE));
   SSLOG_DEBUG("\tReg 0x%x. PCM T St L - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PCMTRANSSTARTLOW));
   SSLOG_DEBUG("\tReg 0x%x. PCM T St H - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PCMTRANSSTARTHIGH));
   SSLOG_DEBUG("\tReg 0x%x. PCM R St L - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PCMRECVSTARTLOW));
   SSLOG_DEBUG("\tReg 0x%x. PCM R St H - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PCMRECVSTARTHIGH));
   SSLOG_DEBUG("\tReg 0x%x. T Gain 2   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_TXGAIN2));
   SSLOG_DEBUG("\tReg 0x%x. R Gain 2   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_RXGAIN2));
   SSLOG_DEBUG("\tReg 0x%x. T Gain 3   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_TXGAIN3));
   SSLOG_DEBUG("\tReg 0x%x. R Gain 3   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_RXGAIN3));
   SSLOG_DEBUG("\tReg 0x%x. GCI Ctrl   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_GCICONTROL));
   SSLOG_DEBUG("\tReg 0x%x. LV T Int   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_LCVTH));
   SSLOG_DEBUG("\tReg 0x%x. LV T IntC  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_LCVTHCONTROL));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 1  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID1));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 2  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID2));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 3  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID3));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 4  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID4));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 5  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID5));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 6  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID6));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 7  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID7));
   SSLOG_DEBUG("\tReg 0x%x. Prg Hyb 8  - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_PROGHYBRID8));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x35));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x36));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x37));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x38));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x39));
   SSLOG_DEBUG("\tReg 0x%x. Reserved   - 0x%x (Res 0x%x)\n", GET_REG_PARMS(0x3A));
   SSLOG_DEBUG("\tReg 0x%x. SQC        - 0x%x (Res 0x%x)\n", GET_REG_PARMS(REG_SPARKQUENCHING));
}
#endif /* DAA_DEBUG */
