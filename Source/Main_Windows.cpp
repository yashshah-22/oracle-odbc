// =================================================================================================
///  @file Main_Windows.cpp
///
///  Implementation of the DllMain() and DSIDriverFactory() for Windows platforms.
///
///  Copyright (C) 2008-2020 Simba Technologies Incorporated.
// =================================================================================================

#include "DSIDriverFactory.h"

#include "OCIDriver.h"
#include "OracleODBCUtils.h"
#include "SimbaSettingReader.h"

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;
using namespace Simba::DSI;

#ifdef SERVER_TARGET
namespace
{
    static simba_handle s_moduleId = 0;
}
#endif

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
#ifdef SERVER_TARGET
        s_moduleId = reinterpret_cast<simba_handle>(in_module);
#else
        DSProductHelper::SetModuleId(reinterpret_cast<simba_handle>(in_module));
#endif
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
#ifdef SERVER_TARGET
    // MAINTENANCE NOTE:
    // DllMain isn't called for server configuration, so set the instance ID here.
    DSProductHelper::SetModuleId(s_moduleId);
    out_instanceID = s_moduleId;;
#else
    out_instanceID = DSProductHelper::GetModuleId();
#endif
    OracleODBCUtils::SetProductInfo();
    SimbaSettingReader::SetConfigurationBranding(OracleODBCUtils::GetConfigBranding());
#ifdef SERVERTARGET
    Simba::Server::SetServiceName(_T("SimbaOracleService"), _T("SimbaOracleService"));
#endif

    return new OCIDriver();
}
