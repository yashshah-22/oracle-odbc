// ==========================================================================================================================
///  @file BadScaleException.h
///
///  Definition of the Class BadScaleException.
///
///  Copyright (C) 2007-2024 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_BADSCALEEXCEPTION_H_
#define _SIMBA_SUPPORT_BADSCALEEXCEPTION_H_

#include "BadTypeMetadataException.h"

namespace Simba
{
namespace Support
{
    /// @brief Used for reporting bad scale type metadata.
    class BadScaleException : public BadTypeMetadataException
    {
    // Public ===============================================================================================================
    public:
        /// @brief Constructor. 
        ///
        /// @param in_supportError  A SupportError for this exception.    
        BadScaleException(const SupportError& in_supportError);

        /// @brief Constructor.
        /// 
        /// @param in_supportError  A SupportError for this exception.
        /// @param in_msgParams     Parameters to be used to construct the error message.
        BadScaleException(const SupportError& in_supportError, const std::vector<simba_wstring>& in_msgParams);
    };
}
}

#endif

