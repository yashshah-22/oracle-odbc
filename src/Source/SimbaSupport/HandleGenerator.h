// ==========================================================================================================================
/// @file HandleGenerator.h
///
/// HandleGenerator class header.
///
/// Copyright (C) 2014-2019 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_HANDLEGENERATOR_H_
#define _SIMBA_SUPPORT_HANDLEGENERATOR_H_

#include "CriticalSection.h"
#include "CriticalSectionLock.h"

#include <algorithm>
#include <limits>

namespace Simba
{
namespace Support
{
    /// @brief Class that generates handles of a specified integer type.
    ///        The first handle generated will be 1.
    /// @param HANDLE_TYPE  The type of handle being generated.
    template<typename HANDLE_TYPE>
    class HandleGenerator
    {
        SIMBA_SAFE_CLASS(HandleGenerator);

        typedef equivalent_simba_int<HANDLE_TYPE, false> HANDLE_TRAITS;
        /// The integer type used internally for incrementing handles.
        typedef typename HANDLE_TRAITS::type HANDLE_INT_TYPE;
    // Public ===============================================================================================================
    public:
#undef max
        /// @brief Constructor.
        ///
        /// @param in_handleLimit   The maximum number of handles to support (at a time).   
        ///                         0 if there's no (explicit) limit.
        HandleGenerator(HANDLE_INT_TYPE in_handleLimit = 0) :
            m_nextHandle(1),
            m_handleLimit((in_handleLimit > 0) ? in_handleLimit : std::numeric_limits<HANDLE_INT_TYPE>::max())
        {
            // Do nothing.
        }

        /// @brief Destructor.
        ~HandleGenerator() {}

        /// @brief Releases the HANDLE_TYPE and sets it for reuse. 
        void RemoveHandle(HANDLE_TYPE in_handle)
        {
            SIMBASSERT(in_handle);

            CriticalSectionLock lock(m_criticalsection);

            SIMBA_RELEASE_ASSERT(
                HANDLE_TRAITS::CastTo(in_handle) < m_nextHandle,
                "Freeing handle %p that was never generated",
                in_handle);
            SIMBA_ASSERT(
                !m_handlesDisposed.Contains(in_handle),
                "Double-free of handle %p",
                in_handle);

            // Add the disposed handle to the disposed handle queue.
            m_handlesDisposed.Push(in_handle);
        }

        /// @brief Generate new HANDLE_TYPE.
        /// 
        /// The first handle generated will be 1.
        /// 
        /// @return The new handle. NON-ZERO values indicate success. 
        ///         A value of ZERO is an error and indicates this generator has run out of handles.
        HANDLE_TYPE GenerateHandle()
        {
            CriticalSectionLock lock(m_criticalsection);

            // Use handle from queue if possible to prevent it from getting too long.
            if (m_handlesDisposed.HasElements())
            {
                return m_handlesDisposed.Pop();
            }

            // Otherwise, check to see if we're out of handles.
            if (m_handleLimit + 1 == m_nextHandle)
            {
                return 0;
            }

            // If not, return next handle.
            return HANDLE_TRAITS::CastFrom(m_nextHandle++);
        }

        /// @brief Get the maximum number of concurrent handles supported by this object.
        HANDLE_INT_TYPE GetHandleLimit() const
        {
            return m_handleLimit;
        }

    // Private ==============================================================================================================
    private:
        // Critical section.
        CriticalSection m_criticalsection;

        // Queue to keep track of freed handles, so we can return them in FIFO order.
        class Queue
        {
            SIMBA_SAFE_CLASS(Queue);
        public:
            Queue() : m_inputVec(&m_vectors[0]), m_outputVec(&m_vectors[1])
            {
                // Do nothing.
            }

            void Push(HANDLE_TYPE in_value)
            {
                m_inputVec->push_back(in_value);
            }

            HANDLE_TYPE Pop()
            {
                if (m_outputVec->empty())
                {
                    SIMBASSERT(!m_inputVec->empty());
                    std::swap(m_inputVec, m_outputVec);
                    std::reverse(m_outputVec->begin(), m_outputVec->end());
                }

                const HANDLE_TYPE result(m_outputVec->back());
                SIMBASSERT(result);
                m_outputVec->pop_back();

                return result;
            }

            bool HasElements() const
            {
                return !m_vectors[0].empty() || !m_vectors[1].empty();
            }

            bool Contains(HANDLE_TYPE in_value) const
            {
                return Contains(in_value, m_vectors[0]) || Contains(in_value, m_vectors[1]);
            }

        private:
            bool Contains(HANDLE_TYPE in_value, const std::vector<HANDLE_TYPE>& in_vec) const
            {
                return in_vec.end() != std::find(in_vec.begin(), in_vec.end(), in_value);
            }

            std::vector<HANDLE_TYPE> m_vectors[2];
            std::vector<HANDLE_TYPE>* m_inputVec;
            std::vector<HANDLE_TYPE>* m_outputVec;
        } m_handlesDisposed;

        /// The maximum number of handles to support.
        const HANDLE_INT_TYPE m_handleLimit;

        /// The integer to return for the next handle.
        HANDLE_INT_TYPE m_nextHandle;
    };
}
}

#endif
