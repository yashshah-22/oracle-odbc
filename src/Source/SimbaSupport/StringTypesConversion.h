// =================================================================================================
///  @file StringTypesConversion.h
///
///  Implementation of the Class StringTypesConversion.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_STRINGTYPESCONVERSION_H_
#define _SIMBA_SUPPORT_STRINGTYPESCONVERSION_H_

#include "IConversionListener.h"
#include "SingleRowConversionListener.h"
#include "ConversionFunctors/CvtLength.h"
#include "TypeDefines.h"
#include "EncodingInfo.h"
#include "AutoArrayPtr.h"
#include "IWStringConverter.h"
#include "IWStreamConverter.h"
#include "ConversionUtilities.h"
#include "NumericTypesConversion.h"
#include "TDWTimestamp.h"
#include "CRTFunctionSafe.h"
#include "SupportException.h"

#include <algorithm>
#include <functional>

namespace Simba
{
namespace Support
{
    extern const simba_double32 s_notANumber32;
    extern const simba_double64 s_notANumber64;
namespace StringTypesConversion
{ 
#if (1 == PLATFORM_IS_LITTLE_ENDIAN)
    static const simba_uint8 s_posInfinity64[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x7F };
    static const simba_uint8 s_negInfinity64[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0xFF };
    static const simba_uint8 s_posInfinity32[] = { 0x00, 0x00, 0x80, 0x7F };
    static const simba_uint8 s_negInfinity32[] = { 0x00, 0x00, 0x80, 0xFF };
#else
    static const simba_uint8 s_posInfinity64[] = { 0x7F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    static const simba_uint8 s_negInfinity64[] = { 0xFF, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    static const simba_uint8 s_posInfinity32[] = { 0x7F, 0x80, 0x00, 0x00 };
    static const simba_uint8 s_negInfinity32[] = { 0xFF, 0x80, 0x00, 0x00 };
#endif

    inline bool IsDouble32InRange(simba_double64& out_value)
    {
        // The Windows include files defines the max/min macros that are then wrongly used to
        // replace the declaration of the max/min function from
        // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
        // taking two parameters. The max/min macro are undefined here to avoid this clash.
#undef max
#undef min

        // Flush denormalized results to zero, following SQL Server's behaviour.
        if ((out_value < std::numeric_limits<simba_double32>::min()) &&
            (out_value > -std::numeric_limits<simba_double32>::min()))
        {
            out_value = 0.0f;
            return true;
        }

        return (fabs(out_value) <= std::numeric_limits<simba_double32>::max());
    }

    inline bool IsDouble64InRange(simba_double64& out_value)
    {
#undef min
        // Flush denormalized results to zero, following SQL Server's behaviour.
        if ((out_value < std::numeric_limits<simba_double64>::min()) &&
            (out_value > -std::numeric_limits<simba_double64>::min()))
        {
            out_value = 0.0;
            return true;
        }

        // Check for overflow.
        return ((out_value != std::numeric_limits<simba_double64>::infinity()) &&
            (out_value != -std::numeric_limits<simba_double64>::infinity()));
    }

    /// @brief Template for a helper function converting character strings to an integer type.
    ///
    /// @param in_strValue      Characters string (NOT OWN).
    /// @param in_length        Length of the input string.
    /// @param in_isCConversion Is it a conversion to a C type (triggers a string truncation
    ///                         error if set and the ).
    /// @param out_value        Output value (variable of type T).
    ///
    /// @param in_listener      Listener on which to post conversion results.
    template<typename T>
    inline void StringToInteger(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        T& out_value,
        IConversionListener& in_listener)
    {
        assert(in_strValue);

        // Skip any leading spaces.
        simba_size_t i = 0;
        for (; (i < in_length) && (' ' == in_strValue[i]); ++i)
        {
            ; // Do nothing.
        }

        if (i == in_length)
        {
            // There were no digits to convert.
            in_listener.Post(
                ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Strip any trailing spaces.
        simba_size_t length = in_length - 1;
        for (; (length > i) && (' ' == in_strValue[length]); --length)
        {
            ; // Do nothing.
        }

        // Add back the trailing character.
        ++length;

        // Check for INFINITY, -INFINITY, NaN.
        if ((2 < length) && (0 == simba_strnicmp(in_strValue + i, POS_INF_STR.c_str(), length)))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if ((3 < length) && (0 == simba_strnicmp(in_strValue + i, NEG_INF_STR.c_str(), length)))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }
        else if ((3 == length) && (0 == simba_strnicmp(in_strValue + i, NAN_STR.c_str(), length)))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        TDWExactNumericType numeric(in_strValue + i, length - i, false);

        if (!numeric.IsValid())
        {
            // The value wasn't a valid numeric literal.
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Get the actual value from the numeric.
        if ((!NumericTypesConversion::CheckAndGetOutputValue(numeric, in_listener, out_value)) || (0 >= numeric.GetScale()))
        {
            // An error occurred, or no fractional truncation was possible.
            return;
        }

        // Fractional string truncation occurred.
        if ((numeric.HasFraction()) && (in_isCConversion))
        {
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
            return;
        }

        NumericTypesConversion::CheckFractTruncation<T>(numeric, in_listener);

    }

    /// @brief Template for a helper function converting character strings to an integer type.
    ///        Legacy interface.
    ///
    /// @param in_strValue      Characters string (NOT OWN).
    /// @param in_length        Length of the input string.
    /// @param in_isCConversion Is it a conversion to a C type (triggers a string truncation
    ///                         error if set and the ).
    /// @param out_value        Output value (variable of type T).
    ///
    /// @return Conversion result object (NOT OWN).
    template<typename T>
    inline ConversionResult* StringToInteger(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        T& out_value)
    {

        SingleRowConversionListener listener;

        StringToInteger(
            in_strValue,
            in_length,
            in_isCConversion,
            out_value,
            listener);

        return listener.Detach();
    }

    /// @brief Template for a helper function converting character strings to an integer type.
    ///
    /// @param in_source        Characters string (NOT OWN).
    /// @param in_sourceLength  Length of the input string.
    /// @param in_target        Pointer to an integer type. Should match template parameter
    ///                         type TargetT.
    /// @param io_targetLength  In input, the capacity of the target buffer. As output the size
    ///                         of type TargetT.
    ///
    /// @param in_listener      Listener on which to post conversion results.
    template <typename TargetT>
    inline void ConvertCharToCNum(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        TargetT unused;
        TargetT& target = in_target ? *static_cast<TargetT*>(in_target) : unused;

        StringToInteger(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            false,
            target,
            in_listener);
    }

    /// @brief Template for a helper function converting character strings to an integer type.
    ///
    /// @param in_source        Characters string (NOT OWN).
    /// @param in_sourceLength  Length of the input string.
    /// @param in_target        Pointer to an integer type. Should match template parameter
    ///                         type TargetT.
    /// @param io_targetLength  In input, the capacity of the target buffer. As output the size
    ///                         of type TargetT.
    ///
    /// @param in_listener      Listener on which to post conversion results.
    template <typename TargetT>
    inline void ConvertCharToSqlNum(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        TargetT unused;
        TargetT& target = in_target ? *static_cast<TargetT*>(in_target) : unused;

        StringToInteger(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            true,
            target,
            in_listener);
    }

    /// @brief A function that will convert CHAR strings to date types.
    ///
    /// This function will accept an optional '-' for negatives.
    ///
    /// @param in_strValue      The string value to convert. (NOT OWN)
    /// @param in_length        The number of characters in in_strValue.
    /// @param in_isCConversion True if a C->SQL conversion; false otherwise.
    /// @param out_year         The resulting converted year.
    /// @param out_month        The resulting converted month.
    /// @param out_day          The resulting converted day.
    ///
    /// @param in_listener      Listener on which to post conversion results.
    inline void StringToDate(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        simba_int16& out_year,
        simba_uint16& out_month,
        simba_uint16& out_day,
        IConversionListener& in_listener)
    {
        assert(in_strValue);

        // Skip any leading spaces.
        simba_size_t i = 0;
        for (; (i < in_length) && (' ' == in_strValue[i]); ++i)
        {
            ; // Do nothing.
        }

        if (i == in_length)
        {
            // There were no digits to convert.
            if (in_isCConversion)
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }

            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        // Strip any trailing spaces.
        simba_size_t length = in_length - 1;
        for (; (length > i) && (' ' == in_strValue[length]); --length)
        {
            ; // Do nothing.
        }

        // Add back the trailing character.
        ++length;

        // Check if dealing with an ODBC date/timestamp literal escape sequence.
        if ('{' == in_strValue[0])
        {
            if ((15 < length) &&
                (0 == strncmp("{d '", in_strValue, 4)) &&
                (0 == strncmp("'}", in_strValue + length - 2, 2)))
            {
                // Strip the leading "{d '" and the trailing "'}".
                length -= 6;
                in_strValue += 4;
            }
            else if ((25 < length) &&
                (0 == strncmp("{ts '", in_strValue, 5)) &&
                (0 == strncmp("'}", in_strValue + length - 2, 2)))
            {
                // Strip the leading "{ts '" and the trailing "'}".
                length -= 7;
                in_strValue += 5;
            }
            else
            {
                if (in_isCConversion)
                {
                    in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                    return;
                }

                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }
        }

        // Convert from string to timestamp.
        TDWTimestamp timestamp(in_strValue + i, length, false);

        if (!timestamp.IsValid())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Since it's a valid timestamp, check to see if it's missing the date portion.
        const size_t dateSeparatorOffset(i + ((0 > timestamp.Year) ? 5 : 4));
        if ((dateSeparatorOffset >= in_length) || (TDW_DATE_SEPARATOR != in_strValue[dateSeparatorOffset]))
        {
            // There was no date portion, it's only an ODBC-time-literal, and thus is invalid.
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Assign the date section.
        out_year = timestamp.Year;
        out_month = timestamp.Month;
        out_day = timestamp.Day;

        // Determine if there was any truncation.
        if ((0 != timestamp.Hour) ||
            (0 != timestamp.Minute) ||
            (0 != timestamp.Second) ||
            (0 != timestamp.Fraction))
        {
            if (in_isCConversion)
            {
                in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
                return;
            }

            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            return;
        }
    }

    /// @brief A wrapping function for legacy interface that will convert CHAR strings to date
    ///        types.
    ///
    /// @param in_strValue      The string value to convert. (NOT OWN)
    /// @param in_length        The number of characters in in_strValue.
    /// @param in_isCConversion True if a C->SQL conversion; false otherwise.
    /// @param out_year         The resulting converted year.
    /// @param out_month        The resulting converted month.
    /// @param out_day          The resulting converted day.
    ///
    /// @return The result of the conversion; NULL if successful. (NOT OWN)
    inline ConversionResult* StringToDate(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        simba_int16& out_year,
        simba_uint16& out_month,
        simba_uint16& out_day)
    {
        SingleRowConversionListener listener;

        StringToDate(
            in_strValue,
            in_length,
            in_isCConversion,
            out_year,
            out_month,
            out_day,
            listener);

        return listener.Detach();
    }

    /// @brief A function that will convert strings to exact numeric types.
    ///
    /// @param in_strValue              The string value to convert. (NOT OWN)
    /// @param in_length                The number of characters in in_strValue.
    /// @param out_numeric              The resulting converted numeric.
    /// @param in_listener              Object that will hold warnings or errors.
    /// @param out_startPtr             On success, will be set to the beginning of the string to convert (whitespace removed)
    /// @param out_endPtr               On success, will be set to the end of the string to convert (whitespace removed)
    ///
    /// @return The result of the conversion; true if successful.
    inline bool DoConvertCharToSqlExactNumeric(
        const simba_char* in_strValue,
        simba_size_t in_length,
        TDWExactNumericType& out_numeric,
        IConversionListener& in_listener,
        const simba_char*& out_startPtr,
        const simba_char*& out_endPtr)
    {
        // Define pointers to the first and the last character of the string.
        assert(0 <= in_length);
        const simba_char* startPtr = in_strValue;
        const simba_char* endPtr = in_strValue + in_length - 1;

        // Ignore all the leading spaces. There is no character to convert if there is only spaces in the string.
        for (; startPtr <= endPtr && ' ' == *startPtr; ++startPtr);
        if (startPtr > endPtr)
        {
            // There were no digits to convert.
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return false;
        }

        // Ignore all the trailing spaces. From removing the leading space, we know that the string does not
        // contain only spaces. The pointers CANNOT cross each other.
        for (; startPtr <= endPtr && ' ' == *endPtr; --endPtr);
        assert(startPtr <= endPtr);

        // Compute the number of characters to convert.
        const simba_unsigned_native length = endPtr - startPtr + 1;

        // Check for INFINITY, -INFINITY, NaN.
        if ((2 < length) && (0 == simba_strnicmp(startPtr, POS_INF_STR.c_str(), length)))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return false;
        }
        else if ((3 < length) && (0 == simba_strnicmp(startPtr, NEG_INF_STR.c_str(), length)))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return false;
        }
        else if ((3 == length) && (0 == simba_strnicmp(startPtr, NAN_STR.c_str(), length)))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return false;
        }

        // Convert from string to exact numeric.
        try
        {
            out_numeric.Set(startPtr, length, true);
        }
        catch (...)
        {
            if (out_numeric.IsValid())
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }

            return false;
        }

        out_startPtr = startPtr;
        out_endPtr = endPtr;

        // Everything went well.
        return true;
    }

    /// @brief A function that will convert SQL_C_CHAR string to exact numeric types.
    ///
    /// @param in_strValue              The string value to convert. (NOT OWN)
    /// @param in_length                The number of characters in in_strValue.
    /// @param in_precision             The precision of the target column/parameter.
    /// @param in_scale                 The scale of the target column/parameter.
    /// @param out_numeric              The resulting converted numeric.
    /// @param in_listener              Object that will hold warnings or errors.
    ///
    /// @return The result of the conversion; true if successful.
    template <TDWType SqlType>
    inline bool ConvertCCharToSqlExactNumeric(
        const simba_char* in_strValue,
        simba_size_t in_length,
        simba_int16 in_precision,
        simba_int16 in_scale,
        TDWExactNumericType& out_numeric,
        IConversionListener& in_listener);
    
    /// @brief TDW_SQL_NUMERIC specialization of ConvertCCharToSqlExactNumeric
    template<>
    inline bool ConvertCCharToSqlExactNumeric<TDW_SQL_NUMERIC>(
        const simba_char* in_strValue,
        simba_size_t in_length,
        simba_int16 in_precision,
        simba_int16 in_scale,
        TDWExactNumericType& out_numeric,
        IConversionListener& in_listener)
    {
        const simba_char* unused;
        if (!DoConvertCharToSqlExactNumeric(in_strValue, in_length, out_numeric, in_listener, unused, unused))
        {
            return false;
        }

        bool truncation(false);
        try
        {
            out_numeric.Adjust(in_precision, in_scale, &truncation);
        }
        catch (SupportException&)
        {
            truncation = true;
        }

        if (truncation)
        {
            // Fractional/whole truncation not allowed in C -> SQL conversions.
            if (out_numeric.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            }

            return false;
        }

        return !truncation;
    }

    /// @brief TDW_SQL_DECIMAL specialization of ConvertCCharToSqlExactNumeric
    template<>
    inline bool ConvertCCharToSqlExactNumeric<TDW_SQL_DECIMAL>(
        const simba_char* in_strValue,
        simba_size_t in_length,
        simba_int16 in_precision,
        simba_int16 in_scale,
        TDWExactNumericType& out_numeric,
        IConversionListener& in_listener)
    {
        UNUSED(in_precision);
        const simba_char* unused;
        if (!DoConvertCharToSqlExactNumeric(in_strValue, in_length, out_numeric, in_listener, unused, unused))
        {
            return false;
        }

        bool truncation(false);
        if (out_numeric.GetScale() != in_scale)
        {
            try
            {
                truncation = out_numeric.SetScale(in_scale);
            }
            catch (SupportException&)
            {
                truncation = true;
            }
        }

        if (truncation)
        {
            // Fractional/whole truncation not allowed in C -> SQL conversions.
            if (out_numeric.IsPositive())
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            }

            return false;
        }

        return !truncation;
    }

