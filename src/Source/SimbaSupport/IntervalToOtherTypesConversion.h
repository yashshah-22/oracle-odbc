// =================================================================================================
///  @file IntervalToOtherTypesConversion.h
///
///  Definition of utility conversion functions used in common by various interval types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_INTERVAL_TYPES_CONVERSION_H_
#define _SIMBA_SUPPORT_INTERVAL_TYPES_CONVERSION_H_

#include "CRTFunctionSafe.h"
#include "ConversionFunctors/CvtLength.h"
#include "ConversionUtilities.h"
#include "NumberConverter.h"
#include "NumericTypesConversion.h"
#include "SingleRowConversionListener.h"

#include <limits>

namespace Simba
{
namespace Support
{
namespace IntervalToOtherTypesConversion
{
    /// @brief Post a fractional truncation warning to the warning listener.
    /// 
    /// @param in_isRoundedUp           True if the value was rounded up.
    /// @param in_listener              Object that will hold warnings or errors.
    inline void PostFractionalTruncationWarning(
        bool in_isRoundedUp,
        IConversionListener& in_listener)
    {
        if (in_isRoundedUp)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
        }
        else
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Post a numeric out of range warning to the warning listener.
    /// 
    /// @param in_isRoundedUp           True if the value was rounded up.
    /// @param in_listener              Object that will hold warnings or errors.
    inline void PostNumericOutOfRangeWarning(
        bool in_isRoundedUp,
        IConversionListener& in_listener)
    {
        if (in_isRoundedUp)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(
                CONV_OVERFLOW_TOO_SMALL));
        }
        else
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(
                CONV_OVERFLOW_TOO_LARGE));
        }
    }

    /// @brief Helper method to initialize a numeric struct
    /// 
    /// @param in_source                Source interval.
    /// @param in_target                Target numeric struct.
    /// @param in_precision             Target precision.
    /// @param in_scale                 Target scale.
    template <typename SourceT>
    inline void InitNumericStruct(
        const SourceT* in_source,
        SQL_NUMERIC_STRUCT* in_target,
        const simba_unsigned_native& in_precision,
        const simba_int16& in_scale)
    {
        memset(in_target, 0, sizeof(SQL_NUMERIC_STRUCT));
        in_target->precision = static_cast<SQLCHAR> (in_precision);
        in_target->scale = static_cast<SQLSCHAR> (in_scale);
        in_target->sign = (in_source->IsNegative) ? 0 : 1;
    }

    /// @brief Swap bytes from little endian to big endian, or vice versa. 
    /// 
    /// @param in_source            The bytes to be swapped.
    template <typename SourceT>
    inline SourceT BytesSwap(const SourceT in_source);

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint16 BytesSwap(const simba_uint16 in_source)
    {
        return bswap_16(in_source);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint32 BytesSwap(const simba_uint32 in_source)
    {
        return bswap_32(in_source);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline simba_uint64 BytesSwap(const simba_uint64 in_source)
    {
        return bswap_64(in_source);
    }

    /// @brief Copy an integer value to a numeric struct
    /// 
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    template <typename SourceT>
    inline void CopyValueToNumeric(
        const SourceT* in_source,
        SQL_NUMERIC_STRUCT* in_target)
    {
#if (1 == PLATFORM_IS_LITTLE_ENDIAN)
        // The values is already little endian, so it can be directly copied.
        simba_memcpy(in_target->val, sizeof(in_target->val), in_source, sizeof(SourceT));
#else
        // Flip the bits so that the numeric value is still little endian.
        SourceT tempsourceT = BytesSwap(*in_source);
        simba_memcpy(in_target->val, sizeof(in_target->val), &tempsourceT, sizeof(SourceT));
#endif
    }

    /// @brief Convert an interval type to a character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_leadingPrecision  Target leading precision.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToChar(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField);

    /// @brief Convert an interval type to a character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_leadingPrecision  Target leading precision.
    /// @param in_precision         Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToChar(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField);

    /// @brief Convert an interval type to a wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_leadingPrecision  Target leading precision.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToWChar(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField);

    /// @brief Convert an interval type to a wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_leadingPrecision  Target leading precision.
    /// @param in_precision         Target precision.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToWChar(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField);

    /// @brief Convert single field to an integer.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourcePrecision   Source precision.
    /// @param in_targetPrecision   Target precision.
    /// @param in_targetScale       Target scale.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSingleFieldToNumeric(
        const TDWSingleFieldInterval* in_source,
        SQL_NUMERIC_STRUCT* in_target,
        simba_signed_native& io_targetLength,
        const simba_unsigned_native& in_sourceLeadingPrecision,
        const simba_int16& in_targetPrecision,
        const simba_int16& in_targetScale,
        IConversionListener& in_listener)
    {
        assert(in_source);
        assert(in_target);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_NUMERIC_STRUCT));

        if (NumberConverter::GetNumberOfDigits(
            in_source->Value) > (in_targetPrecision - in_targetScale))
        {
            PostNumericOutOfRangeWarning(in_source->IsNegative, in_listener);
            return;
        }

        InitNumericStruct<TDWSingleFieldInterval>(
            in_source, 
            in_target, 
            in_sourceLeadingPrecision, 
            0);

        CopyValueToNumeric<simba_uint32>(&in_source->Value, in_target);
    }

    inline simba_int16 RemoveTrailingZeroes(simba_uint32& in_fraction)
    {
        simba_int16 result = 0;
        for (; (in_fraction >= 10) && !(in_fraction % 10); in_fraction /= 10, result++);

        return result;
    }

    /// @brief Convert interval seconds to a numeric.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourcePrecision   Source precision.
    /// @param in_targetPrecision   Target precision.
    /// @param in_targetScale       Target scale.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSecondsToNumeric(
        const TDWSecondInterval* in_source,
        SQL_NUMERIC_STRUCT* in_target,
        simba_signed_native& io_targetLength,
        const simba_int16& in_sourcePrecision,
        const simba_int16& in_targetPrecision,
        const simba_int16& in_targetScale,
        IConversionListener& in_listener)
    {
        assert(in_source);
        assert(in_target);

        if (NumberConverter::GetNumberOfDigits(
            in_source->Second) > (in_targetPrecision - in_targetScale))
        {
            PostNumericOutOfRangeWarning(in_source->IsNegative, in_listener);
            return;
        }

        // Get the SQL_NUMERIC_STRUCT and initialize it.
        InitNumericStruct<TDWSecondInterval>(
            in_source,
            in_target,
            in_targetPrecision,
            in_targetScale);

        // Prepare a value to copy into the numeric struct. The value is stored as an unsigned 
        // number without any scale information, so the seconds are shifted up to allow room 
        // for the fractions. If the second interval was (Second=13, Fraction=54, precision=3, 
        // targetScale=4), the value stored would be 130540, since the seconds would be shifted 
        // left by three places, then the whole value would be shifted once more to account for 
        // the target scale.
        //
        // Note that this doesn't directly use the val[] array in the struct. The val[] array 
        // is an array of SQLCHARs which aren't aligned to a 64-bit integer as needed.
        simba_int16 fractionalPrecision;
        simba_uint64 numericStructVal;
        if (!in_source->Fraction)
        {
            fractionalPrecision = 0;
            numericStructVal = in_source->Second;
        }
        else
        {
            fractionalPrecision = in_sourcePrecision;

            simba_uint32 fraction = in_source->Fraction;
            const simba_int16 numTrailingZeroes = RemoveTrailingZeroes(fraction);
            simba_int16 numFractionalDigits = NumberConverter::GetNumberOfDigits(fraction);

            assert(fractionalPrecision > numTrailingZeroes);
            fractionalPrecision -= numTrailingZeroes;

            // Fractional value must be in range [0, 10^in_sourcePrecision-1]
            if ((numFractionalDigits + numTrailingZeroes) > in_sourcePrecision)
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));
                return;
            }

            if (numFractionalDigits > in_targetScale)
            {
                if (in_targetScale <= 0)
                {
                    fraction = 0;
                }
                else
                {
                    fraction /= static_cast<simba_uint32>(simba_pow10(numFractionalDigits - in_targetScale));
                }

                PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
                numericStructVal = in_source->Second * simba_pow10(in_targetScale) + fraction;
            }
            else 
            {
                numericStructVal = in_source->Second * simba_pow10(fractionalPrecision) + fraction;
                if (numFractionalDigits != in_targetScale)
                {
                    // Adjust the whole value to match the target scale. For example, a value of 1.5 
                    // with fractional precision of 1 converted to a numeric with scale of 4 should be 
                    // stored as 15000.
                    numericStructVal *= simba_pow10(in_targetScale - fractionalPrecision);
                }
            }
        }

        CopyValueToNumeric<simba_uint64>(&numericStructVal, in_target);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_NUMERIC_STRUCT));
    }

    /// @brief Helper method to convert a simba_uint32 value to another integer type.
    /// 
    /// @param in_value             Source value.
    /// @param in_isNegative        True if source is negative.
    /// @param out_target           Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename TargetT>
    inline bool ConvertToIntegerHelper(
        simba_uint32 in_value,
        bool in_isNegative,
        TargetT& out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        if (static_cast<simba_signed_native>(sizeof(TargetT)) > io_targetLength)
        {
            // There's not enough room to store the seconds as the destination integer type.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return false;
        }

        SIMBA_DISABLE_MSVC_WARNING_BEGIN(4018 4127 4146);
            // The Windows include files defines the max/min macros that are then wrongly used to 
            // replace the declaration of the max/min function from 
            // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
            // taking two parameters. The max/min macro are undefined here to avoid this clash.
            #undef max
            #undef min

            if (in_isNegative)
            {
                if (!std::numeric_limits<TargetT>::is_signed ||
                    (static_cast<simba_int64>(std::numeric_limits<TargetT>::min()) > (-1 * static_cast<simba_int64>(in_value))))
                {
                    // Source was negative and the target is unsigned, or the source value was less than
                    // the minimum for the target.
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
                    return false;
                }

                out_target = -static_cast<TargetT>(in_value);
            }
            else
            {
                if ((std::numeric_limits<TargetT>::digits < std::numeric_limits<simba_uint32>::digits) &&
                    (static_cast<simba_uint32>(std::numeric_limits<TargetT>::max()) < in_value))
                {
                    // Source value was greater than the maximum for the target.
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
                    return false;
                }

                out_target = static_cast<TargetT>(in_value);
            }
        SIMBA_DISABLE_MSVC_WARNING_END();

        return true;
    }

    /// @brief Convert interval seconds to an integer.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename TargetT>
    inline void ConvertSecondsToInteger(
        const TDWSecondInterval* in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        if (ConvertToIntegerHelper<TargetT>(
            in_source->Second,
            in_source->IsNegative,
            *static_cast<TargetT*> (in_target),
            io_targetLength,
            in_listener) &&
            0 != in_source->Fraction)
        {
            // The fractional seconds were truncated.
            if (in_source->IsNegative)
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
        }
    }

    /// @brief Convert single field to an integer.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename TargetT>
    inline void ConvertSingleFieldToInteger(
        const TDWSingleFieldInterval* in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        ConvertToIntegerHelper<TargetT>(
            in_source->Value,
            in_source->IsNegative,
            *static_cast<TargetT*> (in_target),
            io_targetLength,
            in_listener);
    }

        

    /// @brief Convert an interval type to a wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_leadingPrecision  Target leading precision.
    /// @param in_precision         Target precision.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToWCharHelper(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        simba_unsigned_native originalTargetLength = io_targetLength;

        AutoArrayPtr<simba_char> buffer(originalTargetLength);

        ConvertToChar<SourceT>(
            in_source,
            in_sourceLength,
            buffer.Get(),
            io_targetLength,
            in_leadingPrecision,
            in_listener,
            in_isPaddingIntervalLeadingField);

        // Set the length of the conversion as if there was enough space.
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        simba_uint32 wcharLength = static_cast<simba_uint32>(
            (io_targetLength + 1) * codeUnitSize);

        if (wcharLength > originalTargetLength) // TODO: we're comparing unsigned with signed
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Convert ASCII string to target encoding.
            // Don't NUL-terminate the source. ConvertFromASCIIString doesn't NUL-terminate the 
            // source but does NUL-terminate the target.
            IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
            converter->ConvertFromASCIIString(
                buffer.Get(),
                static_cast<simba_int32>(io_targetLength),
                in_target,
                wcharLength,
                in_targetEncoding);

        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = CvtLength::MakeLength(wcharLength - codeUnitSize);  // Ignore '\0'
    }

    /// @brief Helper method to convert an interval type to a wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_leadingPrecision  Target leading precision.
    /// @param in_precision         Target precision.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToWCharHelper(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        simba_signed_native originalTargetLength = io_targetLength;

        AutoArrayPtr<simba_char> buffer(originalTargetLength);

        ConvertToChar<SourceT>(
            in_source,
            in_sourceLength,
            buffer.Get(),
            io_targetLength,
            in_leadingPrecision,
            in_precision,
            in_listener,
            in_isPaddingIntervalLeadingField);

        // Set the length of the conversion as if there was enough space.
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        simba_signed_native wcharLength = (io_targetLength + 1) * codeUnitSize;

        if (wcharLength > originalTargetLength) // TODO: we're comparing unsigned with signed
        {
            if (originalTargetLength > 
                ((in_leadingPrecision + 1) * codeUnitSize))
            {
                // Some of the fractional digits will be truncated.
                memset(buffer.Get(), '\0', (originalTargetLength - wcharLength)); 
                io_targetLength = originalTargetLength;

                if (static_cast<const TDWSecondInterval*>(in_source)->IsNegative)
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                }
                else
                {
                    in_listener.Post( ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                }
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }
        }
        else
        {
            // Convert ASCII string to target encoding.
            // Don't NUL-terminate the source. ConvertFromASCIIString doesn't NUL-terminate the 
            // source but does NUL-terminate the target.
            IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
            converter->ConvertFromASCIIString(
                buffer.Get(),
                static_cast<simba_int32>(io_targetLength),
                in_target,
                static_cast<simba_int32>(wcharLength),
                in_targetEncoding);

        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = CvtLength::MakeLength(wcharLength - codeUnitSize);  // Ignore '\0'
    }

    /// @brief Add interval values to a char string.
    /// 
    /// @param in_target        Target char string.
    /// @param in_value         Value to add to the target.
    /// @param in_precision     Precision of the value.
    /// @param in_separator     The separator to add after the value.
    inline simba_char* AddIntervalValueToBuffer(
        simba_char* in_target,
        simba_uint32 in_value,
        simba_signed_native in_precision,
        simba_char in_separator)
    {
        in_target += in_precision + 1;
        *(in_target++) = in_separator;
        *in_target = '0';

        NumberConverter::ConvertUInt32ToString(in_value, 3, in_target);

        return in_target;
    }

    /// @brief Add interval fractions to a char string and fill the remaining buffer with 0s.
    /// 
    /// @param in_target        Target char string.
    /// @param in_value         Value to add to the target.
    /// @param in_precision     Precision of the value.
    inline simba_char* AddFractionsToBuffer(
        simba_char* in_target,
        simba_uint32 in_value,
        simba_uint16 in_precision)
    {
        if (0 < in_precision)
        {
            in_target += 2;
            *(in_target++) = TDW_SECONDFRACTION_SEPARATOR;
            memset(in_target, '0', in_precision);

            NumberConverter::ConvertUInt32ToString(in_value, in_precision + 1, in_target);
        }

        return in_target;
    }

    /// @brief Compute the size of the temporary target interval buffer.
    /// 
    /// @param in_reservedSpace     Amount of space required by separators.
    /// @param in_leadingPrecision  Leading precision of the source.
    inline simba_unsigned_native GetBufferSize(
        const simba_unsigned_native& in_reservedSpace,
        const simba_signed_native& in_leadingPrecision)
    {
        return in_leadingPrecision + in_reservedSpace;
    }

    /// @brief Compute the size of the temporary target interval buffer.
    /// 
    /// @param in_reservedSpace     Amount of space required by separators.
    /// @param in_leadingPrecision  Leading precision of the source.
    /// @param in_precision         Precision of the source.
    inline simba_unsigned_native GetBufferSize(
        const simba_unsigned_native& in_reservedSpace,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision)
    {
        simba_size_t size = in_leadingPrecision + in_reservedSpace;

        if (in_leadingPrecision > 0)
        {
            return size + in_precision + 1;
        }
        else
        {
            return size;
        }

    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWDayHourInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWDayHourInterval* interval = static_cast<const TDWDayHourInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator 
        // and sign, 2 for the hour, and one for the day->hour separator. (1 + 1 + 2 + 1 = 5)
        AutoArrayPtr<simba_char> buffer(GetBufferSize(5, in_leadingPrecision));
        simba_char* bufferPtr = buffer.Get();

        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Day,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        AddIntervalValueToBuffer(
            bufferPtr, 
            interval->Hour, 
            in_leadingPrecision, 
            TDW_DAYHOUR_SEPARATOR);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            // There's not enough room to store the DayToHour interval as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWDayMinuteInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWDayMinuteInterval* interval = static_cast<const TDWDayMinuteInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator 
        // and sign, 2 for the hour, one for the day->hour separator, 2 for the minute, and one 
        // for the hour->minute separator. (1 + 1 + 2 + 1 + 2 + 1 = 8).
        AutoArrayPtr<simba_char> buffer(GetBufferSize(8, in_leadingPrecision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Day,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        bufferPtr = AddIntervalValueToBuffer(
            bufferPtr, interval->Hour, in_leadingPrecision, TDW_DAYHOUR_SEPARATOR);

        AddIntervalValueToBuffer(bufferPtr, interval->Minute, 1, TDW_HOURSECOND_SEPARATOR);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            // There's not enough room to store the DayToHour interval as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWDaySecondInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWDaySecondInterval* interval = static_cast<const TDWDaySecondInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator
        // and sign, 2 for the hour, one for the day->hour separator, 2 for the minute, one for
        // the hour->minute separator, 2 for the second, and one for the minute->second separator.
        // If there are fractional seconds (precision > 0), then add one for the 
        // second->fraction separator, and the trailing precision.
        // (1 + 1 + 2 + 1 + 2 + 1 + 2 + 1 = 11).
        AutoArrayPtr<simba_char> buffer(GetBufferSize(11, in_leadingPrecision, in_precision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Day,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        bufferPtr = AddIntervalValueToBuffer(
            bufferPtr, interval->Hour, in_leadingPrecision, TDW_DAYHOUR_SEPARATOR);

        bufferPtr = AddIntervalValueToBuffer(bufferPtr, interval->Minute, 1, TDW_HOURSECOND_SEPARATOR);

        bufferPtr = AddIntervalValueToBuffer(bufferPtr, interval->Second, 1, TDW_HOURSECOND_SEPARATOR);

        AddFractionsToBuffer(bufferPtr, interval->Fraction, in_precision);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            if (io_targetLength > (in_leadingPrecision + 1))
            {
                // Some of the fractional digits will be truncated.
                buffer[static_cast<simba_int32> ((buffer.Get() - strValuePtr) + io_targetLength - 1)] = '\0';
                length = io_targetLength;

                const bool sourceIsNegative = interval->IsNegative;
                if (sourceIsNegative)
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                }
                else
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                }
            }
            else
            {
                // There's not enough room to store the DayToHour interval as char.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }

        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWHourMinuteInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWHourMinuteInterval* interval =
            static_cast<const TDWHourMinuteInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator 
        // and sign, 2 for the hour, and one for the day->hour separator. (1 + 1 + 2 + 1 = 5)
        AutoArrayPtr<simba_char> buffer(GetBufferSize(5, in_leadingPrecision));
        simba_char* bufferPtr = buffer.Get();

        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Hour,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        AddIntervalValueToBuffer(
            bufferPtr, 
            interval->Minute, 
            in_leadingPrecision, 
            TDW_HOURSECOND_SEPARATOR);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            // There's not enough room to store the DayToHour interval as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWHourSecondInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWHourSecondInterval* interval =
            static_cast<const TDWHourSecondInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator 
        // and sign, 2 for the minute, one for the hour->minute separator, 2 for the second,
        // and one for the minute->second separator.
        // If there are fractional seconds (precision > 0),
        /// then add one for the second->fraction separator, and the trailing precision.
        // (1 + 1 + 2 + 1 + 2 + 1 = 8).
        AutoArrayPtr<simba_char> buffer(GetBufferSize(8, in_leadingPrecision, in_precision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Hour,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        bufferPtr = AddIntervalValueToBuffer(
            bufferPtr, interval->Minute, in_leadingPrecision, TDW_HOURSECOND_SEPARATOR);

        bufferPtr = AddIntervalValueToBuffer(
            bufferPtr, interval->Second, 1, TDW_HOURSECOND_SEPARATOR);

        AddFractionsToBuffer(bufferPtr, interval->Fraction, in_precision);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            if (io_targetLength > (in_leadingPrecision + 1))
            {
                // Some of the fractional digits will be truncated.
                buffer[static_cast<simba_int32> (
                    (buffer.Get() - strValuePtr) +
                    io_targetLength - 1)] = '\0';
                length = io_targetLength;

                const bool sourceIsNegative = interval->IsNegative;
                if (sourceIsNegative)
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                }
                else
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                }
            }
            else
            {
                // There's not enough room to store the DayToHour interval as char.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }

        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWMinuteSecondInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWMinuteSecondInterval* interval =
            static_cast<const TDWMinuteSecondInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator 
        // and sign, 2 for the second, and one for the minute->second separator.
        // If there are fractional seconds (precision > 0), then add one for the second->fraction 
        // separator, and the trailing precision.
        // (1 + 1 + 2 + 1 = 5).
        AutoArrayPtr<simba_char> buffer(GetBufferSize(5, in_leadingPrecision, in_precision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Minute,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        bufferPtr = AddIntervalValueToBuffer(
            bufferPtr, interval->Second, in_leadingPrecision, TDW_HOURSECOND_SEPARATOR);

        AddFractionsToBuffer(bufferPtr, interval->Fraction, in_precision);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            if (io_targetLength > (in_leadingPrecision + 1))
            {
                // Some of the fractional digits will be truncated.
                buffer[static_cast<simba_int32> ((
                    buffer.Get() - strValuePtr) +
                    io_targetLength - 1)] = '\0';
                length = io_targetLength;

                const bool sourceIsNegative = interval->IsNegative;
                if (sourceIsNegative)
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                }
                else
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                }
            }
            else
            {
                // There's not enough room to store the DayToHour interval as char.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }

        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWSecondInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWSecondInterval* interval = static_cast<const TDWSecondInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator 
        // and sign. If there are fractional seconds (precision > 0), then add one for the 
        // separator, and the fractional precision 
        // (1 + 1 = 2).
        AutoArrayPtr<simba_char> buffer(GetBufferSize(2, in_leadingPrecision, in_precision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Second,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        if (0 < in_precision)
        {
            // Set the fractions and separator, and leading 0s that may be overwritten.
            bufferPtr += in_leadingPrecision + 1;
            *(bufferPtr++) = TDW_SECONDFRACTION_SEPARATOR;
            memset(bufferPtr, '0', in_precision);

            // Convert the fraction to char.
            NumberConverter::ConvertUInt32ToString(
                interval->Fraction, in_precision + 1, bufferPtr);
        }

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            if (io_targetLength > (in_leadingPrecision + 1))
            {
                // Some of the fractional digits will be truncated.
                buffer[static_cast<simba_int32> ((
                    buffer.Get() - strValuePtr) +
                    io_targetLength - 1)] = '\0';
                length = io_targetLength;

                const bool sourceIsNegative = interval->IsNegative;
                if (sourceIsNegative)
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
                }
                else
                {
                    in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
                }
            }
            else
            {
                // There's not enough room to store the DayToHour interval as char.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }

        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWSingleFieldInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWSingleFieldInterval* interval =
            static_cast<const TDWSingleFieldInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator and sign.
        AutoArrayPtr<simba_char> buffer(GetBufferSize(2, in_leadingPrecision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Value,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);

    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToChar<TDWYearMonthInterval>(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        assert(in_source);

        // Convert the interval to char, leaving space at the end of the buffer.
        const TDWYearMonthInterval* interval = static_cast<const TDWYearMonthInterval*> (in_source);

        // Allocate space for the leading field, with a character for both the null terminator and sign,
        // 2 for the month, and one for the separator (1 + 1 + 2 + 1 = 5).
        AutoArrayPtr<simba_char> buffer(GetBufferSize(5, in_leadingPrecision));
        simba_char* bufferPtr = buffer.Get();
        simba_char* strValuePtr = GetLeadingIntervalField(
            interval->Year,
            interval->IsNegative,
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16> (in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        AddIntervalValueToBuffer(
            bufferPtr, 
            interval->Month, 
            in_leadingPrecision, 
            TDW_YEARMONTH_SEPARATOR);

        simba_signed_native length =
            static_cast<simba_signed_native> (buffer.GetLength() - (strValuePtr - buffer.Get()));

        if (length > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Copy to the target buffer.
            simba_memcpy(in_target, io_targetLength, strValuePtr, length);
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWDayHourInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWDayHourInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWDayMinuteInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWDayMinuteInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWHourMinuteInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWHourMinuteInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWYearMonthInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWYearMonthInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWDaySecondInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWDaySecondInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_precision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWHourSecondInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWHourSecondInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_precision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWMinuteSecondInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWMinuteSecondInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_precision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWSecondInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const simba_int16& in_precision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWSecondInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_precision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void ConvertToWChar<TDWSingleFieldInterval>(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_signed_native& in_leadingPrecision,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        ConvertToWCharHelper<TDWSingleFieldInterval>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_leadingPrecision,
            in_targetEncoding,
            in_listener,
            in_isPaddingIntervalLeadingField);
    }

}
}
    }

#endif /* _SIMBA_SUPPORT_INTERVAL_TYPES_CONVERSION_H_ */
