// =================================================================================================
///  @file SignalHandlerImpl.h
///
///  SignalHandlerImpl class header.
///
///  Copyright (C) 2006-2012 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_SIGNALHANDLERIMPL_H_
#define _SIMBA_SUPPORT_SIGNALHANDLERIMPL_H_

#include "Simba.h"

#include <signal.h>

#if defined(WIN32) || defined(_WIN64)
    // Windows doesn't define certain signals so detect and define them here using negative
    // values to avoid conflicting with existing definitions (All Windows signal values are positive)
    // Also define flags to tell the implementation code to ignore that signal value since Windows 
    // doesn't understand it and will generate an error.
    //
    // This allows platform agnostic code to define handlers for signals that might only be 
    // generated on one platform.

    #ifndef SIGHUP
        #define SIGHUP    -100
        #define IGNORESIGHUP
    #endif

    #ifndef SIGQUIT
        #define SIGQUIT    -101
        #define IGNORESIGQUIT
    #endif

    #ifndef SIGKILL
        #define SIGKILL -102
        #define IGNORESIGKILL
    #endif

    #ifndef SIGPIPE
        #define SIGPIPE -103
        #define IGNORESIGPIPE
    #endif

    #ifndef SIGALRM
        #define SIGALRM -104
        #define IGNORESIGALRM
    #endif

#endif

namespace Simba
{
namespace Support
{
    /// @brief Implementation class for platform specific OS calls to set signal handling functions.
    class SignalHandlerImpl
    {
    // Public ======================================================================================
    public:
        /// @brief Typedef for the handler function signature common to all platforms.
        typedef void (*HandlerFunction)(simba_int32);

        /// @brief Set the signal handler function to use for a given signal.
        ///
        /// If a signal is ever triggered, the handler is reset to the default handler (no action)
        /// so if you want to re-handle that signal, the handler must re-call SetSignalHandler.
        /// This should be the first thing done in case a signal is thrown while the signal handler
        /// is already running.
        ///
        /// @param in_signal            Signal to assign handler function to. Valid signals are:
        ///                                 - SIGHUP
        ///                                 - SIGINT
        ///                                 - SIGQUIT
        ///                                 - SIGILL
        ///                                 - SIGABRT
        ///                                 - SIGFPE
        ///                                 - SIGKILL
        ///                                 - SIGSEGV
        ///                                 - SIGPIPE
        ///                                 - SIGALRM
        ///                                 - SIGTERM. 
        ///                             Certain signals (mentioned above) are platform specific and 
        ///                             will be ignored.
        /// @param in_handlerFunction   Function to call when the specified signal is raised.
        /// 
        /// @return Returns the previous handler function if any.
        static HandlerFunction SetSignalHandler(
            simba_int32 in_signal, 
            HandlerFunction in_handlerFunction);

        /// @brief Removes a signal handler.
        ///
        /// @param in_signal            Signal to remove the handler for.
        ///
        /// @return Signal handler that was unset.
        static HandlerFunction UnSetSignalHandler(simba_int32 in_signal);

        /// @brief Gets if the signal handler for a signal is set to something non-default.
        /// 
        /// @param in_signal            Signal to check handler for.
        ///
        /// @return True if the signal handler for in_signal has already been set.
        static bool IsHandlerSet(simba_int32 in_signal);

    // Private =====================================================================================
    private:
        /// @brief Constructor.
        SignalHandlerImpl() {}

        /// @brief Destructor.
        ~SignalHandlerImpl() {}    
    };
}
}

#endif