    /// @brief A function that will convert strings to exact numeric types.
    ///
    /// @param in_strValue              The string value to convert. (NOT OWN)
    /// @param in_length                The number of characters in in_strValue.
    /// @param out_numeric              The resulting converted numeric.
    /// @param out_precision            The precision of the converted numeric.
    /// @param in_listener              Object that will hold warnings or errors.
    ///
    /// @return The result of the conversion; true if successful.
    inline bool ConvertCharToSqlExactNumeric(
        const simba_char* in_strValue,
        simba_size_t in_length,
        TDWExactNumericType& out_numeric,
        simba_int16& out_precision,
        IConversionListener& in_listener)
    {
        const simba_char* startPtr;
        const simba_char* endPtr;
        if (!DoConvertCharToSqlExactNumeric(in_strValue, in_length, out_numeric, in_listener, startPtr, endPtr))
        {
            return false;
        }

        // Determine the precision of the converted value.
        // MAINTENANCE NOTE (TGA):
        // I have tried to use the GetPrecision() function of the TDWExactNumeric class to get the precision. 
        // However it seems to make various tests fail. I therefore went back to the old code that computes the 
        // precision based on the digits before a possible exponent indicator (E or e). This would return 
        // a precision of 10 for the string "3.402823466e+38" instead of 39 for the TDWExactNumeric class.
        // This seems to be what other parts of the SDK expects.
        out_precision = 0;
        for (; startPtr <= endPtr ; ++startPtr)
        {
            if (NumberConverter::IsDigit(*startPtr))
            {
                ++out_precision;
            }
            else if (('.' != *startPtr) &&
                ('+' != *startPtr) &&
                ('-' != *startPtr))
            {
                // Ignore leading signs, and the decimal. If it's any other character, then stop.
                break;
            }
        }

        // Everything went well.
        return true;
    }

