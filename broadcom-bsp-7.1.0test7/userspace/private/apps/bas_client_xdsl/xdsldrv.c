/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#include "xdsldrv.h"
#include "xdsl_misc.h"

static char *GetAnnexTypeStr(int annexType)
{
	char *res = "";
	
	switch(annexType) {
		case kAdslTypeAnnexA:
			res ="Annex A";
			break;
		case kAdslTypeAnnexB:
			res ="Annex B";
			break;
		case kAdslTypeAnnexC:
			res ="Annex C";
			break;
		case kAdslTypeSADSL:
			res ="Annex SADSL";
			break;
		case kAdslTypeAnnexI:
			res ="Annex I";
			break;
		case kAdslTypeAnnexAB:
			res ="Annex AB";
			break;
		case kAdslTypeAnnexL:
			res ="Annex L";
			break;
	}
	
	return res;
}

char * GetModulationStr(int modType)
{
   switch (modType)
   {
   case kAdslModGdmt:
      return "G.DMT";
   case kAdslModT1413:
      return "T1.413";
   case kAdslModGlite:
      return "G.lite";
   case kAdslModAnnexI:
      return "AnnexI";
   case kAdslModAdsl2:
      return "ADSL2";
   case kAdslModAdsl2p:
      return "ADSL2+";
   case kAdslModReAdsl2:
      return "RE-ADSL2";
   case kVdslModVdsl2:
      return "VDSL2";
   case kXdslModGfast:
      return "G.fast";
#ifdef CONFIG_MGFAST_SUPPORT
   case kXdslModMgfast:
      return "Mgfast";
#endif
   default:
      return "Unknown";
   }
}

char * GetModulationStr2(int modType, int xdslType)
{
   static char annexMStr[] = "AnnexM EU-  ";
   BcmRet bcmRet;
   
#ifdef CONFIG_VDSL_SUPPORTED
    if(kVdslModVdsl2 == modType)
        return GetAnnexTypeStr(xdslType >> kXdslModeAnnexShift);
#endif

   if (xdslType & kAdsl2ModeAnnexMask)
   {
      adslVersionInfo adslVer;
      int mVal = 32 + (((xdslType & kAdsl2ModeAnnexMask) - 1) << 2);
      bcmRet = xdslCtl_GetVersion(0, &adslVer);
      if( bcmRet == BCMRET_SUCCESS)
         annexMStr[5] = (kAdslTypeAnnexB == adslVer.phyType) ? 'J': 'M';
      annexMStr[sizeof(annexMStr)-3] = '0' + mVal/10;
      annexMStr[sizeof(annexMStr)-2] = '0' + mVal%10;
      return annexMStr;
   }
   else
      return GetAnnexTypeStr(xdslType >> kXdslModeAnnexShift);
}

#ifdef CONFIG_VDSL_SUPPORTED
char * GetSelectedProfileStr(unsigned int vdsl2Profile)
{
	char *res = "Unknown";
	
	switch(vdsl2Profile) {
		case kVdslProfile8a:
			res = "Profile 8a";
			break;
		case kVdslProfile8b:
			res = "Profile 8b";
			break;
		case kVdslProfile8c:
			res = "Profile 8c";
			break;
		case kVdslProfile8d:
			res = "Profile 8d";
			break;
		case kVdslProfile12a:
			res = "Profile 12a";
			break;
		case kVdslProfile12b:
			res = "Profile 12b";
			break;
		case kVdslProfile17a:
			res = "Profile 17a";
			break;
		case kVdslProfile30a:
			res = "Profile 30a";
			break;
#ifdef CONFIG_VDSLBRCMPRIV1_SUPPORT
		case kVdslProfile35b:
			res = "Profile 35b";
			break;
#ifdef CONFIG_VDSLBRCMPRIV2_SUPPORT
		case kVdslProfileBrcmPriv2:
			res = "Profile BrcmPriv2";
			break;
#endif
#endif
#ifdef SUPPORT_DSL_GFAST
		case kGfastProfile106a:
			res = "Profile Gfast 106a";
			break;
		case kGfastProfile212a:
			res = "Profile Gfast 212a";
			break;
		case kGfastProfile106b:
			res = "Profile Gfast 106b";
			break;
		case kGfastProfile106c:
			res = "Profile Gfast 106c";
			break;
		case kGfastProfile212c:
			res = "Profile Gfast 212c";
			break;
#ifdef CONFIG_MGFAST_SUPPORT
		case kMgfastProfileP424a:
			res = "Profile Mgfast P424A";
			break;
		case kMgfastProfileP424d:
			res = "Profile Mgfast P424D";
			break;
		case kMgfastProfileQ424c:
			res = "Profile Mgfast Q424C";
			break;
		case kMgfastProfileQ424d:
			res = "Profile Mgfast Q424D";
			break;
		case kMgfastProfileP424amp:
			res = "Profile Mgfast P424AMP";
			break;
		case kMgfastProfileP424dmp:
			res = "Profile Mgfast P424DMP";
			break;
		case kMgfastProfileQ424cmp:
			res = "Profile Mgfast Q424CMP";
			break;
		case kMgfastProfileQ424dmp:
			res = "Profile Mgfast Q424DMP";
			break;
#endif
#endif
	}
	return res;
} // end of char * GetSelectedProfileStr(unsigned int vdsl2Profile)
#endif // end of #ifdef CONFIG_VDSL_SUPPORTED

