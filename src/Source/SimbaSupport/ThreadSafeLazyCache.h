// ==========================================================================================================================
/// @file ThreadSafeLazyCache.h
///
/// ThreadSafeLazy class header.
///
/// Copyright (C) 2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_THREADSAFETYLAZYCACHE_H
#define _SIMBA_SUPPORT_THREADSAFETYLAZYCACHE_H

#include "Simba.h"

#include "RWLock.h"
#include "simba_optional.h"

#include <map>

namespace Simba
{
namespace Support
{
    /// @brief Class template for a thread safe cache which can only grow. Entries in the cache are const, so once created
    ///        they should never change until the cache is destroyed. This should relax the synchronization needed.
    template <typename KeyT, typename ValueT, typename CompareT = typename std::map<KeyT, const ValueT>::key_compare, typename MapT = std::map<KeyT, const ValueT, CompareT> >
    class ThreadSafeLazyCache
    {
        SIMBA_SAFE_CLASS(ThreadSafeLazyCache);
    public:
        /// @brief Default Constructor.
        ThreadSafeLazyCache()
        {
            // Do nothing.
        }

        /// @brief Try to get a value if it's already been created.
        ///
        /// @param in_key           The key to fetch the value for.
        ///
        /// @return The value previously created by a call to GetFromCacheByCreatingIfNeeded(in_key, ...) on this object,
        ///         NULL if no such call has yet been made.
        const ValueT* GetIfAlreadyCreated(const KeyT& in_key) const
        {
            ReadSectionLock lock(m_rwLock);

            const typename MapT::const_iterator it(m_map.find(in_key));
            return (it == m_map.end()) ? NULL : &it->second;
        }

        /// @brief Get the value for the given key, creating it if this was the first call on this object with in_key.
        ///
        /// @param in_key           The key to fetch (and possibly create) the value for.
        /// @param in_valueCreator  The functor to create the value if needed. Should implement 'MapT::mapped_type operator(const KeyT&)'
        ///
        /// @return The value previously created by a call to GetFromCacheByCreatingIfNeeded(in_key, ...) on this object,
        ///         or the value returned by a call to `in_valueCreator(in_key)` if this was the first call on this object
        ///         for that key.
        template <typename CreateValueT>
        const ValueT& GetFromCacheByCreatingIfNeeded(const KeyT& in_key, CreateValueT in_valueCreator)
        {
            SimbaThirdParty::optional<typename MapT::iterator> it;
            {
                ReadSectionLock lock(m_rwLock);

                it = m_map.find(in_key);
                if (*it == m_map.end())
                {
                    it.reset();
                }
            }

            if (!it.has_value())
            {
                WriteSectionLock lock(m_rwLock);

                it = m_map.find(in_key);
                if (*it == m_map.end())
                {
                    it = m_map.insert(typename MapT::value_type(in_key, in_valueCreator(in_key))).first;
                }
            }

            return (*it)->second;
        }

    private:
        RWLock m_rwLock;
        MapT m_map;
    };
}
}

#endif