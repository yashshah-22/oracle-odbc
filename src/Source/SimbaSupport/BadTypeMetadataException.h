// ==========================================================================================================================
///  @file BadTypeMetadataException.h
///
///  Definition of the Class BadTypeMetadataException.
///
///  Copyright (C) 2007-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_BADTYPEMETADATAEXCEPTION_H_
#define _SIMBA_SUPPORT_BADTYPEMETADATAEXCEPTION_H_

#include "Simba.h"
#include "SupportException.h"

namespace Simba
{
namespace Support
{
    /// @brief Used for reporting bad type metadata.
    class BadTypeMetadataException : public SupportException
    {
    // Public ===============================================================================================================
    public:
        /// @brief Constructor. 
        ///
        /// @param in_supportError  A SupportError for this exception.    
        BadTypeMetadataException(const SupportError& in_supportError);

        /// @brief Constructor.
        /// 
        /// @param in_supportError  A SupportError for this exception.
        /// @param in_msgParams     Parameters to be used to construct the error message.
        DEPRECATED("Deprecated in SEN 10.1.20, use BadTypeMetadataException(const SupportError&, std::vector<LocalizableString>) instead.")
        BadTypeMetadataException(
            const SupportError& in_supportError,
            const std::vector<simba_wstring>& in_msgParams);

        /// @brief Constructor.
        /// 
        /// @param in_supportError  A SupportError for this exception.
        /// @param in_msgParams     Parameters to be used to construct the error message.
        BadTypeMetadataException(
            const SupportError& in_supportError,
            std::vector<LocalizableString> in_msgParams);
    };
}
}

#endif
