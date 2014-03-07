// =================================================================================================
///  @file ConfigurationSettings_Windows.cpp
///
///  Implementation of the Class ConfigSettings
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "ConfigSettings.h"

#include "AutoArrayPtr.h"
#include "ConfigDialogException.h"

#include <odbcinst.h>

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
ConfigSettings::ConfigSettings()
{
    // Clear configuration map
    m_configuration.clear();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
ConfigSettings::~ConfigSettings()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetDSN()
{
    return m_configuration[SETTING_DSN];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetDescription()
{
    return m_configuration[SETTING_DESCRIPTION];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetDriver()
{
    return m_configuration[SETTING_DRIVER];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetPWD()
{
    return m_configuration[SETTING_PWD];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetUID()
{
    return m_configuration[SETTING_UID];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetHost()
{
    return m_configuration[SETTING_HOST];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetPort()
{
    return m_configuration[SETTING_PORT];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
const simba_wstring& ConfigSettings::GetService()
{
    return m_configuration[SETTING_SVC];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetDSN(const simba_wstring& in_dsn)
{
    if (SQLValidDSN(in_dsn.GetAsPlatformString().c_str()))
    {
        m_configuration[SETTING_DSN] = in_dsn;
        m_dsn = in_dsn;
    }
    else
    {
        throw ConfigDialogException(L"DSNError");
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetDescription(const simba_wstring& in_description)
{
    m_configuration[SETTING_DESCRIPTION] = in_description;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetPWD(const simba_wstring& in_pwd)
{
    m_configuration[SETTING_PWD] = in_pwd;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetUID(const simba_wstring& in_uid)
{
    m_configuration[SETTING_UID] = in_uid;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetHost(const simba_wstring& in_host)
{
    m_configuration[SETTING_HOST] = in_host;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetPort(const simba_wstring& in_port)
{
    m_configuration[SETTING_PORT] = in_port;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::SetService(const simba_wstring& in_service)
{
    m_configuration[SETTING_SVC] = in_service;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// Reads DSN's key/value pairs from ODBC.INI and inserts them into the configuration map.  
/// There is no validation on the odbc.ini entries at this point.
///
/// New odbc.ini entries are added to the configuration map.
/// Existing odbc.ini entries are updated in the configuration map.
/// Missing odbc.ini entries are kept in the configuration map (using defaults not previously set
/// value).
////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::ReadConfigurationDSN()
{
    simba_wstring dsnKey(SETTING_DSN);

    // Retrieves DSN's key value pairs.
    // These should come from the original DSN name (m_dsnOrig).
    // Note: m_dsnOrig should have been specified via UpdateConfiguration before the first attempt to
    // read configuration.
    if (!m_dsnOrig.IsNull())
    {
        AutoArrayPtr<wchar_t> keyList;
        ConfigurationMap tmpMap = ReadSettings(m_dsnOrig.GetAsPlatformWString(), L"odbc.ini");
        ConfigurationMap::iterator current = tmpMap.begin();
        ConfigurationMap::iterator end = tmpMap.end();

        while (current != end)
        {

            // Do not add the "DSN" key into a configuration map.
            // If this is the DSN, be sure that we're not clearing it.
            // Otherwise, keep its original value.
            if ((dsnKey != current->first) || !current->second.IsNull())
            {
                // Update the configuration map.
                m_configuration[current->first] = current->second;
            }
            ++current;

        }
    }
}


////////////////////////////////////////////////////////////////////////////////////////////////////
/// Reads DSN's key/value pairs from ODBCINST.INI and inserts them into the configuration map.  
/// There is no validation on the odbcinst.ini entries at this point.
///
/// New odbcinst.ini entries are added to the configuration map.
/// Existing odbcinst.ini entries are updated in the configuration map.
/// Missing odbcinst.ini entries are kept in the configuration map (using defaults not previously
/// set value).
////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::ReadConfigurationDriver()
{    
    simba_wstring setupKey(SETTING_SETUP);

    // Retrieves DSN's key value pairs from ODBCINST.INI
    // Note: m_driver should have been specified via UpdateConfiguration before the first attempt
    // to read configuration.
    if (!m_driver.IsNull())
    {
        ConfigurationMap tmpMap = ReadSettings(m_driver.GetAsPlatformWString(), L"odbcinst.ini");
        ConfigurationMap::iterator current = tmpMap.begin();
        ConfigurationMap::iterator end = tmpMap.end();

        while (current != end)
        {

            // Do not add the "Setup" key into a configuration map.
            if (setupKey != current->first)
            {
                // Update the configuration map.
                m_configuration[current->first] = current->second;
            }
            ++current;
        }

    }
}


////////////////////////////////////////////////////////////////////////////////////////////////////
/// Write configuration map to ODBC.INI.
////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::WriteConfiguration()
{
    // Add data source to the system information.
    // If the data source specification section already exists, 
    // SQLWriteDSNToIni removes the old section before creating the new one.
    if (SQLWriteDSNToIni(
        m_dsn.GetAsPlatformString().c_str(), 
        m_driver.GetAsPlatformString().c_str()))
    {
        // Write DSN's key/value pairs to odbc.ini
        ConfigurationMap::iterator mapIter, mapEnd;
        simba_string iniKey, iniValue;

        simba_string iniDsn(m_dsn.GetAsPlatformString());
        simba_string iniDsnOrig(m_dsnOrig.GetAsPlatformString());

        mapIter = m_configuration.begin();
        mapEnd  = m_configuration.end();

        // Writes value names and data to the odbc.ini subkeys of the system information
        while (mapIter != mapEnd)
        {
            iniKey   = mapIter->first.GetAsPlatformString();
            iniValue = mapIter->second.GetAsPlatformString();

            if ((SETTING_DSN == iniKey) || (SETTING_PWD == iniKey))
            {
                // Don't write out the DSN and the PWD.
                ++mapIter;
                continue;
            }

            if (!SQLWritePrivateProfileString(
                iniDsn.c_str(), 
                iniKey.c_str(), 
                iniValue.c_str(), 
                "ODBC.INI"))
            {
                std::vector<simba_wstring> msgParams;
                msgParams.push_back(iniKey);

                throw ConfigDialogException("WriteError", msgParams);
            }

            // Advance to next key/value pair in the configuration map.
            ++mapIter;
        }

        // DSN name change.
        if (!m_dsnOrig.IsNull() && 
            (0 != m_dsnOrig.GetLength()) && 
            (m_dsnOrig != m_dsn))
        {
            // Remove the odbc.ini entries for the old DSN.
            if (SQLRemoveDSNFromIni(iniDsnOrig.c_str()))
            {
                // Successfully removed original DSN, so update the original to be the new DSN.
                m_dsnOrig = m_dsn;
            }
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// Updates all the values of the map to those of the in_attributeMap.
////////////////////////////////////////////////////////////////////////////////////////////////////
void ConfigSettings::UpdateConfiguration(ConfigurationMap& in_dsnConfigurationMap)
{
    ConfigurationMap::iterator mapIter = in_dsnConfigurationMap.begin();
    ConfigurationMap::iterator mapEnd  = in_dsnConfigurationMap.end();
    simba_wstring key;
    simba_wstring value;

    // Update configuration map to include the values of the in_attributeMap
    // (Whether they previously existed or not.)
    while (mapIter != mapEnd)
    {    
        key = mapIter->first;
        value = mapIter->second;

        // Update the configuration map
        m_configuration[key] = value;

        // Preserve the original DSN value; set the current DSN.
        // Used later to determine if DSN was modified in odbc.ini.
        if (SETTING_DSN == key.GetAsPlatformString())
        {
            m_dsnOrig = value;
            m_dsn = m_dsnOrig;
        }
        else if (SETTING_DRIVER == key.GetAsPlatformString())
        {
            m_driver = value;
        }

        // Advance to next map entry
        ++mapIter;
    }
}


////////////////////////////////////////////////////////////////////////////////////////////////////
/// Read settings from odbc.ini or odbcinst.ini
////////////////////////////////////////////////////////////////////////////////////////////////////
ConfigurationMap ConfigSettings::ReadSettings(std::wstring sectionName, std::wstring filename)
{
    ConfigurationMap retValue;

    std::wstring defaultValue; //Empty string
    AutoArrayPtr<wchar_t> keyBuf(4096); //Use 4096 as initial buffer length

    simba_int32 keyBufLen = 0;

    while (keyBuf.GetLength() < SIMBA_INT16_MAX) // Choose 32KB as max size to ensure the loop will always terminate.
    {
        keyBufLen = SQLGetPrivateProfileStringW(
            sectionName.c_str(),         // The DSN or Driver to check.
            NULL,                   // NULL means get key names in this DSN or Driver.
            defaultValue.c_str(),   // Default value of empty string is unused for the case where getting key names.
            keyBuf.Get(),           // Buffer to store key names in.
            keyBuf.GetLength(),     // Length of the buffer.
            filename.c_str());           // Section/filename to get the keys/values from (ODBC.INI or ODBCINST.INI).

        if (keyBufLen >= (keyBuf.GetLength() - 1))
        {
            // SQLGetPrivateProfileString returns bufLen - 1 if it fills the buffer completely. 
            // In this case, loop and retry with a larger buffer to see if it has more keys.
            keyBuf.Attach(new wchar_t[keyBuf.GetLength() * 2], keyBuf.GetLength() * 2);
        }
        else
        {
            break;
        }
    }

    if (keyBufLen > 0)
    {
        AutoArrayPtr<wchar_t> valBuf(4096); //Use 4096 as initial buffer length
        simba_int32 valBufLen = 0;

        wchar_t* keyNamePtr = keyBuf.Get();

        while(*keyNamePtr)
        {
            *valBuf.Get() = L'\0'; //Null terminate the empty buffer in case no characters are copied into it.

            while (valBuf.GetLength() < SIMBA_INT16_MAX)
            {
                valBufLen = SQLGetPrivateProfileStringW(
                    sectionName.c_str(),     // The DSN to check.
                    keyNamePtr,             // Get a value for a particular key
                    defaultValue.c_str(),   // Default value of empty string is unused because we know the key must exist.
                    valBuf.Get(),           // Buffer to store the value in.
                    valBuf.GetLength(),     // Length of the buffer.
                    filename.c_str());       // Section/filename to get the keys/values from (ODBC.INI or ODBCINST.INI).

                if (valBufLen >= (valBuf.GetLength() - 1))
                {
                    // SQLGetPrivateProfileString returns bufLen - 1 if it fills the buffer completely. 
                    // In this case, loop and retry with a larger buffer
                    valBuf.Attach(new wchar_t[valBuf.GetLength() * 2], valBuf.GetLength() * 2);
                }
                else
                {
                    break;
                }
            }

            simba_wstring keyName(keyNamePtr);
            simba_wstring value(valBuf.Get());


            // Update the configuration map.
            retValue[keyName] = value;


            keyNamePtr += keyName.GetAsPlatformWString().size() + 1;
        }
    }
    return retValue;
}
