// =================================================================================================
///  @file SignalHandlerSingleton.h
///
///  SignalHandlerSingleton class header.
///
///  Copyright (C) 2006-2012 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_SIGNALHANDLERSINGLETON_H_
#define _SIMBA_SUPPORT_SIGNALHANDLERSINGLETON_H_

#include "Simba.h"
#include "SignalHandlerImpl.h"

#include <map>

namespace Simba
{
namespace Support
{
    class ISignalAction;
}
}

namespace Simba
{
namespace Support
{
    /// @brief Singleton class for specifying actions to be used in response to interrupt signals.
    class SignalHandlerSingleton
    {
    // Public ======================================================================================
    public:
        /// @brief Sets an action to handle an interrupt signal.
        /// 
        /// @param in_signal            Interrupt signal to handle
        /// @param in_signalAction      Action to execute when in_signal is raised. NULL unsets the 
        ///                             current action from the signal. (OWN)
        /// @param in_allowOverride     Allow this signal to override any signal handler that was
        ///                             already set. If false, the handler will not be set if an 
        ///                             existing handler is in place.
        void SetSignalAction(
            simba_int32 in_signal, 
            ISignalAction* in_signalAction,
            bool in_allowOverride = true);

        /// @brief Removes any signal actions associated with a signal and handles a
        ///        the signal with the SIG_DFL handler.
        /// 
        /// @param in_signal  The signal to unset actions on.
        void UnSetSignalAction(simba_int32 in_signal);

        /// @brief Get the signalHandlerSingleton instance. 
        /// 
        /// InitializeInstance() must have been called first or this will return NULL.
        static SignalHandlerSingleton* GetInstance();

        /// @brief Set the SignalHandlerSingleton instance. 
        /// 
        /// This should be called early in the program's execution before GetInstance() is called.
        static void InitializeInstance();

        /// @brief Destructs the singleton instance and all owned signal actions.
        static void DestroyInstance();

    // Private =====================================================================================
    private:
        /// @brief Singleton constructor.
        SignalHandlerSingleton();

        /// @brief Singleton destructor.
        ~SignalHandlerSingleton();

        /// @brief Static method to be called by the OS signal handling routines. 
        /// 
        /// Invokes HandleSignal() on the s_signalHandler instance.
        ///
        /// @param in_signal Signal being raised
        static void StaticHandler(simba_int32 in_signal);

        /// @brief Handles a signal by looking up the appropriate ISignalAction and calling its
        /// DoSignalAction function.
        /// 
        /// @param in_signal Signal being raised
        void HandleSignal(simba_int32 in_signal);

        /// @brief Adds or increases the reference count for in_action in m_signalActionCounts
        ///
        /// @param in_action Action to add a reference to 
        void IncreaseActionCount(ISignalAction* in_action);

        /// @brief Lowers or removes the reference count for in_action in m_signalActionCounts
        /// If the count reaches 0, destructs in_action.
        /// 
        /// @param in_action Action to remove a reference to.
        void DecreaseActionCount(ISignalAction* in_action);

        /// @brief Singleton instance of the signal handler
        static SignalHandlerSingleton* s_signalHandler;

        /// @brief Map of signals to their actions.
        std::map<simba_int32, ISignalAction*> m_signalActionMap;

        /// @brief Map of signal actions to a count of the number of signals it they are being used for
        /// OWNED - Actions are destroyed when removal of an action causes the count to reach 0 
        /// or during destruction of the singleton
        std::map<ISignalAction*, simba_uint32> m_signalActionCounts;
    };
}
}

#endif
