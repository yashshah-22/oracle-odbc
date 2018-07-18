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
        DSProductHelper::SetProductInfo(
            L"OracleODBC.did",
            "SimbaOracleODBCDriver.lic",
            "Simba Oracle ODBC Driver",
            VER_PRODUCTVERSION_WSTR,
            "Simba Oracle ODBC Driver");
        s_isProductInfoInitialized = true;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OracleODBCUtils::GetConfigBranding()
{
#if defined(WIN32) || defined(_WIN64)
    return DSProductHelper::GetVendorName() + DS_PATH_SEPARATOR + DSProductHelper::GetDriverName();
#else
    return (DSProductHelper::GetVendorName() + L".oracleodbc.ini").ToLower();
#endif
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OracleODBCUtils::ValidateConnAttr(simba_wstring in_key, simba_wstring in_val)
{
    if (TNS_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {
        ValidateTnsName(in_val);
    }
    else if (HOST_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (PORT_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (SERVICE_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (UID_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (PWD_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (MEM_LIMIT_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else if (ENABLE_TABLE_TYPE_KEY.Compare(in_key, in_key.GetLength(), false) == 0)
    {

    }
    else
    {
        OCITHROWGEN1(L"OCIConnectionUnknownProperty", in_key);
    }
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