char *GetConnectionTypeStr(unsigned char tmType)
{
	return ( kXdslDataPtm == tmType ) ? "PTM":
			((kXdslDataAtm == tmType) || (kXdslDataNitro == tmType)) ? "ATM":
			(kXdslDataRaw == tmType) ? "RAW": "Inactive";
}

unsigned int GetActiveVectoringState(unsigned int lineId, int modType)
{
	char vectState = 0;
	if (kVdslModVdsl2 == modType){
		long len = sizeof(vectState);;
		char oidStr[] = { kOidAdslPrivate, kOIdAdslPrivGetVectState };
		if (BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), &vectState, &len) )
			vectState = 0;
	}
	return vectState;
}

char * GetVendorIdStr_(char *id, char* buf, unsigned int bufsz)
{
    unsigned short version=((unsigned char)id[6]<<8)+(unsigned char)id[7];
    snprintf(buf, bufsz ,"%c%c%c%c:0x%04x",id[2],id[3],id[4],id[5],version);
    return buf; 
}

void PrintAFEIDLDToBuf(unsigned int id, char * buf, unsigned int bufsz)
{
	const char* tmpConstStr;

	txtbuf_t tb;
	TBInit(&tb, false, false, bufsz, 0, buf);
	
	switch(AFE_LD_MASK & id) {
	case AFE_LD_ISIL1556_BITMAP:tmpConstStr="ISIL1556";break;
	case AFE_LD_6301_BITMAP:tmpConstStr="6301";break;
	case AFE_LD_6302_BITMAP:tmpConstStr="6302";break;
		//case AFE_LD_MicroSemiLE87281_BITMAP:tmpConstStr="MicroSemiLE87281";break;
	case AFE_LD_6303_BITMAP:
		//if ( ((AFE_CHIP_MASK & id)==AFE_CHIP_GFAST0_BITMAP) || ((AFE_CHIP_MASK & id)==AFE_CHIP_GFCH0_BITMAP) )
		//	tmpConstStr="MicroSemiLE87281";
		//else
			tmpConstStr="6303";
		break;
	case AFE_LD_6304_BITMAP:tmpConstStr="6304";break;
	case AFE_LD_6305_BITMAP:tmpConstStr="6305";break;
	default:tmpConstStr = "unknown";break;
	}
	tb.concatf(&tb, "%s (rev.%d)", tmpConstStr, ((AFE_LD_REV_MASK&id)>>AFE_LD_REV_SHIFT));
}

static const char* PrintAFEIdFERevCombo(unsigned int id)
{
	static const char* retval = "";

	unsigned int fevRev = (AFE_FE_REV_MASK&id)>>AFE_FE_REV_SHIFT;
	switch(AFE_LD_MASK & id) {
	case AFE_LD_6302_BITMAP:
		switch(fevRev) {
		case AFE_FE_REV_6302_REV1: retval="1"; break;
		case AFE_FE_REV_6302_REV_7_2_21: retval="7.2.21"; break;
		case AFE_FE_REV_6302_REV_7_2_1: retval="7.2.1"; break;
		case AFE_FE_REV_6302_REV_7_2: retval="7.2"; break;
		case AFE_FE_REV_6302_REV_7_2_UR2: retval="7.2 UR2"; break;
		case AFE_FE_REV_6302_REV_7_2_2: retval="7.2.2"; break;
		case AFE_FE_REV_6302_REV_7_2_30: retval="7.2.30"; break;
		case AFE_FE_REV_ISIL_6302_REV_12_40: retval="A.12.40"; break;
		default: break;
		}
		break;
	case AFE_LD_6303_BITMAP:
		switch(fevRev) {
		case AFE_FE_REV_6303_REV_12_3_60: retval="A.12.3.60"; break;
		case AFE_FE_REV_6303_REV_12_3_50: retval="A.12.3.50"; break;
		case AFE_FE_REV_6303_REV_12_3_80: retval="A.12.3.80"; break;
		case AFE_FE_REV_6303_REV_12_3_85: retval="A.12.3.85"; break;
		case AFE_FE_REV_6303_REV_12_3_82: retval="A.12.3.80"; break;
		case AFE_FE_REV_6303_REV_12_3_72: retval="A.12.3.70"; break;
		case AFE_FE_REV_6303_REV_12_3_30: retval="A.12.3.30"; break;
		default: break;
		}
		break;
	case AFE_LD_6304_BITMAP:
		switch(fevRev) {
		case AFE_FE_REV_6304_REV_12_4_60_1: retval="A.12.4.60.1"; break;
		case AFE_FE_REV_6304_REV_12_4_45: retval="A.12.4.45"; break;
		case AFE_FE_REV_6304_REV_12_4_60_2: retval="A.12.4.60.2"; break;
		case AFE_FE_REV_6304_REV_12_4_80: retval="A.12.4.80"; break;
		default: break;
		}
		break;
	case AFE_LD_6305_BITMAP:
		switch(fevRev) {
		case AFE_FE_REV_6305_REV_12_5_60_1: retval="A.12.5.60.1"; break;
		case AFE_FE_REV_6305_REV_12_5_60_2: retval="A.12.5.60.2"; break;
		case AFE_FE_REV_6305_REV_12_5_80: retval="A.12.5.80"; break;
		default: break;
		}
		break;
	default:break;
	}
	
	return retval;
}

