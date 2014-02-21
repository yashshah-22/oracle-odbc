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
    template <typename CollectionT, typename ElementT>
    ElementT* GetBufferOf(CollectionT& in_collection, simba_size_t in_position)
    {
        return &in_collection[in_position];
    }

    template <typename CollectionT, typename ElementT>
    ElementT* GetBufferOf(CollectionT& in_collection)
    {
        return GetBufferOf<CollectionT, ElementT>(in_collection, 0);
    }

    const simba_int32 ORACLEOCI_ERROR = 101;

    // Create a define for UTF8 as Oracle doesn't.
    #define OCI_UTF8ID 178

    // The error code when an OCI function call is interrupted with OCIBreak().
    #define OCI_OPERATION_CANCELLED_ERROR 01013

    // The warning code when a NULL column was used in an aggregate function. This warning gets
    // ignored in the InstantClient so we ignore it here.
    #define OCI_NULL_IN_AGGREGATE 24347

    // Defines the maximum buffer length for OCI error messages.
    const simba_int16 MAX_ERROR_BUFFER_LENGTH = 512; 

    // Connection keys.
    // Data Source name.
    static const simba_wstring DSN_KEY(L"DSN");

    // Host is the host name or IP address of the Oracle server.
    static const simba_wstring HOST_KEY(L"HOST");

    // Port is the port on which the Oracle server is listening on.
    static const simba_wstring PORT_KEY(L"PORT");

    // Valid user id for the target Oracle database.
    static const simba_wstring UID_KEY(L"UID");

    // Valid password for the given UID.
    static const simba_wstring PWD_KEY(L"PWD");

    // The service name (tnsname) of the database.
    static const simba_wstring SERVICE_KEY(L"SVC");

    // Optional upper limit for the amount of bytes the driver's buffers are to be bound by
    static const simba_wstring MEM_LIMIT(L"MEMLIM");

    // Default the maximum memory limit to 100MB.
    #define DEFAULT_MEM_LIMIT 104857600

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
    static const simba_string OCI_TN_LONGRAW("LONG RAW");
    static const simba_string OCI_TN_NCHAR("NCHAR");
    static const simba_string OCI_TN_NCLOB("NCLOB");
    static const simba_string OCI_TN_NUMBER("NUMBER");
    static const simba_string OCI_TN_NVARCHAR2("NVARCHAR2");
    static const simba_string OCI_TN_RAW("RAW");
    static const simba_string OCI_TN_VARCHAR2("VARCHAR2");
    static const simba_string OCI_TN_TIMESTAMP("TIMESTAMP");
    static const simba_string OCI_TN_TIMESTAMP_WTZ("TIMESTAMP_WTZ");
    static const simba_string OCI_TN_INTERVALDAY("INTERVAL DAY");
    static const simba_string OCI_TN_INTERVALYEAR("INTERVAL YEAR");
    static const simba_string OCI_TN_XMLTYPE("XMLTYPE");
    static const simba_string OCI_TN_ROWID("ROWID");
    static const simba_string OCI_TN_UROWID("UROWID");

    static const simba_string OCI_TN_UNKNOWN("UNKNOWN");

    /// @brief Settings structure for the driver.
    struct OCISettings
    {
        // Optional upper limit for the amount of bytes the driver's buffers are to be bound by.
        simba_uint32 m_bufferMemoryLimit;

        /// @brief Constructor.
        OCISettings() : m_bufferMemoryLimit(DEFAULT_MEM_LIMIT) {}
    };
}
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// MACRO Definition
////////////////////////////////////////////////////////////////////////////////////////////////////
#define OCITHROWGEN(...)                                                                           \
{                                                                                                  \
    throw ErrorException(DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, __VA_ARGS__);                        \
}

/// @brief Defines a macro for validating that the previous OCI function call is ok, and
/// throwing an exception if not ok.
/// 
/// @param in_errorHandle       The OCI error handle.
/// @param in_errorCode         The return code from the OCI function call.
    #define CHK_OCI_SUCCESS(in_errorHandle, in_errorCode)                                          \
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
                throw ErrorException(                                                              \
                    true,                                                                          \
                    DIAG_GENERAL_ERROR,                                                            \
                    errorCode,                                                                     \
                    simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));                 \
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

            throw ErrorException(
                true,
                DIAG_GENERAL_ERROR,
                errorCode,
                simba_wstring(reinterpret_cast<simba_char*>(errorMsgBuffer)));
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

#endif
