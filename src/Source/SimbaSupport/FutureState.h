// ==========================================================================================================================
///  @file FutureState.h
///
///  Declaration/Implementation of FutureState, used for the implementation of Future/Promise
///
///  Copyright (C) 2018-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_FUTURESTATE_H_
#define _SIMBA_SUPPORT_FUTURESTATE_H_

#include "Simba.h"

#include "ConditionVariable.h"
#include "CriticalSectionLock.h"
#include "ErrorException.h"
#include "ILogger.h"
#include "INotifiable.h"
#include "SharedPtr.h"
#include "ThreadSafeSharedObject.h"

#include <stdexcept>

namespace Simba
{
namespace Support
{
    namespace Detail
    {
        // Base class to share code between different instantiations of FutureState
        // (and between main template & void specialization)
        class FutureStateBase : public ThreadSafeSharedObject
        {
            SIMBA_SAFE_CLASS(FutureStateBase);
        // Public ===========================================================================================================
        public:
            /// @brief Whether the associated promise has set an error on this object.
            bool HasError() const
            {
                CriticalSectionLock lock(m_condVar);
                return HAS_ERROR == m_state || ERROR_CREATING_ERROR == m_state;
            }

            /// @brief Whether _something_ has been set on this object.
            bool IsReady() const
            {
                CriticalSectionLock lock(m_condVar);
                return Ready();
            }

            /// @brief Wait until IsReady() == true
            void WaitUntilReady() const
            {
                CriticalSectionLock lock(m_condVar);
                while (!Ready())
                {
                    m_condVar.Wait();
                }
            }

        // Protected ========================================================================================================
        protected:
            FutureStateBase(ConditionVariable& in_condVar) :
                m_condVar(in_condVar),
                m_notifiable(NULL),
                m_state(PENDING),
                m_cancelState(NOT_CANCELLED)
            {
                // Do nothing.
            }

            /// @brief Attempt to cancel the associated promise.
            void Cancel()
            {
                INotifiable* toNotify(NULL);

                {
                    CriticalSectionLock lock(m_condVar);

                    while (NOTIFYING == m_cancelState)
                    {
                        m_condVar.Wait();
                    }

                    if (NOT_CANCELLED == m_cancelState)
                    {
                        toNotify = m_notifiable;
                        m_cancelState = toNotify ? NOTIFYING : CANCELLED;
                    }
                }

                if (toNotify)
                {
                    try
                    {
                        Notify(*toNotify);
                    }
                    catch (...)
                    {
                        // Cancellation is best-effort
                        SIMBA_ERROR_TRACE_SWALLOW_EXCEPTIONS();
                    }
                }
            }

            // Note: If the source promise does set a notifiable, then it must call SetCancelNotification(NULL) before
            //       that object is destroyed, to prevent a use-after-free.
            void SetCancelNotification(INotifiable* in_toNotifyOnCancel)
            {
                bool notifyImmediately(false);

                {
                    CriticalSectionLock lock(m_condVar);

                    while (NOTIFYING == m_cancelState)
                    {
                        m_condVar.Wait();
                    }

                    m_notifiable = in_toNotifyOnCancel;
                    if (in_toNotifyOnCancel && (CANCELLED == m_cancelState))
                    {
                        notifyImmediately = true;
                        m_cancelState = NOTIFYING;
                    }
                }

                // Already canceled, so do it now.
                if (notifyImmediately)
                {
                    Notify(*in_toNotifyOnCancel);
                }
            }

            // Notify about cancellation.
            void Notify(INotifiable& in_toNotify)
            {
                try
                {
                    in_toNotify.Notify();
                }
                catch (...)
                {
                    CriticalSectionLock lock(m_condVar);
                    m_cancelState = CANCELLED;

                    m_condVar.NotifyAll();

                    throw;
                }

                CriticalSectionLock lock(m_condVar);
                m_cancelState = CANCELLED;

                m_condVar.NotifyAll();
            }

            // The following should only be called while holding the lock

            bool Ready() const
            {
                return PENDING != m_state;
            }

            ConditionVariable& m_condVar;

            // Used to propagate cancellation to the source promise. (NOT OWN)
            INotifiable* m_notifiable;

            enum
            {
                PENDING,

                COMPLETED,

                HAS_ERROR,

                ERROR_CREATING_ERROR
            } m_state;

            enum
            {
                NOT_CANCELLED,

