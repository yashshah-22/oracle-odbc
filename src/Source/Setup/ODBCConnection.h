//==================================================================================================
///  @file ODBCConnection.h
///
///  Definition of the Class ODBCConnection
///
///  Copyright (C) 2014 Simba Technologies Incorporated
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_ODBCCONNECTION_H_
#define _SIMBA_ORACLEOCI_ODBCCONNECTION_H_

#include "OracleOCI.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief This class represents an ODBC connection to a driver.
    class ODBCConnection
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ODBCConnection() {}

        /// @brief Destructor.
        ~ODBCConnection() {}

        /// @brief Attempts to make a connection to the ODBC driver.
        ///
        /// @param in_connectionString      The string to use to connect.
        ///
        /// @exception ErrorException if there is an error connecting.
        void Connect(const simba_wstring& in_connectionString);
    };
}
}

#endif
