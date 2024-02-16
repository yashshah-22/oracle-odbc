// =================================================================================================
///  @file OracleOCI.h
///
///  OracleDSII constants and definitions.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_ORACLEOCI_H_
#define _SIMBA_ORACLEOCI_ORACLEOCI_H_

#include "Simba.h"

#include "ErrorException.h"
#include "ILogger.h"
#include "IWarningListener.h"
#include "OperationCanceledException.h"
#include "OracleOCIDefinitions.h"

#include <map>

#if defined(WIN32) || defined(_WIN64)
// MAINTENANCE NOTE: On Windows, this header must be included before oci.h or there will be
// build errors due to conflicting definitions of boolean between WTypes.h and RPCNdr.h
#include <WTypes.h>
#endif

#include "oci.h"

namespace Simba
{
namespace OracleOCI
{
        // @brief Get pointer to beginning of an element in a collection.
        //
        // @param in_collection                 The collection.
        // @param in_position                   The position of the element.
        //
        // @return The pointer to the beginning of the requested element in collection. (NOT OWN)
        template <typename CollectionT, typename ElementT>
        ElementT* GetBufferOf(CollectionT& in_collection, simba_size_t in_position)
        {
            return &in_collection[in_position];
        }

        // @brief Get pointer to the beginning of buffer in a collection.
        //
        // @param in_collection                 The collection.
        //
        // @return The pointer to the beginning of the buffer in the collection. (NOT OWN)
        template <typename CollectionT, typename ElementT>
        ElementT* GetBufferOf(CollectionT& in_collection)
        {
            return GetBufferOf<CollectionT, ElementT>(in_collection, 0);
        }

        /// @brief Password encryption method.
        enum EncryptionMethod
        {
            ENCRYPT_NONE,               // No encryption.
            ENCRYPT_DPAPI_CURRENTUSER,  // DPAPI encryption.
            ENCRYPT_DPAPI_LOCALMACHINE, // DPAPI encryption with LOCAL_MACHINE flag set.
        };

        /// @brief CatalogDetails values.
        enum CatalogDetails
        {
            ALL_TABLES,
            USER_DEFINED_TABLES
        };

        const simba_int32 ORACLEOCI_ERROR = 101;

        // Defines the maximum buffer length for OCI error messages.
        const simba_int16 MAX_ERROR_BUFFER_LENGTH = 512;

        // Connection keys.
        // Data Source name.
        static const simba_wstring DSN_KEY(L"DSN");

        // Host is the host name or IP address of the Oracle server.
        static const simba_wstring HOST_KEY(L"HOST");

        // Valid user id for the target Oracle database.
        static const simba_wstring UID_KEY(L"UID");

        // Valid password for the given UID.
        static const simba_wstring PWD_KEY(L"PWD");

        // Check for using statement caching
        static const simba_wstring ENABLE_STMT_CACHE_KEY(L"ENABLESTMTCACHE");

        // Valid password for the given UID.
        static const simba_wstring STMT_CACHE_SIZE_KEY(L"STMTCACHESIZE");

        // Valid Encrypted password for the given UID.
        static const simba_wstring PWDE_KEY(L"PWDE");

        // The service name (tnsname) of the database.
        static const simba_wstring SERVICE_KEY(L"SVC");

        // The TNS name configured in Oracle Client(tnsnames.ora)
        static const simba_wstring TNS_KEY(L"TNS");

        // The flag of using TNS name. Only used on Windows
        static const simba_wstring USE_TNS_KEY(L"USETNS");

        // Optional upper limit for the amount of bytes the driver's buffers are to be bound by
        static const simba_wstring MEM_LIMIT_KEY(L"MEMLIM");

        // The flag to determine if external credentials are to be used for authentication
        static const simba_wstring USE_EXTERNAL_CREDENTIALS_KEY("USEEXTERNALCREDENTIALS");

        // The flag to determine if connection protocol is TCP or TCPS
        static const simba_wstring USE_TCPS_KEY("USETCPS");

        // Enable or disable extra system table types 
        static const simba_wstring ENABLE_TABLE_TYPE_KEY(L"EnableTableTypes");

        // The flag is used to filter user defined tables. 
        static const simba_wstring CATALOG_DETAILS_KEY(L"CatalogDetails");

