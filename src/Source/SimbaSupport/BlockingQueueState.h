// ==========================================================================================================================
///  @file BlockingQueueState.h
///
///  Backing store for BlockingQueue<T>
///
///  Copyright (C) 2018-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_BLOCKINGQUEUESTATE_H_
#define _SIMBA_SUPPORT_BLOCKINGQUEUESTATE_H_

#include "Simba.h"

#include "AutoPtr.h"
#include "ConditionVariable.h"
#include "CriticalSectionLock.h"
#include "ErrorException.h"
#include "ILogger.h"
#include "ThreadSafeSharedObject.h"

#include <stdexcept>
#include <deque>

namespace Simba
{
namespace Support
{
    template <typename T>
    class BlockingQueue;
    template <typename T>
    class BlockingQueueSource;

    /// @brief Used to indicate the result of a call to Pop()/ConditionalPop() on BlockingQueue/BlockingQueueState.
    enum BlockingQueueResult
    {
        /// @brief A value was returned.
        BLOCKING_QUEUE_RETURNED_VALUE,

        /// @brief The queue had a value to return, but the predicate passed into ConditionalPop() rejected it.
        ///        A subsequent call to ConditionalPop() with a different predicate that does not reject the value,
        ///        or a call to Pop(), will return the rejected value. (Assuming no other threads consume it in the meantime)
        BLOCKING_QUEUE_VALUE_REJECTED,

        /// @brief No value was returned because the timeout expired, but the queue may return values in the future.
        BLOCKING_QUEUE_TIMED_OUT,

        /// @brief No value was returned, and no more valus _will_ be returned in the future from this queue.
        BLOCKING_QUEUE_FINISHED
    };

    /// @brief Backing store for BlockingQueue/BlockingQueue source.
    template <typename T>
    class BlockingQueueState : public ThreadSafeSharedObject
    {
        friend class BlockingQueue<T>;
        friend class BlockingQueueSource<T>;

        BlockingQueueState(ConditionVariable& in_condVar) : m_condVar(in_condVar), m_state(UNFINISHED)
        {
            // Do nothing.
        }

        ~BlockingQueueState()
        {
            while (!m_queue.empty())
            {
                delete m_queue.back();
                m_queue.pop_back();
            }
        }

        static bool TrivialConditionalPopPredicate(T&)
        {
            return true;
        }

        /// @brief Try to get an element from the queue, but leave it in the queue if it fails the provided predicate.
        ///
        /// @param out_value                Where to place the returned element (If this method returns BLOCKING_QUEUE_RETURNED_VALUE)
        /// @param in_predicate             The predicate that decides whether a value should be returned or left in the queue.
        /// @param out_remainingElements    The number of elements currently remaining in the queue (Not including the one being returned)
        ///
        /// @return What happened.
        template <typename Predicate>
        BlockingQueueResult ConditionalPop(AutoPtr<T>& out_value, Predicate in_predicate, size_t* out_remainingElements = NULL)
        {
            out_value.Clear();

            CriticalSectionLock lock(m_condVar);

            while ((UNFINISHED == m_state) && m_queue.empty())
            {
                m_condVar.Wait();
            }

            return DoPop(out_value, out_remainingElements, SIMBA_MOVE(in_predicate));
        }

        /// @brief Try to get an element from the queue.
        ///
        /// @param out_value                Where to place the returned element (If this method returns BLOCKING_QUEUE_RETURNED_VALUE)
        /// @param out_remainingElements    The number of elements currently remaining in the queue (Not including the one being returned)
        ///
        /// @return What happened.
        BlockingQueueResult Pop(AutoPtr<T>& out_value, size_t* out_remainingElements = NULL)
        {
            out_value.Clear();

            CriticalSectionLock lock(m_condVar);

            while ((UNFINISHED == m_state) && m_queue.empty())
            {
                m_condVar.Wait();
            }

            return DoPop(out_value, out_remainingElements, &TrivialConditionalPopPredicate);
        }

        /// @brief Try to get an element from the queue.
        ///
        /// @param out_value                Where to place the returned element (If this method returns BLOCKING_QUEUE_RETURNED_VALUE)
        /// @param in_waitTimeInMiliSec     How long to wait before returning BLOCKING_QUEUE_TIMED_OUT
        /// @param out_remainingElements    The number of elements currently remaining in the queue (Not including the one being returned)
        ///
        /// @return What happened.
        BlockingQueueResult Pop(AutoPtr<T>& out_value, simba_uint32 in_waitTimeInMiliSec, size_t* out_remainingElements = NULL)
        {
            out_value.Clear();

            CriticalSectionLock lock(m_condVar);

            if ((UNFINISHED == m_state) && m_queue.empty())
            {
                m_condVar.Wait(in_waitTimeInMiliSec); // TODO: Spurious wakeup
            }
            if ((UNFINISHED == m_state) && m_queue.empty())
            {
                if (out_remainingElements)
                {
                    *out_remainingElements = 0;
                }

                return BLOCKING_QUEUE_TIMED_OUT;
            }

            return DoPop(out_value, out_remainingElements, &TrivialConditionalPopPredicate);
        }

