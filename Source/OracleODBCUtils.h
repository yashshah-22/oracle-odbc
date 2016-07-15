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

        /// @brief Validate Connection properties.
        ///
        /// @param in_key   key name of the property.
        /// @param in_val   value to validate.
        ///
        /// @Throw exception when validation failed.
        static void ValidateConnAttr(simba_wstring in_key, simba_wstring in_val);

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

        /// @brief Validate TNS name.
        ///
        /// @param in_tnsName   TNS name to validate.
        ///
        /// @Throw exception when validation failed.
        static void ValidateTnsName(simba_wstring in_tnsName);
    };
}
}

#endif
