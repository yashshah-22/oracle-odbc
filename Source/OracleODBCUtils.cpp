// =================================================================================================
///  @file OracleODBCUtils.cpp
///
///  Implementation of the Class OracleODBCUtils
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated
// =================================================================================================

#include "OracleODBCUtils.h"

#include "DSProductHelper.h"

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;

// Internal Variables ==============================================================================
namespace
{
// Critical section for protecting s_isProductInfoInitialized.
const CriticalSection PRODUCT_INFO_CRITICAL_SECTION;
// Indicate whether the product info has been initialized.
bool s_isProductInfoInitialized = false;
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::SetProductInfo()
{
    CriticalSectionLock lock(PRODUCT_INFO_CRITICAL_SECTION);
    if (!s_isProductInfoInitialized)
    {
        DSProductHelper::SetProductInfo(
            L"OracleODBC.did",
            "SimbaOracleODBCDriver.lic",
            "Simba Oracle ODBC Driver",
            VER_PRODUCTVERSION_WSTR,
            "Simba Oracle ODBC Driver");
        s_isProductInfoInitialized = true;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OracleODBCUtils::GetConfigBranding()
{
#if defined(WIN32) || defined(_WIN64)
    return DSProductHelper::GetVendorName() + DS_PATH_SEPARATOR + DSProductHelper::GetDriverName();
#else
    return (DSProductHelper::GetVendorName() + L".oracleodbc.ini").ToLower();
#endif
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::ValidateConnAttr(simba_wstring in_key, simba_wstring in_val)
{
    if (TNS_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {
        ValidateTnsName(in_val);
    }
    else if (HOST_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (PORT_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (SERVICE_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (UID_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (PWD_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (MEM_LIMIT_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (ENABLE_TABLE_TYPE_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else
    {
        OCITHROWGEN1(L"OCIConnectionUnknownProperty", in_key);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::ValidateTnsName(simba_wstring in_tnsName)
{
    //There are conflicts between the syntax rules from Oracle's document and the actual test result
    //Leave syntax validation to Oracle, just check for single-byte character
    simba_string tns = in_tnsName.GetAsUTF8();
    for (int i = 0; i < tns.length(); i++)
    {
        if (tns[i] < 0) //highest bit is 1, multi-byte character
        {
            OCITHROWGEN1(L"OCIConnectionInvalidPropertyOnlySingleByte", TNS_KEY);
        }
    }
}
