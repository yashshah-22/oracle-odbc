// ==========================================================================================================================
///  @file BlockingQueue.h
///
///  Object used to access a queue of results from an asynchronous operation.
///
///  Copyright (C) 2018 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_BLOCKINGQUEUE_H_
#define _SIMBA_SUPPORT_BLOCKINGQUEUE_H_

#include "BlockingQueueState.h"

namespace Simba
{
namespace Support
{
    /// @brief Used to access a queue of results from an asynchronous operation.
    /// @tparam T       The type of object returned.
    template <typename T>
    class BlockingQueue
    {
    // Public ===============================================================================================================
    public:
        BlockingQueue(SharedPtr<BlockingQueueState<T> > in_state) : m_state(SIMBA_MOVE(in_state))
        {
            SIMBASSERT(!m_state.IsNull());
        }

        // Create an empty queue.
        BlockingQueue()
        {
            // Do nothing.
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
            if (m_state.IsNull())
            {
                if (out_remainingElements) *out_remainingElements = 0;
                return BLOCKING_QUEUE_FINISHED;
            }

            const BlockingQueueResult result(
                m_state->ConditionalPop(out_value, SIMBA_MOVE(in_predicate), out_remainingElements));

            if (BLOCKING_QUEUE_FINISHED == result)
            {
                // Free the state earlier.
                m_state.Reset();
            }

            return result;
        }

        /// @brief Try to get an element from the queue.
        ///
        /// @param out_value                Where to place the returned element (If this method returns BLOCKING_QUEUE_RETURNED_VALUE)
        /// @param out_remainingElements    The number of elements currently remaining in the queue (Not including the one being returned)
        ///
        /// @return What happened.
        BlockingQueueResult Pop(AutoPtr<T>& out_value, size_t* out_remainingElements = NULL)
        {
            if (m_state.IsNull())
            {
                if (out_remainingElements) *out_remainingElements = 0;
                return BLOCKING_QUEUE_FINISHED;
            }

            const BlockingQueueResult result(m_state->Pop(out_value, out_remainingElements));

            if (BLOCKING_QUEUE_FINISHED == result)
            {
                // Free the state earlier.
                m_state.Reset();
            }

            return result;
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
            if (m_state.IsNull())
            {
                if (out_remainingElements) *out_remainingElements = 0;
                return BLOCKING_QUEUE_FINISHED;
            }

            const BlockingQueueResult result(m_state->Pop(out_value, in_waitTimeInMiliSec, out_remainingElements));

            if (BLOCKING_QUEUE_FINISHED == result)
            {
                // Free the state earlier.
                m_state.Reset();
            }

            return result;
        }

        /// @brief Whether the queue may product more elements.
        ///
        /// Note: This may return a false positive if called between the last time an element is pushed onto the queue
        ///       and the queue is explicitly finished.
        bool HasMore() const
        {
            if (m_state.IsNull())
            {
                return false;
            }

            return m_state->HasMore();
        }

        /// @brief If the queue is in a failed state.
        bool Failed() const
        {
            if (m_state.IsNull())
            {
                return false;
            }

            return m_state->Failed();
        }

    // Private ==============================================================================================================
    private:
        SharedPtr<BlockingQueueState<T> > m_state;
    };
}
}

#endif
