//==================================================================================================
///  @file OracleODBCUtils.h
///
///  Definition of the Class OracleODBCUtils
///
///  Copyright (C) 2012-2014 Simba Technologies Incorporated.
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_ORACLEODBCUTILS_H_
#define _SIMBA_ORACLEOCI_ORACLEODBCUTILS_H_

#include "OracleOCI.h"

#include "CriticalSectionLock.h"
#include "CriticalSection.h"
#include "DSProductHelper.h"
#include "OracleODBCProductVersion.h"

namespace Simba
{
namespace OracleOCI
{
#define DPAPI_CURRENTUSER_STR  "DPAPI_USER"
#define DPAPI_LOCALMACHINE_STR "DPAPI_SYSTEM"
    /// @brief Common utility functions.
    class OracleODBCUtils
    {
    // Public ======================================================================================
    public:
        /// @brief Sets the driver's product information.
        static void SetProductInfo();

        /// @brief Gets the driver config branding.
        ///
        /// @return The driver config branding.
        static simba_wstring GetConfigBranding();

        /// @brief Validate TNS name.
        ///
        /// @param in_tnsName   TNS name to validate.
        ///
        /// @Throw exception when validation failed.
        static void ValidateTnsName(simba_wstring in_tnsName);

        /// @brief Parse Catalog Details.
        ///
        /// @param in_catalogDetails    CatalogDetails to be parsed.
        /// @param in_warningListener   The warning listener to post config changes to (NOT OWN)
        ///
        /// @return CatalogDetails enum.
        static CatalogDetails ParseCatalogDetails(
            const simba_wstring& in_catalogDetails,
            IWarningListener* in_warningListener = NULL);

        /// @brief Helper function to compare DB versions
        ///
        /// @param in_version1      Version being compared
        /// @param in_version2      Version compared to
        /// @param in_log           The driver-wide logger. (NOT OWN)
        ///
        /// @return whether in_version1 is greater than in_version2
        static int DBVersionCompare(
            const simba_string& in_version1,
            const simba_string& in_version2,
            Simba::DriverSupport::DSLogger* in_log);

        /// @brief Converts the given substring to a uint16.
        ///
        /// @param in_string        The string to take a substring of.
        /// @param in_startIndex    The start index.
        /// @param in_endIndex      The one-past-end index, or simba_string::npos.
        ///
        /// @return The converted number.
        static simba_uint16 ConvertSubstring(
            const simba_string& in_string,
            simba_string::size_type in_startIndex,
            simba_string::size_type in_endIndex);

        /// @brief Encrypts a property value. If the encryption method is not NONE, then the
        ///        encrypted value is encoded with Base64 for registry storage.
        ///
        /// @param in_value         The property value.
        /// @param in_method        The encryption method.
        /// @param out_encryptedProperty        The encryption property.
        static void EncryptProperty(
            const simba_string& in_value,
            EncryptionMethod in_method,
            simba_string& out_encryptedProperty);

        /// @brief Decrypts a property value. If the encryption method is not NONE, then the
        ///        encrypted value is first decoded with Base64.
        ///
        /// @param in_encryptedValue         The property value.
        /// @param in_method        The encryption method.
        /// @param out_decryptedProperty        The decrypted property.
        static void DecryptProperty(
            const simba_string& in_encryptedValue,
            EncryptionMethod in_method,
            simba_string& out_decryptedProperty);

        #if defined(WIN32) || defined(_WIN64)
        /// @brief Used to check if User DSN or System DSN
        ///
        /// @return true if user DSN else false.
        static bool IsUserDSN();
        #endif

    // Private =====================================================================================
    private:
        // @brief Default constructor made private to prevent from being used.
        OracleODBCUtils();

        // @brief Copy constructor made private to prevent from being used.
        // 
        // @param in_rhs                    The OracleODBCUtils to copy from.
        OracleODBCUtils(const OracleODBCUtils& in_rhs);

        // @brief Assignment operator made private to prevent from being used.
        //
        // @param in_rhs                    The OracleODBCUtils to copy from.
        //
        // @return This OracleODBCUtils.
        const OracleODBCUtils& operator=(const OracleODBCUtils& in_rhs);

        /// @brief Destructor made private to prevent from being used.
        ~OracleODBCUtils();

        /// @brief Encrypts the given byte string with the given encryption method. This is the
        ///        inverse of EncryptBytes.
        ///
        /// @param in_encrypted     The byte string to encrypt.
        /// @param in_method        The encryption method.
        /// @param out_encryptedProperty        The encryption property.
        static void EncryptBytesUsingDPAPI(
            const simba_string& in_plainText,
            EncryptionMethod in_method,
            simba_string& out_encryptedProperty);

        /// @brief Decrypts the given byte string with the given encryption method. This is the
        ///        inverse of DecryptBytes.
        ///
        /// @param in_plainText     The plaintext byte string.
        /// @param in_method        The encryption method.
        /// @param out_decryptedProperty        The decrypted property.
        static void DecryptBytesUsingDPAPI(
            const simba_string& in_encrypted,
            EncryptionMethod in_method,
            simba_string& out_decryptedProperty);
    };
}
}

#endif
