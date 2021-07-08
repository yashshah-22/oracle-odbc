//// =================================================================================================
///  @file OCIConnectionDialog.cpp
///
///  DSIConnection Dialog implementation.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIConnectionDialog.h"

#include "OCIDSNConfiguration.h"
#include "OCIMainDialog.h"

using namespace Simba::DSI;
using namespace Simba::OracleOCI;

// Public Static ===================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIConnectionDialog::Prompt(
    DSIConnSettingRequestMap& io_connectionSettings, 
    ILogger* in_logger,
    HWND in_parentWindow, 
    bool in_isRequired)
{
    // Set the appropriate dialog properties.
    OCIMainDialog dialog;
    OCIDSNConfiguration dsnConfig(
        "Oracle Driver",
        in_logger,
        Simba::DriverSupport::CONFIG_CONNECTION,
        in_isRequired);
    dsnConfig.Load(io_connectionSettings);

    // Pop the dialog. False return code indicates the dialog was canceled.
    if (dialog.Show(in_parentWindow, dsnConfig))
    {
        dsnConfig.Save(io_connectionSettings);
        return true;
    }

    return false;
}
