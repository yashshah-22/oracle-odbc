// ==========================================================================================================================
///  @file BlockingQueueSource.h
///
///  Object used to fill a BlockingQueue
///
///  Copyright (C) 2018-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_BLOCKINGQUEUESOURCE_H_
#define _SIMBA_SUPPORT_BLOCKINGQUEUESOURCE_H_

#include "BlockingQueue.h"

namespace Simba
{
namespace Support
{
    /// @brief Used to fill a BlockingQueue object with a result.
    template <typename T>
    class BlockingQueueSource
    {
        SIMBA_SAFE_CLASS(BlockingQueueSource);
    // Public ===============================================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_condVar   The condition variable to use for synchronization.
        BlockingQueueSource(ConditionVariable& in_condVar) : m_state(new BlockingQueueState<T>(in_condVar))
        {
            // Do nothing.
        }

        /// @brief Get the queue associated with this object.
        ///
        /// Note: Can be called multiple times, but all returned objects are equivalent (i.e. pull from the same queue in memory)
        BlockingQueue<T> GetQueue() const
        {
            return BlockingQueue<T>(m_state);
        }

        /// @brief Push a value onto the queue.
        size_t Push(AutoPtr<T> in_value)
        {
            return m_state->Push(in_value);
        }


        size_t GetQueueSize() const
        {
            return m_state->GetQueueSize();
        }

        /// @brief Marks the queue as finished.
        void Finish()
        {
            m_state->Finish();
        }

        /// @brief Marks the queue as failed.
        void Finish(const ErrorException& in_error)
        {
            m_state->Finish(in_error);
        }

        /// @brief Whether Finish() was called.
        bool IsFinished() const
        {
            return m_state->IsFinished();
        }

        /// @brief Destructor
        ~BlockingQueueSource()
        {
            if (!m_state->IsFinished())
            {
                try
                {
                    this->Finish(
                        ErrorException(
                            DIAG_GENERAL_ERROR,
                            SEN_LOCALIZABLE_DIAG(SUPPORT_ERROR, L"BlockingQueueNotFinished")));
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
        SharedPtr<BlockingQueueState<T> > m_state;
    };
}
}

#endif
