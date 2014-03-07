// =================================================================================================
///  @file OracleODBCUtils.cpp
///
///  Implementation of the Class OracleODBCUtils
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated
// =================================================================================================

#include "OracleODBCUtils.h"

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;

namespace
{
// Internal Variables ==============================================================================
// Critical section for protecting s_isProductInfoInitialized.
const CriticalSection PRODUCT_INFO_CRITICAL_SECTION;
// Indicate whether the product info has been initialized.
bool s_isProductInfoInitialized = false;
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::EscapeCharactersInString(
    const std::map<simba_char, simba_string>& in_charToEscapeSequence,
    const std::map<simba_char, simba_string>::const_iterator& in_charToEscapeSequenceEnd,
    const simba_char* in_str,
    simba_size_t in_strLen,
    simba_string& out_escapedStr)
{
    if (0 == in_str)
    {
        return;
    }

    // Try to over allocate to the largest possible size where every character in the string has 
    // to be escaped. 
    out_escapedStr.resize(in_strLen * 2);
    const simba_char* const lastChar = in_str + in_strLen - 1;
    simba_size_t currEscapedStrIdx = 0;
    while (lastChar >= in_str)
    {
        const std::map<simba_char, simba_string>::const_iterator specialChar = 
            in_charToEscapeSequence.find(*in_str);

        if (in_charToEscapeSequenceEnd != specialChar)
        {
            out_escapedStr[currEscapedStrIdx] = specialChar->second[0];
            ++currEscapedStrIdx;
            out_escapedStr[currEscapedStrIdx] = specialChar->second[1];
            ++currEscapedStrIdx;
        }
        else
        {
            out_escapedStr[currEscapedStrIdx] = *in_str;
            ++currEscapedStrIdx;
        }
        ++in_str;
    }

    // Shrink the string buffer to the actual length of the escapded string.
    out_escapedStr.resize(currEscapedStrIdx);
}
    
////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::SetProductInfo()
{
    CriticalSectionLock lock(PRODUCT_INFO_CRITICAL_SECTION);
    if (!s_isProductInfoInitialized)
    {
        Simba::DriverSupport::DSProductHelper::SetProductInfo(
            L"SimbaOracleODBC.did",
            "SimbaOracleODBCDriver.lic",
            "Simba Oracle ODBC Driver",
            VER_PRODUCTVERSION_WSTR,
            "Simba Oracle ODBC Driver");
        s_isProductInfoInitialized = true;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OracleODBCUtils::OracleODBCGetConfigBranding()
{
#if defined(WIN32) || defined(_WIN64)
    return Simba::DriverSupport::DSProductHelper::GetVendorName() + 
        Simba::DriverSupport::DS_PATH_SEPARATOR + 
        Simba::DriverSupport::DSProductHelper::GetDriverName();
#else
    return (Simba::DriverSupport::DSProductHelper::GetVendorName() + L".oracleodbc.ini").ToLower();
#endif
}
