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

        const simba_int32 ORACLEOCI_ERROR = 101;

        // The error messages file to use.
#define ERROR_MESSAGES_FILE "OCIMessages"

        // The logging namespace.
#define LOG_NAMESPACE "Simba::OracleOCI"

        // Create a define for UTF8 as Oracle doesn't.
#define OCI_UTF8ID 871

        // Create a define for the Oracle version of UTF8 as Oracle doesn't.
#define OCI_AL32UTF8 873

        // The encoding of character data going into and coming out of the OCI layer.
#define OCI_CHAR_ENCODING ENC_UTF8

        // The encoding of wide character data going into and coming out of the OCI layer.
#define OCI_WCHAR_ENCODING ENC_UTF16_LE

        // The maximum number of bytes needed to encode a Unicode code point.
#define OCI_MAX_NUM_BYTES_PER_CHAR 4

        // The error code when an OCI function call is interrupted with OCIBreak().
#define OCI_OPERATION_CANCELLED_ERROR 01013

        // The error code when column data is truncated.
#define OCI_COLUMN_DATA_TRUNCATION 1406

        // The warning code when a NULL column was used in an aggregate function. This warning gets
        // ignored in the InstantClient so we ignore it here.
#define OCI_NULL_IN_AGGREGATE 24347

        // Checks to see if the SQL type is a timestamp type.
#define OCI_IS_TIMESTAMP(in_sqlType) ((SQL_TYPE_TIMESTAMP == in_sqlType) || \
                                          (SQL_TIMESTAMP == in_sqlType))

        // Maximum precision allowed for Oracle INTERVAL_YEAR_MONTH and INTERVAL_DAY_SECOND
#define OCI_MAX_INTERVAL_PRECISION 9

        // Default statement cache size
#define DEFAULT_STATEMENT_CACHE_SIZE 20

        // Minimum lower bound for statement cache size
#define MIN_STATMENT_CACHE_SIZE 1

        // Maximum upper bound for statement cache size i.e range of uint16
#define MAX_STATEMENT_CACHE_SIZE 65535

        // Maximum ub2 size
#define MAX_UB2 65535

        // Minimum lower bound for fetch buffer size
#define MIN_FETCH_BUFFER_SIZE 32000

        // Maximum upper bound for fetch buffer size 4GB
#define MAX_FETCH_BUFFER_SIZE 4294967295

        // Minimum lower bound for query timeout
#define MIN_QUERY_TIMEOUT -1

        // Minimum lower bound for query timeout
#define DISABLE_CONNECTION_LEVEL_QUERY_TIMEOUT 0

        // Maximum upper bound for query timeout
        // Since we multiply the value with THOUSAND_MULTIPLYER, Max value is 
        // Maximum positive value for a 32-bit signed binary integer / THOUSAND_MULTIPLYER
#define MAX_QUERY_TIMEOUT 2147483

        // Conversion for milisecond to second
#define THOUSAND_MULTIPLYER 1000

        // Default the memory limit to 100MB.
#define DEFAULT_MEM_LIMIT 104857600

        // Default the stable buffer limit for 32bit windows. 
#define MAX_WIN32_MEM_LIMIT 500000000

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

        // Enable or disable extra system table types 
        static const simba_wstring ENABLE_USER_FILTRATION(L"ENABLEUSERFILTRATION");

        // The flag is used to determine if AUTO_IPD should be switched on or off by default
        static const simba_wstring DISABLE_DEFAULT_AUTO_IPD(L"DISABLEDEFAULTAUTOIPD");

        // The flag is used set the Query Timeout
        static const simba_wstring QUERY_TIMEOUT_KEY(L"QUERYTIMEOUT");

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


        /* DEFINES for OCI types that have been shifted to comply with ODBC spec  for user types
        * and not overlap any SQL type definitions (user types should be >4000).
        *
        * These types correspond to OCI's SQLT_* defined inside ocidfn.h, but shifted by 4000.
        */
#define OCI_T_SHIFT_FACTOR 4000

        /* input data types */
