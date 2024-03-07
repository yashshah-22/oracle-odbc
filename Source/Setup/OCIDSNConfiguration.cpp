//==================================================================================================
///  @file OCIDSNConfiguration.cpp
///
///  Implementation of the class OCIDSNConfiguration.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
//==================================================================================================

#include "OCIDSNConfiguration.h"

#include "DSProductHelper.h"
#include "NumberConverter.h"
#include "SimbaSettingReaderConstants.h"
#include <odbcinst.h>
#include "DSIConnection.h"

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;
using namespace Simba::DSI;

// Statics =========================================================================================
namespace
{
    static DSExcludedSettings InitExcludedSettings()
    {
        DSExcludedSettings settings;

        return settings;
    }

    static DSExcludedSettings s_excludeSettings = InitExcludedSettings();
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDSNConfiguration::OCIDSNConfiguration(
    const simba_wstring& in_driverDescription,
    ILogger* in_logger,
    ConfigType in_configType,
    bool in_enableOptionalSettings /* = true */) :
    DSDSNConfiguration(
        in_driverDescription,
        in_logger,
        in_configType,
        in_enableOptionalSettings,
        &s_excludeSettings)
{
    GetLog()->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "OCIDSNConfiguration");

    UWORD configMode;
    m_isUserDSN = (FALSE != SQLGetConfigMode(&configMode)) && (ODBC_USER_DSN == configMode);

    INFO_LOG(GetLog(), LOG_NAMESPACE, "OCIDSNConfiguration", "OCIDSNConfiguration",
        "Configuration mode: %s",
        m_isUserDSN ? "User DSN" : "System DSN or Both");
}

////////////////////////////////////////////////////////////////////////////////////////////////////
std::vector<ConfigurationPair> OCIDSNConfiguration::GetDefaultDriverProperties()
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIDSNConfiguration", "GetDefaultDriverProperties");

    std::vector<ConfigurationPair> defaultProperties;

    defaultProperties.push_back(ConfigurationPair(
        MEM_LIMIT_KEY,
        NumberConverter::ConvertUInt32ToWString(DEFAULT_MEM_LIMIT)));

    defaultProperties.push_back(ConfigurationPair(
        QUERY_TIMEOUT_KEY,
        NumberConverter::ConvertUInt32ToWString(DISABLE_CONNECTION_LEVEL_QUERY_TIMEOUT)));

    return defaultProperties;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::ClearAttribute(const simba_wstring& in_attributeKey)
{
    ConfigurationMap::iterator it = m_configuration.find(in_attributeKey);
    if (m_configuration.end() != it)
    {
        it->second.Clear();
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetAttribute(const simba_wstring& in_attributeKey) const
{
    GET_VALUE(in_attributeKey);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OCIDSNConfiguration::GetConnectionString() const
{
    const simba_wstring EQUALS("=");
    const simba_wstring COLON(":");
    const simba_wstring SEMICOLON(";");
    simba_wstring connString(
        "DRIVER" + EQUALS + Simba::DriverSupport::DSProductHelper::GetDriverName() + SEMICOLON);

    for (ConfigurationMap::const_iterator it = m_configuration.begin(); it != m_configuration.end(); it++)
    {
        std::pair<simba_wstring, simba_wstring> setting = *it;

        if (!setting.second.IsNull() && !setting.second.IsEmpty())
        {
            connString += setting.first + EQUALS + setting.second + SEMICOLON;
        }
    }

    return connString;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetAttribute(
    const simba_wstring& in_attributeKey,
    const simba_wstring& in_attributeValue)
{
    m_updatedConfigMap[in_attributeKey] = in_attributeValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::ClearMap()
{
    m_updatedConfigMap.clear();
}


////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetAttributeCheckbox(
    const simba_wstring& in_attributeKey,
    bool in_attributeValue)
{
    if (in_attributeValue)
    {
        m_updatedConfigMap[in_attributeKey] = "1";
    }
    else
    {
        m_updatedConfigMap[in_attributeKey] = "0";;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::UpdateConfigurationMap()
{
    // Copy settings not set via configuration dialog
    // Copy them only if they are not empty.
    // Because DSN Name will be empty when we add a new DSN.
    if (!m_configuration[DSN_CONFIG_KEY_DSN].IsNull() || !m_configuration[DSN_CONFIG_KEY_DSN].IsEmpty())
    {
        m_updatedConfigMap[DSN_CONFIG_KEY_DSN] = m_configuration[DSN_CONFIG_KEY_DSN];
    }

    if (!m_configuration[DSN_CONFIG_KEY_DRIVER].IsNull() || !m_configuration[DSN_CONFIG_KEY_DRIVER].IsEmpty())
    {
        m_updatedConfigMap[DSN_CONFIG_KEY_DRIVER] = m_configuration[DSN_CONFIG_KEY_DRIVER];
    }

    // Copy Logging properties
    std::initializer_list<simba_wstring> properties{
        SETTING_LOGFILESIZE,
        SETTING_LOGLEVEL,
        SETTING_LOGPATH,
        SETTING_LOGFILECOUNT,
        DSI_CONN_LOCALE };

    for (const simba_wstring& prop : properties)
    {
        auto iter = m_configuration.find(prop);
        if ((m_configuration.end() != iter) && !iter->second.IsEmpty())
        {
            m_updatedConfigMap[prop] = iter->second;
        }
    }

    // Replace old dialog settings in configuration map with new dialog settings
    m_configuration = m_updatedConfigMap;
}