        // Catalog Details Literal.
        static const simba_wstring CATALOG_DETAAILS_LITERAL[] = { L"AllTables", L"UserDefinedTables" };

        // The flag is used to determine if AUTO_IPD should be switched on or off by default
        static const simba_wstring AUTOMATIC_IPD_KEY(L"AutomaticIPD");

        // The flag is used to determine if SQL_WCHAR support should be enabled or disabled by default
        static const simba_wstring FORCE_SQL_WCHAR_SUPPORT(L"ForceSQLWCHARSupport");

        // The flag is used set the Query Timeout
        static const simba_wstring QUERY_TIMEOUT_KEY(L"QUERYTIMEOUT");

        //The flag is used to determine if UseVirtualViews is enabled or not.
        static const simba_wstring USE_VIRTUAL_VIEWS_KEY(L"UseVirtualViews");

        // The flag is used to determine how the bind buffer is allocated memory.
        static const simba_wstring USE_DYNAMIC_BIND_BUFFER_KEY(L"UseDynamicBindBuffer");

        // Authenticator type optional field whether OAuth or not
        static const simba_wstring AUTHENTICATOR(L"Authenticator");

        // Token to authentication using OAuth 
        static const simba_wstring TOKEN(L"TOKEN");

        // The flag to enforce server-side certificate validation on SSL
        // mandatory for Token SSL auth
        static const simba_wstring SSL_SERVER_DN_MATCH("SSL_SERVER_DN_MATCH");

        // To provide SSL Certificate DN 
        static const simba_wstring SSL_SERVER_CERT_DN("SSL_SERVER_CERT_DN");

        // Custom data types - Type Name values.
        static const simba_string OCI_TN_BINARYDOUBLE("BINARY_DOUBLE");
        static const simba_string OCI_TN_BINARYFLOAT("BINARY_FLOAT");
        static const simba_string OCI_TN_BFILE("BFILE");
        static const simba_string OCI_TN_BLOB("BLOB");
        static const simba_string OCI_TN_CHAR("CHAR");
        static const simba_string OCI_TN_CLOB("CLOB");
        static const simba_string OCI_TN_DATE("DATE");
        static const simba_string OCI_TN_FLOAT("FLOAT");
        static const simba_string OCI_TN_LONG("LONG");
        static const simba_string OCI_TN_LONGRAW("LONG_RAW");
        static const simba_string OCI_TN_NCHAR("NCHAR");
        static const simba_string OCI_TN_NCLOB("NCLOB");
        static const simba_string OCI_TN_NUMBER("NUMBER");
        static const simba_string OCI_TN_NVARCHAR2("NVARCHAR2");
        static const simba_string OCI_TN_RAW("RAW");
        static const simba_string OCI_TN_VARCHAR2("VARCHAR2");
        static const simba_string OCI_TN_TIMESTAMP("TIMESTAMP");
        static const simba_string OCI_TN_TIMESTAMP_WTZ("TIMESTAMP_WITH_TIME_ZONE");
        static const simba_string OCI_TN_TIMESTAMP_WLTZ("TIMESTAMP_WITH_LOCAL_TIME_ZONE");
        static const simba_string OCI_TN_INTERVALDAY("INTERVAL_DAY_TO_SECOND");
        static const simba_string OCI_TN_INTERVALYEAR("INTERVAL_YEAR_TO_MONTH");
        static const simba_string OCI_TN_XMLTYPE("XMLTYPE");
        static const simba_string OCI_TN_ROWID("ROWID");
        static const simba_string OCI_TN_UROWID("UROWID");
        static const simba_string OCI_TN_UNKNOWN("UNKNOWN");

        // Oracle version from when object name size was increased from 30 to 128
        static const simba_string ORACLE_DB_VERSION_12_2("12.2.0.1.0");

        /// @brief Settings structure for the driver.
        struct OCISettings
        {
            // Optional upper limit for the amount of bytes the driver's buffers are to be bound by.
            simba_uint32 m_bufferMemoryLimit;

            // Flag to check is sys/system tables are enabled
            bool m_isTableTypeEnabled;

            // Flag to check if forced SQL_WCHAR is enabled
            bool m_isForcedSqlWcharSupportEnabled;