    /// @brief Wrapping legacy interface for a function that will convert strings to exact 
    ///        numeric types.
    /// 
    /// @param in_strValue              The string value to convert. (NOT OWN)
    /// @param in_length                The number of characters in in_strValue.
    /// @param out_numeric              The resulting converted numeric.
    /// @param out_precision            The precision of the converted numeric
    ///
    /// @return Result of the conversion in case of error or NULL if successful.
    inline ConversionResult* ConvertCharToSqlExactNumeric(
        const simba_char* in_strValue,
        simba_size_t in_length,
        TDWExactNumericType& out_numeric,
        simba_int16& out_precision)
    {
        SingleRowConversionListener listener;

        ConvertCharToSqlExactNumeric(
            in_strValue,
            in_length,
            out_numeric,
            out_precision,
            listener);

        return listener.Detach();
    }

    /// @brief A function that will convert strings to time types.
    ///
    /// @param in_strValue      The string value to convert. (NOT OWN)
    /// @param in_length        The number of characters in in_strValue.
    /// @param in_isCConversion True if a C->SQL conversion; false otherwise.
    /// @param in_precision     The seconds precision.
    /// @param out_hour         The resulting converted hour.
    /// @param out_minute       The resulting converted minute.
    /// @param out_second       The resulting converted second.
    /// @param out_fraction     The resulting converted fractional seconds.
    /// @param in_listener      Object that will hold warnings or errors.
    inline void StringToTime(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        simba_int16 in_precision,
        simba_uint16& out_hour,
        simba_uint16& out_minute,
        simba_uint16& out_second,
        simba_uint32& out_fraction,
        IConversionListener& in_listener)
    {
        assert(in_strValue);

        // Skip any leading spaces.
        while ((in_length > 0) && (' ' == in_strValue[0]))
        {
            --in_length;
            ++in_strValue;
        }

        if (0 == in_length)
        {
            // There were no digits to convert.
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Strip any trailing spaces.
        while ((1 < in_length) && (' ' == in_strValue[in_length - 1]))
        {
            --in_length;
        }

        // Check if dealing with an ODBC time/timestamp literal escape sequence.
        if ('{' == in_strValue[0])
        {
            if ((13 < in_length) &&
                (0 == strncmp("{t '", in_strValue, 4)) &&
                (0 == strncmp("'}", in_strValue + in_length - 2, 2)))
            {
                // Strip the leading "{t '" and the trailing "'}".
                in_length -= 6;
                in_strValue += 4;
            }
            else if ((25 < in_length) &&
                (0 == strncmp("{ts '", in_strValue, 5)) &&
                (0 == strncmp("'}", in_strValue + in_length - 2, 2)))
            {
                // Strip the leading "{ts '" and the trailing "'}".
                in_length -= 7;
                in_strValue += 5;
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        // Convert from string to timestamp.
        TDWTimestamp timestamp(in_strValue, in_length, false);

        if (!timestamp.IsValid())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Since it's a valid timestamp, check to see if it's missing the time portion.
        // If it's a date literal the time will be 0 and there will be no ':'.
        if ((0 == timestamp.Hour) &&
            (0 == timestamp.Minute) &&
            (0 == timestamp.Second))
        {
            const simba_char* strEnd = in_strValue + in_length;
            if (strEnd == std::find(in_strValue, strEnd, ':'))
            {
                // This is a date literal.
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        // Ignore the date portion, and assign the time section.
        out_hour = timestamp.Hour;
        out_minute = timestamp.Minute;
        out_second = timestamp.Second;
        out_fraction = timestamp.Fraction;

        // Check if there's fractional truncation. Find the index of the fractional position.
        simba_size_t fractionalIndex;
        for (fractionalIndex = in_length - 1; fractionalIndex > 0; --fractionalIndex)
        {
            if (TDW_TS_FRACTIONAL_SEPARATOR == in_strValue[fractionalIndex])
            {
                break;
            }
        }

        simba_int16 numFractionDigits =
            (0 == fractionalIndex) ? 0 : static_cast<simba_int16>(in_length - fractionalIndex - 1);

        if (numFractionDigits > in_precision)
        {
            simba_uint32 truncation = out_fraction
                % static_cast<simba_uint32>(simba_pow10(TDW_TIME_MAX_FRACTION_PRECISION - in_precision));

            if (0 != truncation)
            {
                if (in_isCConversion)
                {
                    in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
                    return;
                }

                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }

            // Truncate the fraction.
            out_fraction -= truncation;
        }
    }

    /// @brief Legacy interface for a function that will convert strings to time types.
    ///
    /// @param in_strValue      The string value to convert. (NOT OWN)
    /// @param in_length        The number of characters in in_strValue.
    /// @param in_isCConversion True if a C->SQL conversion; false otherwise.
    /// @param in_precision     The seconds precision.
    /// @param out_hour         The resulting converted hour.
    /// @param out_minute       The resulting converted minute.
    /// @param out_second       The resulting converted second.
    /// @param out_fraction     The resulting converted fractional seconds.
    ///
    /// @return Conversion result object (NOT OWN).
    inline ConversionResult* StringToTime(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        simba_int16 in_precision,
        simba_uint16& out_hour,
        simba_uint16& out_minute,
        simba_uint16& out_second,
        simba_uint32& out_fraction)
    {

        SingleRowConversionListener listener;

        StringToTime(
            in_strValue,
            in_length,
            in_isCConversion,
            in_precision,
            out_hour,
            out_minute,
            out_second,
            out_fraction,
            listener);

        return listener.Detach();
    }

    /// @brief A function that will convert strings to timestamp types.
    ///
    /// This function will accept an optional '-' for negatives.
    ///
    /// @param in_strValue      The string value to convert. (NOT OWN)
    /// @param in_length        The number of characters in in_strValue.
    /// @param in_isCConversion True if a C->SQL conversion; false otherwise.
    /// @param in_precision     The seconds precision.
    /// @param out_timestamp    The resulting converted timestamp. (NOT OWN)
    /// @param in_listener      Object that will hold warnings or errors.
    inline void StringToTimestamp(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        simba_int16 in_precision,
        TDWTimestamp* out_timestamp,
        IConversionListener& in_listener)
    {
        assert(in_strValue);
        assert(out_timestamp);

        // Skip any leading spaces.
        simba_size_t i = 0;
        for (; (i < in_length) && (' ' == in_strValue[i]); ++i)
        {
            ; // Do nothing.
        }

        if (i == in_length)
        {
            // There were no digits to convert.
            if (in_isCConversion)
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }

            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        // Strip any trailing spaces.
        simba_size_t length = in_length - 1;
        for (; (length > i) && (' ' == in_strValue[length]); --length)
        {
            ; // Do nothing.
        }

        // Add back the trailing character.
        ++length;

        // Check if dealing with an ODBC timestamp literal escape sequence.
        if (('{' == in_strValue[0]) &&
            (25 < length))
        {
            if ((0 != strncmp("{ts '", in_strValue, 5)) ||
                (0 != strncmp("'}", in_strValue + length - 2, 2)))
            {
                if (in_isCConversion)
                {
                    in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                    return;
                }

                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            // Strip the leading "{ts '" and the trailing "'}".
            length -= 7;
            in_strValue += 5;
        }

        // Convert from string to timestamp.
        *out_timestamp = TDWTimestamp(in_strValue + i, length - i, false);

        if (!out_timestamp->IsValid())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        if (0 == out_timestamp->Fraction)
        {
            return;
        }

        // Check if there's fractional truncation. Find the index of the fractional position.
        simba_size_t fractionalIndex;
        for (fractionalIndex = length - 1; fractionalIndex > 0; --fractionalIndex)
        {
            if (TDW_TS_FRACTIONAL_SEPARATOR == in_strValue[fractionalIndex])
            {
                break;
            }
        }

        simba_int16 numFractionDigits =
            (0 == fractionalIndex) ? 0 : static_cast<simba_int16>(length - fractionalIndex - 1);

        if (numFractionDigits > in_precision)
        {
            simba_uint32 truncation = out_timestamp->Fraction
                % static_cast<simba_uint32>(simba_pow10(TDW_TS_MAX_FRACTION_PRECISION - in_precision));

            if (0 != truncation)
            {
                if (in_isCConversion)
                {
                    in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
                    return;
                }

                in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
            }

            // Truncate the fraction.
            out_timestamp->Fraction -= truncation;
        }
    }

    /// @brief Legacy interface for a function that will convert strings to timestamp types.
    ///
    /// This function will accept an optional '-' for negatives.
    ///
    /// @param in_strValue      The string value to convert. (NOT OWN)
    /// @param in_length        The number of characters in in_strValue.
    /// @param in_isCConversion True if a C->SQL conversion; false otherwise.
    /// @param in_precision     The seconds precision.
    /// @param out_timestamp    The resulting converted timestamp. (NOT OWN)
    ///
    /// @return The result of the conversion; NULL if successful. (NOT OWN)
    inline ConversionResult* StringToTimestamp(
        const simba_char* in_strValue,
        simba_size_t in_length,
        bool in_isCConversion,
        simba_int16 in_precision,
        TDWTimestamp* out_timestamp)
    {

        SingleRowConversionListener listener;

        StringToTimestamp(
            in_strValue,
            in_length,
            in_isCConversion,
            in_precision,
            out_timestamp,
            listener);

        return listener.Detach();
    }

    /// @brief Convert a character to a bit type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param out_bit              The bit result of the conversion.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToBit(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        simba_byte& out_bit,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Skip any leading spaces.
        simba_signed_native begin = 0;
        while ((begin < in_sourceLength) && (' ' == in_source[begin]))
        {
            ++begin;
        }

        if (begin == in_sourceLength)
        {
            // There were no digits to convert.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        // Strip any trailing spaces.
        simba_signed_native end = in_sourceLength - 1;
        while ((end > begin) && (' ' == in_source[end]))
        {
            --end;
        }

        // Add back 1 to the length (we subtracted one from the length above for the sake of
        // indexing in_source.
        ++end;

        // Short-circuit the more expensive case of a long value if the value is already in a
        // good format.
        if (1 == end)
        {
            if ('0' == in_source[begin])
            {
                out_bit = 0;
                return;
            }
            else if ('1' == in_source[begin])
            {
                out_bit = 1;
                return;
            }
        }

        // Check for INFINITY, -INFINITY, NaN.
        if (((2 < end) && (0 == simba_strnicmp(in_source + begin, POS_INF_STR.c_str(), end))) ||
            ((3 < end) && (0 == simba_strnicmp(in_source + begin, NEG_INF_STR.c_str(), end))) ||
            ((3 == end) && (0 == simba_strnicmp(in_source + begin, NAN_STR.c_str(), end))))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        // Convert to exact numeric.
        TDWExactNumericType numeric(in_source + begin, end - begin, false);

        if (!numeric.IsValid())
        {
            // The value wasn't a valid numeric literal.
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        NumericTypesConversion::ConvertNumToBit(numeric, out_bit, in_listener);

    }

    /// @brief Convert a wide character string to a bit type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param out_bit              The bit result of the conversion.
    /// @param in_sourceEncoding    The encoding of the source string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToBit(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        simba_byte& out_bit,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener)
    {
        assert(in_source);

        AutoArrayPtr<simba_char> newSource =
            UnicodeStringTypesConversion::ConvertToChar(in_source, in_sourceLength, in_sourceEncoding);

        if (newSource.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }
        else
        {
            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertCharToBit(
                newSource.Get(),
                newSource.GetLength() - 1,
                out_bit,
                in_listener);
        }

    }

    /// @brief Convert a character to a date type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToSqlDate(
        const void* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWDate));

        TDWDate unused;
        TDWDate* target = in_target ? static_cast<TDWDate*>(in_target) : &unused;

        StringToDate(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            true,
            target->Year,
            target->Month,
            target->Day,
            in_listener);
    }

    /// @brief Convert a character to a date type.
    ///
    /// @param in_source            Source buffer.
    /// @param io_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToDate(
        const void* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_DATE_STRUCT));

        SQL_DATE_STRUCT unused;
        SQL_DATE_STRUCT* target = in_target ? static_cast<SQL_DATE_STRUCT*>(in_target) : &unused;

        StringToDate(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            false,
            target->year,
            target->month,
            target->day,
            in_listener);
    }

    /// @brief Convert a wide character string to a date type.
    ///
    /// @param in_source            Source buffer.
    /// @param io_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToSqlDate(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWDate));
        TDWDate unused;
        TDWDate* target = in_target ? static_cast<TDWDate*>(in_target) : &unused;

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
        }
        else
        {
            // Subtract -1 from the source length to remove the NUL-terminator.
            StringToDate(
                buffer.Get(),
                buffer.GetLength() - 1,
                true,
                target->Year,
                target->Month,
                target->Day,
                in_listener);
        }
    }

