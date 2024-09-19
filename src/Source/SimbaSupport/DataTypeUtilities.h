// =================================================================================================
///  @file DataTypeUtilities.h
///
///  Definition of the class DataTypeUtilities
///
///  Copyright (C) 2011 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_DATATYPEUTILITIES_H_
#define _SIMBA_SUPPORT_DATATYPEUTILITIES_H_

#include "Simba.h"

#include "TypeDefines.h"
#include "NumberConverter.h"

namespace Simba
{
namespace Support
{
    typedef std::pair<simba_uint64, simba_uint32> SecondFraction;

    /// This is an internal file for data type utility functions. There is no class defined here
    /// currently but this header is reserved for it, should the need arise.

    /// @brief Subtract two second/fractional values from one another.
    ///
    /// Will compute the correct seconds and fractions result, while indicating if the sign of the
    /// result should be flipped from the sign of the first second/fraction value.
    ///
    /// @param in_second1       The seconds value of the first value.
    /// @param in_fraction1     The fractions value of the first value.
    /// @param in_second2       The seconds value of the second value.
    /// @param in_fraction2     The fractions value of the second value.
    /// @param in_precision     The precision of the fractional seconds.
    /// @param out_secFrac      The resulting value.
    ///
    /// @return True if the sign of the first fraction should be flipped for the result; false
    ///         otherwise.
    template <typename T>
    inline bool SubtractSecs(
        T in_second1,
        simba_uint32 in_fraction1,
        T in_second2,
        simba_uint32 in_fraction2,
        simba_int16 in_precision,
        SecondFraction& out_secFrac)
    {
        bool shouldFlipSign = false;

        if (in_second1 == in_second2)
        {
            out_secFrac.first = 0;

            if (in_fraction1 < in_fraction2)
            {
                // The second fraction is greater (ie 0.5 - 0.6), so the sign of the result should
                // flip.
                shouldFlipSign = true;
                out_secFrac.second = in_fraction2 - in_fraction1;
            }
            else
            {
                out_secFrac.second = in_fraction1 - in_fraction2;
            }
        }
        else if (in_second1 > in_second2)
        {
            out_secFrac.first = in_second1 - in_second2;

            if (in_fraction1 < in_fraction2)
            {
                // The second fraction is greater (ie 2.5 - 1.6), so take a second from the result
                // and use it as a fraction.
                out_secFrac.first--;
                in_fraction1 += FRACTIONS_PER_SECOND_PREC[in_precision];
            }

            out_secFrac.second = in_fraction1 - in_fraction2;
        }
        else
        {
            shouldFlipSign = true;
            out_secFrac.first = in_second2 - in_second1;

            if (in_fraction2 < in_fraction1)
            {
                // The second fraction is greater (ie 2.5 - 1.6), so take a second from the result
                // and use it as a fraction.
                out_secFrac.first--;
                in_fraction2 += FRACTIONS_PER_SECOND_PREC[in_precision];
            }

            out_secFrac.second = in_fraction2 - in_fraction1;
        }

        return shouldFlipSign;
    }

    /// @brief Adds the two fractional seconds values together.
    /// 
    /// Use this function when both of the interval data types have the same signedness (both
    /// are !IsNegative, or both are IsNegative).
    /// 
    /// If in_value1 + in_value2 exceeds 1 second (1000000000 nanoseconds), then in_totalSeconds
    /// will be incremented by 1 second and the total fractional seconds will get 1 second
    /// subtracted from it.
    /// 
    /// @param in_value1        The fractional seconds for the first interval (in nanoseconds).
    /// @param in_value2        The fractional seconds for the second interval (in nanoseconds).
    /// @param in_precision     The precision of the fractional seconds.
    /// @param io_totalSeconds  The total number of seconds in the interval (all fields have
    ///                         been converted to their equivalent seconds values and added
    ///                         together). (in seconds)
    template <typename T>
    inline simba_uint32 AddFracSecs(
        simba_uint32 in_value1,
        simba_uint32 in_value2,
        simba_int16 in_precision,
        T& io_totalSeconds)
    {
        SIMBASSERT((0 <= in_precision) && (TDW_INTERVAL_MAX_FRACTION_PRECISION >= in_precision));

        // It is safe to use a simba_uint32 to store the total value because the maximum value
        // that in_value1 or in_value2 can have is 999,999,999 nanoseconds.
        simba_uint32 fractionalSeconds = in_value1 + in_value2;

        if (FRACTIONS_PER_SECOND_PREC[in_precision] <= fractionalSeconds)
        {
            // Add 1 second to in_totalSeconds.
            ++io_totalSeconds;

            // Subtract 1 billion nanoseconds from fractionalSeconds.
            // 1 second = 1 billion nanoseconds.
            fractionalSeconds -= FRACTIONS_PER_SECOND_PREC[in_precision];
        }

        return fractionalSeconds;
    }

