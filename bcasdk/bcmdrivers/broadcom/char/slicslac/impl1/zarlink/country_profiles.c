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
 ****************************************************************************/

#include <bcm_country.h>
#include <vp_profile.h>
#include <country_gains.h>
#include <slicslac_zarlink.h>

#define __UNUSED__   __attribute((unused))

/* The WinSlac coefficients are generated in vp_profile.c for each country. The
 * following macros generate arrays indexed by country id for quick access. */
#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##_Profile_Dlp,
static const short int gFXSProfilesDlp[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##_Profile_Tx_Gain,
static const short int gFXSProfilesTxGain[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##Profile,
static const VpProfileDataType *gFXSProfiles[VRG_COUNTRY_MAX] __UNUSED__ =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##Profile_RF14,
static const VpProfileDataType *gFXSProfilesRF14[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_WB##country##Profile,
static const VpProfileDataType *gFXSWBProfiles[VRG_COUNTRY_MAX] __UNUSED__ =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_WB##country##Profile_RF14,
static const VpProfileDataType *gFXSWBProfilesRF14[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##RingProfile,
static const VpProfileDataType *gFXSRingProfiles[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##RingProfile_886,
static const VpProfileDataType *gFXSRingProfiles_886[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##RingProfile_887,
static const VpProfileDataType *gFXSRingProfiles_887[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##Profile_890,
static const VpProfileDataType *gFXSProfiles_890[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_WB##country##Profile_890,
static const VpProfileDataType *gFXSWBProfiles_890[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##RingProfile_890,
static const VpProfileDataType *gFXSRingProfiles_890[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXS_##country##RingProfile_890HV,
static const VpProfileDataType *gFXSRingProfiles_890HV[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXO_##country##Profile,
static const VpProfileDataType *gFXOProfiles[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXO_DIALING_##country##_Profile,
static const VpProfileDataType *gFXODialProfiles[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXO_##country##Profile_890,
static const VpProfileDataType *gFXOProfiles_890[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};

#undef  COUNTRY_ARCHIVE_MAKE_NAME
#define COUNTRY_ARCHIVE_MAKE_NAME( country ) FXO_DIALING_##country##_Profile_890,
static const VpProfileDataType *gFXODialProfiles_890[VRG_COUNTRY_MAX] =
{
   #include <countryArchive.h>
};



/****************************************************************************
 * FUNCTION:   zarlinkFxsGetLocale
 *
 * PURPOSE:    This function gets the WinSLAC profile for the
 *             selected country.
 *
 * PARAMETERS: country - the country to select.
 *
 * RETURNS:    Pointer to the correct profile data.
 *
 ***************************************************************************/
VpProfileDataType* zarlinkFxsGetLocale(VpDeviceType deviceType, VRG_COUNTRY country, VpOptionCodecType codec)
{
   /* Wideband */
   if(codec == VP_OPTION_WIDEBAND)
   {
      if(deviceType == VP_DEV_880_SERIES || deviceType == VP_DEV_886_SERIES || deviceType == VP_DEV_887_SERIES)
      {
         /* Assume always using ZARLINK_RF14 protocol */
         return (VpProfileDataType *)gFXSWBProfilesRF14[country];
      }
      else if(deviceType == VP_DEV_890_SERIES)
      {
         return (VpProfileDataType *)gFXSWBProfiles_890[country];
      }
   }
   /* Narrowband */
   else
   {
      if(deviceType == VP_DEV_880_SERIES || deviceType == VP_DEV_886_SERIES || deviceType == VP_DEV_887_SERIES)
      {
         /* Assume always using ZARLINK_RF14 protocol */
         return (VpProfileDataType *)gFXSProfilesRF14[country];
      }
      else if(deviceType == VP_DEV_890_SERIES)
      {
         return (VpProfileDataType *)gFXSProfiles_890[country];
      }
   }

   return NULL;
}

/****************************************************************************
 * FUNCTION:   zarlinkFxsGetRingLocale
 *
 * PURPOSE:    This function gets the Ring tone profile for the
 *             selected country.
 *
 * PARAMETERS: country - the country to select.
 *
 * RETURNS:    Pointer to the correct profile data.
 *
 ***************************************************************************/
VpProfileDataType* zarlinkFxsGetRingLocale(VpDeviceType deviceType, VpDevCtxType* pDevCtx, VRG_COUNTRY country)
{
   if(deviceType == VP_DEV_880_SERIES)
   {
      return (VpProfileDataType *)gFXSRingProfiles[country];
   }
   else if(deviceType == VP_DEV_886_SERIES)
   {
      return (VpProfileDataType *)gFXSRingProfiles_886[country];
   }
   else if(deviceType == VP_DEV_887_SERIES)
   {
      return (VpProfileDataType *)gFXSRingProfiles_887[country];
   }
   else if(deviceType == VP_DEV_890_SERIES)
   {
      VpDeviceInfoType  deviceInfo;

      deviceInfo.pLineCtx = VP_NULL;
      deviceInfo.pDevCtx = pDevCtx;
      VpGetDeviceInfo(&deviceInfo);

      /* VP890_DEV_PCN_89136 || VP890_DEV_PCN_89336 */
      if(deviceInfo.productCode == 0x4 || deviceInfo.productCode == 0x5)
      {
         return (VpProfileDataType *)gFXSRingProfiles_890HV[country];
      }
      else
      {
         return (VpProfileDataType *)gFXSRingProfiles_890[country];
      }
   }

   return NULL;
}

/****************************************************************************
 * FUNCTION:   zarlinkDaaGetLocale
 *
 * PURPOSE:    This function gets the WinSLAC profile for the
 *             selected country.
 *
 * PARAMETERS: country - the country to select.
 *             pFXOProfiles - pointer to FXO Profile structure
 *
 * RETURNS:    Pointer to the correct profile data.
 *
 ***************************************************************************/
VpProfileDataType* zarlinkDaaGetLocale(VpDeviceType deviceType, VRG_COUNTRY country)
{
   if(deviceType == VP_DEV_880_SERIES || deviceType == VP_DEV_886_SERIES)
   {
      return (VpProfileDataType *)gFXOProfiles[country];
   }
   else if(deviceType == VP_DEV_890_SERIES)
   {
      return (VpProfileDataType *)gFXOProfiles_890[country];
   }

   return NULL;
}

/****************************************************************************
 * FUNCTION:   zarlinkDaaGetDialLocale
 *
 * PURPOSE:    This function gets the WinSLAC profile for the
 *             selected country.
 *
 * PARAMETERS: country - the country to select.
 *             pFXOProfiles - pointer to FXO Profile structure
 *
 * RETURNS:    Pointer to the correct profile data.
 *
 ***************************************************************************/
VpProfileDataType* zarlinkDaaGetDialLocale(VpDeviceType deviceType, VRG_COUNTRY country)
{
   if(deviceType == VP_DEV_880_SERIES || deviceType == VP_DEV_886_SERIES)
   {
      return (VpProfileDataType *)gFXODialProfiles[country];
   }
   else if(deviceType == VP_DEV_890_SERIES)
   {
      return (VpProfileDataType *)gFXODialProfiles_890[country];
   }

   return NULL;
}

/****************************************************************************
 * FUNCTION:   zarlinkSlicGetDlp
 *
 * PURPOSE:    This function gets the DLP for the selected country.
 *
 * PARAMETERS: country - the country to select.
 *
 * RETURNS:    Dlp value
 *
 ***************************************************************************/
short int zarlinkSlicGetDlp(VRG_COUNTRY country)
{
   return gFXSProfilesDlp[country];
}

/****************************************************************************
 * FUNCTION:   zarlinkSlicGetTxGain
 *
 * PURPOSE:    This function gets the TX gain for the selected country.
 *
 * PARAMETERS: country - the country to select.
 *
 * RETURNS:    TX gain
 *
 ***************************************************************************/
short int zarlinkSlicGetTxGain(VRG_COUNTRY country)
{
   return gFXSProfilesTxGain[country];
}

