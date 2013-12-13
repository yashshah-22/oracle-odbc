// =================================================================================================
///  @file Main_Windows.cpp
///
///  Implementation of the DllMain() and DSIDriverFactory() for Windows platforms.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "DSIDriverFactory.h"

#include "OCIDriver.h"
#include "SimbaSettingReader.h"

#ifdef SERVERTARGET
#include "SimbaServer.h"
#endif

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

static simba_handle s_oracleOCIModuleId = 0;

//==================================================================================================
/// @brief DLL entry point.
///
/// @param in_module        Handle of the current module.
/// @param in_reasonForCall DllMain called with parameter telling if DLL is loaded into process or 
///                         thread address space.
/// @param in_reserved      Unused.
///
/// @return TRUE if successful, FALSE otherwise.
//==================================================================================================
BOOL APIENTRY DllMain(HINSTANCE in_module, DWORD in_reasonForCall, LPVOID in_reserved)
{
    if (DLL_PROCESS_ATTACH == in_reasonForCall)
    {
        s_oracleOCIModuleId = reinterpret_cast<simba_handle> (in_module);
    }

    return TRUE;
}

//==================================================================================================
/// @brief Creates an instance of IDriver for a driver. 
///
/// The resulting object is made available through DSIDriverSingleton::GetDSIDriver().
///
/// @param out_instanceID   Unique identifier for the IDriver instance.
///
/// @return IDriver instance. (OWN)
//==================================================================================================
IDriver* Simba::DSI::DSIDriverFactory(simba_handle& out_instanceID)
{
    out_instanceID = s_oracleOCIModuleId;

    // Set the branding for this driver.
    SimbaSettingReader::SetConfigurationBranding("Simba\\Simba Oracle ODBC Driver");
#ifdef SERVERTARGET
    Simba::Server::SetServiceName(_T("SimbaOracleService"), _T("SimbaOracleService"));
#endif

    return new OCIDriver();
}