    /// @brief Convert a wide character string to a date type.
    ///
    /// @param in_source            Source buffer.
    /// @param io_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToDate(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_DATE_STRUCT));
        SQL_DATE_STRUCT unused;
        SQL_DATE_STRUCT* target = in_target ? static_cast<SQL_DATE_STRUCT*>(in_target) : &unused;

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
        }
        else
        {
            // Subtract -1 from the source length to remove the NUL-terminator.
            StringToDate(
                buffer.Get(),
                buffer.GetLength() - 1,
                false,
                target->year,
                target->month,
                target->day,
                in_listener);
        }
    }

    /// @brief Convert a character to a GUID type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param io_target            The GUID result of the conversion.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToSqlGuid(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        TDWGuid* io_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Skip any leading spaces.
        simba_signed_native begin = 0;
        while ((begin < in_sourceLength) && (' ' == in_source[begin]))
        {
            ++begin;
        }

        if (begin == in_sourceLength)
        {
            // There were no digits to convert.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        // Strip any trailing spaces.
        simba_signed_native end = in_sourceLength - 1;
        while ((end > begin) && (' ' == in_source[end]))
        {
            --end;
        }

        // Add back 1 to the length (we subtracted one from the length above for the sake of
        // indexing in_source.
        ++end;

        // Normalize
        const simba_char* str = in_source + begin;
        end -= begin;

        // Check if dealing with an ODBC date literal escape sequence.
        if (('{' == str[0]) && (44 < end))
        {
            if ((0 != strncmp("{guid '", str, 7)) ||
                (0 != strncmp("'}", str + end - 2, 2)))
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            // Strip the leading "{guid '" and the trailing "'}".
            end -= 9;
            str += 7;
        }

        io_target->Set(str, end, false);

        if (!io_target->IsValid)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TDWGuid));

    }

    /// @brief Convert a character to a GUID type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param io_target            The GUID result of the conversion.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToGuid(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        SQLGUID* io_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);
        TDWGuid out_guid;

        ConvertCharToSqlGuid(in_source, in_sourceLength, &out_guid, io_targetLength, in_listener);

        if (out_guid.IsValid)
        {
            io_target->Data1 = out_guid.Data1;
            io_target->Data2 = out_guid.Data2;
            io_target->Data3 = out_guid.Data3;
            simba_memcpy(io_target->Data4, sizeof(io_target->Data4), out_guid.Data4, TDW_GUID_NUM_DATA4_BYTES);
        }

        io_targetLength = CvtLength::MakeLength(sizeof(SQLGUID));

    }

    /// @brief Convert a wide character string to a GUID type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param io_target            The GUID result of the conversion.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToGuid(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        SQLGUID* io_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener)
    {
        assert(in_source);

        AutoArrayPtr<simba_char> newSource =
            UnicodeStringTypesConversion::ConvertToChar(in_source, in_sourceLength, in_sourceEncoding);

        if (newSource.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }
        else
        {
            ConvertCharToGuid(
                newSource.Get(),
                newSource.GetLength() - 1,
                io_target,
                io_targetLength,
                in_listener);
        }

    }

    /// @brief Convert a wide character string to a GUID type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param io_target            The GUID result of the conversion.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToSqlGuid(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        TDWGuid* io_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener)
    {
        assert(in_source);

        AutoArrayPtr<simba_char> newSource =
            UnicodeStringTypesConversion::ConvertToChar(in_source, in_sourceLength, in_sourceEncoding);

        if (newSource.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }
        else
        {
            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertCharToSqlGuid(
                newSource.Get(),
                newSource.GetLength() - 1,
                io_target,
                io_targetLength,
                in_listener);
        }

    }

    /// @brief Convert a character to a exact numeric type.
    ///
    /// @param in_source                Source buffer.
    /// @param in_sourceLength          Source buffer length.
    /// @param in_sourcePrecision       Source precision.
    /// @param in_target                Target buffer.
    /// @param in_targetPrecision       Target precision.
    /// @param in_targetScale           Target scale.
    /// @param in_listener              Object that will hold warnings or errors.
    inline void ConvertCharToExactNum(
        const simba_char* in_source,
        simba_uint32 in_sourceLength,
        simba_int16,
        SQL_NUMERIC_STRUCT* in_target,
        simba_int16 in_targetPrecision,
        simba_int16 in_targetScale,
        IConversionListener& in_listener)
    {
        assert(in_source);

        SQL_NUMERIC_STRUCT unused;
        SQL_NUMERIC_STRUCT* target = in_target ? static_cast<SQL_NUMERIC_STRUCT*>(in_target) : &unused;

        // Create a temporary SEN numeric to convert the string to.
        TDWExactNumericType tdwNumeric;
        simba_int16 precision = 0;

        bool result = ConvertCharToSqlExactNumeric(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            tdwNumeric,
            precision,
            in_listener);

        if (!result)
        {
            // An error occurred while converting to the SEN numeric.
            return;
        }

        // Convert to the C numeric.
        NumericTypesConversion::ConvertToExactNumeric(
            &tdwNumeric,
            target,
            in_targetPrecision,
            in_targetScale,
            in_listener);
    }

    /// @brief Convert a wide character string to a exact numeric type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_sourcePrecision   Source precision.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param in_targetPrecision   Target precision.
    /// @param in_targetScale       Target scale.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToExactNum(
        const void* in_source,
        simba_signed_native in_sourceLength,
        simba_int16,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_int16 in_targetPrecision,
        simba_int16 in_targetScale,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        SQL_NUMERIC_STRUCT unused;
        SQL_NUMERIC_STRUCT* target = in_target ? static_cast<SQL_NUMERIC_STRUCT*>(in_target) : &unused;

        // Create a temporary SEN numeric to convert the string to.
        TDWExactNumericType tdwNumeric;
        simba_int16 precision = 0;

        bool result = ConvertCharToSqlExactNumeric(
            buffer.Get(),
            buffer.GetLength() - 1,
            tdwNumeric,
            precision,
            in_listener);

        if (!result)
        {
            // An error occurred while converting to the SEN numeric.
            return;
        }

        // Convert to the C numeric.
        NumericTypesConversion::ConvertToExactNumeric(
            &tdwNumeric,
            target,
            in_targetPrecision,
            in_targetScale,
            in_listener);

    }

    /// @brief Convert a SQL_C_WCHAR string to a exact numeric type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_precision         The precision of the target column/parameter.
    /// @param in_scale             The scale of the target column/parameter.
    /// @param out_numeric          Target buffer.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    template <TDWType SqlType>
    inline void ConvertCWCharToSqlExactNumeric(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        simba_int16 in_precision,
        simba_int16 in_scale,
        TDWExactNumericType& out_numeric,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            in_source, in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        ConvertCCharToSqlExactNumeric<SqlType>(
            buffer.Get(),
            buffer.GetLength() - 1,
            in_precision,
            in_scale,
            out_numeric,
            in_listener);
    }

    /// @brief Convert a character to a time type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToSqlTime(
        const void* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_int16& in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTime));

        TDWTime unused;
        TDWTime* target = in_target ? static_cast<TDWTime*>(in_target) : &unused;

        // Convert to the SQL time.
        StringToTime(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            true,
            in_targetPrecision,
            target->Hour,
            target->Minute,
            target->Second,
            target->Fraction,
            in_listener);
    }

    /// @brief Convert a character to a time type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToTime(
        const void* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIME_STRUCT));

        SQL_TIME_STRUCT unused;
        SQL_TIME_STRUCT* target = in_target ? static_cast<SQL_TIME_STRUCT*>(in_target) : &unused;

        simba_uint32 unusedFraction;

        // Convert to the C time.
        StringToTime(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            false,
            0,
            target->hour,
            target->minute,
            target->second,
            unusedFraction,
            in_listener);
    }

    /// @brief Convert a wide character string to a time type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToSqlTime(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        const simba_int16& in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTime));

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
        }
        else
        {
            TDWTime unused;
            TDWTime* target = in_target ? static_cast<TDWTime*>(in_target) : &unused;

            // Convert to the SQL time.
            StringToTime(
                buffer.Get(),
                buffer.GetLength() - 1,
                true,
                in_targetPrecision,
                target->Hour,
                target->Minute,
                target->Second,
                target->Fraction,
                in_listener);
        }
    }

    /// @brief Convert a wide character string to a time type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToTime(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIME_STRUCT));

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
        }
        else
        {
            SQL_TIME_STRUCT unused;
            SQL_TIME_STRUCT* target = in_target ? static_cast<SQL_TIME_STRUCT*>(in_target) : &unused;

            simba_uint32 unusedFraction;

            // Convert to the C time.
            StringToTime(
                buffer.Get(),
                buffer.GetLength() - 1,
                false,
                0,
                target->hour,
                target->minute,
                target->second,
                unusedFraction,
                in_listener);
        }
    }

    /// @brief Convert a character to a timestamp type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToSqlTimestamp(
        const void* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTimestamp));

        TDWTimestamp unused;
        TDWTimestamp* target = in_target ? static_cast<TDWTimestamp*>(in_target) : &unused;

        // Convert to the C timestamp.
        StringToTimestamp(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            true,
            in_targetPrecision,
            target,
            in_listener);
    }

    /// @brief Convert a character to a timestamp type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharToTimestamp(
        const void* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIMESTAMP_STRUCT));

        SQL_TIMESTAMP_STRUCT unused;
        SQL_TIMESTAMP_STRUCT* target = in_target ? static_cast<SQL_TIMESTAMP_STRUCT*>(in_target) : &unused;

        // Convert to the C timestamp.
        StringToTimestamp(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            false,
            in_targetPrecision,
            reinterpret_cast<TDWTimestamp*>(target),
            in_listener);
    }

    /// @brief Convert a wide character string to a timestamp type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToSqlTimestamp(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTimestamp));

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        TDWTimestamp unused;
        TDWTimestamp* target = in_target ? static_cast<TDWTimestamp*>(in_target) : &unused;

        // Convert to the C timestamp.
        StringToTimestamp(
            buffer.Get(),
            buffer.GetLength() - 1,
            true,
            in_targetPrecision,
            target,
            in_listener);

    }

    /// @brief Convert a wide character string to a timestamp type.
    ///
    /// @param in_source            Source buffer.
    /// @param io_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertWCharToTimestamp(
        const void* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIMESTAMP_STRUCT));

        // Convert from WCHAR to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        if (buffer.IsNull())
        {
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        SQL_TIMESTAMP_STRUCT unused;
        SQL_TIMESTAMP_STRUCT* target = in_target ? static_cast<SQL_TIMESTAMP_STRUCT*>(in_target) : &unused;

        // Convert to the C timestamp.
        StringToTimestamp(
            buffer.Get(),
            buffer.GetLength() - 1,
            false,
            in_targetPrecision,
            reinterpret_cast<TDWTimestamp*>(target),
            in_listener);

    }

    /// @brief Helper function to convert from char/wchar types to char/wchar types.
    ///
    /// @param in_sourceBuffer          The source buffer. (NOT OWN)
    /// @param in_sourceBufferLength    The source buffer length.
    /// @param in_sourceEncoding        The source buffer encoding.
    /// @param io_targetBuffer          The target buffer. (NOT OWN). If NULL, this method will
    ///                                 always return NULL.
    /// @param in_targetBufferLength    The target buffer length, only used if io_targetBuffer
    ///                                 is not NULL.
    /// @param in_targetEncoding        The target buffer encoding.
    /// @param out_copiedLength         The length of the converted data copied to io_targetBuffer. (NOT OWN)
    /// @param out_convertedLength      The total length of the converted data, not counting the NULL terminator.
    ///                                 If no truncation occurred, this will be the same as out_copiedLength (NOT OWN)
    /// @param in_nulTerminate          Should the destination data be nul terminated.
    /// @param in_isCToSQLConversion    Whether this is a C -> SQL conversion.
    /// @param io_converter             AutoPtr to store the converter in for caching for reuse.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCharHelper(
        const void* in_sourceBuffer,
        simba_signed_native in_sourceBufferLength,
        EncodingType in_sourceEncoding,
        void* io_targetBuffer,
        simba_signed_native in_targetBufferLength,
        EncodingType in_targetEncoding,
        simba_signed_native* out_copiedLength,
        simba_signed_native* out_convertedLength,
        bool in_nullTerminate,
        bool in_isCToSQLConversion,
        AutoPtr<IWStreamConverter>& io_converter,
        IConversionListener& in_listener)
    {
        assert(out_copiedLength);

        // Should have enough space for at least the null terminator, if it has been requested.
        assert(!io_targetBuffer ||
            !in_nullTerminate ||
            (EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding) <= in_targetBufferLength));

        if (io_converter.IsNull() || !io_converter->CanConvert(in_sourceEncoding, in_targetEncoding))
        {
            IWStreamConverterFactory* converterFactory = Platform::GetPlatform()->GetWStreamConverterFactory();
            io_converter = converterFactory->MakeNewWStreamConverter(
                in_sourceEncoding,
                in_targetEncoding,
                in_nullTerminate);
        }
        else
        {
            io_converter->ReInitialize();
        }

        io_converter->SetSource(reinterpret_cast<const simba_byte*>(in_sourceBuffer), in_sourceBufferLength);


        if (io_targetBuffer)
        {
            io_converter->SetTarget(reinterpret_cast<simba_byte*>(io_targetBuffer), in_targetBufferLength);
            *out_copiedLength = io_converter->Convert(true);

            if (io_converter->HasTargetDataLeft())
            {
                if (in_isCToSQLConversion)
                {
                    // Conversion failed.
                    in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
                    return;
                }
                else
                {
                    in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
                }
            }

            if (out_convertedLength)
            {
                *out_convertedLength = *out_copiedLength;
            }
        }
        else
        {
            *out_copiedLength = 0;

            if (out_convertedLength)
            {
                *out_convertedLength = 0;
            }
        }

        if (out_convertedLength && io_converter->HasTargetDataLeft())
        {
            // Now we have to convert anything remaining to find out the total length of the converted data.
            simba_byte scratchBuffer[1024];
            const simba_signed_native nullTerminatorBytes =
                in_nullTerminate ? EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding) : 0;
            for (;;)
            {
                io_converter->SetTarget(scratchBuffer, sizeof(scratchBuffer));

                if (SOURCE_FINISHED != io_converter->Convert(false))
                {
                    *out_convertedLength += sizeof(scratchBuffer) - nullTerminatorBytes;
                }
                else
                {
                    *out_convertedLength += io_converter->Convert(true);
                    break;
                }
            }
        }
    }

    /// @brief Function to convert from char/wchar types to identical char/wchar types.
    ///
    /// @param in_source                The source buffer. (NOT OWN)
    /// @param in_sourceLength          The source buffer length.
    /// @param in_target                The target buffer. (NOT OWN). If NULL, this method will
    ///                                 always return NULL.
    /// @param io_targetLength          The target buffer length, only used if io_targetBuffer
    /// @param in_targetCapacity        The target buffer capacity.
    ///
    /// @param in_listener              Object that will hold warnings or errors.
    template <simba_uint8 CODE_UNIT_SIZE, bool NullTerminate, bool IsCToSQLConversion>
    inline void CharIdenticalHelper(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_signed_native in_targetCapacity,
        IConversionListener& in_listener)
    {
        if (in_target)
        {
            assert(in_sourceLength >= 0);
            assert(in_targetCapacity >= 0);

            const simba_uint8 NullTerminatorSize(NullTerminate ? CODE_UNIT_SIZE : 0);
            const simba_signed_native targetCapacityNeeded = in_sourceLength + NullTerminatorSize;

            simba_signed_native length = in_sourceLength;
            if (in_targetCapacity < targetCapacityNeeded)
            {
                if (IsCToSQLConversion)
                {
                    // Truncation means conversion failed in a C->SQL conversion.
                    in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
                    return;
                }

                in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());

                // Can only copy over targetCapacity bytes.
                assert(in_targetCapacity >= NullTerminatorSize);
                length = in_targetCapacity - NullTerminatorSize;

                // Prevent partial code units from being output.
                length -= (length % CODE_UNIT_SIZE);
            }

            simba_byte* const target = static_cast<simba_byte*>(in_target);
            simba_memcpy(target, in_targetCapacity, in_source, static_cast<size_t>(length));

            if (NullTerminate)
            {
                // Null-terminate.
                SIMBA_DISABLE_MSVC_WARNING_BEGIN(4127) // 'Conditional expression is constant'
                if (1 == CODE_UNIT_SIZE)
                SIMBA_DISABLE_MSVC_WARNING_END()
                {
                    target[length] = 0;
                }
                else
                {
                    simba_memset(target + length, 0, CODE_UNIT_SIZE);
                }
            }
        }

        io_targetLength = CvtLength::MakeLength(in_sourceLength);
    }

    /// @brief Convert a (wide) character string to a (w)char.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_targetEncoding    The encoding of the target string.
    /// @param io_converter         The stream converter.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToCharFromWChar(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        const EncodingType& in_targetEncoding,
        AutoPtr<IWStreamConverter>& io_converter,
        IConversionListener& in_listener)
    {
        assert(in_source);

        simba_signed_native copiedLength = 0;
        simba_signed_native convertedLength = 0;

        ConvertCharHelper(
            in_source,
            in_sourceLength,
            in_sourceEncoding,
            in_target,
            io_targetLength,
            in_targetEncoding,
            &copiedLength,
            &convertedLength,
            true,
            false,
            io_converter,
            in_listener);

        io_targetLength = convertedLength;
    }

    /// @brief Convert a C (wide) character string to a SQL (w)char.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// @param in_targetEncoding    The encoding of the target string.
    /// @param io_converter         The stream converter.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCToSqlCharFromWChar(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        const EncodingType& in_targetEncoding,
        AutoPtr<IWStreamConverter>& io_converter,
        IConversionListener& in_listener)
    {
        assert(in_source);

        simba_signed_native copiedLength = 0;
        simba_signed_native convertedLength = 0;

        ConvertCharHelper(
            in_source,
            in_sourceLength,
            in_sourceEncoding,
            in_target,
            io_targetLength,
            in_targetEncoding,
            &copiedLength,
            &convertedLength,
            false,
            true,
            io_converter,
            in_listener);

        io_targetLength = convertedLength;
    }

    /// @brief Convert a wchar/char string to a wchar/char.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetCapacity    Capacity of target string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    template <simba_uint8 CODE_UNIT_SIZE, bool NullTerminate, bool IsCToSQLConversion>
    inline void ConvertCharIdentical(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        simba_signed_native in_targetCapacity,
        IConversionListener& in_listener)
    {
        assert(in_source);

        CharIdenticalHelper<CODE_UNIT_SIZE, NullTerminate, IsCToSQLConversion>(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            in_targetCapacity,
            in_listener);
    }

    /// @brief Convert a char string to an approximate numeric type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_isDoublePrecision    
    ///                             True if converting to a TDW_C_DOUBLE (simba_double64) and
    ///                             false if converting to a TDW_C_FLOAT (simba_double32).
    ///                             Default = false;
    inline void ConvertCharToApproxNum(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_isDoublePrecision = false)
    {
        assert(in_source);

        // Skip any leading and trailing spaces.
        const simba_char* endStrPtr = in_source + in_sourceLength;
        simba_char* strPtr = const_cast<simba_char*> (in_source);

        while (strPtr < endStrPtr && ' ' == *strPtr) strPtr++;
        while (strPtr < endStrPtr && ' ' == *(endStrPtr-1)) endStrPtr--;

        if (strPtr >= endStrPtr)
        {
            // There were no digits to convert.
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        const simba_size_t length = endStrPtr - strPtr;

        // Check for INFINITY, -INFINITY, NaN.
        if ((2 < length) && (0 == simba_strnicmp(strPtr, POS_INF_STR.c_str(), length)))
        {
            // Accept anything in the range [INF, INFINITY].
            if (in_target && in_isDoublePrecision)
            {
                simba_memcpy(in_target, io_targetLength, s_posInfinity64, sizeof(simba_double64));
            }
            else if (in_target && !in_isDoublePrecision)
            {
                simba_memcpy(in_target, io_targetLength, s_posInfinity32, sizeof(simba_double32));
            }

            return;
        }
        else if ((3 < length) && (0 == simba_strnicmp(strPtr, NEG_INF_STR.c_str(), length)))
        {
            // Accept anything in the range [-INF, -INFINITY].
            if (in_target && in_isDoublePrecision)
            {
                simba_memcpy(in_target, io_targetLength, s_negInfinity64, sizeof(simba_double64));
            }
            else if (in_target && !in_isDoublePrecision)
            {
                simba_memcpy(in_target, io_targetLength, s_negInfinity32, sizeof(simba_double32));
            }

            return;
        }
        else if ((3 == length) && (0 == simba_strnicmp(strPtr, NAN_STR.c_str(), length)))
        {
            // Accept only NaN.
            if (in_target && in_isDoublePrecision)
            {
                simba_memcpy(in_target, io_targetLength, &s_notANumber64, sizeof(simba_double64));
            }
            else if (in_target && !in_isDoublePrecision)
            {
                simba_memcpy(in_target, io_targetLength, &s_notANumber32, sizeof(simba_double32));
            }

            return;
        }
    
        simba_double64 value64;
        try
        {
                value64 = NumberConverter::ConvertStringToFloatingPoint<simba_double64>(strPtr, length, true);
        }
        catch (...)
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }
        
        // Perform a range check. This will flush the value to zero in case of underflow.
        if ((in_isDoublePrecision && IsDouble64InRange(value64)) ||
            (!in_isDoublePrecision && IsDouble32InRange(value64)))
        {
            // Value in range, no error.
            if (in_target && in_isDoublePrecision)
            {
                *static_cast<simba_double64*> (in_target) = static_cast<simba_double64> (value64);
            }
            else if (in_target && !in_isDoublePrecision)
            {
                *static_cast<simba_double32*> (in_target) = static_cast<simba_double32> (value64);
            }

            return;
        }
        else
        {
            if ('-' == *strPtr)
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            }
        }

    }

    /// @brief Convert a wide char string to an approximate numeric type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_isDoublePrecision True if converting to a TDW_C_DOUBLE (simba_double64) and
    ///                             false if converting to a TDW_C_FLOAT (simba_double32).
    ///                             Default = false;
    inline void ConvertWCharToApproxNum(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener,
        bool in_isDoublePrecision = false)
    {
        assert(in_source);

        AutoArrayPtr<simba_char> newSource =
            UnicodeStringTypesConversion::ConvertToChar(in_source, in_sourceLength, in_sourceEncoding);

        if (newSource.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }
        else
        {
            // Subtract -1 from the source length to remove the NUL-terminator.
            ConvertCharToApproxNum(
                newSource.Get(),
                newSource.GetLength() - 1,
                in_target,
                io_targetLength,
                in_listener,
                in_isDoublePrecision);
        }
    }

    /// @brief Template for an helper function to convert wide characters string to an integer
    ///        value.
    ///
    /// @param in_source        Source value (NOT OWN).
    /// @param in_sourceLength  Source length in bytes.
    /// @param in_target        Target buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, length of the data before
    ///                         possible truncation.
    /// @param in_sourceEncoding Encoding of the wide character string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename TargetT>
    inline void ConvertWCharToCNum(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Convert from WCHAR to ASCII.
        // Convert from Unicode to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        assert(!CvtLength::IsNull(in_sourceLength));

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        TargetT unused;
        TargetT& target = in_target ? *static_cast<TargetT*>(in_target) : unused;

        // Subtract -1 from the source length to remove the NUL-terminator.
        StringTypesConversion::StringToInteger(
            buffer.Get(),
            buffer.GetLength() - 1,
            false,
            target,
            in_listener);
    }


    /// @brief Template for an helper function to convert wide characters string to an integer
    ///        value.
    ///
    /// @param in_source        Source value (NOT OWN).
    /// @param in_sourceLength  Source length in bytes.
    /// @param in_target        Target buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, length of the data before
    ///                         possible truncation.
    /// @param in_sourceEncoding Encoding of the wide character string.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename TargetT>
    inline void ConvertWCharToSqlNum(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Convert from WCHAR to ASCII.
        // Convert from Unicode to ASCII.
        AutoArrayPtr<simba_char> buffer =
            UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source), in_sourceLength, in_sourceEncoding);

        assert(!CvtLength::IsNull(in_sourceLength));

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        TargetT unused;
        TargetT& target = in_target ? *static_cast<TargetT*>(in_target) : unused;

        // Subtract -1 from the source length to remove the NUL-terminator.
        StringTypesConversion::StringToInteger(
            buffer.Get(),
            buffer.GetLength() - 1,
            true,
            target,
            in_listener);
    }

    /// @brief Helper function converting a character string containing the hexadecimal 
    ///        representation of a large binary value to a binary array.
    ///
    /// @param in_source        Source value (NOT OWN).
    /// @param in_sourceLength  Source length in bytes.
    /// @param in_target        Target buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, length of the data before
    ///                         possible truncation.
    /// @param in_isTargetCType Indicate if the target is SQL or C value (this has an impact on
    ///                         the size that is reported in io_targetLength in case of truncation;
    ///                         in case of C value, it is the size that would have been needed
    ///                         if the data was not truncated; for SQL value, it is the size of 
    ///                         what have been converted with a negative value indicating a 
    ///                         truncation).
    ///
    /// @param in_listener      Object that will hold warnings or errors.
    inline void ConvertHexaStringToBinary(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        bool in_isTargetCType,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Set the length of the conversion as if there was enough space.
        //in_target.SetConvertedLength(numBytes);

        // If the string starts with 0x or 0X move to what is following but only if at least 1 
        // character follows it.
        simba_unsigned_native numChars = in_sourceLength;
        const simba_char* sourcePtr = reinterpret_cast<const simba_char*>(in_source);
        assert(sourcePtr);
        if ((3 <= numChars) && ('0' == *sourcePtr) &&
            (('x' == *(sourcePtr + 1)) || ('X' == *(sourcePtr + 1))))
        {
            sourcePtr += 2;
            numChars -= 2;
        }

        // Don't try to convert possible spaces at the end of the string.
        for (const simba_char* spacePtr = sourcePtr + numChars - 1;
            0 < numChars && ' ' == *spacePtr;
            spacePtr--, numChars--);

        if (NULL == in_target)
        {
            // Check for invalid hex digits.
            const simba_char* endPtr = reinterpret_cast<const simba_char*>(sourcePtr)+
                numChars;
            if (endPtr != std::find_if(reinterpret_cast<const simba_char*>(sourcePtr), endPtr,
                std::not1(std::ptr_fun(isxdigit))))
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            }
            return;
        }

        simba_unsigned_native numBytes = numChars / 2;
        const simba_unsigned_native requiredSize = numBytes;

        // Ignore the last character if there are an odd number of characters. This should not 
        // produce any warnings or errors.
        if (numChars & 1)
        {
            --numChars;
        }

        //in_target.SetLength(numBytes);
        bool hasStringTruncation = false;

        //Check if length positive, cast it to unsigned - avoid warnings 
        // of signed/unsigned mismatch
        assert(io_targetLength >= 0);
        simba_unsigned_native targetLength = static_cast<simba_unsigned_native>(io_targetLength);

        if (numBytes > targetLength)
        {
            // Use the shorter length.
            numBytes = targetLength;
            numChars = numBytes * 2;
            hasStringTruncation = true;
        }

        // Get a pointer to the target.
        simba_byte* targetPtr = reinterpret_cast<simba_byte*>(in_target);
        assert(targetPtr);

        // Loop through the character data, converting each two hex digits to a byte. If a space 
        // is met, all remaining characters must be spaces.
        for (const simba_char* endPtr = reinterpret_cast<const simba_char*>(sourcePtr) + numChars;
            sourcePtr < endPtr;
            sourcePtr += 1, ++targetPtr)
        {
            simba_char curChar = *sourcePtr;

            // If we have reached a space, the remaining characters in the input string should all 
            // be spaces.
            if (' ' == curChar)
            {
                break;
            }

            // Read two characters at a time, and return error if the hex char is invalid.
            if (NumberConverter::IsDigit(curChar))
            {
                *targetPtr = (curChar - '0') << 4;
            }
            else if (isxdigit(curChar))
            {
                // (0 - 'A' + 10) = -55, so replace "- 'A' + 10" with "-55" to reduce the number of
                // operations.
                *targetPtr = static_cast<simba_byte>((toupper(curChar) - 55) << 4);
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }

            ++sourcePtr;
            curChar = *sourcePtr;

            if (NumberConverter::IsDigit(curChar))
            {
                *targetPtr += (curChar - '0');
            }
            else if (isxdigit(curChar))
            {
                // (0 - 'A' + 10) = -55, so replace "- 'A' + 10" with "-55" to reduce the number of
                // operations.
                *targetPtr += static_cast<simba_byte>(toupper(*sourcePtr) - 55);
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
                return;
            }
        }

        if (hasStringTruncation)
        {
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
        }

        if (in_isTargetCType)
        {
            io_targetLength = CvtLength::MakeLength(requiredSize);
        }
        else
        {
            if (hasStringTruncation)
            {
                io_targetLength = CvtLength::MakeTruncated(numBytes);
            }
            else
            {
                io_targetLength = CvtLength::MakeLength(numBytes);
            }
        }
    }

    /// @brief Helper function to convert a SQL character value to a C binary value.
    ///
    /// @param in_source        Source value (NOT OWN).
    /// @param in_sourceLength  Source length in bytes.
    /// @param in_target        Target buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, length of the data before
    ///                         possible truncation.
    ///
    /// @param in_listener      Object that will hold warnings or errors.
    inline void ConvertCCharToSqlBinary(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        ConvertHexaStringToBinary(
            in_source,
            in_sourceLength,
            in_target,
            io_targetLength,
            false,
            in_listener);
    }

    /// @brief Helper function to convert a SQL wide-character value to a C binary value.
    ///
    /// @param in_source        Source value (NOT OWN).
    /// @param in_sourceLength  Source length in bytes.
    /// @param in_target        Target buffer (NOT OWN).
    /// @param io_targetLength  In input, capacity. In output, length of the data before
    ///                         possible truncation.
    /// @param in_sourceEncoding      
    ///                         Encoding of the wide character string.
    ///
    /// @param in_listener      Object that will hold warnings or errors.
    inline void ConvertCWCharToSqlBinary(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_sourceEncoding,
        IConversionListener& in_listener)
    {
        assert(in_source);

        // Convert from WCHAR to ASCII.
        AutoArrayPtr <simba_char> buffer = UnicodeStringTypesConversion::ConvertToChar(
            static_cast<const simba_char*>(in_source),
            in_sourceLength,
            in_sourceEncoding);

        if (buffer.IsNull())
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_CHAR_VAL_FOR_CAST());
            return;
        }

        // Subtract -1 from the source length to remove the NUL-terminator.
        ConvertHexaStringToBinary(
            &buffer[0],
            buffer.GetLength() - 1,
            in_target,
            io_targetLength,
            false,
            in_listener);
    }
}
}
}

#endif /* _SIMBA_SUPPORT_STRINGTYPESCONVERSION_H_ */