            // Flag to set CatalogDetails
            CatalogDetails m_catalogDetails;

            // Indicated if Statement Caching  enabled on this connection.
            bool m_isStmtCacheEnabled;

            // Statement cahche size.
            simba_uint16 m_stmtCacheSize;

            // Authenticate using external credentials. No username or password is provided. (OWN)
            bool m_useExternalCredentials;

            // Use TCPS for protocol type (OWN)
            bool m_useTcps;

            // Flag of using TNS name or not
            bool m_useTNS;

            // Flag to determine how bind buffer is allocated memory
            bool m_useDynamicBindBuffer;

            // TNS Name (OWN)
            simba_string m_TNS;

            // User Name (OWN)
            simba_string m_uid;
            
            // Password (OWN)
            simba_string m_password;

            // Service Name (OWN)
            simba_string m_svc;

            // Host Name (OWN)
            simba_string m_host;

            // Port (OWN)
            simba_uint16 m_port;

            // Query Timeout (OWN)
            simba_uint32 m_queryTimeout;
            
            // Authenticator (OWN)
            simba_string m_authenticator;

            // Token (OWN)
            simba_string m_token;

            // SSL_SERVER_DN_MATCH to enforce server-side certificate validation (OWN)
            bool m_ssl_server_dn_match;
            
            // SSL_SERVER_CERT_DN to provide SSL certificate DN (OWN)
            simba_string m_ssl_server_cert_dn;

            /// @brief Constructor.
            OCISettings() :
                m_bufferMemoryLimit(DEFAULT_MEM_LIMIT),
                m_isTableTypeEnabled(false),
                m_isForcedSqlWcharSupportEnabled(false),
                m_catalogDetails(ALL_TABLES),
                m_isStmtCacheEnabled(false),
                m_useExternalCredentials(false),
                m_useTcps(false),
                m_useTNS(false),
                m_ssl_server_dn_match(false),
                m_queryTimeout(0),
                m_stmtCacheSize(DEFAULT_STATEMENT_CACHE_SIZE),
                m_useDynamicBindBuffer(false)
            {
            }
        };
}
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// MACRO Definition
////////////////////////////////////////////////////////////////////////////////////////////////////
/// Macros to facilitate exception throwing in the OracleOCI DSII.
// Throw an ErrorException with state key DIAG_GENERAL_ERROR, component id ORACLEOCI_ERROR, and the 
// given message id.  Row number and column number may also be specified.
#define OCITHROWGEN(...)                                                                \
{                                                                                       \
    throw Simba::Support::ErrorException(Simba::Support::DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, __VA_ARGS__); \
}

// Throw an ErrorException with state key DIAG_GENERAL_ERROR, component id ORACLEOCI_ERROR, and the 
// given message id and message parameter.
#define OCITHROWGEN1(id, param)                                                         \
{                                                                                       \
    std::vector<simba_wstring> msgParams;                                               \
    msgParams.push_back(param);                                                         \
    throw Simba::Support::ErrorException(Simba::Support::DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, id, msgParams);\
}

// Throw an ErrorException with state key DIAG_GENERAL_ERROR, component id ORACLEOCI_ERROR, and the 
// given message id and two message parameters.
#define OCITHROWGEN2(id, param1, param2)                                                \
{                                                                                       \
    std::vector<simba_wstring> msgParams;                                               \
    msgParams.push_back(param1);                                                        \
    msgParams.push_back(param2);                                                        \
    throw Simba::Support::ErrorException(Simba::Support::DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, id, msgParams);\
}


/// @brief Defines a macro for validating that the previous OCI function call is ok, and
/// throwing an exception if not ok.
/// 
/// @param in_errorHandle       The OCI error handle.
/// @param in_errorCode         The return code from the OCI function call.
/// @param id                   The input 
#define CHK_OCI_SUCCESS1(in_errorHandle, in_errorCode,id)                                          \
    {                                                                                              \
        switch (in_errorCode)                                                                      \
        {                                                                                          \
            case OCI_SUCCESS_WITH_INFO:                                                            \
            case OCI_ERROR:                                                                        \
            {                                                                                      \
                sb4 errorCode = 0;                                                                 \
                text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];                                      \
                OCIErrorGet(                                                                       \
                    reinterpret_cast<void*> (in_errorHandle),                                      \
                    1,                                                                             \
                    NULL,                                                                          \
                    &errorCode,                                                                    \
                    errorMsgBuffer,                                                                \
                    static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),                                     \
                    OCI_HTYPE_ERROR);                                                              \
                                                                                                   \
                std::vector<simba_wstring> msgParams;                                              \
                msgParams.push_back(simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer))); \
                                                                                                   \
                throw Simba::Support::ErrorException(                                              \
                    Simba::Support::DIAG_GENERAL_ERROR,                                            \
                    ORACLEOCI_ERROR,                                                               \
                    id,                                                                            \
                    msgParams);                                                                    \
             }                                                                                     \
            case OCI_INVALID_HANDLE:                                                               \
            {                                                                                      \
                OCITHROWGEN("OCIInvalidHandle");                                                   \
            }                                                                                      \
                                                                                                   \
            case OCI_STILL_EXECUTING:                                                              \
            {                                                                                      \
                OCITHROWGEN("OCIStillExecuting");                                                  \
            }                                                                                      \
                                                                                                   \
            default: {;}                                                                           \
        }                                                                                          \
}


