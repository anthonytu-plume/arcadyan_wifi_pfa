/******************************************************************************
 * <:label-3PIP:2015:NONE:sip
 * 
 * :>
 *****************************************************************************/
//==============================================================================
//==============================================================================
//
//   Copyright(c) 2010 Media5 Corporation ("Media5")
//
//  NOTICE:
//   This document contains information that is confidential and proprietary to
//   Media5.
//
//   Media5 reserves all rights to this document as well as to the Intellectual
//   Property of the document and the technology and know-how that it includes
//   and represents.
//
//   This publication cannot be reproduced, neither in whole nor in part, in any
//   form whatsoever without prior written approval by Media5.
//
//   Media5 reserves the right to revise this publication and make changes at
//   any time and without the obligation to notify any person and/or entity of
//   such revisions and/or changes.
//
//==============================================================================
//==============================================================================
#ifndef MXG_CSDPFMTPISAC_H
//M5T_INTERNAL_USE_BEGIN
#define MXG_CSDPFMTPISAC_H
//M5T_INTERNAL_USE_END

//==============================================================================
//====  INCLUDES + FORWARD DECLARATIONS  =======================================
//==============================================================================

//-- M5T Global definitions
#ifndef MXG_MXCONFIG_H
#include "Config/MxConfig.h"
#endif

#ifndef MXG_SDPPARSERCFG_H
#include "Config/SdpParserCfg.h" // MXD_SDP_ENABLE_ISAC_FMTP_ATTRIBUTE
#endif

#ifdef MXD_SDP_ENABLE_ISAC_FMTP_ATTRIBUTE

#ifndef MXG_CSDPFIELDATTRIBUTEFMTP_H
#include "SdpParser/CSdpFieldAttributeFmtp.h"
#endif

MX_NAMESPACE_START(MXD_GNS)

//-- Forward Declarations

//==============================================================================
//====  CONSTANTS + DEFINES  ===================================================
//==============================================================================

//==============================================================================
//====  NEW TYPE DEFINITIONS  ==================================================
//==============================================================================

//==============================================================================
//== Class: CSdpFmtpIsac
//==============================================================================
//<GROUP TID_PACKAGE_SDPPARSER_CLASSES>
//
// Description:
//   This class is the implementation of an iSAC payload format for the
//   iSAC GIPS codec. It is used to parse the fmtp attribute in SDP.
//
//   The format of this fmtp attribute is based on the format of
//   CSdpFieldAttributeFmtp, but it is more specific in its
//   format-specific-parameters.
//
//  Optional parameters handled by this class (From draft-legrand-rtp-isac-02):
//  <PRE>
//      - ibitrate
//      - maxrate
//  </PRE>
//
// Location:
//   SdpParser/CSdpFmtpIsac.h
//
// See Also:
//   CSdpFieldAttributeFmtp
//
//==============================================================================
class CSdpFmtpIsac: public CSdpFieldAttributeFmtp
{
//-- Friend Declarations

//-- New types within class namespace
public:
protected:
private:

//-- Published Interface
public:
    //-- << Constructors / Destructors / Operators >>

    // Summary:
    //  Default Constructor.
    CSdpFmtpIsac(IN EFmtpType eFmtpType);

    // Summary:
    //  Destructor.
    virtual ~CSdpFmtpIsac();

    // Summary:
    //  Copy Constructor.
    CSdpFmtpIsac(IN const CSdpFmtpIsac& rSrc);

    // Summary:
    //  Assignment Operator.
    CSdpFmtpIsac& operator=(IN const CSdpFmtpIsac& rSrc);

    // Summary:
    //  Returns the initial bitrate to maintain using the iSAC codec.
    unsigned int GetInitialBitrate() const;
    
    // Summary:
    //  Sets the initial bitrate to maintain using the iSAC codec.
    void SetInitialBitrate(IN unsigned int uInitialBitrate);
    
    // Summary:
    //  Returns the maximum bitrate that MUST NOT be exceeded.
    unsigned int GetMaximumBitrate() const;
    
    // Summary:
    //  Sets the maximum bitrate that MUST NOT be exceeded.
    void SetMaximumBitrate(IN unsigned int uMaximumBitrate);
    
