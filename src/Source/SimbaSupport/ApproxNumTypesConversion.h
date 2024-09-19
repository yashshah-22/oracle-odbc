/// =================================================================================================
///  @file ApproxNumTypesConversion.h
///
///  Definition of utility conversion functions used in common by various approximate numeric types
///  (e.g. float).
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_APPROX_NUM_TYPES_CONVERSION_H_
#define _SIMBA_SUPPORT_APPROX_NUM_TYPES_CONVERSION_H_

#include "CRTFunctionSafe.h"
#include "ConversionFunctors/CvtLength.h"
#include "SingleRowConversionListener.h"
#include "DateTimeIntervalTypeMapping.h"
#include "ConversionUtilities.h"
#include "TypeDefines.h"
#include "modp_numtoa.h"
#include "NumericTypesConversion.h"
#include "StringTypesConversion.h"
#include "TDWTypeToDataTypeMapping.h"

#include <limits>

namespace Simba
{
namespace Support
{
namespace ApproxNumTypesConversion
{
    /// @brief Convert approximate numeric type to bit type.
    ///
    /// @param in_source         Source data.
    /// @param out_value         Output data.
    ///
    /// @param in_listener       Listener in which to post possible conversion error/warning
    ///                          (only one per conversion is allowed).
    template <typename T>
    inline void ConvertToBit(
        T in_source,
        simba_byte& out_value,
        IConversionListener& in_listener)
    {
        if (2.0 <= in_source)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (0.0 > in_source)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        if (in_source == 0.0)
        {
            out_value = 0;
        }
        else if (in_source == 1.0)
        {
            out_value = 1;
        }
        else if (1.0 > in_source)
        {
            // In the range (0, 1).
            out_value = 0;
            in_listener.Post(
                ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
        else
        {
            // In the range (1, 2).
            out_value = 1;
            in_listener.Post(
                ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Convert SQL approximate numeric type to C bit type.
    ///
    /// NOTE: Function created to be compliant with the API of the SQL to SQL or C to SQL
    ///       converters.
    ///
    /// @param in_source         Source data.
    /// @param out_value         Output data.
    ///
    /// @return New created conversion result object if an error/warning was posted, else NULL.
    template <typename T>
    inline ConversionResult* ConvertToBit(
        T in_source,
        simba_byte& out_value)
    {
        SingleRowConversionListener listener;
        ConvertToBit(in_source, out_value, listener);
        return listener.Detach();
    }

    /// @brief Convert SQL approximate numeric type to C integer types.
    ///
    /// @param in_source         Source data.
    /// @param out_value         Output data.
    /// @param in_listener       Listener in which to post possible conversion error/warning
    ///                          (only one per conversion is allowed).
    template <typename SourceT, typename DestT>
    inline void ConvertToInt(
        SourceT in_source,
        DestT& out_value,
        IConversionListener& in_listener)
    {
        assert(std::numeric_limits<DestT>::is_integer);

        // The Windows include files defines the max/min macros that are then wrongly used to
        // replace the declaration of the max/min function from
        // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
        // taking two parameters. The max/min macro are undefined here to avoid this clash.
#undef max
#undef min

        if (in_source > std::numeric_limits<DestT>::max())
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (in_source < std::numeric_limits<DestT>::min())
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        // Check for fractional truncation.
        if (0.0 != (in_source - floor(in_source)))
        {
            if (in_source < 0.0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                    CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                    CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
        }

        // Convert the value.
        out_value = static_cast<DestT>(in_source);
    }

    /// @brief Convert SQL approximate numeric type to C integer types.
    ///
    /// NOTE: Function created to be compliant with the API of the SQL to SQL or C to SQL
    ///       converters.
    ///
    /// @param in_source         Source data.
    /// @param out_value         Output data.
    ///
    /// @return New created conversion result object if an error/warning was posted, else NULL.
    template <typename SourceT, typename DestT>
    inline ConversionResult* ConvertToInt(
        SourceT in_source,
        DestT& out_value)
    {
        SingleRowConversionListener listener;
        ConvertToInt(in_source, out_value, listener);
        return listener.Detach();
    }

    /// @brief Convert the double precision to single precision and check for overflow.
    ///
    /// @param in_source        The double precision source value. (NOT OWN)
    /// @param io_target        The single precision target value. (NOT OWN)
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    inline void ConvertDoubleToSingle(
        const simba_double64* in_source,
        simba_double32* io_target,
        IConversionListener& in_listener)
    {
        assert(in_source);
        assert(io_target);

        *io_target = static_cast<simba_double32>(*in_source);

        // The Windows include files defines the max/min macros that are then wrongly used to
        // replace the declaration of the max/min function from
        // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
        // taking two parameters. The max/min macro are undefined here to avoid this clash.
#undef min
#undef max

        if (*in_source > std::numeric_limits<simba_double32>::max())
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (*in_source < -std::numeric_limits<simba_double32>::max())
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }
    }

    /// @brief Convert the double precision to single precision and check for overflow.
    ///
    /// @param in_source        The double precision source value. (NOT OWN)
    /// @param io_target        The single precision target value. (NOT OWN)
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    inline ConversionResult* ConvertDoubleToSingle(
        const simba_double64* in_source,
        simba_double32* io_target)
    {
        SingleRowConversionListener listener;
        ConvertDoubleToSingle(in_source, io_target, listener);
        return listener.Detach();
    }

    /// @brief Set the sign of the interval value and adapt the source value so it is always
    ///        positive.
    ///
    /// @param io_source        Source primitive value.
    /// @param io_target        Target interval value.
    template<typename SourceT>
    inline void SetIntervalSignAndAdaptSource(
        SourceT& io_source,
        SQL_INTERVAL_STRUCT& io_target)
    {
        if (0.0 > io_source)
        {
            io_target.interval_sign = SQL_TRUE;
            io_source *= -1.0;
        }
        else
        {
            io_target.interval_sign = SQL_FALSE;
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Specialization for SQL_BIT source (can never be negative).
    template<>
    inline void SetIntervalSignAndAdaptSource(
        simba_uint8&,
        SQL_INTERVAL_STRUCT& io_target)
    {
        io_target.interval_sign = SQL_FALSE;
    }

    /// @brief Generic template checking for fractional truncation and setting the fraction
    ///        if needed.
    ///
    /// @param in_source        The source approximate numeric value.
    /// @param io_target        The target interval. (NOT OWN)
    /// @param in_precision     The target precision.
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    template <SQLINTERVAL IntervalTypeT, typename SourceT>
    inline void CheckFraction(
        SourceT in_source,
        SQL_INTERVAL_STRUCT* io_target,
        simba_int16,
        IConversionListener&)
    {
        UNUSED(io_target);
        if (0.0 != (in_source - floor(static_cast<simba_double64>(in_source))))
        {
            // The fractional component was truncated.
            if (in_source < 0.0)
            {
                ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                    CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
            }
            else
            {
                ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                    CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
            }
        }
    }

    /// @brief Generic template checking for fractional truncation and setting the fraction
    ///        if needed.
    ///
    /// @param in_source        The source approximate numeric value.
    /// @param io_target        The target interval. (NOT OWN)
    /// @param in_precision     The target precision.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    template <SQLINTERVAL IntervalTypeT, typename SourceT>
    inline ConversionResult* CheckFraction(
        SourceT in_source,
        SQL_INTERVAL_STRUCT* io_target,
        simba_int16 in_precision)
    {
        SingleRowConversionListener listener;
        CheckFraction<IntervalTypeT, SourceT>(
            in_source,
            io_target,
            in_precision,
            listener);
        return listener.Detach();
    }

    /// @brief Check the for fractional truncation, and set the fraction if needed.
    ///
    /// @param in_source        The source approximate numeric value.
    /// @param io_target        The target interval. (NOT OWN)
    /// @param in_precision     The target precision.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    template <typename SourceT>
    inline void CheckAndSetFraction(
        SourceT in_source,
        SQL_INTERVAL_STRUCT* io_target,
        simba_int16 in_precision,
        IConversionListener&)
    {
        assert(io_target);

        // Get the fractional part of the second, and adjust it to move the accepted
        // fractional part into the whole digits.
        SourceT fraction = in_source - floor(in_source);
        fraction *= static_cast<SourceT>(pow(static_cast<SourceT>(10.0), in_precision));

        // Assign the fractional part, truncating any remaining fraction.
        io_target->intval.day_second.fraction = static_cast<SQLUINTEGER>(fraction);

        // Test for fractional truncation.
        if (io_target->intval.day_second.fraction < fraction)
        {
            ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
        }
        else if (io_target->intval.day_second.fraction > fraction)
        {
            ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(
                CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
        }
    }

    /// @brief Check the for fractional truncation, and set the fraction if needed.
    ///
    /// @param in_source        The source approximate numeric value.
    /// @param io_target        The target interval. (NOT OWN)
    /// @param in_precision     The target precision.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    template <typename SourceT>
    inline ConversionResult* CheckAndSetFraction(
        SourceT in_source,
        SQL_INTERVAL_STRUCT* io_target,
        simba_int16 in_precision)
    {
        SingleRowConversionListener listener;
        CheckAndSetFraction(
            in_source,
            io_target,
            in_precision,
            listener);
        return listener.Detach();
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CheckFraction<SQL_IS_SECOND, simba_double32>(
        simba_double32 in_source,
        SQL_INTERVAL_STRUCT* io_target,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        CheckAndSetFraction(in_source, io_target, in_precision, in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CheckFraction<SQL_IS_SECOND, simba_double64>(
        simba_double64 in_source,
        SQL_INTERVAL_STRUCT* io_target,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        CheckAndSetFraction(in_source, io_target, in_precision, in_listener);
    }

    /// @brief Convert approximate numeric to single field interval.
    ///
    /// @param in_source        Source data pointer. (NOT OWN)
    /// @param in_sourceLength  Source data length.
    /// @param in_target        Target data pointer. (NOT OWN)
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param in_lengthOrIntervalPrecision
    ///                         Target interval precision.
    /// @param in_precision     The target precision.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    template<TDWType SqlType, TDWType CType>
    inline void ConvertToSingleFieldInterval(
        const void* in_source,
        simba_signed_native,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(SQL_INTERVAL_STRUCT));

        typename TDWTypeMapping<SqlType>::DataType sourceValue =
            *static_cast<const typename TDWTypeMapping<SqlType>::DataType*>(in_source);

        SQL_INTERVAL_STRUCT* targetValue =
            static_cast<SQL_INTERVAL_STRUCT*>(in_target);
        assert(targetValue);

        // Clear out struct (as we only assign to 1 of the fields later on)
        memset(targetValue, 0, sizeof(*targetValue));

        /* Set the sign and type of the interval. */
        SetIntervalSignAndAdaptSource(sourceValue, *targetValue);

        targetValue->interval_type = DateTimeIntervalTypeMapping<CType>::INTERVAL;

        /* Check to ensure the type won't truncate data. */
        simba_uint32 sourceInteger = static_cast<simba_uint32>(sourceValue);
        if ((TDW_INTERVAL_MAX_FIELD_VALUE < sourceValue) ||
            (in_lengthOrIntervalPrecision <
            NumberConverter::GetNumberOfDigits(sourceInteger)))
        {
            /* Truncation of a whole digit will occur. */
            if (sourceValue < 0.0)
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(
                    CONV_OVERFLOW_TOO_SMALL));
                return;
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(
                    CONV_OVERFLOW_TOO_LARGE));
                return;
            }
        }


        /* Assign the value to the correct field of the interval. */
        NumericTypesConversion::GetFieldReference<DateTimeIntervalTypeMapping<CType>::INTERVAL>
            (targetValue) = static_cast<SQLUINTEGER>(sourceInteger);

        CheckFraction<DateTimeIntervalTypeMapping<CType>::INTERVAL>(
            sourceValue,
            targetValue,
            in_precision);
    }

    /// @brief Convert the special cases (NaN/-INF/INF) to CHAR.
    ///
    /// @param in_source        Source string representing the special value.
    /// @param in_target        Target buffer pointer.
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    inline void ConvertSpecialToChar(
        const simba_string& in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_shouldNullTerminate)
    {
        simba_signed_native capacity = io_targetLength;

        io_targetLength = CvtLength::MakeLength(static_cast<simba_signed_native>(
            in_source.size()));

        if (in_target)
        {
            // Get the capacity of the target, withholding space for the null terminator.
            const simba_unsigned_native nullTerminatorSize = in_shouldNullTerminate ? 1 : 0;
            simba_unsigned_native capacityMinusNull = capacity - nullTerminatorSize;

            if (in_source.size() > capacityMinusNull)
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            simba_memcpy(in_target, capacity, in_source.c_str(), in_source.size() + nullTerminatorSize);
        }
    }

    /// @brief Converts an approximate numeric to char.
    ///
    /// @param in_source        Source data pointer. (NOT OWN)
    /// @param in_sourceLength  Source data length.
    /// @param in_target        Target data pointer. (NOT OWN)
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    template<TDWType SqlType, bool IsSqlToCConversion>
    inline void ConvertToChar(
        const void* in_source,
        simba_signed_native,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // Note: Any fixes here should be replicated in ApproxNumToWCharCvt. Unfortunately,
        // the code is duplicated due to the need to do different checks due to differing
        // capacities and sizes of digits.
        const bool shouldNullTerminate = IsSqlToCConversion;

        typename TDWTypeMapping<SqlType>::DataType data =
            *static_cast<const typename TDWTypeMapping<SqlType>::DataType*>(in_source);

        // Whether or not the value is NaN or INF.
        const simba_string* specialCase = NULL;
        if (NumberConverter::IsNan(data))
        {
            specialCase = &NAN_STR;
        }
        else if (std::numeric_limits<typename TDWTypeMapping<SqlType>::DataType>::infinity() == data)
        {
            specialCase = &POS_INF_STR;
        }
        else if (-std::numeric_limits<typename TDWTypeMapping<SqlType>::DataType>::infinity() == data)
        {
            specialCase = &NEG_INF_STR;
        }

        if (specialCase)
        {
            ConvertSpecialToChar(*specialCase, in_target, io_targetLength, in_listener, shouldNullTerminate);
            return;
        }

        // Convert to string. The size is equivalent to DOUBLE_FLOAT_DISPLAY_SIZE + 1 for the NULL.
        assert(24 == DOUBLE_FLOAT_DISPLAY_SIZE);
        const size_t tempBufferSize = DOUBLE_FLOAT_DISPLAY_SIZE + 1;
        simba_char tempBuffer[tempBufferSize];
        simba_signed_native sigDigits = 0;

        // Convert double value to string (sprintf %g style) with sigDigits significant digits.
        simba_int32 numCharacters = modp_dtoa3(
            data,
            tempBuffer,
            GetSigDigits<typename TDWTypeMapping<SqlType>::DataType>());

        assert(numCharacters <= 25);

#if !defined(_MSC_VER) || _MSC_VER >= 1900
        if ((4 < numCharacters) && (EXPONENTIAL_CHAR == tempBuffer[numCharacters - 4]))
        {
            // On non-Windows platforms and VS2015+, gcvt output 2 exponent digits instead of 3 on 
            // Windows. Therefore add a zero at the beginning of the exponent in that situation,
            // so these cases can be handled in the same way in remaining part of the function.
            simba_memmove(tempBuffer + numCharacters - 1, tempBufferSize - numCharacters + 1, tempBuffer + numCharacters - 2, 2);
            tempBuffer[numCharacters - 2] = '0';
            tempBuffer[++numCharacters] = '\0';
        }
#endif

        // There are three cases emitted by GCVT:
        //  1) No fraction, no exponent:     xxxx.
        //  2) Fraction, no exponent:        xxxx.xxxx
        //  3) Exponent, optional fraction:  xxxx[.xxxx]e+xxx
        //     Note in this case that the exponent will always be 3 digits.
        if ('.' == tempBuffer[numCharacters - 1])
        {
            // Omit the trailing decimal point, if there is one. This also means there is
            // no exponent and no fractions, so sigDigits is the same as numCharacters.
            tempBuffer[--numCharacters] = '\0';
            sigDigits = numCharacters;
        }
        else if ((5 < numCharacters) && (EXPONENTIAL_CHAR == tempBuffer[numCharacters - 5]))
        {
            // The exponent will be at the 5th last index, as there are always 3
            // exponential digits, the sign of the exponent, and the 'e' for the exponent.

            if ('.' == tempBuffer[numCharacters - 6])
            {
                // Ensure values like 1.e+005 are actually output as 1e+005.
                simba_memmove(tempBuffer + numCharacters - 6, tempBufferSize - numCharacters + 6,tempBuffer + numCharacters - 5, 5);
                tempBuffer[--numCharacters] = '\0';
                sigDigits = numCharacters;
            }
        }
        else
        {
            // No exponent was found, determine how many significant digits there are.
            for (;
                (sigDigits < numCharacters) && ('.' != tempBuffer[sigDigits]);
                ++sigDigits);
        }

        simba_signed_native capacity = io_targetLength;
        io_targetLength = CvtLength::MakeLength(numCharacters);

        if (in_target)
        {
            // Only add a null-terminator when doing SQL -> C conversions.
            const simba_signed_native nullTerminatorSize = shouldNullTerminate ? 1 : 0;

            // Get the capacity of the target, withholding space for the null terminator.
            simba_signed_native capacityMinusNull = capacity - nullTerminatorSize;

            if (sigDigits > capacityMinusNull)
            {
                // Whole digits will be truncated.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            if (numCharacters > capacityMinusNull)
            {
                // Fractional digits will be truncated.
                numCharacters = static_cast<simba_int32>(capacityMinusNull);
                if (data >= 0)
                {
                    // The fractional component was rounded down.
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                }
                else
                {
                    // The fractional component was rounded up.
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                }
            }

            // Copy the value to the target.
            simba_char* targetBuffer = static_cast<simba_char*>(in_target);
            simba_memcpy(targetBuffer, capacity, tempBuffer, numCharacters);

            if (shouldNullTerminate)
            {
                targetBuffer[numCharacters] = '\0';
            }
        }
    }

    /// @brief Convert the special cases (NaN/-INF/INF) to WCHAR.
    ///
    /// @param in_source        Source string representing the special value.
    /// @param in_target        Target buffer pointer.
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param in_targetEncoding
    ///                         Target data encoding.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    inline void ConvertSpecialToWChar(
        const simba_wstring& in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener,
        bool in_nullTerminate = true)
    {
        // Save the output buffer capacity.
        simba_signed_native capacity = CvtLength::GetLength(io_targetLength);

        // Get the encoding and code unit size.
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);

        simba_int32 targetLengthInBytes = in_source.GetLength() * codeUnitSize;
        io_targetLength = CvtLength::MakeLength(static_cast<simba_signed_native>(
            targetLengthInBytes));

        if (in_target)
        {
            // Get the capacity of the target, withholding space for the null terminator.
            const simba_signed_native nullTerminatorSize = in_nullTerminate ? codeUnitSize : 0;
            simba_signed_native capacityMinusNull = capacity - nullTerminatorSize;

            if (targetLengthInBytes > capacityMinusNull)
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            IWStringConverter* converter = Platform::GetPlatform()->GetWStringConverter();
            simba_byte* target = static_cast<simba_byte*>(in_target);
            bool isTruncated = false;

            converter->ConvertFromWString(
                in_source,
                target,
                static_cast<simba_int32>(capacityMinusNull),
                in_targetEncoding,
                isTruncated);

            if (in_nullTerminate)
            {
                memset(target + targetLengthInBytes, 0, codeUnitSize);
            }

            if (isTruncated)
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }
        }
    }

    /// @brief Converts the data assuming the target buffer is already set up.
    ///
    /// @param in_source        Source data object.
    /// @param in_sourceLength  Source data length.
    /// @param in_target        Target buffer pointer.
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param in_targetEncoding
    ///                         Target data encoding.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    ///
    /// @return The result of conversion.
    template <TDWType SqlType, bool IsSqlToCConversion>
    inline void ConvertToWChar(
        const void* in_source,
        simba_signed_native,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener)
    {
        const bool shouldNullTerminate = IsSqlToCConversion;

        // Save the output buffer capacity.
        simba_signed_native capacity = CvtLength::GetLength(io_targetLength);

        // Note: Any fixes here should be replicated in ApproxNumToWCharCvt. Unfortunately,
        // the code is duplicated due to the need to do different checks due to differing
        // capacities and sizes of digits.
        typename TDWTypeMapping<SqlType>::DataType data =
            *static_cast<const typename TDWTypeMapping<SqlType>::DataType*>(in_source);

        // Whether or not the value is NaN or INF.
        const simba_wstring* specialCase = NULL;
        if (NumberConverter::IsNan(data))
        {
            specialCase = &NAN_WSTR;
        }
        else if (std::numeric_limits<typename TDWTypeMapping<SqlType>::DataType>::infinity() == data)
        {
            specialCase = &POS_INF_WSTR;
        }
        else if (-std::numeric_limits<typename TDWTypeMapping<SqlType>::DataType>::infinity() == data)
        {
            specialCase = &NEG_INF_WSTR;
        }

        if (specialCase)
        {
            return ConvertSpecialToWChar(
                *specialCase,
                in_target,
                io_targetLength,
                in_targetEncoding,
                in_listener,
                shouldNullTerminate);
        }

        // Get the encoding and code unit size.
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);

        // Convert to string. The size is equivalent to DOUBLE_FLOAT_DISPLAY_SIZE + 1 for the NULL.
        assert(25 == (DOUBLE_FLOAT_DISPLAY_SIZE + 1));
        const size_t tempBufferSize = DOUBLE_FLOAT_DISPLAY_SIZE + 1;
        simba_char tempBuffer[tempBufferSize];
        simba_signed_native sigDigits = 0;

        // Convert double value to string (sprintf %g style) with sigDigits significant digits.
        simba_int32 numCharacters = modp_dtoa3(
            data,
            tempBuffer,
            GetSigDigits<typename TDWTypeMapping<SqlType>::DataType>());

        assert(numCharacters <= 25);

#if !defined(_MSC_VER) || _MSC_VER >= 1900
        if ((4 < numCharacters) && (EXPONENTIAL_CHAR == tempBuffer[numCharacters - 4]))
        {
            // On non-Windows platforms and VS2015+, gcvt can output 2 exponent digits so a zero
            // needs to be inserted in that situation.
            simba_memmove(tempBuffer + numCharacters - 1, tempBufferSize - numCharacters + 1,tempBuffer + numCharacters - 2, 2);
            tempBuffer[numCharacters - 2] = '0';
            tempBuffer[++numCharacters] = '\0';
        }
#endif

        // There are three cases omitted by GCVT:
        //  1) No fraction, no exponent:     xxxx.
        //  2) Fraction, no exponent:        xxxx.xxxx
        //  3) Exponent, optional fraction:  xxxx[.xxxx]e+xxx
        //     Note in this case that the exponent will always be 3 digits.
        if ('.' == tempBuffer[numCharacters - 1])
        {
            // Omit the trailing decimal point, if there is one. This also means there is no exponent,
            // and no fractions, so sigDigits is the same as numCharacters.
            tempBuffer[--numCharacters] = '\0';
            sigDigits = numCharacters;
        }
        else if ((5 < numCharacters) && (EXPONENTIAL_CHAR == tempBuffer[numCharacters - 5]))
        {
            // The exponent will be at the 5th last index, as there are always 3 exponential digits,
            // the sign of the exponent, and the 'e' for the exponent.

            if ('.' == tempBuffer[numCharacters - 6])
            {
                // Ensure values like 1.e+005 are actually output as 1e+005.
                simba_memmove(tempBuffer + numCharacters - 6, tempBufferSize - numCharacters + 6, tempBuffer + numCharacters - 5, 5);
                tempBuffer[--numCharacters] = '\0';
                sigDigits = numCharacters;
            }
        }
        else
        {
            // No exponent was found, determine how many significant digits there are.
            for (;
                (sigDigits < numCharacters) && ('.' != tempBuffer[sigDigits]);
                ++sigDigits);
        }

        io_targetLength = CvtLength::MakeLength(numCharacters * codeUnitSize);

        TypeConversionFractionalTruncationSpecifier truncationType =
            CONV_FRACTIONAL_TRUNCATION_INVALID;
        if (in_target)
        {
            // Only add a null-terminator when doing SQL -> C conversions.
            const simba_signed_native nullTerminatorSize = shouldNullTerminate ? codeUnitSize : 0;

            // Get the capacity of the target, withholding space for the null terminator.
            simba_signed_native capacityMinusNull = capacity - nullTerminatorSize;

            if ((sigDigits * codeUnitSize) > capacityMinusNull)
            {
                // Whole digits will be truncated.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            if ((numCharacters * codeUnitSize) > capacityMinusNull)
            {
                // Fractional digits will be truncated.
                numCharacters = static_cast<simba_int32>(capacityMinusNull) / codeUnitSize;
                if (data >= 0)
                {
                    // The fractional component was rounded down.
                    //result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                    truncationType = CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN;
                }
                else
                {
                    // The fractional component was rounded up.
                    //result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                    truncationType = CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP;
                }
            }

            // Convert to a Unicode string.
            io_targetLength = CvtLength::MakeLength(capacity);
            if (UnicodeStringTypesConversion::ConvertFromChar(
                tempBuffer,
                numCharacters,
                in_target,
                io_targetLength,
                in_targetEncoding,
                shouldNullTerminate))
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }
        }

        if (CONV_FRACTIONAL_TRUNCATION_INVALID != truncationType)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(truncationType));
        }
    }

    /// @brief Convert a SQL approximate numeric to a C exact numeric.
    ///
    /// @param in_source        Source data pointer. (NOT OWN)
    /// @param io_target        Target data pointer. (NOT OWN)
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    template<typename SourceT>
    inline void ConvertSqlApproxNumToCNumeric(
        const SourceT& in_source,
        SQL_NUMERIC_STRUCT* io_target,
        simba_int16 in_targetPrecision,
        simba_int16 in_targetScale,
        IConversionListener& in_listener)
    {
        TDWExactNumericType senNumeric = TDWExactNumericType(in_source);
        NumericTypesConversion::ConvertToExactNumeric(
            &senNumeric,
            io_target,
            in_targetPrecision,
            in_targetScale,
            in_listener);
    }

    /// @brief Convert a SQL approximate numeric to a C exact numeric.
    ///
    /// @param in_source        Source data pointer. (NOT OWN)
    /// @param io_target        Target data pointer. (NOT OWN)
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param targetScale      Target data scale. (NOT OWN)
    /// @param targetPrecision  Target data precision. (NOT OWN)
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    /// @param in_rounding      True if rounding is desired.
    template<typename SourceT>
    inline void ConvertCApproxNumToSqlNumeric(
        const SourceT& in_source,
        TDWExactNumericType* io_target,
        simba_signed_native& io_targetLength,
        const simba_int16& targetScale,
        const simba_int16& targetPrecision,
        IConversionListener& in_listener,
        bool in_rounding = false)
    {
        assert(io_target);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWExactNumericType));

        *io_target = in_source;

        bool hasFractionalTruncation = false;
        if (io_target->GetScale() != targetScale)
        {
            try
            {
                if (in_rounding)
                {
                    *io_target = io_target->Round(targetScale);
                }
                else
                {
                    hasFractionalTruncation = io_target->SetScale(targetScale);
                }
            }
            catch (...)
            {
                if (io_target->IsPositive())
                {
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
                }
                else
                {
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
                }
                return;
            }
        }

        if (targetPrecision < io_target->GetPrecision())
        {
            if (io_target->IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            }
        }
        else if (hasFractionalTruncation) {
            if (io_target->IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
        }
    }


    /// @brief Convert C approximate numeric to SQL integer.
    ///
    /// @param in_source        Source data reference.
    /// @param out_target        Target data reference.
    ///
    /// @param in_listener      The conversion listener in which to post conversion error/warning.
    template <typename CSourceT, typename SqlTargetT>
    inline void ConvertCApproxNumToSqlInteger(
        const CSourceT& in_source,
        SqlTargetT& out_target,
        IConversionListener& in_listener)
    {
        // The Windows include files defines the max/min macros that are then wrongly used to 
        // replace the declaration of the max/min function from 
        // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
        // taking two parameters. The max/min macro are undefined here to avoid this clash.
        #undef max
        #undef min

        // The highest integer value cannot fit into the limit of a float. This was discovered when
        // converting 2147483647 (represented as 2.14748365e9 as a float) to an int. The value was 
        // passing the first limit test (as the limits were converted most probably to float) and
        // then was converted to -2147483648 instead of 2147483647.
        //
        // In order to solve this, the limits are then type-casted to the double type to be sure 
        // that every integer values would fit even if they are loosing precision. This should help
        // us detect a truncation that would then overflow during conversion.
        if (in_source > static_cast<double>(std::numeric_limits<SqlTargetT>::max()))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (in_source < static_cast<double>(std::numeric_limits<SqlTargetT>::min()))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        // Convert the value, but don't check for truncation when going C->SQL.
        out_target = static_cast<SqlTargetT>(in_source);
    }

    /// @brief [SEN-5494] Overload for convert C approximate numeric to SQL BigInt.
    ///
    /// @param in_source        Source data reference.
    /// @param out_target        Target data reference.
    ///
    /// @param in_listener      The conversion listener in which to post conversion error/warning.
    template <typename CSourceT>
    inline void ConvertCApproxNumToSqlInteger(
        const CSourceT& in_source,
        simba_int64& out_target,
        IConversionListener& in_listener)
    {
        #undef max
        #undef min

        // For converting to 64bit signed integers, a '>=' is needed for the first case or else an overflow
        // edge case won't be detected. The maximum BigInt is 2^63-1, but since it has no exact
        // floating-point representation, it will be rounded to 2^63. If the source value was exactly 2^63
        // then the condition will fail if it was just '>', hence an overflow exception will not be thrown.
        if (in_source >= static_cast<double>(std::numeric_limits<simba_int64>::max()))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (in_source < static_cast<double>(std::numeric_limits<simba_int64>::min()))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        out_target = static_cast<simba_int64>(in_source);
    }

    /// @brief Get the correct field reference for the specified interval type.
    ///
    /// @tparam DestT           The type of the interval.
    /// @param io_interval      The target interval. (NOT OWN)
    ///
    /// @return The leading field reference.
    template <typename DestT>
    inline simba_uint32& GetApproxNumFieldReference(DestT& io_interval)
    {
        return io_interval.Value;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint32& GetApproxNumFieldReference<TDWSecondInterval>(
        TDWSecondInterval& io_interval)
    {
        return io_interval.Second;
    }

    // @brief Check the for fractional truncation and set the fraction if needed.
    //
    // @tparam CSourceT        The input C type.
    // @param in_source        The source approximate numeric value.
    // @param io_target        The target interval.
    // @param in_precision     The target precision.
    ///
    // @param in_listener       The conversion listener in which to post conversion error/warning.
    template <typename CSourceT>
    inline void CheckAndSetFractionCToSql(
        CSourceT in_source,
        TDWSecondInterval& io_target,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        // Get the fractional part of the second, and adjust it to move the accepted fractional part
        // into the whole digits.
        CSourceT fraction = in_source - floor(in_source);
        in_source -= fraction;
        fraction *= static_cast<CSourceT>(pow(static_cast<CSourceT>(10.0), in_precision));

        // Assign the fractional part, truncating any remaining fraction.
        io_target.Fraction = static_cast<simba_uint32>(fraction);

        // Test for fractional truncation.
        if (0.0 != (in_source - floor(in_source)))
        {
            // The fractional component was truncated.
            if (in_source < 0.0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
        }
    }

    /// @brief Check the for fractional truncation and set the fraction if needed.
    ///
    /// @tparam CSourceT        The input C type.
    /// @tparam SqlTargetT      The output SQL type.
    /// @param in_source        The source approximate numeric value.
    /// @param io_target        The target interval.
    /// @param in_precision     The target precision.
    ///
    /// @param in_listener      The conversion listener in which to post conversion error/warning.
    template <typename CSourceT, typename SqlTargetT>
    inline void CheckFractionCToSql(
        const CSourceT& in_source,
        SqlTargetT& /*io_target*/,
        simba_int16 /*in_precision*/,
        IConversionListener& in_listener)
    {
        if (0.0 != (in_source - floor(in_source)))
        {
            // The fractional component was truncated.
            if (in_source < 0.0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CheckFractionCToSql<simba_double32, TDWSecondInterval>(
        const simba_double32& in_source,
        TDWSecondInterval& io_target,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        CheckAndSetFractionCToSql(in_source, io_target, in_precision, in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void CheckFractionCToSql<simba_double64, TDWSecondInterval>(
        const simba_double64& in_source,
        TDWSecondInterval& io_target,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        CheckAndSetFractionCToSql(in_source, io_target, in_precision, in_listener);
    }

    /// @brief Convert C approximate numeric values to SQL single field intervals.
    ///
    /// @tparam CSourceTDW      The TDWType value identifying the input C type.
    /// @tparam SqlTargetTDW    The TDWType value identifying the output SQL type.
    /// @param in_source        The source approximate numeric value (provided as copy because 
    ///                         value modified in function).
    /// @param out_target       The target interval.
    /// @param in_lengthOrIntervalPrecision 
    ///                        The length or interval precision field from the SQL 
    ///                         metadata of the target.
    /// @param in_precision     The target precision.
    ///
    /// @param in_listener      The conversion listener in which to post conversion error/warning.
    template <TDWType CSourceTDW, TDWType SqlTargetTDW>
    inline void ConvertCApproxNumToSqlSingleFieldInterval(
        typename TDWTypeMapping<CSourceTDW>::DataType in_source,
        typename TDWTypeMapping<SqlTargetTDW>::DataType& out_target,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        // Set the sign and type of the interval.
        if (0.0 > in_source)
        {
            out_target.IsNegative = true;
            in_source *= -1.0;
        }
        else
        {
            out_target.IsNegative = false;
        }

        // Check to ensure the type won't truncate data.
        simba_uint32 sourceInteger = static_cast<simba_uint32>(in_source);
        if ((TDW_INTERVAL_MAX_FIELD_VALUE < in_source) ||
            (in_lengthOrIntervalPrecision < NumberConverter::GetNumberOfDigits(sourceInteger)))
        {
            // Truncation of a whole digit will occur.
            if (0.0 > in_source)
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
                return;
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
                return;
            }
        }

        // Assign the value to the correct field of the interval.
        GetApproxNumFieldReference<typename TDWTypeMapping<SqlTargetTDW>::DataType>(out_target) = 
            sourceInteger;

        CheckFractionCToSql(in_source, out_target, in_precision, in_listener);
    }
}
}
}

#endif
