// ==========================================================================================================================
///  @file BadPrecisionException.h
///
///  Definition of the Class BadPrecisionException.
///
///  Copyright (C) 2007-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_BADPRECISIONEXCEPTION_H_
#define _SIMBA_SUPPORT_BADPRECISIONEXCEPTION_H_

#include "Simba.h"
#include "BadTypeMetadataException.h"

namespace Simba
{
namespace Support
{
    /// @brief Used for reporting bad Precision type metadata.
    class BadPrecisionException : public BadTypeMetadataException
    {
    // Public ===============================================================================================================
    public:
        /// @brief Constructor. 
        ///
        /// @param in_supportError  A SupportError for this exception.    
        BadPrecisionException(const SupportError& in_supportError);

        /// @brief Constructor.
        /// 
        /// @param in_supportError  A SupportError for this exception.
        /// @param in_msgParams     Parameters to be used to construct the error message.
        DEPRECATED("Deprecated in SEN 10.1.20, use BadPrecisionException(const SupportError&, std::vector<LocalizableString>) instead.")
        BadPrecisionException(
            const SupportError& in_supportError,
            const std::vector<simba_wstring>& in_msgParams);

        /// @brief Constructor.
        /// 
        /// @param in_supportError  A SupportError for this exception.
        /// @param in_msgParams     Parameters to be used to construct the error message.
        BadPrecisionException(
            const SupportError& in_supportError,
            std::vector<LocalizableString> in_msgParams);
    };
}
}

#endif
