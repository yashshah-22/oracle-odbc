// =================================================================================================
///  @file NumericTypesConversion.h
///
///  Implementation of the Class NumericTypesConversion.
///
///  Copyright (C) 2015-2020 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_NUMERICTYPECONVERSION_H_
#define _SIMBA_SUPPORT_NUMERICTYPECONVERSION_H_

#include "ConversionFunctors/CvtLength.h"
#include "ConversionUtilities.h"
#include "CRTFunctionSafe.h"
#include "IConversionListener.h"
#include "SimbaNumberCast.h"
#include "SupportException.h"
#include "UnicodeStringTypesConversion.h"

#include "tools.h"

#undef max

namespace Simba
{
namespace Support
{
namespace NumericTypesConversion
{
#ifdef _MSC_VER
    // Disable the given warnings in Visual Studio until the next matching SIMBA_DISABLE_MSVC_WARNING_END()
#define SIMBA_DISABLE_MSVC_WARNING_BEGIN(_warning) \
    __pragma(warning( push )) \
    __pragma(warning( disable: _warning ))
// End the region for which the previous SIMBA_DISABLE_MSVC_WARNING_BEGIN() is in effect
// Note: These regions can nest, and this macro ends the region started by the most recent associated _BEGIN()
// Note: Will also terminate the current SIMBA_DISABLE_MSVC_DEPRECATION_WARNING_BEGIN region
#define SIMBA_DISABLE_MSVC_WARNING_END() __pragma(warning( pop ))
#else
#define SIMBA_DISABLE_MSVC_WARNING_BEGIN(warning)
#define SIMBA_DISABLE_MSVC_WARNING_END()
#endif

#define SIMBA_DISABLE_MSVC_DEPRECATION_WARNING_BEGIN() SIMBA_DISABLE_MSVC_WARNING_BEGIN(4996)
    // Note: Will terminate the current SIMBA_DISABLE_MSVC_WARNING_BEGIN/SIMBA_DISABLE_MSVC_DEPRECATION_WARNING_BEGIN region
#define SIMBA_DISABLE_MSVC_DEPRECATION_WARNING_END() SIMBA_DISABLE_MSVC_WARNING_END()

#define SIMBARETHROW() SIMBA_MULTI_LINE_MACRO_BEGIN SIMBA_TRACE("Rethrowing current exception"); throw; SIMBA_MULTI_LINE_MACRO_END

// Defined for #pragma warning messages.
#define MACRO_TO_STRING2(x) #x
#define MACRO_TO_STRING(x) MACRO_TO_STRING2(x)

// Align to 2, 4 or 8 byte boundary.
#define SIMBA_ALIGN2(a)     (((a) + 1) & ~1)
#define SIMBA_ALIGN4(a)     (((a) + 3) & ~3)
#define SIMBA_ALIGN8(a)     (((a) + 7) & ~7)


    // Disable warnings about conditional expressions being constant.
    SIMBA_DISABLE_MSVC_WARNING_BEGIN(4127);

    /// @brief Template to get the value of a TDWExactNumericType as an integer value.
    /// @tparam IntT        Integer type to get.
    /// @tparam sizeOf      Number of bytes of the integer type.
    /// @tparam isSigned    True if the integer is signed, false otherwise.
    /// @tparam isIntegral  True if it is an integral, false otherwise.
    template<typename IntT, simba_uint8 sizeOf, bool isSigned, bool isIntegral>
    struct GetFromNumericT;

