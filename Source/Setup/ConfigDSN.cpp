//==================================================================================================
///  @file ConfigDSN.cpp
///
///  Implementation of ConfigDSN
///
///  Copyright (C) 2013-2015 Simba Technologies Incorporated.
//==================================================================================================

#include "ConfigDSN.h"
#include "DSConfigDSN.h"
#include "OCIDSNConfiguration.h"
#include "OCIMainDialog.h"

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;

//==================================================================================================
/// @brief Create the DSN configuration object for the data source.
///
/// @param in_driverDescription     Driver description. This is the entry of the driver in
///                                 'ODBCINST/ODBC Drivers'.
/// @param in_configType            The way the configuration will be used.
/// @param in_logger                The logger to use for this object. (NOT OWN)
//==================================================================================================
DSDSNConfiguration* Simba::DriverSupport::CreateDSNConfiguration(
    const simba_wstring& in_driverDescription,
    ILogger* in_logger,
    ConfigType in_configType)
{
    assert(in_logger);
    return new OCIDSNConfiguration(in_driverDescription, in_logger, in_configType);
}

//==================================================================================================
/// @brief Pops up the main driver configuration dialog.
///
/// @param in_parentWindow      The handle to the dialog that created in_dialog.
/// @param in_configSettings    The settings modified by the dialog.
///
/// @return Returns true if the user OKed the dialog; false, if they cancelled it.
//==================================================================================================
bool Simba::DriverSupport::ShowMainDialog(
    HWND in_parentWindow,
    DSDSNConfiguration* in_configSettings)
{
    assert(in_configSettings);
    return OCIMainDialog::Show(in_parentWindow, *static_cast<OCIDSNConfiguration*>(in_configSettings));
}
