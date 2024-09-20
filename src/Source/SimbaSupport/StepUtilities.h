// =================================================================================================
///  @file StepUtilities.h
///
///  Definition of StepUtilities class
///
///  Copyright (C) 2014-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_STEPUTILITIES_H_
#define _SIMBA_SUPPORT_STEPUTILITIES_H_

#include "Simba.h"

namespace Simba
{
namespace Support
{
    /// @brief A class providing utility functions for Step-based concurrency testing
    class StepUtilities
    {
    // Public ======================================================================================
    public:
        /// @brief  Get the Step key from Touchstone
        static void GetStepKey();

        /// @brief  Send the message to the Step Daemon
        /// @param  in_message  The message to be sent   
        static void SendStepMessage(const simba_char* in_message);
    };
        
}
}

#endif
