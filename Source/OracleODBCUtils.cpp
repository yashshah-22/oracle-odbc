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
            L"SimbaOracleODBC.did",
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
