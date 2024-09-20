// ==========================================================================================================================
///  @file AsyncProcedure.h
///
///  Declaration/Implementation of AsyncProcedure. Used for synchronization.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_ASYNC_PROCEDURE_H_
#define _SIMBA_SUPPORT_ASYNC_PROCEDURE_H_

#include "Promise.h"

namespace Simba
{
namespace Support
{
    /// @brief Used to synchronize between threads. One thread can wait for the 'asynchronous procedure' to complete,
    ///        _and_ get notified if it completes in error.
    class AsyncProcedure : private Promise<void>
    {
    // Public ===============================================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_condVar       The condition variable used for synchronization.
        explicit AsyncProcedure(ConditionVariable& in_condVar) : Promise<void>(in_condVar), m_future(GetFuture())
        {
            // Do nothing.
        }

        using Promise<void>::IsSet;
        using Promise<void>::SetIsComplete;
        using Promise<void>::SetError;

        /// @brief Block until SetIsComplete() or SetError() is called on this object.
        ///
        /// @exception if SetError() was called on this object (before SetIsComplete())
        void Wait() const
        {
            m_future.Get();
        }

        /// @brief Block until SetIsComplete() or SetError() is called on this object., or the given timeout expires.
        ///
        /// @param in_waitTimeInMiliSec     Maximum number of milliseconds to wait before timing out.
        ///
        /// @return True if SetIsComplete() was called,
        ///         False if the timeout expired before SetIsComplete() or SetError() were called.
        /// @exception Ff SetError() was called on this object (before SetIsComplete() or the timeout expired)
        bool Wait(simba_uint32 in_waitTimeInMiliSec) const
        {
            return m_future.Get(in_waitTimeInMiliSec);
        }

    // Private ==============================================================================================================
    private:
        const Future<void> m_future;
    };
}
}

#endif