    /// @brief Finds the indices of the given characters sequentially in a given string.
    ///
    /// It will try to find the index of the first given character at the start of the string,
    /// then it will try to find the index of the second character starting right after the position
    /// where the first character was found, and so on.
    ///
    /// This function will return when either the NULL terminator or the specified number of
    /// characters has been searched or the specified number of indices have been found.
    /// 
    /// @param in_source        The source string to search. (NOT OWN)
    /// @param in_length        The maximum number of characters to search.
    /// @param in_characters    The array of characters to search for. (NOT OWN)
    /// @param in_count         The number of characters in the in_characters array.
    /// @param out_indices      The array to store the indices. (NOT OWN), it is assumed big enough
	///							to hold in_count indices.
    /// 
    /// @return The number of character indices found.
    inline simba_size_t FindIndices(
        const simba_char* in_source, 
        simba_size_t in_length,
        simba_char* in_characters,
        simba_size_t in_count,
        simba_size_t* out_indices)
    {
        if (in_count == 0)
        {
            // Nothing to find.
            return simba_string::npos;
        }

        // Use a temporary pointer so the starting location is not lost.
        const simba_char* sourcePtr = in_source;
        simba_size_t index = 0;

        // Loop through in_source looking for the characters until the maximum number of characters
        // has been hit, the string terminates or there are no more characters to find.
        while ((0 < in_length--) && ('\0' != *sourcePtr) && (index < in_count))
        {
            if (in_characters[index] == *sourcePtr)
            {
                out_indices[index] = sourcePtr - in_source;
                index++;
            }

            ++sourcePtr;
        }

        // Return the count of indices found.
        return index;
    }

    /// @brief Converts slices of a given string to unsigned 32-bit integers.
	///
	/// This function should be used with the results of FindIndices(). The characters at the positions in
	/// in_indices are the slice delimiters, they are not converted.
	/// The first slice goes from the start of the given string to the character right before the first index.
	/// The last slice goes from the character right after the last index to the end of the given string.
	///
	/// This function will throw a number conversion exception if any slice cannot be converted to an unsigned 32-bit integer.
    ///
    /// Any unused values in out_values will be set to 0.
    /// 
    /// @param in_source    The source string to convert from. (NOT OWN)
    /// @param in_length    The maximum number of characters to use from in_source.
	/// @param in_indices   The array of indices that delimit the slices. (NOT OWN), they are assumed to be
	///						in ascending order with the last index being smaller than in_length.
	/// @param in_count     The number of indices in in_indices.
	/// @param out_values   The array to store the converted values. It must be big enough
	///						to hold in_count + 1 values.
	///
    template <simba_size_t N>
    void ConvertSlices(
        const simba_char* in_source, 
        simba_size_t in_length,
        simba_size_t* in_indices,
        simba_size_t in_count,
        simba_uint32* (&out_values)[N])
    {
        SIMBASSERT(in_source);
        SIMBASSERT(in_indices);
        SIMBASSERT(N > in_count);

        // Special case, convert from the start to the end of the given string.
        if (0 == in_count)
        {
            *(out_values[0]) = NumberConverter::ConvertStringToUInt32(in_source, in_length, true);
            
            // Set all the unused values in out_values to 0.
            for (simba_size_t i = 1; i < N; ++i)
            {
                *(out_values[i]) = 0;
            }

            return;
        }

        simba_size_t index = 0;
        simba_size_t length = in_indices[0];
        const simba_char* from = in_source;

        while (index < in_count)
        {
            *(out_values[index]) = NumberConverter::ConvertStringToUInt32(from, length, true);

            // Calculate the starting position and length of the next slice to convert.
            from = in_source + in_indices[index] + 1;
            
            index++;
            if (index < in_count)
            {
                length = in_indices[index] - in_indices[index - 1] - 1;
            }
        }

        // There is always a last slice, which goes to the end of in_source.
        length = in_length - in_indices[index - 1] - 1;
        *(out_values[index]) = NumberConverter::ConvertStringToUInt32(from, length, true);

        // Set all the unused values in out_values to 0.
        for (simba_size_t i = index + 1; i < N; ++i)
        {
            *(out_values[i]) = 0;
        }
    }
}
}

#endif