    /// @brief Get a simba_uint8 representation of this numeric.
    ///
    /// @param in_numeric           The exact numeric holding the value.
    /// @param out_outOfRange       Identifier if in value is out of range.
    ///                             True if there was an out of range error; false otherwise
    ///
    /// @return the simba_uint8 representation of this numeric; invalid if out_outOfRange is
    ///         true.
    template <typename IntT>
    IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
    {
        return GetFromNumericT<
            IntT,
            sizeof(IntT),
            std::numeric_limits<IntT>::is_signed,
            std::numeric_limits<IntT>::is_integer
        >::GetFromNumeric(in_numeric, out_outOfRange);
    }


    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 1, true, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetInt8(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 1, false, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetUInt8(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 2, true, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetInt16(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 2, false, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetUInt16(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 4, true, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetInt32(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 4, false, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetUInt32(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 8, true, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetInt64(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 8, false, true >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetUInt64(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 4, true, false >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetSingle(out_outOfRange));
        }
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename IntT>
    struct GetFromNumericT < IntT, 8, true, false >
    {
        static IntT GetFromNumeric(const TDWExactNumericType& in_numeric, bool& out_outOfRange)
        {
            return static_cast<IntT>(in_numeric.GetDouble(out_outOfRange));
        }
    };

    /// @brief Generic template of a function that gets the field reference corresponding
    ///        to the specified interval type
    ///
    /// @tparam IntervalTypeT   The type of the interval.
    /// @param io_interval      The target interval. (NOT OWN)
    template <SQLINTERVAL IntervalTypeT>
    inline SQLUINTEGER& GetFieldReference(SQL_INTERVAL_STRUCT* io_interval);

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline SQLUINTEGER& GetFieldReference<SQL_IS_DAY>(
        SQL_INTERVAL_STRUCT* io_interval)
    {
        return io_interval->intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline SQLUINTEGER& GetFieldReference<SQL_IS_HOUR>(
        SQL_INTERVAL_STRUCT* io_interval)
    {
        return io_interval->intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline SQLUINTEGER& GetFieldReference<SQL_IS_MINUTE>(
        SQL_INTERVAL_STRUCT* io_interval)
    {
        return io_interval->intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline SQLUINTEGER& GetFieldReference<SQL_IS_MONTH>(
        SQL_INTERVAL_STRUCT* io_interval)
    {
        return io_interval->intval.year_month.month;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline SQLUINTEGER& GetFieldReference<SQL_IS_SECOND>(
        SQL_INTERVAL_STRUCT* io_interval)
    {
        return io_interval->intval.day_second.second;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline SQLUINTEGER& GetFieldReference<SQL_IS_YEAR>(
        SQL_INTERVAL_STRUCT* io_interval)
    {
        return io_interval->intval.year_month.year;
    }

    /// @brief Check if the specified value is out of range, and get the value if not.
    ///
    /// @param in_numeric           The exact numeric holding the value.
    /// @param in_listener          Listener for posting errors
    /// @param out_value            The value to store the specific type in.
    ///
    /// @return false if error, otherwise true.
    template <typename T>
    inline bool CheckAndGetOutputValue(
        const TDWExactNumericType& in_numeric,
        IConversionListener& in_listener,
        T& out_value)
    {
        bool outOfRange = false;
        out_value = GetFromNumeric<T>(in_numeric, outOfRange);

        if (outOfRange)
        {
            if (in_numeric.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
                return false;
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
                return false;
            }
        }

        return true;
    }

    /// @brief Check if the specified value is out of range, legacy interface.
    ///
    /// @param in_source            The exact numeric holding the value.
    /// @param io_target            The value to store the specific type in.
    ///
    /// @return false if error, otherwise true.
    template <typename TargetT>
    inline bool GetOutputValue(
        const TDWExactNumericType* in_source,
        TargetT* io_target)
    {
        SingleRowConversionListener listener;

        CheckAndGetOutputValue<TargetT>(*in_source, listener, *io_target);

        return listener.HasResult();
    }

    /// @brief Check for fractional truncation.
    ///
    /// @tparam TargetT           The destination type.
    /// @param in_numeric        Source numeric data. (NOT OWN)
    ///
    /// @param in_listener        Listener for posting errors
    template<typename TargetT>
    inline void CheckFractTruncation(
        const TDWExactNumericType& in_numeric,
        IConversionListener& in_listener)
    {
        // Check for fractional truncation if no other error was returned.
        if (in_numeric.HasFraction())
        {
            if (in_numeric.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template<>
    inline void CheckFractTruncation<simba_double32>(
        const TDWExactNumericType& in_numeric,
        IConversionListener&)
    {
        UNUSED(in_numeric);
        //; do nothing
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template<>
    inline void CheckFractTruncation<simba_double64>(
        const TDWExactNumericType& in_numeric,
        IConversionListener&)
    {
        UNUSED(in_numeric);
        //; do nothing
    }

    /// @brief Check for fractional truncation legacy interface.
    ///
    /// @tparam TargetT           The destination type.
    /// @param in_source          Source numeric data. (NOT OWN)
    template<typename TargetT>
    inline ConversionResult* CheckTruncation(const TDWExactNumericType* in_source)
    {
        SingleRowConversionListener listener;

        CheckFractTruncation<TargetT>(*in_source, listener);

        return listener.Detach();
    }

    /// @brief Converts source into C exact numeric.
    ///
    /// @param in_source            Source string representing the special value.
    ///
    /// @param in_listener          The conversion listener in which to post conversion
    ///                             error/warning.
    inline void ConvertToExactNumeric(
        const TDWExactNumericType* in_source,
        SQL_NUMERIC_STRUCT* out_target,
        simba_int16 in_targetPrecision,
        simba_int16 in_targetScale,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // The sign of the value influences the truncation warning or out-of-range error to generate.
        const bool isPositive = in_source->IsPositive();
        bool isOutOfRange;
        bool hasFractionalTruncation;

        // The given output buffer might be NULL. In that case use a local structure on the stack.
        SQL_NUMERIC_STRUCT tempStruct;
        SQL_NUMERIC_STRUCT& target = (NULL != out_target ? *out_target : tempStruct);

        // Convert the value forcing the given precision and scale.
        in_source->ToSqlNumericStruct(
            target,
            in_targetPrecision, 
            in_targetScale, 
            isOutOfRange, 
            hasFractionalTruncation);

        // Check for overflow and post error.
        if (isPositive && isOutOfRange)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(
                CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (isOutOfRange)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(
                CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        // Check for truncation and post warning.
        if (isPositive && hasFractionalTruncation)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
        else if (hasFractionalTruncation)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
        }
    }

    /// @brief Helper function for converting exact numeric to bit value.
    ///
    /// @param in_source        Source exact numeric value.
    /// @param out_bitValue     Target bit value.
    ///
    /// @param in_listener      Listener in which to post conversion result.
    template <typename NumericT>
    inline void ConvertNumToBit(
        const NumericT& in_source,
        simba_byte& out_bitValue,
        IConversionListener& in_listener)
    {
        // Determine the actual value.
        if (in_source == 0)
        {
            out_bitValue = 0;
        }
        else if (in_source == 1)
        {
            out_bitValue = 1;
        }
        else if (in_source < 0)
        {
            // The value was negative.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
        }
        else if (in_source >= 2)
        {
            // The value was too large.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
        }
        else if (in_source < 1)
        {
            // The value was in the range (0, 1), so truncate the fraction.
            out_bitValue = 0;
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
        }
        else
        {
            // The value was in the range (1, 2), so truncate the fraction.
            out_bitValue = 1;
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Converts a C exact numeric into a SQL primitive.
    ///
    /// @param in_source            Source C exact numeric.
    /// @param in_target            Target SQL primitive.
    /// @param io_targetLength      Capacity of target buffer in input, length of converted data as output.
    ///
    /// @param in_listener          The conversion listener in which to post conversion error/warning.
    template<typename TargetT>
    inline void ConvertCExactNumericToSqlPrimitive(
        const SQL_NUMERIC_STRUCT* in_source,
        simba_int16 in_sourceScale,
        TargetT* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        const TDWExactNumericType sourceNumeric(*in_source, in_sourceScale);

        bool outOfRange = false;
        *in_target = GetFromNumeric<TargetT>(sourceNumeric, outOfRange);
        io_targetLength = sizeof(TargetT);

        if (outOfRange)
        {
            if (sourceNumeric.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            }
        }
    }

    /// @brief Converts a C exact numeric into a SQL decimal.
    ///
    /// @param in_source            Source C exact numeric.
    /// @param in_sourcePrecision   Source precision.
    /// @param in_target            Target SQL exact numeric.
    /// @param io_targetLength      Capacity of target buffer in input, length of converted data as output.
    /// @param in_targetScale       Target scale.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          The conversion listener in which to post conversion error/warning.
    /// 
    /// @return     True if an error was posted.
    inline bool ConvertCExactNumericToSqlDecimal(
        const SQL_NUMERIC_STRUCT* in_source,
        simba_int16,
        simba_int16 in_sourceScale,
        TDWExactNumericType* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetScale,
        simba_int16,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(TDWExactNumericType));

        in_target->Set(
            in_source->val, 
            sizeof(in_source->val),
            in_source->sign == 1,
            in_sourceScale);

        bool fractionalTruncationOccurred(false);
        if (in_target->GetScale() != in_targetScale)
        {
            try
            {
                fractionalTruncationOccurred = in_target->SetScale(in_targetScale);
            }
            catch (...)
            {
                fractionalTruncationOccurred = true;
            }
        }

        if (fractionalTruncationOccurred)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(
                    in_target->IsPositive() ? CONV_OVERFLOW_TOO_LARGE : CONV_OVERFLOW_TOO_SMALL));
        }

        return fractionalTruncationOccurred;
    }

    /// @brief Converts a C exact numeric into a SQL exact numeric.
    ///
    /// @param in_source            Source C exact numeric.
    /// @param in_sourcePrecision   Source precision.
    /// @param in_target            Target SQL exact numeric.
    /// @param io_targetLength      Capacity of target buffer in input, length of converted data as output.
    /// @param in_targetScale       Target scale.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          The conversion listener in which to post conversion error/warning.
    inline void ConvertCExactNumericToSqlExactNumeric(
        const SQL_NUMERIC_STRUCT* in_source,
        simba_int16 in_sourcePrecision,
        simba_int16 in_sourceScale,
        TDWExactNumericType* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetScale,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        bool hasError = ConvertCExactNumericToSqlDecimal(in_source,
            in_sourcePrecision,
            in_sourceScale,
            in_target,
            io_targetLength,
            in_targetScale,
            in_targetPrecision,
            in_listener);

        // SQL_DECIMAL requires at least the precision specified in the metadata.
        if (!hasError && 
            (in_targetPrecision < in_sourcePrecision) &&
            (in_target->GetPrecision() > in_targetPrecision))
        {
            if (in_target->IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            }
        }
    }

    /// @brief Converts an exact numeric into a char string.
    ///
    /// @param in_source        Source string representing the special value.
    /// @param in_sourceLength  Source length.
    /// @param in_target        Target buffer pointer.
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    /// @param in_nullTerminate Indicator if it should be null terminated, def true 
    ///                         (for C->SQL pass in false).
    ///
    /// @return true if conversion was successful (possibly with a warning), false otherwise.
    inline bool ConvertExactNumericToChar(
        const TDWExactNumericType* in_source,
        simba_signed_native,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_shouldNumericToStringKeepLeadingZero,
        bool in_shouldNumericToStringTruncateZero,
        bool in_nullTerminate = true)
    {
        // Total number of digits - fractional digits + 1 for null terminator and + 1 for negative sign.
        const simba_int16 precision(in_source->GetPrecision());
        assert(precision > 0);

        const simba_int32 scale(-in_source->GetScale());
        const bool isNegative(!in_source->IsPositive());
        const bool isZero(in_source->IsZero());
        const bool canTruncateToZero(precision <= -scale);
        const simba_size_t bufferCapacity(SIMBA_NUMBER_CAST(simba_size_t, io_targetLength));

        simba_signed_native minLength;
        if (isZero)
        {
            minLength = 1;
        }
        else if (scale >= 0)
        {
            minLength = precision;
        }
        else if (canTruncateToZero)
        {
            // abs(in_source) < 1 => can truncate to zero
            minLength = 1;
        }
        else
        {
            // Total number of digits - fractional digits
            minLength = precision + scale;
        }

        assert(minLength > 0);

        if (isNegative && !canTruncateToZero)
        {
            // +1 for negative sign
            minLength++;
        }

        if (in_nullTerminate)
        {
            // +1 for null terminator.
            minLength++;
        }
            
        if (minLength > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return false;
        }
        else if (!in_target)
        {
            io_targetLength = minLength;
            return true;
        }

        if (isZero)
        {
            // Compute the number of bytes available in the output buffer depending if the string
            // needs to be null terminated or not.
            simba_char* targetPtr = in_target;
            simba_size_t spaceAvailable = io_targetLength - in_nullTerminate;
            assert(spaceAvailable); 
            const bool appendTrailingZeroes((0 > scale) && !in_shouldNumericToStringTruncateZero);

            // Output the leading zero if the driver keep the leading zero or truncate trailing zero
            // (if it truncates trailing zero, it means we won't output '.0__0' so we want at least 
            // to output '0') or if there is only 1 character available in the buffer (in case 
            // only 1 character is available we want to output '0' and not '.').
            // or if appendTrailingZeroes is false.
            if (in_shouldNumericToStringKeepLeadingZero || 
                in_shouldNumericToStringTruncateZero  || 
                1 == spaceAvailable || 
                !appendTrailingZeroes)
            {
                *(targetPtr++) = '0';
                spaceAvailable--;
            }

            // Append '.0___0' only if if the scale is negative (a positive scale would indicate a 
            // number like '0___0' and only 1 '0' is output in that case) and driver does not 
            // truncate trailing zeroes.
            if (appendTrailingZeroes)
            {
                // Track case when we cannot output the decimal digit and all trailing zeroes.
                bool hasTruncation = false;

                // Output the decimal digit.
                if (0 < spaceAvailable)
                {
                    *(targetPtr++) = '.';
                    spaceAvailable--;
                }
                else
                {
                    hasTruncation = true;
                }

                // Output now zeroes but taking care of not overflowing the buffer.
                if (static_cast<simba_size_t>(-scale) <= spaceAvailable)
                {
                    // The buffer is large enough. Output only zeroes requested by the scale.
                    spaceAvailable = -scale;
                }
                else
                {
                    // The buffer is not large enough. Report a truncation error.
                    hasTruncation = true;
                }
                if (spaceAvailable)
                {
                    memset(targetPtr, '0', spaceAvailable);
                    targetPtr += spaceAvailable;
                }

                // Report possible truncation.
                if (hasTruncation)
                {
                    in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
                }
            }

            // Add the null terminator if requested.
            if (in_nullTerminate)
            {
                *targetPtr = '\0';
            }            

            // Compute the number of characters that were actually output in the target buffer.
            io_targetLength = targetPtr - in_target;
        }
        else if (canTruncateToZero && (bufferCapacity < (3 + isNegative + in_nullTerminate)))
        {
            // We have a number whose absolute value is less than one, and there's not enough space for the initial
            // "-0."/"0." + any additional digits, so we have to truncate it zero.
            simba_memcpy(in_target, bufferCapacity, "0", 1 + in_nullTerminate);

            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
        }
        else
        {
            BUF buf = buf_auto(
                (std::max)(
                    in_source->GetCharArraySize(in_shouldNumericToStringKeepLeadingZero),
                    static_cast<size_t>(precision + isNegative + 1)));
            struct bufCleaner
            {
                bufCleaner(BUF& in_toClean) : m_toClean(in_toClean) {}
                ~bufCleaner() { buf_exit(&m_toClean); }
                BUF& m_toClean;
            } cleaner(buf);

            const auto charArray([&]() { return reinterpret_cast<simba_char*>(buf_head(&buf)); });
            const auto charArraySize([&]() { return buf_left(&buf); });
            const auto resizeCharArray([&](size_t in_neededSize) { buf_fit(&buf, in_neededSize); });

            simba_size_t charArrayLength(
                in_source->ToCharArray(
                    { charArray(), charArraySize() },
                    in_shouldNumericToStringKeepLeadingZero));
                
            // Check if we need to append '.' and/or trailing zeros        
            if (static_cast<simba_size_t>(precision + isNegative) >= charArrayLength)
            {
                simba_signed_native lengthDiff = charArrayLength - precision;

                resizeCharArray(charArrayLength + abs(lengthDiff) + 1);

                if (isNegative)
                {
                    // Remove 1 from difference because of the sign '-'
                    --lengthDiff;
                }

                if ((lengthDiff == scale) && (scale != 0))
                {
                    charArray()[charArrayLength++] = '.';
                }
                else if (scale < 0)
                {
                    // We've already placed the '.', so discount it from the difference (i.e, consider the length of the 
                    // charArray to be one smaller.
                    --lengthDiff;
                }

                simba_memset(charArray() + charArrayLength, '0', abs(lengthDiff));
                charArrayLength += abs(lengthDiff);
            }

            // + 1 for the null terminator.
            if ((charArrayLength + in_nullTerminate) > bufferCapacity)
            {
                // Subtract 1 for NULL terminator.
                if (in_nullTerminate)
                {
                    --io_targetLength;
                }

                // Check if the last character is a '.'. 
                // For example make sure we only copy over '12345' and not '12345.'.
                if (minLength == io_targetLength)
                {
                    --io_targetLength;
                }

                simba_memcpy(in_target, bufferCapacity, charArray(), io_targetLength);
                if (in_nullTerminate)
                {
                    in_target[io_targetLength] = '\0';
                }

                in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
            }
            else
            {
                // + 1 for the null terminator.
                simba_memcpy(in_target, bufferCapacity, charArray(), charArrayLength + in_nullTerminate);
                io_targetLength = charArrayLength;
            }
        }

        return true;
    }

    /// @brief Converts an exact numeric into a char string.
    ///
    /// @param in_source        Source string representing the special value.
    /// @param in_sourceLength  Source length.
    /// @param in_target        Target buffer pointer.
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param in_targetEncoding    Encoding to use for the target.
    ///
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    /// @param in_nullTerminate Indicator if it should be null terminated, def true 
    ///                         (for C->SQL pass in false).
    inline void ConvertExactNumericToWChar(
        const TDWExactNumericType* in_source,
        simba_signed_native in_sourceLength,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener,
        bool in_shouldNumericToStringKeepLeadingZero,
        bool in_shouldNumericToStringTruncateZero,
        bool in_nullTerminate = true)
    {
        BUF tempBuff = buf_auto(io_targetLength / EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding));
        try
        {
            simba_signed_native charArrayLength(buf_left(&tempBuff));
            if (ConvertExactNumericToChar(
                in_source,
                in_sourceLength,
                reinterpret_cast<simba_char*>(buf_tail(&tempBuff)),
                charArrayLength,
                in_listener,
                in_shouldNumericToStringKeepLeadingZero,
                in_shouldNumericToStringTruncateZero,
                in_nullTerminate))
            {
                assert(
                    (charArrayLength > 0) &&
                    (static_cast<size_t>(charArrayLength) <= buf_left(&tempBuff)) &&
                    (static_cast<simba_unsigned_native>(charArrayLength) <= std::numeric_limits<simba_uint32>::max()));

                if (UnicodeStringTypesConversion::ConvertFromChar(
                    reinterpret_cast<simba_char*>(buf_tail(&tempBuff)),
                    SIMBA_NUMBER_CAST_THROW(simba_uint32, charArrayLength),
                    in_target,
                    io_targetLength,
                    in_targetEncoding,
                    in_nullTerminate))
                {
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                }
            }

            buf_exit(&tempBuff);
        }
        catch (...)
        {
            buf_exit(&tempBuff);

            SIMBARETHROW();
        }
    }

    /// @brief Converts a SQL exact numeric into a C char string.
    ///
    /// @param in_source        Source string representing the special value.
    /// @param in_target        Target buffer pointer.
    /// @param io_targetLength  Capacity of target buffer in input, length of converted
    ///                         data as output.
    /// @param in_listener      The conversion listener in which to post conversion
    ///                         error/warning.
    template<typename TargetT>
    inline void ConvertToIntOrApproxNum(
        const void* in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        const TDWExactNumericType* numeric = static_cast<const TDWExactNumericType*>(in_source);

        assert(numeric);

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        TargetT unused;
        TargetT* target;
        if (in_target)
        {
            target = static_cast<TargetT*>(in_target);
        }
        else
        {
            target = &unused;
        }

        // Get the actual value from the numeric.
        if (!CheckAndGetOutputValue(*numeric, in_listener, *target))
        {
            // An error occurred, or no fractional truncation was possible.
            return;
        }

        CheckFractTruncation<TargetT>(*numeric, in_listener);
    }

    /// @brief Get the unsigned value of the source and assign it to the target.
    ///
    /// @param in_source        The source value.
    /// @param io_target        The target value.
    ///
    /// @param in_listener      Object that will hold warnings or errors.
    template <typename SourceT>
    inline void SetValue(
        SourceT in_source,
        SQLUINTEGER& io_target,
        IConversionListener& in_listener)
    {
        if (TDW_INTERVAL_MAX_FIELD_VALUE < in_source)
        {
            // The field is above what is acceptable for the leading field.
            in_listener.Post(
                ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            return;
        }

        // All unsigned values don't need to be checked.
        io_target = static_cast<SQLUINTEGER> (in_source);
    }

    /// @brief Convert the integer value to the specified interval type.
    ///
    /// @param in_source        Source data buffer (NOT OWN).
    /// @param in_target        Target data buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, target length before possible
    ///                         truncation.
    /// @param in_lengthOrIntervalPrecision 
    ///                         Length in bytes or precision of the target.
    ///
    /// @param in_listener      Object that will hold warnings or errors.
    template <typename SourceT, SQLINTERVAL IntervalTypeT>
    inline void ConvertIntToSingleFieldInterval(
        const void* in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(SQL_INTERVAL_STRUCT));

        const SourceT* sourceValue = static_cast<const SourceT*>(in_source);
        assert(sourceValue);

        SQL_INTERVAL_STRUCT* targetValue =
            static_cast<SQL_INTERVAL_STRUCT*> (in_target);
        assert(targetValue);

        memset(targetValue, 0, sizeof(*targetValue));

        // Set the sign and type of the interval.
        targetValue->interval_sign = (0 > *sourceValue) ? SQL_TRUE : SQL_FALSE;
        targetValue->interval_type = IntervalTypeT;

        // Check to ensure the type won't truncate data.
        if (in_lengthOrIntervalPrecision < NumberConverter::GetNumberOfDigits(*sourceValue))
        {
            // Truncation of a whole digit will occur.
            if (*sourceValue)
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }

            return;
        }

        // Assign the value to the correct field of the interval, checking for out of range errors.
        SetValue(*sourceValue, GetFieldReference<IntervalTypeT>(targetValue), in_listener);
    }


    /// @brief Convert the numeric value to the specified interval type.
    ///
    /// @param in_source        Source data buffer (NOT OWN).
    /// @param in_target        Target data buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, target length before possible
    ///                         truncation.
    /// @param in_targetPrecision Precision of the target.
    /// @param in_lengthOrIntervalPrecision 
    ///                         Length in bytes or precision of the target.
    ///
    /// @param in_listener      Object that will hold warnings or errors.
    template <SQLINTERVAL IntervalTypeT>
    inline void ConvertExactNumToSingleFieldInterval(
        const TDWExactNumericType* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        simba_unsigned_native in_lengthOrIntervalPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);
        assert(in_target);

        memset(in_target, 0, sizeof(*in_target));

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_INTERVAL_STRUCT));

        // Set the sign and type of the interval.
        if (in_source->IsPositive())
        {
            in_target->interval_sign = SQL_FALSE;
        }
        else
        {
            in_target->interval_sign = SQL_TRUE;
        }

        // Check to ensure the type won't truncate data.
        bool outOfRange = false;
        simba_int32 sourceInteger = in_source->GetInt32(outOfRange);
        if (SQL_TRUE == in_target->interval_sign)
        {
            sourceInteger = -sourceInteger;
        }

        if (outOfRange ||
            (TDW_INTERVAL_MAX_FIELD_VALUE < sourceInteger) ||
            (in_lengthOrIntervalPrecision < NumberConverter::GetNumberOfDigits(sourceInteger)))
        {
            // Truncation of a whole digit will occur.
            if (in_source->IsPositive())
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
                return;
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
                return;
            }
        }

        in_target->interval_type = IntervalTypeT;

        // Assign the value to the correct field of the interval.
        GetFieldReference<IntervalTypeT>(in_target) = static_cast<SQLUINTEGER>(sourceInteger);

        if (SQL_IS_SECOND == IntervalTypeT)
        {
            if (in_source->GetScale() <= 0)
            {
                // A positive scale means there is no fraction.
                in_target->intval.day_second.fraction = 0;
                return;
            }

            // Get the fractional part of the second, and adjust it to move the accepted fractional part
            // into the whole digits.
            // Create a copy since division will be done.
            TDWExactNumericType tempNumeric(*in_source);

            if (!tempNumeric.IsPositive())
            {
                // The division routine only works correctly when the value is positive.
                tempNumeric.Negate();
            }

            assert(0 <= in_targetPrecision);

            bool fracTrunc = false;
            outOfRange = false;
            in_target->intval.day_second.fraction =
                tempNumeric.GetFraction(fracTrunc, outOfRange, in_targetPrecision);
            assert(!outOfRange);

            // Check if there will be fractional truncation.
            if (fracTrunc)
            {
                in_listener.Post(
                    ConversionResult::MAKE_FRACTIONAL_TRUNCATION(
                        tempNumeric.IsPositive() ?
                            CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN :
                            CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
        }
        else
        {
            CheckFractTruncation<TDWExactNumericType>(*in_source, in_listener);
        }
    }

    /// @brief Convert the C numeric value to a SQL second interval type.
    ///
    /// @param in_source            Source data buffer (NOT OWN).
    /// @param in_target            Target data buffer (NOT OWN).
    /// @param io_targetLength      In input, capacity. In output, target length before possible truncation.
    /// @param in_targetPrecision   Precision of the target.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertCNumToSqlSecondInterval(
        const SourceT* in_source,
        TDWSecondInterval* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(TDWSecondInterval));
        
        // Check to ensure the type won't truncate data.
        TDWExactNumericType sourceNumeric(*in_source);
        if (in_targetPrecision < sourceNumeric.GetPrecision())
        {
            // Truncation of a whole digit will occur.
            if (*in_source < 0)
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
            return;
        }

        if (TDW_INTERVAL_MAX_FIELD_VALUE < *in_source)
        {
            // The field is above what is acceptable for the leading field.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            return;
        }

        // Set the sign and type of the interval.
        in_target->IsNegative = (0 > *in_source);
        if (in_target->IsNegative)
        {
            in_target->Second = static_cast<simba_uint32>(-1 * *in_source);
        }
        else
        {
            in_target->Second = static_cast<simba_uint32>(*in_source);
        }
    }

    /// @brief Convert the C numeric value to a SQL second interval type.
    ///
    /// @param in_source            Source data buffer (NOT OWN).
    /// @param in_sourcePrecision   Source precision.
    /// @param in_sourceScale       Source scale.
    /// @param in_target            Target data buffer (NOT OWN).
    /// @param io_targetLength      In input, capacity. In output, target length before possible truncation.
    /// @param in_targetPrecision   Precision of the target.
    /// @param in_targetFractionalPrecision
    ///                             Fractional precision of the target.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCNumToSqlSecondInterval(
        const SQL_NUMERIC_STRUCT* in_source,
        simba_int16 /*in_sourcePrecision*/,
        simba_int16 in_sourceScale,
        TDWSecondInterval* in_target,
        simba_signed_native& io_targetLength,
        simba_unsigned_native in_targetPrecision,
        simba_int16 in_targetFractionalPrecision,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(TDWSecondInterval));

        TDWExactNumericType sourceNumeric(*in_source, in_sourceScale);

        // Set the sign.
        in_target->IsNegative = !sourceNumeric.IsPositive();
        if (in_target->IsNegative)
        {
            sourceNumeric.Negate();
        }

        // Check to ensure the type won't truncate data.
        bool outOfRange = false;
        simba_uint32 sourceInteger = abs(sourceNumeric.GetInt32(outOfRange));
        if (outOfRange ||
            (TDW_INTERVAL_MAX_FIELD_VALUE < sourceInteger) ||
            (in_targetPrecision < NumberConverter::GetNumberOfDigits(sourceInteger)))
        {
            // Truncation of a whole digit will occur.
            if (sourceNumeric.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            return;
        }

        in_target->Second = sourceInteger;

        // Check for fractional truncation, or if the fractions should be set for seconds.
        assert(0 <= in_targetFractionalPrecision);

        if (sourceNumeric.GetScale() <= 0)
        {
            // A positive scale means there is no fraction.
            in_target->Fraction = 0;
            return;
        }

        // Get the fractional part of the second, and adjust it to move the accepted fractional part
        // into the whole digits.
        // Create a copy since division will be done.
        TDWExactNumericType tempNumeric(*in_source, in_sourceScale);

        if (!tempNumeric.IsPositive())
        {
            // The division routine only works correctly when the value is positive.
            tempNumeric.Negate();
        }

        // Extract the fractional part and assign it to the target.
        in_target->Fraction = 0;

        bool fracTrunc = false;
        in_target->Fraction = tempNumeric.GetFraction(fracTrunc, outOfRange, in_targetFractionalPrecision);

        assert(!outOfRange);

        // Check if there will be fractional truncation.
        if (tempNumeric.IsPositive() && fracTrunc)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
        else if (fracTrunc)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
        }
    }

    /// @brief Convert the C numeric value to a SQL single field interval type.
    ///
    /// @param in_source            Source data buffer (NOT OWN).
    /// @param in_target            Target data buffer (NOT OWN).
    /// @param io_targetLength      In input, capacity. In output, target length before possible truncation.
    /// @param in_targetPrecision   Precision of the target.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCNumToSqlSingleFieldInterval(
        TDWExactNumericType in_source,
        TDWSingleFieldInterval* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(TDWSingleFieldInterval));

        // Set the sign.
        in_target->IsNegative = !in_source.IsPositive();
        if (in_target->IsNegative)
        {
            in_source.Negate();
        }

        // Check to ensure the type won't truncate data.
        bool outOfRange = false;
        simba_uint32 sourceInteger = abs(in_source.GetInt32(outOfRange));
        if (outOfRange ||
            (TDW_INTERVAL_MAX_FIELD_VALUE < sourceInteger) ||
            (in_targetPrecision < in_source.GetPrecision()))
        {
            // Truncation of a whole digit will occur.
            if (in_source.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            return;
        }

        in_target->Value = sourceInteger;

        // Check for fractional truncation.
        if (in_source.HasFraction())
        {
            // The fractional component was truncated.
            if (in_source.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP));
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void SetValue<simba_int8>(
        simba_int8 in_source,
        SQLUINTEGER& io_target,
        IConversionListener& in_listener)
    {
        // The minimum value is different then the negative of the maximum value, so simba_abs can't
        // be used here.
        if (0 > in_source)
        {
            io_target = -static_cast<simba_int16>(in_source);
        }
        else
        {
            io_target = in_source;
        }

        if (TDW_INTERVAL_MAX_FIELD_VALUE < io_target)
        {
            // The field is above what is acceptable for the leading field.
            if (in_source < 0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void SetValue<simba_int16>(
        simba_int16 in_source,
        SQLUINTEGER& io_target,
        IConversionListener& in_listener)
    {
        io_target = simba_abs(in_source);

        if (TDW_INTERVAL_MAX_FIELD_VALUE < io_target)
        {
            // The field is above what is acceptable for the leading field.
            if (in_source < 0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void SetValue<simba_int32>(
        simba_int32 in_source,
        SQLUINTEGER& io_target,
        IConversionListener& in_listener)
    {
        io_target = simba_abs(in_source);

        if (TDW_INTERVAL_MAX_FIELD_VALUE < io_target)
        {
            // The field is above what is acceptable for the leading field.
            if (in_source < 0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline void SetValue<simba_int64>(
        simba_int64 in_source,
        SQLUINTEGER& io_target,
        IConversionListener& in_listener)
    {
        in_source = simba_abs(in_source);

        if (TDW_INTERVAL_MAX_FIELD_VALUE < io_target)
        {
            // The field is above what is acceptable for the leading field.
            if (in_source < 0)
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(
                    ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
        }

        io_target = static_cast<SQLUINTEGER> (in_source);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <typename SourceType>
    inline void ConvertCIntegerToSqlExactNumeric(
        SourceType in_source, 
        TDWExactNumericType& in_target, 
        simba_int16 in_targetPrecision, 
        IConversionListener& in_listener)
    {
        // Assign the value. Then verify if the precision of the converted value fit the provided precision.
        in_target = in_source;
        if (in_target.GetPrecision() > in_targetPrecision)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
    }

    SIMBA_DISABLE_MSVC_WARNING_END(); // 4127
}
}
}
#endif
