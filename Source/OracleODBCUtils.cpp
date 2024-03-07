// =================================================================================================
///  @file OracleODBCUtils.cpp
///
///  Implementation of the Class OracleODBCUtils
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated
// =================================================================================================

#include "OracleODBCUtils.h"

#include "DSProductHelper.h"
#include "DSEncryptionUtils.h"
#include <odbcinst.h>

using namespace Simba::OracleOCI;
using namespace Simba::DriverSupport;

// Internal Variables ==============================================================================
namespace
{
// Critical section for protecting s_isProductInfoInitialized.
const CriticalSection PRODUCT_INFO_CRITICAL_SECTION;
// Indicate whether the product info has been initialized.
bool s_isProductInfoInitialized = false;

// Used to indicate the Method used in Encryption
simba_string encryptionMethodToWString[3] = {
    "",
    DPAPI_CURRENTUSER_STR,
    DPAPI_LOCALMACHINE_STR
    };
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::SetProductInfo()
{
    CriticalSectionLock lock(PRODUCT_INFO_CRITICAL_SECTION);
    if (!s_isProductInfoInitialized)
    {
        simba_string componentName;
#ifdef SIMBA_ORCL
        componentName = "Oracle";
#elif defined SIMBA_AORC
        componentName = "AnglesForOracle";
#else
        componentName = "Oracle";
#endif
        simba_wstring customUnixConfigEnvVarPostfix("_" + simba_wstring(componentName).ToUpper() + "_ODBC_INI");
        simba_wstring customUnixIniFileSuffix("." + simba_wstring(componentName).ToLower() + "odbc.ini");

        DSProductHelper::SetProductInfo(
            componentName + "ODBC.did",
            "Simba" + componentName + "ODBCDriver.lic",
            "Simba " + componentName + " ODBC Driver",
            VER_PRODUCTVERSION_WSTR,
            VER_PRODUCTNAME_STR,
            customUnixConfigEnvVarPostfix.GetAsPlatformWString().c_str(), // SIMBA_ORACLE_ODBC_INI
            customUnixIniFileSuffix.GetAsPlatformWString().c_str()); // simba.oracleodbc.ini
        s_isProductInfoInitialized = true;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OracleODBCUtils::GetConfigBranding()
{
#if defined(WIN32) || defined(_WIN64)
    return DSProductHelper::GetVendorName() + DS_PATH_SEPARATOR + DSProductHelper::GetDriverName();
#else
    return (DSProductHelper::GetVendorName() + L".oracleodbc.ini").ToLower(simba_wstring::LOCALE_US);
#endif
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::ValidateTnsName(simba_wstring in_tnsName)
{
    //There are conflicts between the syntax rules from Oracle's document and the actual test result
    //Leave syntax validation to Oracle, just check for single-byte character
    simba_string tns = in_tnsName.GetAsUTF8();
    for (int i = 0; i < tns.length(); i++)
    {
        if (tns[i] < 0) //highest bit is 1, multi-byte character
        {
            OCITHROWGEN1(L"OCIConnectionInvalidPropertyOnlySingleByte", TNS_KEY);
        }
    }
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
CatalogDetails OracleODBCUtils::ParseCatalogDetails(
    const simba_wstring& in_catalogDetails,
    IWarningListener* in_warningListener)
{
    try
    {
        simba_int16 catalogDetails = NumberConverter::ConvertWStringToInt16(in_catalogDetails);
        switch (catalogDetails)
        {
            case 0:
                return ALL_TABLES;
            case 1:
                return USER_DEFINED_TABLES;
        }
    }
    catch (...)
    {
        if (in_catalogDetails.IsEqual(CATALOG_DETAAILS_LITERAL[0], false))
            return  ALL_TABLES;
        else if (in_catalogDetails.IsEqual(CATALOG_DETAAILS_LITERAL[1], false))
            return USER_DEFINED_TABLES;
    }

    if (in_warningListener != NULL)
    {
        // If the value the user set is out of bound
        // we will log a warning message and use default settings
        std::vector<simba_wstring> messageParams;
        messageParams.push_back(CATALOG_DETAILS_KEY);
        messageParams.push_back(in_catalogDetails);

        in_warningListener->PostWarning(
            DIAG_OPT_VAL_CHANGED,
            ORACLEOCI_ERROR,
            "OracleConnectionStringOptionChanged",
            messageParams);
    }

    return ALL_TABLES;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
int OracleODBCUtils::DBVersionCompare(
    const simba_string& in_version1,
    const simba_string& in_version2,
    Simba::DriverSupport::DSLogger* m_log)
{
    simba_string::size_type version1Start = 0;
    simba_string::size_type version1End = 0;
    simba_string::size_type version2Start = 0;
    simba_string::size_type version2End = 0;
    while (simba_string::npos != version1End && simba_string::npos != version2End)
    {
        version1End = in_version1.find('.', version1Start);
        version2End = in_version1.find('.', version2Start);
        try
        {
            simba_uint16 version1 = ConvertSubstring(in_version1, version1Start, version1End);
            simba_uint16 version2 = ConvertSubstring(in_version2, version2Start, version2End);
            if (version1 > version2)
                return 1;
            else if (version1 < version2)
                return -1;
        }
        catch (const ErrorException&)
        {
            m_log->LogError(LOG_NAMESPACE, "OracleODBCUtils", "DBVersionCompare", "Conversion of sub-version to int failed");
        }
        version1Start = version1End + 1;
        version2Start = version2End + 1;
    }

    if (simba_string::npos == version1End && simba_string::npos == version2End)
    {
        return 0;
    }

    // Added as a precaution. 
    else if (simba_string::npos == version1End)
    {
        return -1;
    }
    else if (simba_string::npos == version2End)
    {
        return 1;
    }
    
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint16 OracleODBCUtils::ConvertSubstring(
    const simba_string& in_string,
    simba_string::size_type in_startIndex,
    simba_string::size_type in_endIndex)
{
    simba_string::size_type length = (in_endIndex == simba_string::npos) ?
        simba_string::npos : (in_endIndex - in_startIndex);

    return NumberConverter::ConvertStringToUInt16(in_string.substr(in_startIndex, length));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::EncryptProperty(
    const simba_string& in_value,
    EncryptionMethod in_method,
    simba_string& out_encryptedProperty)
{
    #if defined(WIN32) || defined(_WIN64)
    if (ENCRYPT_NONE == in_method)
    {
        out_encryptedProperty = in_value;
        return;
    }
    simba_string encryptedBytes;
    EncryptBytesUsingDPAPI(in_value, in_method, encryptedBytes);
    DSEncryptionUtils::BinaryToBase64String(
        encryptedBytes.c_str(),
        encryptedBytes.size(),
        out_encryptedProperty);

    return;
    #endif
    OCITHROWGEN1("OCIUnsupportedEncryptionMethod", encryptionMethodToWString[in_method]);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::DecryptProperty(
    const simba_string& in_encryptedValue,
    EncryptionMethod in_method,
    simba_string& out_decryptedProperty)
{
    #if defined(WIN32) || defined(_WIN64)
    if (ENCRYPT_NONE == in_method)
    {
        out_decryptedProperty = in_encryptedValue;
        return;
    }

    // Decode from Base64 to bytes.
    simba_string byteString(3 * ((in_encryptedValue.size() + 3) / 4), '\0');
    simba_size_t byteStringLength = DSEncryptionUtils::Base64StringToBinary(
        in_encryptedValue.c_str(),
        in_encryptedValue.size(),
        reinterpret_cast<simba_byte*>(&byteString[0]));
    byteString.resize(byteStringLength);

    // Decrypt from bytes to property values.
    return DecryptBytesUsingDPAPI(byteString, in_method, out_decryptedProperty);
    #endif
    OCITHROWGEN1("OCIUnsupportedEncryptionMethod", encryptionMethodToWString[in_method]);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::DecryptBytesUsingDPAPI(
    const simba_string& in_encrypted,
    EncryptionMethod in_method,
    simba_string& out_decryptedProperty)
{
    if (ENCRYPT_NONE == in_method)
    {
        out_decryptedProperty = in_encrypted;
        return;
    }

    switch (in_method)
    {
    #if defined(WIN32) || defined(_WIN64)
    case ENCRYPT_DPAPI_CURRENTUSER:
    case ENCRYPT_DPAPI_LOCALMACHINE:
    {
        try
        {
            out_decryptedProperty = DSEncryptionUtils::DPAPIDecrypt(in_encrypted.data(), in_encrypted.size());
            return;
        }
        catch (const ErrorException& e)
        {
            // MAINTENANCE NOTE: Rethrow as OCIError because we don't include DriverSupport
            // messages.
            OCITHROWGEN1(
                "OCIDecryptError",
                e.HasMessageParams() ? e.GetMessageParams()->front() : simba_wstring());
        }
    }
    #endif
    default:
    {
        OCITHROWGEN1("OCIUnsupportedEncryptionMethod", encryptionMethodToWString[in_method]);
    }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::EncryptBytesUsingDPAPI(
    const simba_string& in_plainText,
    EncryptionMethod in_method,
    simba_string& out_encryptedProperty)
{
    if (ENCRYPT_NONE == in_method)
    {
        out_encryptedProperty = in_plainText;
        return;
    }

    switch (in_method)
    {
    #if defined(WIN32) || defined(_WIN64)
    case ENCRYPT_DPAPI_CURRENTUSER:
    case ENCRYPT_DPAPI_LOCALMACHINE:
    {
        try
        {
            out_encryptedProperty = DSEncryptionUtils::DPAPIEncrypt(
                in_plainText.data(),
                in_plainText.size(),
                (ENCRYPT_DPAPI_LOCALMACHINE == in_method));
            return;
        }
        catch (const ErrorException& e)
        {
            // MAINTENANCE NOTE: Rethrow as OCIError because we don't include DriverSupport
            // messages.
            OCITHROWGEN1(
                "OCIEncryptError",
                e.HasMessageParams() ? e.GetMessageParams()->front() : simba_wstring());
        }
    }
    #endif
    default:
    {
        OCITHROWGEN1("OCIUnsupportedEncryptionMethod", encryptionMethodToWString[in_method]);
    }
}
}

#if defined(WIN32) || defined(_WIN64)
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool OracleODBCUtils::IsUserDSN()
{
    UWORD configMode;
    return (SQLGetConfigMode(&configMode)) && (ODBC_USER_DSN == configMode);
}
#endif
