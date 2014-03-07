//==================================================================================================
///  @file OracleODBCUtils.h
///
///  Definition of the Class OracleODBCUtils
///
///  Copyright (C) 2012-2014 Simba Technologies Incorporated.
//==================================================================================================

#ifndef _SIMBA_HARDY_ORACLEODBCUTILS_H_
#define _SIMBA_HARDY_ORACLEODBCUTILS_H_

#include "OracleOCI.h"

#include "CriticalSectionLock.h"
#include "CriticalSection.h"
#include "DSProductHelper.h"
#include "OracleODBCProductVersion.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Common utilitiy functions.
    class OracleODBCUtils
    {
    // Public ======================================================================================
    public:
        /// @brief Escape special characters in a specified string with the specified escape
        /// sequences.
        ///
        /// @param in_charToEscapeSequence      The maps characters to escape to the corresponding 
        ///                                     escape sequence.
        /// @param in_charToEscapeSequenceEnd   Points to the end of the map in_charToEscapeSequence.
        /// @param in_str                       The string to escape.
        /// @param in_strLen                    The length of in_str.
        /// @param out_escapedStr`              The string buffer for storing the escaped string.
        static void EscapeCharactersInString(
            const std::map<simba_char, simba_string>& in_charToEscapeSequence,
            const std::map<simba_char, simba_string>::const_iterator& in_charToEscapeSequenceEnd,
            const simba_char* in_str,
            simba_size_t in_strLen,
            simba_string& out_escapedStr);
    
        /// @brief Sets the dirver's product information.
        static void SetProductInfo();

        /// @brief Gets the driver config branding.
        ///
        /// @return The driver config branding.
        static simba_wstring OracleODBCGetConfigBranding();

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

        // Descrictor made private to prevent from being used.
        ~OracleODBCUtils();
    };
}
}

#endif