#define OCI_T_CHR  4001                        /* (ORANET TYPE) character string */
#define OCI_T_NUM  4002                          /* (ORANET TYPE) oracle numeric */
#define OCI_T_INT  4003                                 /* (ORANET TYPE) integer */
#define OCI_T_FLT  4004                   /* (ORANET TYPE) Floating point number */
#define OCI_T_STR  4005                                /* zero terminated string */
#define OCI_T_VNU  4006                        /* NUM with preceding length byte */
#define OCI_T_PDN  4007                  /* (ORANET TYPE) Packed Decimal Numeric */
#define OCI_T_LNG  4008                                                  /* long */
#define OCI_T_VCS  4009                             /* Variable character string */
#define OCI_T_NON  4010                      /* Null/empty PCC Descriptor entry */
#define OCI_T_RID  4011                                                /* rowid */
#define OCI_T_DAT  4012                                /* date in oracle format */
#define OCI_T_VBI  4015                                 /* binary in VCS format */
#define OCI_T_BFLOAT 4021                                /* Native Binary float*/
#define OCI_T_BDOUBLE 4022                             /* NAtive binary double */
#define OCI_T_BIN  4023                                  /* binary data(DTYBIN) */
#define OCI_T_LBI  4024                                          /* long binary */
#define OCI_T_UIN  4068                                     /* unsigned integer */
#define OCI_T_SLS  4091                        /* Display sign leading separate */
#define OCI_T_LVC  4094                                  /* Longer longs (char) */
#define OCI_T_LVB  4095                                   /* Longer long binary */
#define OCI_T_AFC  4096                                      /* Ansi fixed char */
#define OCI_T_AVC  4097                                        /* Ansi Var char */
#define OCI_T_IBFLOAT  4100                          /* binary float canonical */
#define OCI_T_IBDOUBLE 4101                         /* binary double canonical */
#define OCI_T_CUR  4102                                        /* cursor  type */
#define OCI_T_RDD  4104                                    /* rowid descriptor */
#define OCI_T_LAB  4105                                          /* label type */
#define OCI_T_OSL  4106                                        /* oslabel type */

#define OCI_T_NTY  4108                                   /* named object type */
#define OCI_T_REF  4110                                            /* ref type */
#define OCI_T_CLOB 4112                                       /* character lob */
#define OCI_T_BLOB 4113                                          /* binary lob */
#define OCI_T_BFILEE 4114                                   /* binary file lob */
#define OCI_T_CFILEE 4115                                /* character file lob */
#define OCI_T_RSET 4116                                     /* result set type */
#define OCI_T_NCO  4122      /* named collection type (varray or nested table) */
#define OCI_T_VST  4155                                      /* OCIString type */
#define OCI_T_ODT  4156                                        /* OCIDate type */

        /* datetimes and intervals */
#define OCI_T_DATE                      4184                      /* ANSI Date */
#define OCI_T_TIME                      4185                           /* TIME */
#define OCI_T_TIME_TZ                   4186            /* TIME WITH TIME ZONE */
#define OCI_T_TIMESTAMP                 4187                      /* TIMESTAMP */
#define OCI_T_TIMESTAMP_TZ              4188       /* TIMESTAMP WITH TIME ZONE */
#define OCI_T_INTERVAL_YM               4189         /* INTERVAL YEAR TO MONTH */
#define OCI_T_INTERVAL_DS               4190         /* INTERVAL DAY TO SECOND */
#define OCI_T_TIMESTAMP_LTZ             4232        /* TIMESTAMP WITH LOCAL TZ */

#define OCI_T_PNTY   4241              /* pl/sql representation of named types */

#define OCI_T_LBI_LLENGTH               4   /*The length of leading length data retrieved from Oracle*/

        /// @brief Settings structure for the driver.
        struct OCISettings
        {
            // Optional upper limit for the amount of bytes the driver's buffers are to be bound by.
            simba_uint32 m_bufferMemoryLimit;

            // Flag to check is sys/system tables are enabled
            bool m_isTableTypeEnabled;

            // Flag to disable all system tables
            bool m_isUserFiltrationEnabled;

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
            
            /// @brief Constructor.
            OCISettings() :
                m_bufferMemoryLimit(DEFAULT_MEM_LIMIT),
                m_isTableTypeEnabled(false),
                m_isUserFiltrationEnabled(false),
                m_isStmtCacheEnabled(false),
                m_useExternalCredentials(false),
                m_useTcps(false),
                m_useTNS(false),
                m_queryTimeout(0),
                m_stmtCacheSize(DEFAULT_STATEMENT_CACHE_SIZE)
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
/// @ return   bool value indicating whether warning/error can be ignored. 
///                       True - can be ignored.
///                       False - cannot be ignored.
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
                return true;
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