/// @brief Defines a macro for validating that the previous OCI function call is ok, and
/// throwing an exception if not ok.
/// 
/// @param in_errorHandle       The OCI error handle.
/// @param in_errorCode         The return code from the OCI function call.
#define CHK_OCI_SUCCESS(in_errorHandle, in_errorCode)                                              \
    {                                                                                              \
        switch (in_errorCode)                                                                      \
        {                                                                                          \
            case OCI_SUCCESS_WITH_INFO:                                                            \
            case OCI_ERROR:                                                                        \
            {                                                                                      \
                sb4 errorCode = 0;                                                                 \
                text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];                                      \
                OCIErrorGet(                                                                       \
                    reinterpret_cast<void*> (in_errorHandle),                                      \
                    1,                                                                             \
                    NULL,                                                                          \
                    &errorCode,                                                                    \
                    errorMsgBuffer,                                                                \
                    static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),                                     \
                    OCI_HTYPE_ERROR);                                                              \
                                                                                                   \
                if (OCI_OPERATION_CANCELLED_ERROR == errorCode)                                    \
                {                                                                                  \
                    throw Simba::DSI::OperationCanceledException(                                  \
                        true,                                                                      \
                        errorCode,                                                                 \
                        simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));             \
                }                                                                                  \
                                                                                                   \
                std::vector<simba_wstring> msgParams;                                              \
                msgParams.push_back(simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer))); \
                                                                                                   \
                throw Simba::Support::ErrorException(                                              \
                    Simba::Support::DIAG_GENERAL_ERROR,                                            \
                    ORACLEOCI_ERROR,                                                               \
                    "OCIGeneralError",                                                             \
                    msgParams);                                                                    \
            }                                                                                      \
                                                                                                   \
            case OCI_INVALID_HANDLE:                                                               \
            {                                                                                      \
                OCITHROWGEN("OCIInvalidHandle");                                                   \
            }                                                                                      \
                                                                                                   \
            case OCI_STILL_EXECUTING:                                                              \
            {                                                                                      \
                OCITHROWGEN("OCIStillExecuting");                                                  \
            }                                                                                      \
                                                                                                   \
            default: {;}                                                                           \
        }                                                                                          \
}


// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Validates the result of OCIStmtExecute and throws an appropriate exception.
/// 
/// @param in_errorHandle       The OCI error handle. (NOT OWN)
/// @param in_errorCode         The return code from the OCI function call.
/// @param in_warningListener   The warning listener to log warnings to. If this is NULL,
///                             warnings are treated as errors instead. (NOT OWN)
////////////////////////////////////////////////////////////////////////////////////////////////////
inline void CheckStmtExecute(
    OCIError* in_errorHandle,
    sword in_errorCode,
    IWarningListener* in_warningListener = NULL)
{
    using namespace Simba::OracleOCI;

    switch (in_errorCode)
    {
    case OCI_SUCCESS_WITH_INFO:
    {
        if (in_warningListener)
        {
            sb4 errorCode = 0;
            text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];
            OCIErrorGet(
                reinterpret_cast<void*> (in_errorHandle),
                1,
                NULL,
                &errorCode,
                errorMsgBuffer,
                static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),
                OCI_HTYPE_ERROR);

            // Ignore this particular warning, as the InstantClient does.
            if (OCI_NULL_IN_AGGREGATE != errorCode)
            {
                in_warningListener->PostPreformattedWarning(
                    DIAG_GENERAL_WARNING,
                    errorCode,
                    simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
            }

            break;
        }

        // Intentional fall-through for NULL warning listeners.
    }

    case OCI_ERROR:
    {
        sb4 errorCode = 0;
        text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];
        OCIErrorGet(
            reinterpret_cast<void*> (in_errorHandle),
            1,
            NULL,
            &errorCode,
            errorMsgBuffer,
            static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),
            OCI_HTYPE_ERROR);

        if (OCI_OPERATION_CANCELLED_ERROR == errorCode)
        {
            throw Simba::DSI::OperationCanceledException(
                true,
                errorCode,
                simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
        }
        else if (OCI_COLUMN_DATA_TRUNCATION == errorCode)
        {
            in_warningListener->PostPreformattedWarning(
                DIAG_GENERAL_WARNING,
                errorCode,
                simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
            break;
        }

        std::vector<simba_wstring> msgParams;
        msgParams.push_back(simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
        throw Simba::Support::ErrorException(
            Simba::Support::DIAG_GENERAL_ERROR,
            ORACLEOCI_ERROR,
            "OCIGeneralError",
            msgParams);
    }

    case OCI_INVALID_HANDLE:
    {
        OCITHROWGEN("OCIInvalidHandle");
    }

    case OCI_STILL_EXECUTING:
    {
        OCITHROWGEN("OCIStillExecuting");
    }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Validates the result of OCIStmtFetch and check if warning/error can be ignored.
/// 
/// @param in_errorHandle       The OCI error handle. (NOT OWN)
/// @param in_errorCode         The return code from the OCI function call.
/// @param in_warningListener   The warning listener to log warnings to. If this is NULL,
///                             warnings are treated as errors instead. (NOT OWN)
///
/// @ return   bool value indicating whether warning/error can be ignored i.e. the fetch thread
///            should be throw an error.
///                       True - can be ignored and fetch thread doesn't throw an error
///                       False - cannot be ignored and fetch thread throws an error
////////////////////////////////////////////////////////////////////////////////////////////////////
inline bool CheckStmtFetch(
    OCIError* in_errorHandle,
    sword in_errorCode,
    IWarningListener* in_warningListener = NULL)
{
    using namespace Simba::OracleOCI;

    switch (in_errorCode)
    {
    case OCI_SUCCESS_WITH_INFO:
    {
        if (in_warningListener)
        {
            sb4 errorCode = 0;
            text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];
            OCIErrorGet(
                reinterpret_cast<void*> (in_errorHandle),
                1,
                NULL,
                &errorCode,
                errorMsgBuffer,
                static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),
                OCI_HTYPE_ERROR);
            // Ignore this particular warning, as the InstantClient does.
            if (OCI_NULL_IN_AGGREGATE != errorCode)
            {
                in_warningListener->PostPreformattedWarning(
                    DIAG_GENERAL_WARNING,
                    errorCode,
                    simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
            }
            return true;
        }
        // Intentional fall-through for NULL warning listeners.
    }
    case OCI_ERROR:
    {
        sb4 errorCode = 0;
        text errorMsgBuffer[MAX_ERROR_BUFFER_LENGTH];
        OCIErrorGet(
            reinterpret_cast<void*> (in_errorHandle),
            1,
            NULL,
            &errorCode,
            errorMsgBuffer,
            static_cast<ub4>(MAX_ERROR_BUFFER_LENGTH),
            OCI_HTYPE_ERROR);
        if (OCI_COLUMN_DATA_TRUNCATION == errorCode)
        {
            in_warningListener->PostPreformattedWarning(
                DIAG_GENERAL_WARNING,
                errorCode,
                simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
            return true;
        }
        break;
    }
    case OCI_INVALID_HANDLE:
    case OCI_STILL_EXECUTING:
    {
        return false;
    }
    default:
    {
        return true;
    }
    }
    return false;
}
#endif
