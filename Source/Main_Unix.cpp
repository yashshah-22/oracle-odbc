// =================================================================================================
///  @file Main_Unix.cpp
///
///  Implementation of the DSIDriverFactory() for Unix platforms.
///
///  Copyright: Copyright (C) 2012 Simba Technologies Incorporated.
// =================================================================================================

#include "DSIDriverFactory.h"
#include "OCIDriver.h"
#include "SimbaSettingReader.h"

#include <unistd.h>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

//==================================================================================================
/// @brief DSIDriver factory implementation.
///
/// @param out_instanceID   Handle to the DSIDriver instance.   
///
/// @return New instance of the DSIDriver.
//==================================================================================================
IDriver* Simba::DSI::DSIDriverFactory(simba_handle& out_instanceID)
{
    out_instanceID = getpid();
    
    SimbaSettingReader::SetConfigurationBranding(L"simba.oracleodbc.ini");

    return new OCIDriver();
}