                CANCELLED,

                NOTIFYING
            } m_cancelState;
        };
    }

    template <typename T>
    class Future;
    template <typename T, typename NotifyWasSet>
    class Promise;

    // @brief Backing store for implementation of Promise/Future.
    template <typename T>
    class FutureState : public Detail::FutureStateBase
    {
        template <typename S, typename NotifyWasSet>
        friend class Promise;
        friend class Future<T>;

        FutureState(ConditionVariable& in_condVar) : Detail::FutureStateBase(in_condVar)
        {
            // Do nothing.
        }

        ~FutureState()
        {
            switch (m_state)
            {
                case COMPLETED:
                {
                    // OK if already consumed, since delete NULL is a no-op
                    delete m_valueOrError.Value;
                    break;
                }

                case HAS_ERROR:
                {
                    SIMBASSERT(m_valueOrError.Error);
                    delete m_valueOrError.Error;
                    break;
                }

                default:
                    break;
            }
        }

        /// @brief Whether the associated promise has set a value on this object.
        bool HasValue() const
        {
            CriticalSectionLock lock(m_condVar);
            return (COMPLETED == m_state) && m_valueOrError.Value;
        }

        /// @brief Wait until the value/error is ready, then get it.
        const AutoPtr<T> Get()
        {
            CriticalSectionLock lock(m_condVar);
            while (!Ready())
            {
                m_condVar.Wait();
            }

            return DoGet();
        }

        /// @brief Wait (with a timeout) until the value/error is ready, return it, or NULL if timed out.
        const AutoPtr<T> Get(simba_uint32 in_waitTimeInMiliSec)
        {
            CriticalSectionLock lock(m_condVar);
            if (!Ready())
            {
                // TODO: Account for spurious wakeup?
                m_condVar.Wait(in_waitTimeInMiliSec);
            }

            if (!Ready())
            {
                return AutoPtr<T>();
            }

            return DoGet();
        }

        /// @brief Set a value on this object. Should be called by the associated promise.
        template <typename NotifyWasSet>
        void Set(AutoPtr<T> in_value, NotifyWasSet in_notifyWasSet)
        {
            SIMBASSERT(!in_value.IsNull());

            CriticalSectionLock lock(m_condVar);
            EnsureUnready();

            m_valueOrError.Value = in_value.Detach();
            m_state = COMPLETED;

            m_condVar.NotifyAll();
            in_notifyWasSet();
        }

        /// @brief Set a value on this object. Should be called by the associated promise.
        template <typename NotifyWasSet>
        void Set(const T& in_value, NotifyWasSet in_notifyWasSet)
        {
            Set(AutoPtr<T>(new T(in_value)), in_notifyWasSet);
        }

        /// @brief Set an error on this object. Should be called by the associated promise.
        template <typename NotifyWasSet>
        void SetError(const ErrorException& in_error, NotifyWasSet in_notifyWasSet)
        {
            CriticalSectionLock lock(m_condVar);
            EnsureUnready();

            try
            {
                m_valueOrError.Error = new ErrorException(in_error);
                m_state = HAS_ERROR;
            }
            catch (...)
            {
                m_state = ERROR_CREATING_ERROR;

                SIMBA_ERROR_TRACE_SWALLOW_EXCEPTIONS();

                try
                {
                    SIMBA_TRACE("Failed to store error: %s", in_error.ToString().GetAsUTF8().c_str());
                }
                catch (...)
                {
                    SIMBA_ERROR_TRACE_SWALLOW_EXCEPTIONS();
                }
            }

            m_condVar.NotifyAll();
            in_notifyWasSet();
        }

        // The following should only be called while holding the lock

        const AutoPtr<T> DoGet()
        {
            switch (m_state)
            {
                case COMPLETED:
                {
                    if (m_valueOrError.Value)
                    {
                        AutoPtr<T> result(m_valueOrError.Value);
                        m_valueOrError.Value = NULL;

                        return result;
                    }

                    SIMBATHROW(std::runtime_error("Simba::Support::FutureState::DoGet(): Attempted to retrieve value more than once."));
                }

                case HAS_ERROR:
                {
                    SIMBA_RELEASE_ASSERT(m_valueOrError.Error, "State is HAS_ERROR, but error is NULL!");
                    SIMBATHROW(*m_valueOrError.Error);
                }

                case ERROR_CREATING_ERROR:
                {
                    SIMBATHROW(
                        std::runtime_error(
                            "Simba::Support::FutureState::DoGet(): Error occurred in generating value, and another error occurred attempting to store the first error."));
                }

                case PENDING:
                default:
                {
                    SIMBA_ABORT_ON_INVALID_ENUM(m_state);
                }
            }
        }

