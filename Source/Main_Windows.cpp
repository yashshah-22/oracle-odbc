// =================================================================================================
///  @file Main_Windows.cpp
///
///  Implementation of the DllMain() and DSIDriverFactory() for Windows platforms.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "DSIDriverFactory.h"

#include "OCIDriver.h"
#include "ConfigSettings.h"
#include "MainDialog.h"
#include "SimbaSettingReader.h"

#include <odbcinst.h>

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
    return new OCIDriver();
}

//==================================================================================================
/// @brief Parse the specified string into a configuration map.
///
/// @param in_attributes        A list of attributes in the form of key-value pairs. The pairs will
///                             take the form of <key>=<value> with \ used as the delimiter.
///                             An example would be "DSN=sample\0UID=Simba\0PWD=Simba\0\0".
/// @param in_delimiter         The key/value delimiter.
///
/// @return The specified string parsed into a map of the key/value pairs. (OWN)
//==================================================================================================
template <typename CHAR_TYPE>
ConfigurationMap* ParseAttributes(const CHAR_TYPE* in_attributes, CHAR_TYPE in_delimiter)
{
    AutoPtr<ConfigurationMap> attributeMap(new ConfigurationMap());

    while (*in_attributes)
    {
        std::basic_string<CHAR_TYPE> keyValPair(in_attributes);

        // Split this pair into a key and value.
        simba_size_t entrySeparator = keyValPair.find(in_delimiter);

        std::basic_string<CHAR_TYPE> key;
        std::basic_string<CHAR_TYPE> value;

        if (std::basic_string<CHAR_TYPE>::npos != entrySeparator)
        {
            key = keyValPair.substr(0, entrySeparator);
            value = keyValPair.substr(entrySeparator + 1);
        }

        if ((0 != key.length()) && (0 != value.length()))
        {
            attributeMap->insert(std::make_pair(key, value));
        }

        // Advanced to the next pair. (+1 to skip the NUL-terminator)
        in_attributes += keyValPair.length()+1;
    }

    return attributeMap.Detach();
}

//==================================================================================================
/// @brief Adds, modifies, or deletes data sources from the system information. This is done through
/// a dialog which will prompt for user interaction.
///
/// @param in_parentWindow      The parent window handle.
/// @param in_requestType       Contains the type of request, one of the following:
///                                 ODBC_ADD_DSN
///                                 ODBC_CONFIG_DSN
///                                 ODBC_REMOVE_DSN
///                                 ODBC_ADD_SYS_DSN
///                                 ODBC_CONFIG_SYS_DSN
///                                 ODBC_REMOVE_SYS_DSN
///                                 ODBC_REMOVE_DEFAULT_DSN
/// @param in_configurationMap  The configuration map, after parsing keys.
///
/// @return TRUE if the function succeeds; FALSE otherwise.
//==================================================================================================
BOOL ConfigDSNInternal(
    HWND in_parentWindow,
    WORD in_requestType,
    ConfigurationMap& in_configurationMap)
{
    BOOL isSuccessful = false;

    switch (in_requestType)
    {
        case ODBC_REMOVE_DSN:
        case ODBC_REMOVE_SYS_DSN:
        {
            // Take the same action if removing either a User or System DSN.
            simba_string dsn(in_configurationMap[SETTING_DSN].GetAsPlatformString());
            isSuccessful = SQLRemoveDSNFromIni(dsn.c_str());

            break;
        }

        case ODBC_ADD_DSN:
        case ODBC_ADD_SYS_DSN:
        {                
            try
            {
                // Create the main dialog.
                MainDialog mainDialog;

                // Create the settings modified by the dialog.
                ConfigSettings configSettings;
                configSettings.UpdateConfiguration(in_configurationMap);
                configSettings.ReadConfigurationDriver();

                mainDialog.Show(in_parentWindow, s_oracleOCIModuleId, configSettings, false);
                mainDialog.Dispose(in_parentWindow);
            }
            catch (...)
            {
                ; // Do nothing, allow following code to cleanup.
            }

            break;
        }

        case ODBC_CONFIG_DSN:
        case ODBC_CONFIG_SYS_DSN:
        {
            try
            {
                // Create the main dialog.
                MainDialog mainDialog;

                // Create the settings modified by the dialog.
                ConfigSettings configSettings;
                configSettings.UpdateConfiguration(in_configurationMap);
                configSettings.ReadConfigurationDSN();

                mainDialog.Show(in_parentWindow, s_oracleOCIModuleId, configSettings, true);
                mainDialog.Dispose(in_parentWindow);
            }
            catch (...)
            {
                ; // Do nothing, allow following code to cleanup.
            }

            break;
        }
    }

    return isSuccessful;
}

