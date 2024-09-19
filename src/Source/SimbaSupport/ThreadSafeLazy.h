// ==========================================================================================================================
/// @file ThreadSafeLazy.h
///
/// ThreadSafeLazy class header.
///
/// Copyright (C) 2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_THREADSAFETYLAZY_H
#define _SIMBA_SUPPORT_THREADSAFETYLAZY_H

#include "plat.h"

#include "AutoPtr.h"
#include "CriticalSectionLock.h"

#include <atomic>

namespace Simba
{
namespace Support
{
    /// @brief 'Deleter' to use if you don't want your object to actually be destroyed.
    ///        Useful when using ThreadSafeLazy instances at global scope, if you don't want to run the destructor
    ///        during static destruction.
    template <typename T>
    struct NonDeleter
    {
        static void Free(T* in_toNotDelete)
        {
            UNUSED(in_toNotDelete);
            // Do nothing.
        }
    };

    /// @brief The purpose of ThreadSafeLazy is to create an instance of T using double checked locking pattern.
    /// @param T                The type of object that GetInstance() returns a reference to.
    /// @param TCreator         The class that creates the actual instance of T. It should overrides various form of 
    ///                         DoCreateInstance() depending on the needs (see comments of the function below).
    /// @param Deleter          The deleter for any created instance.
    /// @param TConcreteCreator If TCreator needs to (optionally) delegate creating the instance to a   
    ///                         temporary concrete creator, this is for that purpose.
    template<class T, class TCreator, typename Deleter = AutoPtr_DefaultDeallocator<T>, class TConcreteCreator = void>
    class ThreadSafeLazy
    {
        SIMBA_SAFE_CLASS(ThreadSafeLazy)
    // Public ===============================================================================================================
    public:
        /// @brief Singleton accessor/creator for class T.
        ///
        /// @param in_creator   The concrete creator of T.
        /// 
        /// @return The instance.
        T& GetInstance(const TConcreteCreator* in_creator = nullptr)
        {
            // This check for initialization is to avoid locking if the singleton is already
            // initialized.
            T* result(this->m_instance.load(std::memory_order_acquire));
            if (!result)
            {
                // Lock and then check initialization in case another thread has already initialized
                // it while waiting on this lock.
                CriticalSectionLock lock(this->m_criticalSection);
                result = this->m_instance.load(std::memory_order_relaxed);
                if (!result)
                {
                    result = this->CreateInstance(in_creator);
                    SIMBASSERT(result);

                    this->m_instance.store(result, std::memory_order_release);
                }
            }

            return *result;
        }

        /// @brief Take the singleton instance for class T if one has been previously created.
        ///
        /// @return The instance. (OWN)
        AutoPtr<T, Deleter> TakeInstance()
        {
            CriticalSectionLock lock(this->m_criticalSection);
            AutoPtr<T, Deleter> result(this->m_instance);
            this->m_instance = nullptr;

            return result;
        }

        /// @brief Set the instance on this object.
        ///
        /// @return The previous instance, if any.
        AutoPtr<T, Deleter> SetInstance(AutoPtr<T, Deleter> in_toSet)
        {
            CriticalSectionLock lock(this->m_criticalSection);
            AutoPtr<T, Deleter> result(this->m_instance);
            this->m_instance = in_toSet.Detach();

            return result;
        }

        /// @brief Whether the instance exists.
        ///
        /// @return True if it is, false otherwise.
        bool HasInstance()
        {
            return nullptr != this->m_instance.load(std::memory_order_acquire);
        }

        /// @brief Singleton accessor for the instance.
        ///        Caller of this function has to make sure the instance has been initialized.
        ///
        /// @return The driver instance. 
        T& GetInstanceUnlocked()
        {
            T* const result(this->m_instance.load(std::memory_order_relaxed));
            SIMBASSERT(result);

            return *result;
        }

        // Protected ===========================================================================================================
    protected:
        ThreadSafeLazy() : m_instance(nullptr)
        {
            // Do nothing.
        }

        ~ThreadSafeLazy()
        {
            Deleter::Free(m_instance.load(std::memory_order_relaxed));
        }

        // Private =============================================================================================================
    private:
        /// @brief Create an instance of T.
        ///
        /// @param in_creator   The concrete creator of T.
        /// 
        /// @return The instance. (OWN)
        T* CreateInstance(const TConcreteCreator* in_creator)
        {
            if (in_creator)
            {
                return this->DoCreateInstance(*this, in_creator);
            }
            else
            {
                return this->DoCreateInstance(*this);
            }
        }

        /// @brief Create an instance of T.
        ///        The parameter type is used as a tag to dispatch to different implementation for the type.
        ///        If a subclass (which acts as the TCreator) inherits this class multiple times as the subclass 
        ///        needs to create different types of instance, then the subclass needs to override this function
        ///        for each type T it intends to create.
        ///        If a subclass only inherits this class once, then the subclass only needs to implement
        ///        DoCreateInstance() which creates an instance for the only type it intends to create.
        ///
        /// @return The instance. (OWN)
        virtual T* DoCreateInstance(const ThreadSafeLazy<T, TCreator, Deleter, TConcreteCreator>&)
        {
            return this->DoCreateInstance();
        }

        /// @brief Create an instance of T.
        ///
        /// @param in_creator   The concrete creator of T.
        /// 
        /// @return The instance. (OWN)
        virtual T* DoCreateInstance(const ThreadSafeLazy<T, TCreator, Deleter, TConcreteCreator>&, const TConcreteCreator* in_creator)
        {
            return this->DoCreateInstance(in_creator);
        }

        /// @brief Create an instance of T.
        ///
        /// @return The instance. (OWN)
        virtual T* DoCreateInstance()
        {
            SIMBA_ABORT("Implement DoCreateInstance() in your ThreadSafeLazy subclass");
        }

        /// @brief Create an instance of T.
        ///
        /// @return The instance. (OWN)
        virtual T* DoCreateInstance(const TConcreteCreator*)
        {
            SIMBA_ABORT("Implement DoCreateInstance(const TConcreteCreator*) in your ThreadSafeLazy subclass");
        }

        // CriticalSection for accessing the instance
        CriticalSection m_criticalSection;

        // The instance of T
        std::atomic<T*> m_instance;
    };

}
}

#endif
