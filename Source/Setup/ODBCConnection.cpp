// =================================================================================================
///  @file ODBCConnection.cpp
///
///  Definition of the ODBCConnection class.
///
///  Copyright (C) 2014 Simba Technologies Incorporated.
// =================================================================================================

#include "ODBCConnection.h"

#include "ErrorException.h"
#include "IODBCStringConverter.h"

using namespace Simba::OracleOCI;

// Macros ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Check that the return code is success, with a general exception if not.
///
/// @param rc               The input return code.
///
/// @exception ErrorException if the return code is not success.
////////////////////////////////////////////////////////////////////////////////////////////////////
#define CHECK_SUCCESS_GEN(rc)                                                                      \
{                                                                                                  \
    if (SQL_SUCCESS != (rc))                                                                       \
    {                                                                                              \
        OCITHROWGEN(L"OCIConnectionErrorGen");                                                      \
    }                                                                                              \
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Check that the return code is success for an environment, with an exception if not.
///
/// @param rc               The input return code.
/// @param hEnv             The environment handle.
///
/// @exception ErrorException if the return code is not success.
////////////////////////////////////////////////////////////////////////////////////////////////////
#define CHECK_SUCCESS_ENV(rc, hEnv)                                                                \
{                                                                                                  \
    if (SQL_SUCCESS != (rc))                                                                       \
    {                                                                                              \
        ThrowError(hEnv, SQL_HANDLE_ENV);                                                          \
    }                                                                                              \
}

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Free all the specified handles.
///
/// @param in_hEnv                  The environment handle to free.
/// @param in_hDbc                  The connection handle to free.
////////////////////////////////////////////////////////////////////////////////////////////////////
inline void CleanUp(SQLHENV& in_hEnv, SQLHDBC& in_hDbc)
{
    if (SQL_NULL_HDBC != in_hDbc)
    {
        SQLDisconnect(in_hDbc);
        SQLFreeHandle(SQL_HANDLE_DBC, in_hDbc);
    }

    if (SQL_NULL_HENV != in_hEnv)
    {
        SQLFreeHandle(SQL_HANDLE_ENV, in_hEnv);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Throw an exception with a message extracted from the input handle.
/// 
/// It is expected there is an error to extract from the input handle.
/// 
/// @param in_handle                The input handle to get the message from.
/// @param in_handleType            The type of the input handle.
////////////////////////////////////////////////////////////////////////////////////////////////////
void ThrowError(SQLHDBC in_handle, SQLSMALLINT in_handleType)
{
#ifndef SERVERTARGET
    // Get the error message associated with the handle.
    SQLCHAR sqlState[6];
    SQLINTEGER nativeError = 0;
    SQLCHAR errorMsg[1024];
    SQLSMALLINT errorMsgLen = 0;

    SQLRETURN diagRc = SQLGetDiagRec(
        in_handleType,
        in_handle,
        1,
        sqlState,
        &nativeError,
        errorMsg,
        1024,
        &errorMsgLen);

    if (SQL_SUCCESS != diagRc)
    {
        // If getting the diagnostics failed, then attempting to get them again would result
        // in an infinite loop, so simply report a general error.
        OCITHROWGEN(L"OCIConnectionErrorGen");
    }

    IODBCStringConverter* converter = Platform::GetPlatform()->GetODBCStringConverter();

    simba_wstring message;
    converter->ConvertSQLCHARCharsToWString(errorMsg, errorMsgLen, false, message);

    throw ErrorException(
        true, 
        DIAG_GENERAL_ERROR, 
        0, 
        message);                 

#endif
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void ODBCConnection::Connect(const simba_wstring& in_connectionString)
{
#ifndef SERVERTARGET
    SQLHENV hEnv = NULL;
    SQLHDBC hDbc = NULL;

    try
    {
        // Create the environment.
        SQLRETURN rc = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
        CHECK_SUCCESS_GEN(rc);

        rc = SQLSetEnvAttr(
            hEnv, 
            SQL_ATTR_ODBC_VERSION, 
            reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), 
            SQL_IS_INTEGER);
        CHECK_SUCCESS_ENV(rc, hEnv);

        // Create the connection.
        rc = SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
        CHECK_SUCCESS_ENV(rc, hEnv);

        // Try to connect.
        simba_string connString = in_connectionString.GetAsPlatformString();
        simba_int16 outConnStringLength = 0;

        rc = SQLDriverConnect(
            hDbc, 
            NULL, 
            reinterpret_cast<SQLCHAR*>(const_cast<simba_char*>(connString.c_str())),
            static_cast<SQLSMALLINT>(connString.size()),
            NULL,
            512,
            &outConnStringLength,
            SQL_DRIVER_NOPROMPT);
        if (SQL_SUCCESS != rc)
        {
            ThrowError(hDbc, SQL_HANDLE_DBC);
        }
    }
    catch (...)
    {
        CleanUp(hEnv, hDbc);
        throw;
    }

    CleanUp(hEnv, hDbc);
#endif
}
