// ==========================================================================================================================
///  @file SafeRegex.h
///
///  SafeRegex class definition.
///
///  Copyright (C) 2019 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_RAIIREGULAREXPRESSION_
#define _SIMBA_SUPPORT_RAIIREGULAREXPRESSION_

#include <Simba.h>

#include <vector>

struct URegularExpression;      // q.v. icu/.../include/unicode/uregex.h

namespace Simba
{
namespace Support
{
    /// @brief Wrap an URegularExpression* & give it RAII semantics. Must not use a given instance in more than
    ///        one thread at a time.
    class SafeRegex
    {
    public:
        /// @brief Constructor.
        ///
        /// @param in_pattern   The pattern to use. Must not be NULL. (NOT OWN)
        /// @param in_flags     The flags to pass to uregex_openC()
        SafeRegex(const char* in_pattern, simba_uint32 in_flags = 0);

        /// @brief Copy constructor.
        SafeRegex(const SafeRegex& in_other);

        /// @brief Destructor.
        ~SafeRegex();

        /// @brief Attempt to match this pattern against the string set on this object, starting at offset in_startPos.
        ///
        /// @param in_startPos  The (0-based) offset of where in the string (set by SetText()) to start looking for a match.
        ///                     Must be a valid object for the string which was last set.
        ///
        /// @return Whether a match was found.
        /// @exception If an error occurs.
        bool Find(simba_int32 in_startPos);

        /// @brief Get the offset of the start of the given group in the last match.
        ///
        /// @param in_group     The group who's start-offset to fetch.
        ///
        /// @return The starting offset of the given group, or -1 if the group was not matched.
        /// @exception If an error occurs.
        simba_int32 GetGroupStart(simba_int32 in_group);

        /// @brief Get the offset of the end of the given group in the last match.
        ///
        /// @param in_group     The group who's end-offset to fetch.
        ///
        /// @return The ending offset of the given group, or -1 if the group was not matched.
        /// @exception If an error occurs.
        simba_int32 GetGroupEnd(simba_int32 in_group);

        /// @brief Whether the given group was matched in the last call to Find()
        bool HasGroup(simba_int32 in_group);

        /// @brief Set the string to match against in subsequent calls to Find().
        void SetText(const simba_wstring& in_toSet);

        URegularExpression& Get() const
        {
            return *m_regex;
        }

    private:
        SafeRegex& operator=(const SafeRegex&);

        URegularExpression* m_regex;
    };
}
}

#endif//_SIMBA_SUPPORT_RAIIREGULAREXPRESSION_