        size_t GetQueueSize() const
        {
            CriticalSectionLock lock(m_condVar);

            return m_queue.size();
        }

        /// @brief Whether the queue may produce more elements.
        ///
        /// Note: This may return a false positive if called between the last time an element is pushed onto the queue
        ///       and the queue is explicitly finished.
        bool HasMore() const
        {
            CriticalSectionLock lock(m_condVar);

            return !m_queue.empty() || (UNFINISHED == m_state);
        }

        /// @brief If the queue is in a failed state.
        bool Failed() const
        {
            CriticalSectionLock lock(m_condVar);

            return m_queue.empty() && (FINISHED_WITH_ERROR == m_state);
        }

        /// @brief Whether Finish() has been called on this object.
        bool IsFinished() const
        {
            CriticalSectionLock lock(m_condVar);

            return (UNFINISHED != m_state);
        }

        /// @brief Try to get an element from the queue.
        ///
        /// @param out_value                Where to place the returned element (If this method returns BLOCKING_QUEUE_RETURNED_VALUE)
        /// @param out_remainingElements    The number of elements currently remaining in the queue (Not including the one being returned)
        /// @param in_predicate             The predicate that decides whether a value should be returned or left in the queue.
        ///
        /// @return What happened.
        template <typename Predicate>
        BlockingQueueResult DoPop(AutoPtr<T>& out_value, size_t* out_remainingElements, Predicate in_predicate)
        {
            if (!m_queue.empty())
            {
                SIMBASSERT(m_queue.back());
                if (!in_predicate(*m_queue.back()))
                {
					if (out_remainingElements)
					{
						*out_remainingElements = m_queue.size();
					}
                    return BLOCKING_QUEUE_VALUE_REJECTED;
                }

                out_value.Attach(m_queue.back());
                m_queue.pop_back();

                if (out_remainingElements)
                {
                    *out_remainingElements = m_queue.size();
                }

                return BLOCKING_QUEUE_RETURNED_VALUE;
            }
            else if (FINISHED_WITHOUT_ERROR == m_state)
            {
                SIMBASSERT(m_error.IsNull());

                if (out_remainingElements)
                {
                    *out_remainingElements = 0;
                }

                return BLOCKING_QUEUE_FINISHED;
            }

            SIMBASSERT(FINISHED_WITH_ERROR == m_state);
            if (!m_error.IsNull())
            {
                throw *m_error;
            }

            SIMBATHROW(std::runtime_error(
                "Simba::Support::BlockingQueueState::DoPop(): Error occurred in generating value, and another error occurred attempting to store the first error."));
        }

        /// @brief Push a value onto the queue. Should be called by BlockingQueueSource
        size_t Push(AutoPtr<T> in_value)
        {
            SIMBASSERT(!in_value.IsNull());

            CriticalSectionLock lock(m_condVar);
            EnsureUnfinished();

            m_queue.push_front(in_value.Get());
            in_value.Detach();

            m_condVar.NotifyAll();

            return m_queue.size();
        }

        /// @brief Set this queue as finished. Should be called by BlockingQueueSource
        void Finish()
        {
            CriticalSectionLock lock(m_condVar);
            EnsureUnfinished();

            m_state = FINISHED_WITHOUT_ERROR;

            m_condVar.NotifyAll();
        }

        /// @brief Set this queue as failed. Should be called by BlockingQueueSource
        void Finish(const ErrorException& in_error)
        {
            CriticalSectionLock lock(m_condVar);
            EnsureUnfinished();

            m_state = FINISHED_WITH_ERROR;
            try
            {
                m_error.Attach(new ErrorException(in_error));
            }
            catch (...)
            {
                SIMBA_ERROR_TRACE_SWALLOW_EXCEPTIONS();
            }

            m_condVar.NotifyAll();
        }

        void EnsureUnfinished()
        {
            switch (m_state)
            {
                case UNFINISHED:
                {
                    // Affirmative
                    return;
                }

                case FINISHED_WITHOUT_ERROR:
                case FINISHED_WITH_ERROR:
                {
                    SIMBATHROW(
                        ErrorException(
                            DIAG_GENERAL_ERROR,
                            SEN_LOCALIZABLE_DIAG(SUPPORT_ERROR, L"BlockingQueueAlreadyFinished")));
                }

                default:
                {
                    SIMBA_ABORT_ON_INVALID_ENUM(m_state);
                }
            }
        }

        ConditionVariable& m_condVar;
        std::deque<T*> m_queue;
        AutoPtr<ErrorException> m_error;

        enum State
        {
            UNFINISHED,

            FINISHED_WITHOUT_ERROR,

            FINISHED_WITH_ERROR
        } m_state;
    };
}
}

#endif