        void EnsureUnready()
        {
            if (Ready())
            {
                SIMBATHROW(
                    ErrorException(
                        DIAG_GENERAL_ERROR,
                        SEN_LOCALIZABLE_DIAG(SUPPORT_ERROR, L"FutureAlreadySet")));
            }
        }

        // TODO: Use a Variant class here.
        union
        {
            T* Value;
            ErrorException* Error;
        } m_valueOrError;
    };

    // Specialized for void when we don't care about the return value, just waiting for completion (or failure)
    template <>
    class FutureState<void> : public Detail::FutureStateBase
    {
        template <typename S, typename NotifyWasSet>
        friend class Promise;
        friend class Future<void>;

        FutureState(ConditionVariable& in_condVar) : Detail::FutureStateBase(in_condVar)
        {
            // Do nothing.
        }

        /// @brief Whether the associated promise has set a value on this object.
        bool IsComplete() const
        {
            CriticalSectionLock lock(m_condVar);
            return COMPLETED == m_state;
        }

        /// @brief Wait until complete/failed, and then throw if failed, or return otherwise.
        void Get() const
        {
            CriticalSectionLock lock(m_condVar);
            while (!Ready())
            {
                m_condVar.Wait();
            }

            DoGet();
        }

        /// @brief Wait until complete/failed (with a timeout), and then throw if failed, or return otherwise.
        ///
        /// @return True if complete, false if timed out.
        bool Get(simba_uint32 in_waitTimeInMiliSec) const
        {
            CriticalSectionLock lock(m_condVar);
            if (!Ready())
            {
                // TODO: Account for spurious wakeup?
                m_condVar.Wait(in_waitTimeInMiliSec);
            }

            if (!Ready())
            {
                return false;
            }

            DoGet();
            return true;
        }

        /// @brief Set a value on this object. Should be called by the associated promise.
        template <typename NotifyWasSet>
        void SetIsComplete(NotifyWasSet in_notifyWasSet)
        {
            CriticalSectionLock lock(m_condVar);
            if (Ready())
            {
                SIMBATHROW(ErrorException(DIAG_GENERAL_ERROR, SUPPORT_ERROR, L"FutureAlreadySet"));
            }

            m_state = COMPLETED;

            m_condVar.NotifyAll();
            in_notifyWasSet();
        }

        /// @brief Set an error on this object. Should be called by the associated promise.
        template <typename NotifyWasSet>
        void SetError(const ErrorException& in_error, NotifyWasSet in_notifyWasSet)
        {
            CriticalSectionLock lock(m_condVar);
            if (Ready())
            {
                SIMBATHROW(ErrorException(DIAG_GENERAL_ERROR, SUPPORT_ERROR, L"FutureAlreadySet"));
            }

            try
            {
                m_error.Attach(new ErrorException(in_error));
                m_state = HAS_ERROR;
            }
            catch (...)
            {
                m_state = ERROR_CREATING_ERROR;

                SIMBA_ERROR_TRACE_SWALLOW_EXCEPTIONS();
                SIMBA_TRACE("Failed to store error: %s", in_error.ToString().GetAsUTF8().c_str());
            }

            m_condVar.NotifyAll();
            in_notifyWasSet();
        }

        // The following should only be called while holding the lock

        void DoGet() const
        {
            switch (m_state)
            {
                case COMPLETED:
                {
                    return;
                }

                case HAS_ERROR:
                {
                    SIMBA_RELEASE_ASSERT(!m_error.IsNull(), "State is HAS_ERROR, but error is NULL!");
                    SIMBATHROW(*m_error);
                }

                case ERROR_CREATING_ERROR:
                {
                    SIMBATHROW(std::runtime_error("Simba::Support::FutureState<void>::DoGet(): Error occurred in generating value, and another error occurred attempting to store the first error."));
                }

                case PENDING:
                default:
                {
                    SIMBA_ABORT_ON_INVALID_ENUM(m_state);
                }
            }
        }

        AutoPtr<ErrorException> m_error;
    };
}
}

#endif