//==================================================================================================
/// @brief Adds, modifies, or deletes data sources from the system information. This is done through
/// a dialog which will prompt for user interaction.
///
/// @param in_parentWindow      The parent window handle.
/// @param in_requestType       Contains the type of request, one of the following:
///                                 ODBC_ADD_DSN
///                                 ODBC_CONFIG_DSN
///                                 ODBC_REMOVE_DSN
///                                 ODBC_ADD_SYS_DSN
///                                 ODBC_CONFIG_SYS_DSN
///                                 ODBC_REMOVE_SYS_DSN
///                                 ODBC_REMOVE_DEFAULT_DSN
/// @param in_driverDescription The driver description (usually the name of the DBMS) presented to
///                             the user instead of the physical driver name.
/// @param in_attributes        A list of attributes in the form of key-value pairs. The pairs will
///                             take the form of <key>=<value> with \ used as the delimiter.
///                             An example would be "DSN=sample\0UID=Simba\0PWD=Simba\0\0".
///
/// @return TRUE if the function succeeds; FALSE otherwise.
//==================================================================================================
BOOL INSTAPI ConfigDSN(
    HWND in_parentWindow,
    WORD in_requestType,
    LPCSTR in_driverDescription,
    LPCSTR in_attributes)
{
    // Parse the attribute string into a map of attributes.
    AutoPtr<ConfigurationMap> configurationMap(ParseAttributes(in_attributes, '='));

    // Add the driver to the attributes.
    configurationMap->insert(std::make_pair(SETTING_DRIVER, simba_wstring(in_driverDescription)));

    return ConfigDSNInternal(in_parentWindow, in_requestType, *configurationMap);
}

//==================================================================================================
/// @brief Adds, modifies, or deletes data sources from the system information. This is done through
/// a dialog which will prompt for user interaction.
///
/// @param in_parentWindow      The parent window handle.
/// @param in_requestType       Contains the type of request, one of the following:
///                                 ODBC_ADD_DSN
///                                 ODBC_CONFIG_DSN
///                                 ODBC_REMOVE_DSN
///                                 ODBC_ADD_SYS_DSN
///                                 ODBC_CONFIG_SYS_DSN
///                                 ODBC_REMOVE_SYS_DSN
///                                 ODBC_REMOVE_DEFAULT_DSN
/// @param in_driverDescription The driver description (usually the name of the DBMS) presented to
///                             the user instead of the physical driver name.
/// @param in_attributes        A list of attributes in the form of key-value pairs. The pairs will
///                             take the form of <key>=<value> with \ used as the delimiter.
///                             An example would be "DSN=sample\0UID=Simba\0PWD=Simba\0\0".
///
/// @return TRUE if the function succeeds; FALSE otherwise.
//==================================================================================================
BOOL INSTAPI ConfigDSNW(
    HWND in_parentWindow,
    WORD in_requestType,
    LPCWSTR in_driverDescription,
    LPCWSTR in_attributes)
{
    // Parse the attribute string into a map of attributes.
    AutoPtr<ConfigurationMap> configurationMap(ParseAttributes(in_attributes, L'='));

    // Add the driver to the attributes.
    configurationMap->insert(std::make_pair(SETTING_DRIVER, simba_wstring(in_driverDescription)));

    return ConfigDSNInternal(in_parentWindow, in_requestType, *configurationMap);
}
