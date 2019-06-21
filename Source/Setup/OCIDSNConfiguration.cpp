//==================================================================================================
///  @file OCIDSNConfiguration.cpp
///
///  Implementation of the class OCIDSNConfiguration.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
//==================================================================================================

#include "OCIDSNConfiguration.h"

#include "AutoArrayPtr.h"
#include "ConfigurationReader.h"
#include "DSIFileLogger.h"
#include "DSProductHelper.h"
#include "NumberConverter.h"
#include "OCIDialogConsts.h"
#include "OCISetupException.h"
#include "OracleODBCUtils.h"
#include "SimbaSettingReaderConstants.h"
#include "DSEncryptionUtils.h"
#include "DSSetupException.h"
#include <odbcinst.h>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::DriverSupport;
using namespace std;

// Static =========================================================================================
static const simba_wstring DSN_CONFIG_KEY_DSN(L"DSN");
static const simba_wstring DSN_CONFIG_KEY_DRIVER(L"Driver");
#define BYTES_PER_MB 1048576U

// Macros ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Retrieve the specified value from the configurations.
///
/// @param key      The key to look up in the configurations.
////////////////////////////////////////////////////////////////////////////////////////////////////
#define GET_VALUE(key)                                                                             \
{                                                                                                  \
    ConfigurationMap::const_iterator itr = m_configuration.find(key);                              \
    if (itr == m_configuration.end())                                                              \
    {                                                                                              \
        return s_emptyVal;                                                                         \
    }                                                                                              \
    return itr->second;                                                                            \
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Retrieve the specified value from the configurations as a bool
///
/// @param key      The key to look up in the configurations.
////////////////////////////////////////////////////////////////////////////////////////////////////
#define GET_VALUE_BOOL(key)                                                                        \
{                                                                                                  \
    ConfigurationMap::const_iterator itr = m_configuration.find(key);                              \
    if ((itr == m_configuration.end()) || itr->second.IsEmpty())                                   \
{                                                                                              \
    return false;                                                                              \
}                                                                                              \
    wchar_t firstChar = itr->second.CharAt(0);                                                     \
    return (L'f' != firstChar) &&                                                                  \
    (L'F' != firstChar) &&                                                                 \
    (L'0' != firstChar) &&                                                                 \
    (L'n' != firstChar) &&                                                                 \
    (L'N' != firstChar);                                                                   \
}

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Get a driver registry value.
///
/// @param in_key                   The key of the value to get. (NOT OWN)
/// @param in_default               The default value to use if the key isn't present. 
///                                 (NOT OWN)
///
/// @return The value fetched from the driver registry.
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring GetDriverRegistryValue(
    const simba_char* in_key, 
    const simba_char* in_default)
{
    simba_wstring path(L"SOFTWARE\\");
    path += OracleODBCUtils::GetConfigBranding();
    path += L"\\Driver";

    // Load the driver registry value via the Configuration reader.
    SectionConfigMap configMap = DSProductHelper::GetDriverConfigurations();

    SectionConfigMap::iterator itr = configMap.find(in_key);
    if (configMap.end() == itr)
    {
        // Return the default value if the value isn't found.
        return in_default;
    }

    return itr->second.GetWStringValue();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Set a driver value in the registry.
///
/// @param in_key                   The key of the value to set. (NOT OWN)
/// @param in_value                 The value to set in the registry.
////////////////////////////////////////////////////////////////////////////////////////////////////
void SetDriverRegistryValue(const simba_char* in_key, const simba_wstring& in_value)
{
    simba_wstring path(L"SOFTWARE\\");
    path += OracleODBCUtils::GetConfigBranding();
    path += L"\\Driver";
    std::wstring wPath = path.GetAsPlatformWString();

    // Open the registry key.
    HKEY key;
    if (RegCreateKey(HKEY_LOCAL_MACHINE, wPath.c_str(), &key))
    {
        throw OCISetupException(OCISetupException::CFG_DLG_ERROR_REGISTRY_WRITE);
    }

    try
    {
        // Write the value.
        std::wstring setting = simba_wstring(in_key).GetAsPlatformWString();
        std::wstring value = in_value.GetAsPlatformWString();
        DWORD valueLength = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
        if (RegSetValueEx(
                key, 
                setting.c_str(), 
                0, 
                REG_SZ, 
                reinterpret_cast<const BYTE*>(value.c_str()), 
                valueLength))
        {
            throw OCISetupException(OCISetupException::CFG_DLG_ERROR_REGISTRY_WRITE);
        }
    }
    catch (...)
    {
        RegCloseKey(key);
        throw;
    }

    RegCloseKey(key);
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDSNConfiguration::OCIDSNConfiguration(
    const simba_wstring& in_driverDescription,
    ILogger* in_logger) : 
        m_driver(in_driverDescription),
        m_logger(in_logger),
        m_configType(CT_NEW_DSN)
{
    assert(m_logger);
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "OCIDSNConfiguration");
}

////////////////////////////////////////////////////////////////////////////////////////////////////
ConfigType OCIDSNConfiguration::GetConfigType() const
{
    return m_configType;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetDescription() const
{
    GET_VALUE(DESC_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetDriver() const
{
    return m_driver;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetDSN() const
{
    GET_VALUE(DSN_CONFIG_KEY_DSN);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetHost() const
{
    GET_VALUE(HOST_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetLogLevel() const
{
    GET_VALUE(SETTING_LOGLEVEL);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetLogMaxNum() const
{
    GET_VALUE(SETTING_LOGFILECOUNT);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetLogMaxSize() const
{
    GET_VALUE(SETTING_LOGFILESIZE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetLogNamespace() const
{
    GET_VALUE(SETTING_LOGNAMESPACE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetLogPath() const
{
    GET_VALUE(SETTING_LOGPATH);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetPassword() const
{
    GET_VALUE(PWD_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetPort() const
{
    GET_VALUE(DS_PORT_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetServiceName() const
{
    GET_VALUE(SERVICE_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetUser() const
{
    GET_VALUE(UID_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetTNS() const
{
    GET_VALUE(TNS_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetUseTNS() const
{
    GET_VALUE_BOOL(USE_TNS_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetEnableTableTypes() const
{
    GET_VALUE_BOOL(ENABLE_TABLE_TYPE_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetEnableUserFilteration() const
{
    GET_VALUE_BOOL(ENABLE_USER_FILTERATION);
}
////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetDisableDefaultAutoIPD() const
{
    GET_VALUE_BOOL(DISABLE_DEFAULT_AUTO_IPD);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetEnableStmtCache() const
{
    GET_VALUE_BOOL(ENABLE_STMT_CACHE_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetStmtCacheSize() const
{
    GET_VALUE(STMT_CACHE_SIZE_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& OCIDSNConfiguration::GetMemlim() const
{
    GET_VALUE(MEM_LIMIT_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetUseExternalCredentials() const
{
    GET_VALUE_BOOL(USE_EXTERNAL_CREDENTIALS_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIDSNConfiguration::GetUseTcps() const
{
    GET_VALUE_BOOL(USE_TCPS_KEY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::Load(const simba_wstring& in_attributeString)
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "Load");

    m_configType = CT_EXISTING_DSN;

    // Loading the defaults will also load the logging properties.
    LoadDefaults();

    // NOTE: only DSN attribute is set.
    ParseDSNAttribute(in_attributeString);
    wstring dsn = GetDSN().GetAsPlatformWString();

    if (FALSE == SQLValidDSNW(dsn.c_str()))
    {
        throw OCISetupException(OCISetupException::CFG_DLG_ERROR_INVALID_KEYWORD_VALUE);
    }

    if (!dsn.empty())
    {
        wstring defaultValue;
        AutoArrayPtr<wchar_t> keyBuf(4096);
        simba_int32 keyBufLen = 0;

        // Choose 32KB as max size to ensure the loop will always terminate.
        while (keyBuf.GetLength() < SIMBA_INT16_MAX)
        {
            keyBufLen = SQLGetPrivateProfileStringW(
                dsn.c_str(),            // The DSN or Driver to check.
                NULL,                   // NULL means get key names in this DSN or Driver.
                defaultValue.c_str(),   // Default value of empty string is unused for the case where getting key names.
                keyBuf.Get(),           // Buffer to store key names in.
                static_cast<simba_int32>(keyBuf.GetLength()),// Length of the buffer.
                L"odbc.ini");           // Section/filename to get the keys/values from (ODBC.INI or ODBCINST.INI).

            if (keyBufLen >= static_cast<simba_int32>(keyBuf.GetLength() - 1))
            {
                // SQLGetPrivateProfileString returns bufLen - 1 if it fills the buffer completely. 
                // In this case, loop and retry with a larger buffer to see if it has more keys.
                keyBuf.Resize(keyBuf.GetLength() * 2);
            }
            else
            {
                break;
            }
        }

        if (keyBufLen > 0)
        {
            // Use 4096 as initial buffer length.
            AutoArrayPtr<wchar_t> valBuf(4096);
            simba_int32 valBufLen = 0;

            wchar_t* keyNamePtr = keyBuf.Get();

            while (*keyNamePtr)
            {
                // Null terminate the empty buffer in case no characters are copied into it.
                *valBuf.Get() = '\0';

                while (valBuf.GetLength() < SIMBA_INT16_MAX)
                {
                    valBufLen = SQLGetPrivateProfileStringW(
                        dsn.c_str(),            // The DSN to check.
                        keyNamePtr,             // Get a value for a particular key
                        defaultValue.c_str(),   // Default value of empty string is unused because we know the key must exist.
                        valBuf.Get(),           // Buffer to store the value in.
                        static_cast<simba_int32>(valBuf.GetLength()),// Length of the buffer.
                        L"odbc.ini");           // Section/filename to get the keys/values from (ODBC.INI or ODBCINST.INI).

                    if (valBufLen >= static_cast<simba_int32>(valBuf.GetLength() - 1))
                    {
                        // SQLGetPrivateProfileString returns bufLen - 1 if it fills the buffer 
                        // completely. In this case, loop and retry with a larger buffer
                        valBuf.Resize(valBuf.GetLength() * 2);
                    }
                    else
                    {
                        break;
                    }
                }

                simba_wstring keyName(keyNamePtr);

                //Check for encrypted password
                if (PWDE_KEY.IsEqual(keyName, false))
                {
                    simba_wstring encrypted = simba_wstring(valBuf.Get());
                    if (!encrypted.IsEmpty())
                    {
                        simba_string clearText;
                        try
                        {
                            // decrypt and store into PWD key for use throught
                            #if defined(WIN32) || defined(_WIN64)
                            OracleODBCUtils::DecryptProperty(encrypted.GetAsPlatformString(),
                                (OracleODBCUtils::IsUserDSN() ? ENCRYPT_DPAPI_CURRENTUSER : ENCRYPT_DPAPI_LOCALMACHINE),
                                clearText);
                            #else
                            DSEncryptionUtils::DecryptPWDFromHex(encrypted.GetAsPlatformString(), clearText);
                            #endif
                            m_configuration[PWD_KEY] = clearText;
                        }
                        catch (...)
                        {
                            EXCEPTION_LOG_SWALLOW_EXCEPTIONS(m_logger, LOG_NAMESPACE, "OCIDSNConfiguration", "Load", "Could not Load encrypted password");
                            m_configuration[PWD_KEY] = "";

                        }
                        keyNamePtr += keyName.GetLength() + 1;
                        continue;
                    }
                }
                if (PWD_KEY.IsEqual(keyName, false))
                {// Donot read PWD value if in registry if it exists;
                 // This will allow for backwards compatible DSNs;  
                 // but will force users to re-enter PWD as PWD will appear blank
                    keyNamePtr += keyName.GetLength() + 1;
                    continue;
                }

                m_configuration[keyName] = simba_wstring(valBuf.Get());
                keyNamePtr += keyName.GetLength() + 1;
            }
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::LoadConnectionSettings(
    const DSIConnSettingRequestMap& in_connectionSettings)
{
    ENTRANCE_LOG(m_logger, LOG_NAMESPACE, "OCIDSNConfiguration", "LoadConnectionSettings");

    m_configuration.clear();

    for (DSIConnSettingRequestMap::const_iterator itr = in_connectionSettings.begin();
         itr != in_connectionSettings.end();
         ++itr)
    {
        m_configuration.insert(ConfigurationMap::value_type(
            itr->first, 
            itr->second.GetWStringValue()));
    }

    m_configType = CT_CONNECTION;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::LoadDefaults()
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "LoadDefaults");

    m_configuration[DSN_CONFIG_KEY_DRIVER] = m_driver;

    // Load the proper logging properties even if this is new.
    LoadLoggingProperties();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::RetrieveConnectionSettings(
    DSIConnSettingRequestMap& out_connectionSettings)
{
    ENTRANCE_LOG(m_logger, LOG_NAMESPACE, "OCIDSNConfiguration", "RetrieveConnectionSettings");

    out_connectionSettings.clear();

    for (ConfigurationMap::const_iterator itr = m_configuration.begin();
         itr != m_configuration.end();
         ++itr)
    {
        out_connectionSettings.insert(DSIConnSettingRequestMap::value_type(
            itr->first, 
            itr->second));
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::Save()
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "Save");

    // Add data source to the system information.
    // If the data source specification section already exists, SQLWriteDSNToIni removes the old 
    // section before creating the new one.
    const wstring dsn = GetDSN().GetAsPlatformWString();
    const wstring driver = GetDriver().GetAsPlatformWString();

    if (SQLWriteDSNToIniW(dsn.c_str(), driver.c_str()))
    {
        // Write the configuration settings to odbc.ini.
        for (ConfigurationMap::iterator itr = m_configuration.begin();
             itr != m_configuration.end();
             ++itr)
        {

            if (itr->first.IsEqual(SETTING_LOGLEVEL, false) ||
                itr->first.IsEqual(SETTING_LOGNAMESPACE, false) ||
                itr->first.IsEqual(SETTING_LOGPATH, false) ||
                itr->first.IsEqual(SETTING_LOGFILECOUNT, false) ||
                itr->first.IsEqual(SETTING_LOGFILESIZE, false) ||
                itr->first.IsEqual(DSN_CONFIG_KEY_DSN, false))
            {
                // Don't write the DSN, password, or logging settings.
                continue;
            }


            wstring key = itr->first.GetAsPlatformWString();

            if (key.empty()|| (key == PWDE_KEY.GetAsPlatformWString()))
            {   // Never consider PWDE value read from registry
                // Always encrypt PWD only and set PWD key to PWDE then write to registry 
                // Remove this value from odbc.ini.
                SQLWritePrivateProfileStringW(dsn.c_str(), key.c_str(), NULL, L"ODBC.INI");

                continue;
            }

            wstring value = itr->second.GetAsPlatformWString();

            if (PWD_KEY.IsEqual(itr->first, false))
            {   //At the time of loading PWDE is decrypted and used as PWD throughout;
                //PWD is then either over written durin SetPassword() or remains the same;
                //This PWD is then encrypted and saved as PWDE in registry
                simba_string encrypted;
                try {
                    #if defined(WIN32) || defined(_WIN64)
                    OracleODBCUtils::EncryptProperty(
                        itr->second.GetAsPlatformString(),
                        (OracleODBCUtils::IsUserDSN() ? ENCRYPT_DPAPI_CURRENTUSER : ENCRYPT_DPAPI_LOCALMACHINE),
                        encrypted);
                    #else
                    DSEncryptionUtils::EncryptPWDToHex(itr->second.GetAsPlatformString(), encrypted);
                    #endif
                    //PWD will never exist in registry, only PWDE will
                    key = PWDE_KEY.GetAsPlatformWString();
                    value = simba_wstring(encrypted).GetAsPlatformWString();
                }
                catch (...)
                {
                    ERROR_LOG(m_logger, LOG_NAMESPACE, "OCIDSNConfiguration", "Save", "Could not set encrypted password");
                    throw OCISetupException(OCISetupException::CFG_DLG_ERROR_REQUEST_FAILED);
                }
            }


            if (!SQLWritePrivateProfileStringW(
                    dsn.c_str(),
                    key.c_str(),
                    value.c_str(),
                    L"ODBC.INI"))
            {
                // An error occurred.
                throw OCISetupException(OCISetupException::CFG_DLG_ERROR_REQUEST_FAILED);
            }
        }

        // Write out the logging settings.
        SetDriverRegistryValue(SETTING_LOGLEVEL, GetLogLevel());
        SetDriverRegistryValue(SETTING_LOGNAMESPACE, GetLogNamespace());
        SetDriverRegistryValue(SETTING_LOGPATH, GetLogPath());
        SetDriverRegistryValue(SETTING_LOGFILECOUNT, GetLogMaxNum());

        // Convert from MB to bytes.
        simba_uint32 size = NumberConverter::ConvertWStringToUInt32(GetLogMaxSize());
        SetDriverRegistryValue(SETTING_LOGFILESIZE, NumberConverter::ConvertToWString(size * BYTES_PER_MB));
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetDescription(const simba_wstring& in_description)
{
    m_configuration[DESC_KEY] = in_description;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetDSN(const simba_wstring& in_dsn)
{
    wstring dsnWstr = in_dsn.GetAsPlatformWString();   

    if (SQLValidDSNW(dsnWstr.c_str()))
    {
        m_configuration[DSN_CONFIG_KEY_DSN] = in_dsn;
    }
    else
    {
        throw DSSetupException(DSSetupException::CFG_DLG_ERROR_SETUP_DSN_INVALID_DSN);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetHost(const simba_wstring& in_host)
{
    m_configuration[HOST_KEY] = in_host;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetLogLevel(const simba_wstring& in_level)
{
    m_configuration[SETTING_LOGLEVEL] = in_level;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetLogMaxNum(const simba_wstring& in_maxNum)
{
    try
    {
        if (!in_maxNum.IsEmpty())
        {
            NumberConverter::ConvertWStringToUInt32(in_maxNum);
        }

        m_configuration[SETTING_LOGFILECOUNT] = in_maxNum;
    }
    catch (ErrorException&)
    {
        throw OCISetupException(OCISetupException::CFG_DLG_ERROR_INVALID_MAX_LOG_NUM);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetLogMaxSize(const simba_wstring& in_maxSize)
{
    try
    {
        if (!in_maxSize.IsEmpty() && 
            (4096 < NumberConverter::ConvertWStringToUInt16(in_maxSize)))
        {
            // Restrict the size of the log files to 4096 MB, since the log rotation code will 
            // simply clamp to this size anyway.
            throw OCISetupException(OCISetupException::CFG_DLG_ERROR_INVALID_MAX_LOG_SIZE);
        }

        m_configuration[SETTING_LOGFILESIZE] = in_maxSize;
    }
    catch (ErrorException&)
    {
        throw OCISetupException(OCISetupException::CFG_DLG_ERROR_INVALID_MAX_LOG_SIZE);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetLogNamespace(const simba_wstring& in_namespace)
{
    m_configuration[SETTING_LOGNAMESPACE] = in_namespace;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetLogPath(const simba_wstring& in_path)
{
    m_configuration[SETTING_LOGPATH] = in_path;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetPassword(const simba_wstring& in_password)
{// The new PWD gets encrypted in save as PWDE
    m_configuration[PWD_KEY] = in_password;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetPort(const simba_wstring& in_port)
{
    try
    {
        NumberConverter::ConvertWStringToUInt16(in_port, true);
        m_configuration[DS_PORT_KEY] = in_port;
    }
    catch (ErrorException&)
    {
        throw OCISetupException(OCISetupException::CFG_DLG_ERROR_INVALID_PORT);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetServiceName(const simba_wstring& in_serviceName)
{
    m_configuration[SERVICE_KEY] = in_serviceName;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetUser(const simba_wstring& in_user)
{
    m_configuration[UID_KEY] = in_user;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetTNS(const simba_wstring& in_tns)
{
    OracleODBCUtils::ValidateTnsName( in_tns);
    m_configuration[TNS_KEY] = in_tns;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetUseTNS(bool in_usetns)
{
    if (in_usetns)
    {
        m_configuration[USE_TNS_KEY] = L"true";
    }
    else
    {
        m_configuration[USE_TNS_KEY] = L"false";
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetEnableStmtCaching(bool in_enableStmtCaching)
{
    if (in_enableStmtCaching)
    {
        m_configuration[ENABLE_STMT_CACHE_KEY] = L"true";
    }
    else
    {
        m_configuration[ENABLE_STMT_CACHE_KEY] = L"false";
    }
}////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetStmtCacheSize(simba_wstring& in_stmtCacheSize)
{
        m_configuration[STMT_CACHE_SIZE_KEY] = in_stmtCacheSize;// cast this to ub4
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetEnableTableTypes(bool in_enableTableTypes)
{
    if (in_enableTableTypes)
    {
        m_configuration[ENABLE_TABLE_TYPE_KEY] = L"1";
    }
    else
    {
        m_configuration[ENABLE_TABLE_TYPE_KEY] = L"0";
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetEnableUserFilteration(bool in_enableUserFilteration)
{
    if (in_enableUserFilteration)
    {
        m_configuration[ENABLE_USER_FILTERATION] = L"1";
    }
    else
    {
        m_configuration[ENABLE_USER_FILTERATION] = L"0";
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetDisableDefaultAutoIPD(const bool in_disableDefaultAutoIPD)
{
    if (in_disableDefaultAutoIPD)
    {
        m_configuration[DISABLE_DEFAULT_AUTO_IPD] = L"1";
    }
    else
    {
        m_configuration[DISABLE_DEFAULT_AUTO_IPD] = L"0";
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetMemlim(simba_wstring& in_memlim)
{
    m_configuration[MEM_LIMIT_KEY] = in_memlim;
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetUseExternalCredentials(bool in_useExternalCredentials)
{
    if (in_useExternalCredentials)
    {
        m_configuration[USE_EXTERNAL_CREDENTIALS_KEY] = L"true";
    }
    else
    {
        m_configuration[USE_EXTERNAL_CREDENTIALS_KEY] = L"false";
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::SetUseTcps(bool in_tcps)
{
    if (in_tcps)
    {
        m_configuration[USE_TCPS_KEY] = L"true";
    }
    else
    {
        m_configuration[USE_TCPS_KEY] = L"false";
    }
}
// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::LoadLoggingProperties()
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "LoadLoggingProperties");

    // Get the logging level, and ensure it fits one of the expected values.
    simba_wstring logLevel = GetDriverRegistryValue(SETTING_LOGLEVEL, "0");
    logLevel = NumberConverter::ConvertInt32ToWString(
        Simba::DSI::DSIFileLogger::ConvertStringToLogLevel(logLevel.GetAsUTF8()));

    m_configuration[SETTING_LOGLEVEL] = logLevel;
    m_configuration[SETTING_LOGNAMESPACE] = GetDriverRegistryValue(SETTING_LOGNAMESPACE, "");
    m_configuration[SETTING_LOGPATH] = GetDriverRegistryValue(SETTING_LOGPATH, "");
    m_configuration[SETTING_LOGFILECOUNT] = GetDriverRegistryValue(
        SETTING_LOGFILECOUNT, 
        NumberConverter::ConvertToString(DSI_FILELOGGER_DEFAULT_MAXFILECOUNT).c_str());

    simba_wstring size = GetDriverRegistryValue(
        SETTING_LOGFILESIZE,
        NumberConverter::ConvertToString(DSI_FILELOGGER_DEFAULT_MAXFILESIZE).c_str());
    try
    {
        // Convert from bytes to MB.
        simba_uint32 intSize = NumberConverter::ConvertWStringToUInt32(size);
        size = NumberConverter::ConvertToWString(intSize / BYTES_PER_MB);
    }
    catch (...)
    {
        // Use the default if something goes wrong.
        size = NumberConverter::ConvertToWString(DSI_FILELOGGER_DEFAULT_MAXFILESIZE / BYTES_PER_MB);
    }

    m_configuration[SETTING_LOGFILESIZE] = size;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIDSNConfiguration::ParseDSNAttribute(const simba_wstring& in_attributeString)
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIDSNConfiguration", "ParseDSNAttribute");
    simba_string attributeStr = in_attributeString.GetAsUTF8();
    m_logger->LogInfo(
        LOG_NAMESPACE, 
        "OCIDSNConfiguration", 
        "ParseDSNAttribute",
        "%s",
        attributeStr.c_str());

    if (!in_attributeString.IsEmpty())
    {
        static const wstring pairDelimiter = L"\\";
        static const wstring entryDelimiter = L"=";

        wstring attributeString = in_attributeString.GetAsPlatformWString();

        // Split the attribute string into key/value pairs, so each entry will have a single 
        // key/value.
        simba_size_t beginPairSeparator = 0;
        simba_size_t endPairSeparator = attributeString.find(pairDelimiter);

        while (beginPairSeparator != endPairSeparator)
        {
            wstring entry = attributeString.substr(beginPairSeparator, endPairSeparator);

            // Split this pair into a key and value.
            simba_size_t entrySeparator = entry.find(entryDelimiter);

            wstring key;

            if (wstring::npos != entrySeparator)
            {
                key = entry.substr(0, entrySeparator);
                if (key == DSN_CONFIG_KEY_DSN.GetAsPlatformWString())
                {
                    wstring dsn(entry.substr(entrySeparator + 1));
                    SetDSN(dsn.c_str());
                    break;
                }
            }

            // Advance to the next pair.
            beginPairSeparator = endPairSeparator;
            endPairSeparator = attributeString.find(pairDelimiter, endPairSeparator + 1);
        }
    }
}