static const char* PrintAFEIdFERevADSL(unsigned int id)
{
	static const char* retval = "";

	unsigned int fevRev = (AFE_FE_REV_MASK&id)>>AFE_FE_REV_SHIFT;
	switch(AFE_LD_MASK & id) {
	case AFE_LD_6301_BITMAP:
		switch(fevRev) {
		case AFE_FE_REV_6301_REV_5_1_1: retval = "5.1.1"; break;
		case AFE_FE_REV_6301_REV_5_1_2: retval = "5.1.2"; break;
		case AFE_FE_REV_6301_REV_5_1_3: retval = "5.1.3"; break;
		case AFE_FE_REV_6301_REV_5_1_4: retval = "5.1.4"; break;
		default: break;
		}
		break;
	case AFE_LD_6302_BITMAP:
		switch(fevRev) {
		case AFE_FE_REV_6302_REV_5_2_1: retval = "5.2.1"; break;
		case AFE_FE_REV_6302_REV_5_2_2: retval = "5.2.2"; break;
		case AFE_FE_REV_6302_REV_5_2_3: retval = "5.2.3"; break;
		default: break;
		}
		break;
	default:break;
	}
	
	return retval;
}

static const char* PrintAFEIdFERevVDSL(unsigned int id)
{
	static const char* retval = "";

	switch((AFE_FE_REV_MASK&id)>>AFE_FE_REV_SHIFT) {
	case AFE_FE_REV_ISIL_REV1:retval="1";break;
	case AFE_FE_REV_ISIL_REV_12_21:retval="12.21";break;
	default:break;
	}
	
	return retval;
}

