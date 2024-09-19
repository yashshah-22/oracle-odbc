// ==========================================================================================================================
///  @file Future.h
///
///  Object used to access the result of an asynchronous operation.
///
///  Copyright (C) 2018-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_FUTURE_H_
#define _SIMBA_SUPPORT_FUTURE_H_

#include "Simba.h"

#include "FutureState.h"

namespace Simba
{
namespace Support
{
    /// @brief Used to access the result of an asynchronous operation.
    /// See Simba::Support::Promise
    ///
    /// @tparam T       The type of object returned.
    template <typename T>
    class Future
    {
        template <typename S, typename NotifyWasSet>
        friend class Promise;
    // Public ===============================================================================================================
    public:

        /// @brief Create an 'invalid' future.
        Future()
        {
            // Do nothing.
        }

        /// @brief Attempt to cancel the computation of this Future's value.
        ///
        /// Note: If the associated promise supports cancellation, it should set an error on this Future.
        void Cancel()
        {
            if (IsValid())
            {
                m_state->Cancel();
            }
        }

        /// @brief Clear this object to make it equivalent to a default-constructed one.
        ///
        /// After this call, IsValid() will return false.
        void Clear()
        {
            m_state.Reset(NULL);
        }

        /// @brief Whether the associated promise has set an error on this future.
        ///
        /// Will return false if this isn't a 'valid' future.
        bool HasError() const
        {
            return IsValid() && m_state->HasError();
        }

        /// @brief Whether the associated promise has set a value on this future.
        ///
        /// Will return false if this isn't a 'valid' future.
        bool HasValue() const
        {
            return IsValid() && m_state->HasValue();
        }

        /// @brief Whether the computation associated with this future is complete
        ///
        /// Will return true if this isn't a 'valid' future.
        bool IsReady() const
        {
            return !IsValid() || m_state->IsReady();
        }

        /// @brief Whether this object is associated with a promise.
        bool IsValid() const
        {
            return !m_state.IsNull();
        }

        /// @brief Wait until IsReady() is true.
        void WaitUntilReady() const
        {
            if (IsValid())
            {
                m_state->WaitUntilReady();

                SIMBASSERT(IsReady());
            }
        }

        /// @brief Get the value associated with this future.
        ///
        /// Note: This will throw if there is no promise associated with this future, or if
        ///       it sets an error on the future.
        ///
        /// @return The value associated with this future. Will not be NULL.
        const AutoPtr<T> Get()
        {
            if (!IsValid())
            {
                SIMBATHROW(std::runtime_error("Simba::Support::Future::Get(): Attempted to retrieve value from invalid Future."));
            }

            return m_state->Get();
        }

        /// @brief Get the value associated with this future.
        ///
        /// Note: This will throw if there is no promise associated with this future, or if
        ///       it sets an error on the future.
        ///
        /// @param in_waitTimeInMiliSec     Maximum number of milliseconds to wait before timing out.
        ///
        /// @return The value associated with this future, or NULL if we timed out before it was ready.
        const AutoPtr<T> Get(simba_uint32 in_waitTimeInMiliSec)
        {
            if (!IsValid())
            {
                SIMBATHROW(std::runtime_error("Simba::Support::Future::Get(): Attempted to retrieve value from invalid Future."));
            }

            return m_state->Get(in_waitTimeInMiliSec);
        }

        void Swap(Future<T> in_other)
        {
            m_state.Swap(in_other.m_state);
        }

        friend void swap(Future<T>& in_first, Future<T>& in_second)
        {
            in_first.Swap(in_second);
        }

    // Private ==============================================================================================================
    private:
        Future(SharedPtr<FutureState<T> > in_state) : m_state(SIMBA_MOVE(in_state))
        {
            SIMBASSERT(!m_state.IsNull());
        }

        SharedPtr<FutureState<T> > m_state;
    };

    // Specialized for void when we don't care about the return value, just waiting for completion (or failure)
    template <>
    class Future<void>
    {
        template <typename S, typename NotifyWasSet>
        friend class Promise;
    // Public ===============================================================================================================
    public:

        /// @brief Create an 'invalid' future.
        Future()
        {
            // Do nothing.
        }

        /// @brief Attempt to cancel the computation of this Future's value.
        ///
        /// Note: If the associated promise supports cancellation, it should set an error on this Future.
        void Cancel()
        {
            if (IsValid())
            {
                m_state->Cancel();
            }
        }

        /// @brief Clear this object to make it equivalent to a default-constructed one.
        ///
        /// After this call, IsValid() will return false.
        void Clear()
        {
            m_state.Reset(NULL);
        }

        /// @brief Whether the associated promise has set an error on this future.
        ///
        /// Will return false if this isn't a 'valid' future.
        bool HasError() const
        {
            return IsValid() && m_state->HasError();
        }

        /// @brief Whether the associated promise has completed successfully.
        ///
        /// Will return false if this isn't a 'valid' future.
        bool IsComplete() const
        {
            return IsValid() && m_state->IsComplete();
        }

        /// @brief Whether the computation associated with this future is complete
        ///
        /// Will return true if this isn't a 'valid' future.
        bool IsReady() const
        {
            return !IsValid() || m_state->IsReady();
        }

        /// @brief Whether this object is associated with a promise.
        bool IsValid() const
        {
            return !m_state.IsNull();
        }

        /// @brief Wait until IsReady() is true.
        void WaitUntilReady() const
        {
            if (IsValid())
            {
                m_state->WaitUntilReady();

                SIMBASSERT(IsReady());
            }
        }

        /// @brief Block until the associated promise completes (or fails)
        ///
        /// @exception if there is no promise associated with this future, or if it sets an error on the future.
        void Get() const
        {
            if (!IsValid())
            {
                SIMBATHROW(std::runtime_error("Simba::Support::Future<void>::Get(): Attempted to wait on invalid Future."));
            }

            m_state->Get();
        }

        /// @brief Block until the associated promise completes (or fails), or the given timeout expires.
        ///
        /// @param in_waitTimeInMiliSec     Maximum number of milliseconds to wait before timing out.
        ///
        /// @return true if the future completed successfully, false if we timed out before it was ready.
        /// @exception if there is no promise associated with this future, or if it sets an error on the future.
        bool Get(simba_uint32 in_waitTimeInMiliSec) const
        {
            if (!IsValid())
            {
                SIMBATHROW(std::runtime_error("Simba::Support::Future<void>::Get(): Attempted to wait on invalid Future."));
            }

            return m_state->Get(in_waitTimeInMiliSec);
        }

        void Swap(Future in_other)
        {
            m_state.Swap(in_other.m_state);
        }

        friend void swap(Future& in_first, Future& in_second)
        {
            in_first.Swap(in_second);
        }

        // Private ==============================================================================================================
    private:
        Future(SharedPtr<FutureState<void> > in_state) : m_state(SIMBA_MOVE(in_state))
        {
            SIMBASSERT(!m_state.IsNull());
        }

        SharedPtr<FutureState<void> > m_state;
    };
}
}

#endif
