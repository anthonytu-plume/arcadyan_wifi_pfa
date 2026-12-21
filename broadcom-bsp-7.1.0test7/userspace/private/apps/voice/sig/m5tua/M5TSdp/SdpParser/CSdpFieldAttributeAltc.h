/**********************************************************************************
** <:copyright-BRCM:2018:proprietary:sip
** 
**    Copyright (c) 2018 Broadcom 
**    All Rights Reserved
** 
**  This program is the proprietary software of Broadcom and/or its
**  licensors, and may only be used, duplicated, modified or distributed pursuant
**  to the terms and conditions of a separate, written license agreement executed
**  between you and Broadcom (an "Authorized License").  Except as set forth in
**  an Authorized License, Broadcom grants no license (express or implied), right
**  to use, or waiver of any kind with respect to the Software, and Broadcom
**  expressly reserves all rights in and to the Software and all intellectual
**  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
**  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
**  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
** 
**  Except as expressly set forth in the Authorized License,
** 
**  1. This program, including its structure, sequence and organization,
**     constitutes the valuable trade secrets of Broadcom, and you shall use
**     all reasonable efforts to protect the confidentiality thereof, and to
**     use this information only in connection with your use of Broadcom
**     integrated circuit products.
** 
**  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
**     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
**     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
**     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
**     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
**     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
**     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
**     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
**     PERFORMANCE OF THE SOFTWARE.
** 
**  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
**     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
**     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
**     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
**     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
**     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
**     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
**     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
**     LIMITED REMEDY.
** :>
***********************************************************************************/
#ifndef MXG_CSDPFIELDATTRIBUTEALTC_H
//M5T_INTERNAL_USE_BEGIN
#define MXG_CSDPFIELDATTRIBUTEALTC_H

//==============================================================================
//====  INCLUDES + FORWARD DECLARATIONS  =======================================
//==============================================================================


//-- M5T Global definitions
#ifndef MXG_SDPPARSERCFG_H
#include "Config/SdpParserCfg.h"
#endif


//-- Data Members
#ifndef MXG_CSTRING_H
#include "Cap/CString.h"
#endif


//-- Parameters used by Value


//-- Interface Realized and/or Parent
#ifndef MXG_CSDPPARSER_H
#include "SdpParser/CSdpParser.h"
#endif


MX_NAMESPACE_START(MXD_GNS)


//-- Forward Declarations
class CBlob;
//M5T_INTERNAL_USE_END

//==============================================================================
//====  CONSTANTS + DEFINES  ===================================================
//==============================================================================

//==============================================================================
//====  NEW TYPE DEFINITIONS  ==================================================
//==============================================================================

//==============================================================================
//==  Class: CSdpFieldAttributeAltc
//========================================
//<GROUP TID_PACKAGE_SDPPARSER_CLASSES>
//
// Summary:
//  This class implements an abstraction of the rtcp SDP attribute.
//
// Description:
//  This class is an abstraction of the altc SDP attribute, as described in
//  RFC 6947. This complies to the following ABNF (using rules in RFC 5234):
//
//  The "altc" attribute adheres to the [RFC4566] "attribute" production.
//  The ABNF syntax [RFC5234] of altc is provided below.
//
//      altc-attr = "altc" ":" att-value
//      att-value = altc-num SP addrtype SP connection-address SP port
//                  ["/" rtcp-port]
//      altc-num  = 1*DIGIT
//      rtcp-port = port
//
// Location:
//   SdpParser/CSdpFieldAttributeAltc.h
//
// See also:
//  CSdpParser
//
//==============================================================================
class CSdpFieldAttributeAltc : public CSdpParser
{
//-- Friend Declarations

//-- Published Interface
public:
    //-- << Constructors / Destructors / Operators >>

    // Summary: Default constructor.
    CSdpFieldAttributeAltc();

    // Summary: Destructor.
    virtual ~CSdpFieldAttributeAltc();


    // Summary: Copy Constructor.
    CSdpFieldAttributeAltc(IN const CSdpFieldAttributeAltc& rSrc);


    //-- << CSdpParser >>.
    // Summary:
    //   Assignment operator.
    CSdpFieldAttributeAltc& operator= (IN const CSdpFieldAttributeAltc& rFrom);

    // Summary: Comparison operator.
    bool operator==(IN const CSdpFieldAttributeAltc& rFrom) const;

    // Summary:
    //   Parses all the needed information for this field.
    EParserResult Parse(INOUT const char*& rpszStartPosition,
                        OUT mxt_result& rres);

    // Summary:
    //   Resets the data in the parser.
    virtual void Reset();

    // Summary:
    //   Serializes the data member into the proper rtcp media attribute syntax.
    void Serialize(INOUT CBlob& rBlob) const;

    // Summary:
    //   Validates the parsed data.
    virtual bool Validate();

    //-- << Accessors >>.

    // Summary:
    //   Gets ALTC number
    uint16_t     GetAltcNumber() const;
    // Summary:
    //   Gets the address type ID.
    EAddressType GetAddressTypeId() const;
    // Summary:
    //   Gets the address type string.
    const char*  GetAddressTypeString() const;
    // Summary:
    //   Gets the RTCP port.
    int32_t      GetPort() const;
    // Summary:
    //   Gets the RTCP address.
    const char*  GetAddress() const;