void PrintAFEIDVerboseToBuf(unsigned int id, char * buf, unsigned int bufsz)
{
	const char* tmpConstStr;
	const char* tmpConstStr2;

	txtbuf_t tb;
	TBInit(&tb, false, false, bufsz, 0, buf);
	
	switch(AFE_CHIP_MASK & id) {
	case AFE_CHIP_INT_BITMAP:tmpConstStr="Internal";break;
	case AFE_CHIP_6505_BITMAP:tmpConstStr="6506";break;
	case AFE_CHIP_6306_BITMAP:tmpConstStr="6306";break;
	case AFE_CHIP_CH0_BITMAP:tmpConstStr="CH0";break;
	case AFE_CHIP_CH1_BITMAP:tmpConstStr="CH1";break;
		//case AFE_CHIP_RNC_BITMAP:tmpConstStr="RNC";break;
		//case AFE_CHIP_GFAST_BITMAP:tmpConstStr="G.fast";break;
	case AFE_CHIP_GFAST0_BITMAP:tmpConstStr="G.fast CH0";break;
	case AFE_CHIP_GFAST1_BITMAP:tmpConstStr="G.fast CH1";break;
	case AFE_CHIP_GFCH0_BITMAP:tmpConstStr="G.fast/VDSL CH0";break;
	case AFE_CHIP_GFCH1_BITMAP:tmpConstStr="G.fast/VDSL CH1";break;
	default:tmpConstStr = "unknown";break;
	}
	//tb.concatf(&tb, "afeChip: %s (rev.%d);", tmpConstStr, ((AFE_CHIP_REV_MASK & id)>>AFE_CHIP_REV_SHIFT) );
	tb.concatf(&tb, "%s (rev.%d);", tmpConstStr, ((AFE_CHIP_REV_MASK & id)>>AFE_CHIP_REV_SHIFT) );

	switch(AFE_LD_MASK & id) {
	case AFE_LD_ISIL1556_BITMAP:tmpConstStr="ISIL1556";break;
	case AFE_LD_6301_BITMAP:tmpConstStr="6301";break;
	case AFE_LD_6302_BITMAP:tmpConstStr="6302";break;
		//case AFE_LD_MicroSemiLE87281_BITMAP:tmpConstStr="MicroSemiLE87281";break;
	case AFE_LD_6303_BITMAP:
		//if ( ((AFE_CHIP_MASK & id)==AFE_CHIP_GFAST0_BITMAP) || ((AFE_CHIP_MASK & id)==AFE_CHIP_GFCH0_BITMAP) )
		//	tmpConstStr="MicroSemiLE87281";
		//else
			tmpConstStr="6303";
		break;
	case AFE_LD_6304_BITMAP:tmpConstStr="6304";break;
	case AFE_LD_6305_BITMAP:tmpConstStr="6305";break;
	default:tmpConstStr = "unknown";break;
	}
	//tb.concatf(&tb, "lineDriverChip: %s (rev.%d);", tmpConstStr, ((AFE_LD_REV_MASK&id)>>AFE_LD_REV_SHIFT));
	tb.concatf(&tb, "%s (rev.%d);", tmpConstStr, ((AFE_LD_REV_MASK&id)>>AFE_LD_REV_SHIFT));

	switch(AFE_FE_ANNEX_MASK & id) {
	case AFE_FE_ANNEXA_BITMAP:tmpConstStr="A";break;
	case AFE_FE_ANNEXB_BITMAP:tmpConstStr="B";break;
	case AFE_FE_ANNEXJ_BITMAP:tmpConstStr="J";break;
	case AFE_FE_ANNEXBJ_BITMAP:tmpConstStr="B/J";break;
	case AFE_FE_ANNEXM_BITMAP:tmpConstStr="M";break;
	case AFE_FE_ANNEXX_BITMAP:tmpConstStr="X";break;
	case AFE_FE_ANNEXC_BITMAP:tmpConstStr="C";break;
	default:tmpConstStr = "unknown";break;
	}
	//tb.concatf(&tb, "Annex: %s\n", tmpConstStr);
	tb.concatf(&tb, "%s;", tmpConstStr);

	tmpConstStr2="";
	switch(AFE_FE_AVMODE_MASK & id) {
	case AFE_FE_AVMODE_COMBO_BITMAP:
		tmpConstStr = "Combo";
		tmpConstStr2 = PrintAFEIdFERevCombo(id);
		break;
	case AFE_FE_AVMODE_ADSL_BITMAP:
		tmpConstStr="ADSL";
		tmpConstStr2 = PrintAFEIdFERevADSL(id);
		break;
	case AFE_FE_AVMODE_VDSL_BITMAP:
		tmpConstStr = "VDSL";
		tmpConstStr2 = PrintAFEIdFERevVDSL(id);
		break;
	default:tmpConstStr = "unknown";break;
	}
	//tb.concatf(&tb, "AV Mode: %s\n", tmpConstStr);
	tb.concatf(&tb, "%s;", tmpConstStr);

	if(tmpConstStr2[0]!='\0')
		//tb.concatf(&tb, "FE Rev: %s\n", tmpConstStr2);
		tb.concatf(&tb, "%s;", tmpConstStr2);
	else
		//tb.concatf(&tb, "FE Rev: %d\n", ((AFE_FE_REV_MASK&id)>>AFE_FE_REV_SHIFT));
		tb.concatf(&tb, "%d;", ((AFE_FE_REV_MASK&id)>>AFE_FE_REV_SHIFT));

	if ( (AFE_COAX_MASK|AFE_FE_RESERVE_MASK) & id ) {
		//tb.concatf(&tb, "Other: ");
		if (AFE_COAX_MASK & id)
			tb.concatf(&tb, "COAX ");
		if (AFE_FE_RESERVE_RNC & id)
			tb.concatf(&tb, "RNC ");
		if (AFE_FE_RESERVE_LD15V & id)
			tb.concatf(&tb, "LD15V");
	}
}

void *GetInventoryObject(int lineId, int objId, char *dst, long dstLen, char *defaultValue)
{
	char  oidStr[] = {kOidAdslPrivate, kOidAdslPrivateGetOemData, 0};
	BcmRet	bcmRet;

	oidStr[2] = objId;
	bcmRet = xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), dst, &dstLen);
	if (BCMRET_SUCCESS != bcmRet)
		dstLen = 0;
	if (0 == dstLen)
		dst = defaultValue;
	return dst;
}