    //-- << CSdpFieldAttributeFmtp >>

    // Summary:
    //  Serializes the Fmtp field value in a string and returns its value.
    //  Also used by Serialize to add the format-specific-parameters to the
    //  blob.
    virtual const char* GetValue() const;

    //-- << CSdpParser >>

    // Summary:
    //  Parses the data. Can return any type of EParserResult.
    virtual EParserResult Parse(INOUT const char*& rpszStartPosition,
                                OUT mxt_result& rres);

    // Summary:
    //  Validates and checks the validity of the parsed data.
    virtual bool Validate();

    // Summary:
    //  Resets the data in the parser.
    virtual void Reset();

    // Summary:
    //  Generates a copy of the current object.
    virtual GO CSdpFieldAttributeFmtp* GenerateCopy() const;


//-- Hidden Methods
protected:
private:
    // Summary:
    //  Gets the corresponding rendering size from the string.
    unsigned int GetParameterTypeFromStr(IN const char* pszParameterType);

//-- Hidden Data Members
protected:
private:
    
    // The initial target bitrate to maintain when using the iSAC codec.
    unsigned int m_uInitialBitrate;
    
    // The maximum bitrate that MUST not be exceeded.
    unsigned int m_uMaximumBitrate;
};


//==============================================================================
//====  INLINE METHODS  ========================================================
//==============================================================================

//==============================================================================
//
//   GenerateCopy
//
//==============================================================================
//
//  Returns:
//      A copy of the current object. Ownership is given.
//
//  Description:
//      Generates a copy of the current object.
//
//==============================================================================
inline GO CSdpFieldAttributeFmtp* CSdpFmtpIsac::GenerateCopy() const
{
    return MX_NEW(CSdpFmtpIsac)(*this);
}

//==============================================================================
//
//   GetInitialBitrate
//
//==============================================================================
//
//  Returns:
//      The initial bitrate to use when setting up the voice channel.
//
//  Description:
//      Returns the initial bitrate to use when setting up the voice channel.
//
//==============================================================================
inline unsigned int CSdpFmtpIsac::GetInitialBitrate() const
{
    return m_uInitialBitrate;
}

//==============================================================================
//
//   SetInitialBitrate
//
//==============================================================================
//
//  Parameters:
//   uInitialBitrate:
//      The initial bitrate.
//
//  Returns:
//      The initial bitrate to use when setting up the voice channel.
//
//  Description:
//      Returns the initial bitrate to use when setting up the voice channel.
//
//==============================================================================
inline void CSdpFmtpIsac::SetInitialBitrate(IN unsigned int uInitialBitrate)
{
    m_uInitialBitrate = uInitialBitrate;
}

//==============================================================================
//
//   GetMaximumBitrate
//
//==============================================================================
//
//  Parameters:
//   uMaximumBitrate:
//      The maximum bitrate.
//
//  Returns:
//      The maximum bitrate that MUST NOT be exceeded on the voice
//      channel.
//
//  Description:
//      Returns the maximum bitrate that MUST NOT be exceeded on the voice
//      channel.
//
//==============================================================================
inline unsigned int CSdpFmtpIsac::GetMaximumBitrate() const
{
    return m_uMaximumBitrate;
}

//==============================================================================
//
//   SetMaximumBitrate
//
//==============================================================================
//
//  Parameters:
//   uMaximumBitrate:
//      The maximum bitrate.
//
//  Returns:
//      The maximum bitrate that MUST NOT be exceeded on the voice
//      channel.
//
//  Description:
//      Returns the maximum bitrate that MUST NOT be exceeded on the voice
//      channel.
//
//==============================================================================
inline void CSdpFmtpIsac::SetMaximumBitrate(IN unsigned int uMaximumBitrate)
{
    m_uMaximumBitrate = uMaximumBitrate;
}

MX_NAMESPACE_END(MXD_GNS)
#endif //-- #ifdef MXD_SDP_ENABLE_ISAC_FMTP_ATTRIBUTE
#endif //-- #ifndef MXG_CSDPFMTPISAC_H