    //-- << Mutators >>.
    // Summary:
    //   Sets the unique ALTC attribute number.
    void SetAltcNumber(IN uint16_t uNumber);
    // Summary:
    //   Sets the address type ID.
    void SetAddressTypeId(IN EAddressType eAddressType);
    // Summary:
    //   Sets the address type string.
    void SetAddressTypeString(IN const char* pszAddressType);
    // Summary:
    //   Sets the ALTC address.
    void SetAddress(IN const char* pszAddress);
    // Summary:
    //   Sets the ALTC port.
    void SetPort(IN uint16_t uPort);

//M5T_INTERNAL_USE_BEGIN
//-- Hidden Methods
protected:
private:
    //-- << Deactivated Constructors / Destructors / Operators >>

    // Summary:
    //   Updates the address type ID and string representation.
    void UpdateAddressTypeIdHelper(IN EAddressType eAddressTypeId);


//-- Hidden Data Members
protected:
private:
    // The ALTC number
    uint16_t     m_nAltcNum;

    // The address type of the alternate address specified by ALTC attribute.
    EAddressType m_eAddressType;

    // The string representation of the address type.
    CString      m_strAddressType;

    // The alternate address specified by ALTC attribute.
    CString      m_strAddress;

    // The port value.
    int32_t      m_nPort;
//M5T_INTERNAL_USE_END
};


//==============================================================================
//====  INLINE METHODS  ========================================================
//==============================================================================

//==============================================================================
//==
//==  GetNetworkTypeId
//==
//==============================================================================
//
//  Returns:
//      The ALTC attribute number
//
//  Description:
//      Returns the unique number of ALTC attribute
//
//==============================================================================
inline uint16_t CSdpFieldAttributeAltc::GetAltcNumber() const
{
    return m_nAltcNum;
}

//==============================================================================
//==
//==  GetAddressTypeId
//==
//==============================================================================
//
//  Returns:
//      The attribute CSdpParser::EAddressType.
//
//  Description:
//      Returns the address type ID.
//
//==============================================================================
inline CSdpParser::EAddressType CSdpFieldAttributeAltc::GetAddressTypeId() const
{
    return m_eAddressType;
}

//==============================================================================
//==
//==  GetAddressTypeString
//==
//==============================================================================
//
//  Returns:
//      The address type string.
//
//  Description:
//      Returns the address type string.
//
//==============================================================================
inline const char* CSdpFieldAttributeAltc::GetAddressTypeString() const
{
    return m_strAddressType.CStr();
}

//==============================================================================
//==
//==  GetAddress
//==
//==============================================================================
//
//  Returns:
//      The rtcp attribute address.
//
//  Description:
//      Returns the rtcp attribute address.
//
//==============================================================================
inline const char* CSdpFieldAttributeAltc::GetAddress() const
{
    return m_strAddress.CStr();
}

//==============================================================================
//==
//==  GetPort
//==
//==============================================================================
//
//  Returns:
//      The rtcp attribute port.
//
//  Description:
//      Returns the rtcp attribute port.
//
//==============================================================================
inline int32_t CSdpFieldAttributeAltc::GetPort() const
{
    return m_nPort;
}

//==============================================================================
//==
//==  SetNetworkTypeId
//==
//==============================================================================
//
//  Parameters:
//      eNetworkType:
//       The ENetworkType to set.
//
//  Description:
//      Sets the network type ID.
//
//==============================================================================
inline void
CSdpFieldAttributeAltc::SetAltcNumber(uint16_t uAltcNum)
{
    m_nAltcNum = uAltcNum;
}

//==============================================================================
//==
//==  SetAddressTypeId
//==
//==============================================================================
//
//  Parameters:
//      eAddressType:
//       The EAddressType to set.
//
//  Description:
//      Sets the address type ID.
//
//==============================================================================
inline void
CSdpFieldAttributeAltc::SetAddressTypeId(IN EAddressType eAddressType)
{
    UpdateAddressTypeIdHelper(eAddressType);
}

//==============================================================================
//==
//==  SetAddressTypeString
//==
//==============================================================================
//
//  Parameters:
//      pszAddressType:
//       The address type string to set.
//
//  Description:
//      Sets the address type string.
//
//==============================================================================
inline void 
CSdpFieldAttributeAltc::SetAddressTypeString(IN const char* pszAddressType)
{
    UpdateAddressTypeIdHelper(GetAddressTypeIdFromStr(pszAddressType));
}

//==============================================================================
//==
//==  SetAddress
//==
//==============================================================================
//
//  Parameters:
//      pszAddress:
//       The address to set.
//
//  Description:
//      Sets the address.
//
//==============================================================================
inline void CSdpFieldAttributeAltc::SetAddress(IN const char* pszAddress)
{
    m_strAddress = pszAddress;
}

//==============================================================================
//==
//==  SetPort
//==
//==============================================================================
//
//  Parameters:
//      uPort:
//       The port to set.
//
//  Description:
//      Sets the port of the rtcp sttribute.
//
//==============================================================================
inline void CSdpFieldAttributeAltc::SetPort(IN uint16_t uPort)
{
    m_nPort = uPort;
}

MX_NAMESPACE_END(MXD_GNS)

#endif //-- #ifndef MXG_CSdpFieldAttributeAltc_H


