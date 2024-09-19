///////////////////////////////////////////////////////////////////////////////////////////////////
///  @file ISignalAction.h
///
///  ISignalAction interface header.
///
///  Copyright (C) 2006-2011 Simba Technologies Incorporated.
///////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef _SIMBA_SUPPORT_ISIGNALACTION_H_
#define _SIMBA_SUPPORT_ISIGNALACTION_H_

#include "Simba.h"

// Include SignalHandlerImpl.h for the possible signal code definitions
#include "SignalHandlerImpl.h"

namespace Simba
{
namespace Support
{
    /// @brief Interface for defining actions to respond to interrupt signals being raised.
    class ISignalAction
    {
    // Public ======================================================================================
    public:
        /// @brief Destructor.
        virtual ~ISignalAction() {}

        /// @brief Handles a given signal.
        ///
        /// If this SignalAction is set for multiple signals, it may be possible for a second 
        /// interrupt signal to interrupt the first execution of DoSignalAction. The 
        /// implementation of DoSignalAction should be aware of this possibility and handle it 
        /// appropriately.
        ///
        /// Upon return from DoSignalAction, the program will resume from it's previous point of
        /// execution. To avoid this, DoSignalAction may call exit() to terminate all execution.
        ///
        /// Because the state of the program is unknown, DoSignalAction should avoid directly or
        /// indirectly (de)allocating memory on the heap, using low-level I/O, using system calls,
        /// or using setjmp & longjmp.
        ///
        /// @param in_signal Id of the signal being handled.
        virtual void DoSignalAction(simba_int32 in_signal) = 0;

        /// @brief Check to see if the signal handler for this action should be re-set after being 
        /// triggered. The SignalHandlerSingleton checks this after calling DoSignalAction().
        ///
        /// @param in_signal Signal to possibly be re-set.
        ///
        /// @return True if the signal should be re-set, false if it should be unset.
        virtual bool ResetSignal(simba_int32 in_signal) = 0;

    // Protected ===================================================================================
    protected:
        /// @brief Protected constructor for derived classes.
        ISignalAction() {}
    };
}
}

#endif
