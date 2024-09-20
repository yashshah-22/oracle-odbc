// ==========================================================================================================================
///  @file Promise.h
///
///  Declaration/Implementation of Promise. Used to populate Futures.
///
///  Copyright (C) 2018-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_PROMISE_H_
#define _SIMBA_SUPPORT_PROMISE_H_

#include "Simba.h"

#include "Future.h"
#include "ILogger.h"

namespace Simba
{
namespace Support
{
    namespace detail
    {
        struct DoNothing
        {
            void operator()()
            {
                // Do nothing.
            }
        };
    }

    /// @brief Used to fill a Future object with a result.
    ///
    /// @tparam NotifyWasSet        Called after setting the promise's value (before releasing the lock)
    ///
    /// Note: An object of this type is not thread-safe. Communication between it and it's paired FutureState _is_,
    ///       but any methods on this object itself should only be called from a single thread at a time.
    template <typename T, typename NotifyWasSet = Simba::Support::detail::DoNothing>
    class Promise
    {
        SIMBA_SAFE_CLASS(Promise);
    // Public ===============================================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_condVar       The condition variable used for synchronization.
        Promise(ConditionVariable& in_condVar, NotifyWasSet in_notifyWasSet = NotifyWasSet()) :
            m_state(new FutureState<T>(in_condVar)),
            m_notifyWasSet(in_notifyWasSet)
        {
            // Do nothing.
        }

        /// @brief Get a Future<T> linked with this object.
        ///
        /// This may be called multiple times, and each time it will return an equivalent object (i.e. any set value
        /// can be retrieved from any of them, but only once in total).
        Future<T> GetFuture() const
        {
            return Future<T>(m_state);
        }

        /// @brief Whether Set() has been called on this object.
        bool IsSet() const
        {
            return m_state->IsReady();
        }

        /// @brief Set a value on the associated Future.
        ///
        /// @param in_value     The value to set.
        void Set(AutoPtr<T> in_value)
        {
            m_state->Set(in_value, m_notifyWasSet);
        }

        /// @brief Set a value on the associated Future.
        ///
        /// @param in_value     The value to set. (Will create a copy on the heap)
        void Set(const T& in_value)
        {
            m_state->Set(in_value, m_notifyWasSet);
        }

        /// @brief Set an error on the associated Future.
        ///
        /// @param in_error     The error to set.
        void SetError(const ErrorException& in_error)
        {
            m_state->SetError(in_error, m_notifyWasSet);
        }

        /// @brief Provide a way for the associated Future to cancel this computation.
        ///
        /// @param in_toNotifyOnCancel      The object to notify when the Future associated with this Promise attempts to cancel.
        ///                                 If NULL, unsets the previously-set object. (NOT OWN)
        ///
        /// Note: call SetCancelNotification(NULL) to unset the object before it gets destroyed.
        void SetCancelNotification(INotifiable* in_toNotifyOnCancel)
        {
            m_state->SetCancelNotification(in_toNotifyOnCancel);
        }

        /// @brief Destructor.
        ~Promise()
        {
            if (!IsSet())
            {
                try
                {
                    m_state->SetError(
                        ErrorException(
                            DIAG_GENERAL_ERROR,
                            SEN_LOCALIZABLE_DIAG(SUPPORT_ERROR, L"FutureNotSetAtPromiseDestruction")),
                        m_notifyWasSet);
                }
                catch (...)
                {
                    SIMBA_ABORT_ON_UNEXPECTED_EXCEPTION();
                }
            }
        }

    // Private ==============================================================================================================
    private:
        const SharedPtr<FutureState<T> > m_state;
        const NotifyWasSet m_notifyWasSet;
    };

    // Specialized for void when we don't care about the return value, just waiting for completion (or failure)
    template <typename NotifyWasSetT>
    class Promise<void, NotifyWasSetT>
    {
        SIMBA_SAFE_CLASS(Promise);
    // Public ===============================================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_condVar       The condition variable used for synchronization.
        Promise(ConditionVariable& in_condVar, NotifyWasSetT in_notifyWasSet = NotifyWasSetT()) :
            m_state(new FutureState<void>(in_condVar)),
            m_notifyWasSet(in_notifyWasSet)
        {
            // Do nothing.
        }

        /// @brief Get a Future<void> linked with this object.
        ///
        /// This may be called multiple times, and each time it will return an equivalent object (i.e. any set value
        /// can be retrieved from any of them, but only once in total).
        Future<void> GetFuture() const
        {
            return Future<void>(m_state);
        }

        /// @brief Whether Set() has been called on this object.
        bool IsSet() const
        {
            return m_state->IsReady();
        }

        /// @brief Set a value on the associated Future.
        ///
        /// @param in_value     The value to set.
        void SetIsComplete()
        {
            m_state->SetIsComplete(m_notifyWasSet);
        }

        /// @brief Set an error on the associated Future.
        ///
        /// @param in_error     The error to set.
        void SetError(const ErrorException& in_error)
        {
            m_state->SetError(in_error, m_notifyWasSet);
        }

        /// @brief Provide a way for the associated Future to cancel this computation.
        ///
        /// @param in_toNotifyOnCancel      The object to notify when the Future associated with this Promise attempts to cancel.
        ///                                 If NULL, unsets the previously-set object. (NOT OWN)
        ///
        /// Note: call SetCancelNotification(NULL) to unset the object before it gets destroyed.
        void SetCancelNotification(INotifiable* in_toNotifyOnCancel)
        {
            m_state->SetCancelNotification(in_toNotifyOnCancel);
        }

        /// @brief Destructor.
        ~Promise()
        {
            if (!IsSet())
            {
                try
                {
                    m_state->SetError(
                        ErrorException(
                            DIAG_GENERAL_ERROR,
                            SEN_LOCALIZABLE_DIAG(SUPPORT_ERROR, L"FutureNotSetAtPromiseDestruction")),
                            m_notifyWasSet);
                }
                catch (...)
                {
                    SIMBA_ERROR_TRACE_SWALLOW_EXCEPTIONS();
                    SIMBA_ABORT("Should never get here!");
                }
            }
        }

    // Private ==============================================================================================================
    private:
        const SharedPtr<FutureState<void> > m_state;
        const NotifyWasSetT m_notifyWasSet;
    };
}
}

#endif
