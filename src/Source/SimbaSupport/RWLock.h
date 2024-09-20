// ==========================================================================================================================
/// @file RWLock.h
///
/// RWLock class header.
///
/// Copyright (C) 2014-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_RWLOCK_H_
#define _SIMBA_SUPPORT_RWLOCK_H_

#include "Simba.h"

namespace Simba
{
namespace Support
{
    // Forward declarations to allow use of friend class
    class ReadSectionLock;
    class WriteSectionLock;

    /// @brief A class that wraps platform specific "Read/Write Lock" implementation.
    ///        Must be used with ReadSectionLock or WriteSectionLock to ensure proper pairing of
    ///        read/write lock & unlock calls.
    class RWLock
    {
        SIMBA_SAFE_CLASS(RWLock);
    // Public ===============================================================================================================
    public:

        // ReadSectionLock and WriteSectionLock are friend classes to access members of the RWLock
        // to ensure that the appropriate Acquire is always paired with the related Release.
        friend class ReadSectionLock;
        friend class WriteSectionLock;

        /// @brief Constructor.
        RWLock();

        /// @brief Destructor.
        ~RWLock();

    // Private ==============================================================================================================
    private:
        /// @brief Enters a critical section.
        void AcquireRead() const
        {
            // MAINTENANCE NOTE: Inlined for performance reasons.
#if defined(WIN32) || defined(_WIN64)
            ::AcquireSRWLockShared(&m_lock);
#else
            if (const int error = pthread_rwlock_rdlock(&m_lock))
            {
                SIMBA_ABORT("pthread_rwlock_rdlock() failed with %d", error);
            }
#endif
        }

        /// @brief Enters a critical section.
        void AcquireWrite() const
        {
            // MAINTENANCE NOTE: Inlined for performance reasons.
#if defined(WIN32) || defined(_WIN64)
            ::AcquireSRWLockExclusive(&m_lock);
#else
            if (const int error = pthread_rwlock_wrlock(&m_lock))
            {
                SIMBA_ABORT("pthread_rwlock_wrlock() failed with %d", error);
            }
#endif
        }

        /// @brief Leaves a critical section.
        void ReleaseRead() const
        {
            // MAINTENANCE NOTE: Inlined for performance reasons.
#if defined(WIN32) || defined(_WIN64)
            ::ReleaseSRWLockShared(&m_lock);
#else
            if (const int error = pthread_rwlock_unlock(&m_lock))
            {
                SIMBA_ABORT("pthread_rwlock_unlock() failed with %d", error);
            }
#endif
        }

        /// @brief Leaves a critical section.
        void ReleaseWrite() const
        {
            // MAINTENANCE NOTE: Inlined for performance reasons.
#if defined(WIN32) || defined(_WIN64)
            ::ReleaseSRWLockExclusive(&m_lock);
#else
            if (const int error = pthread_rwlock_unlock(&m_lock))
            {
                SIMBA_ABORT("pthread_rwlock_unlock() failed with %d", error);
            }
#endif
        }

        // Platform-dependent RWLock object
        mutable simba_rwlock m_lock;
    };

    /// @brief A class that supports exception safe use of a RWLock to preform a read lock.
    class ReadSectionLock
    {
        SIMBA_SAFE_CLASS(ReadSectionLock);
    // Public ===============================================================================================================
    public:
        /// @brief Constructor acquires the read lock.
        ///
        /// @param in_lock          The lock to acquire.
        ReadSectionLock(const RWLock& in_lock): m_lock(in_lock)
        {
            m_lock.AcquireRead();
        }

        /// @brief Destructor releases the read lock.
        ~ReadSectionLock()
        {
            m_lock.ReleaseRead();
        }

    // Private ==============================================================================================================
    private:
        // The lock. Const so a ReadSectionLock can be used inside a const method.
        const RWLock& m_lock;
    };

    /// @brief A class that supports exception safe use of a RWLock to preform a write lock.
    class WriteSectionLock
    {
        SIMBA_SAFE_CLASS(WriteSectionLock);
    // Public ===============================================================================================================
    public:
        /// @brief Constructor acquires the write lock.
        ///
        /// @param in_lock          The lock to acquire.
        WriteSectionLock(const RWLock& in_lock): m_lock(in_lock)
        {
            m_lock.AcquireWrite();
        }

        /// @brief Destructor releases the write lock.
        ~WriteSectionLock()
        {
            m_lock.ReleaseWrite();
        }

    // Private ==============================================================================================================
    private:
        // The lock. Const so a WriteSectionLock can be used inside a const method.
        const RWLock& m_lock;
    };
}
}

#endif
