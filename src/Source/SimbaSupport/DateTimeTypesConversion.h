// ==========================================================================================================================
///  @file DateTypesConversion.h
///
///  Definition of utility conversion functions used in common by various date types.
///
///  Copyright (C) 2015-2023 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_DATETYPECONVERSION_H_
#define _SIMBA_SUPPORT_DATETYPECONVERSION_H_

#include "Simba.h"

#include "ConversionFunctors/CvtLength.h"
#include "EncodingInfo.h"
#include "TypeDefines.h"
#include "UnicodeStringTypesConversion.h"

namespace Simba
{
namespace Support
{
namespace DateTimeTypesConversion
{
    /// @brief Convert the source SQL date to a ASCII character string.
    ///
    /// @param in_year              The year of the source date.
    /// @param in_month             The month of the source date.
    /// @param in_day               The day of the source date.
    /// @param out_target           Target string buffer (NOT OWN).
    /// @param io_targetLength      Capacity of target buffer in input, length of converted data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_nullTerminate     Whether to null-terminate the result.
    inline void ConvertDateToChar(
        simba_int16 in_year,
        simba_uint16 in_month,
        simba_uint16 in_day,
        simba_char* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_nullTerminate = true)
    {
        assert(out_target);

        if (!TDWDate::Validate(in_year, in_month, in_day))
        {
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());

            return;
        }

        const simba_signed_native length(
            static_cast<simba_signed_native>(DATE_DISPLAY_SIZE) + (0 > in_year) + in_nullTerminate);

        assert(CvtLength::IsLength(io_targetLength));
        const simba_signed_native capacity(CvtLength::GetLength(io_targetLength));

        // Set the length that would be used if there was no truncation, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(length - in_nullTerminate);

        if (out_target)
        {
            if (length > capacity)
            {
                // There's not enough room to store the date as char.
                return in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            }

            // Fill with zeros so that if a number is less than the set digits, it will be
            // left-padded with 0.
            memset(out_target, '0', io_targetLength);

            // Convert the number.
            simba_int16 newYear;
            if (0 > in_year)
            {
                // Add the negative sign.
                *out_target++ = '-';
                newYear = -in_year;
            }
            else
            {
                newYear = in_year;
            }

            NumberConverter::ConvertToString(newYear, 4, out_target, false);
            out_target[4] = TDW_DATE_SEPARATOR;
            NumberConverter::ConvertToString(in_month, 2, out_target + 5, false);
            out_target[7] = TDW_DATE_SEPARATOR;
            NumberConverter::ConvertToString(in_day, 2 + in_nullTerminate, out_target + 8, in_nullTerminate);
        }
    }

    /// @brief Convert the source SQL date to a SQL/C Unicode character string.
    ///
    /// @param in_year              The year of the source date.
    /// @param in_month             The month of the source date.
    /// @param in_day               The day of the source date.
    /// @param out_target           Target string buffer (NOT OWN).
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_targetEncoding    The target Unicode encoding to convert to.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertDateToWChar(
        simba_int16 in_year,
        simba_uint16 in_month,
        simba_uint16 in_day,
        simba_char* out_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener,
        bool in_nullTerminate)
    {
        assert(out_target);

        // Create a target buffer with space for a sign.
        simba_char temp[DATE_DISPLAY_SIZE + 1];
        temp[0] = '\0';

        simba_signed_native tempLen(static_cast<simba_signed_native>(sizeof(temp)));
        ConvertDateToChar(in_year, in_month, in_day, temp, tempLen, in_listener, false);

        if (!temp[0])
        {
            // Conversion to char failed, error should be in listener
            return;
        }

        assert(tempLen <= sizeof(temp));

        if (UnicodeStringTypesConversion::ConvertFromChar(
            temp,
            static_cast<simba_int32>(tempLen),
            out_target,
            io_targetLength,
            in_targetEncoding,
            in_nullTerminate))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
    }

    /// @brief Helper function converting the source SQL date to a C timestamp.
    ///
    /// @param in_source            Source date.
    /// @param out_target           Target buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlDateToCTimestamp(
        const TDWDate* in_source,
        SQL_TIMESTAMP_STRUCT* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener&)
    {
        assert(out_target);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIMESTAMP_STRUCT));
        memset(out_target, 0, sizeof(SQL_TIMESTAMP_STRUCT));
        out_target->year = in_source->Year;
        out_target->month = in_source->Month;
        out_target->day = in_source->Day;
    }

    /// @brief Helper function converting the source C date to a SQL date.
    ///
    /// @param in_source            Source date.
    /// @param out_target           Target buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCDateToSqlDate(
        const SQL_DATE_STRUCT* in_source,
        TDWDate* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(out_target);

        if (!TDWDate::Validate(in_source->year, in_source->month, in_source->day))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TDWDate));
        out_target->Year = in_source->year;
        out_target->Month = in_source->month;
        out_target->Day = in_source->day;
    }

    /// @brief Helper function converting the source C date to a SQL timestamp.
    ///
    /// @param in_source            Source date.
    /// @param out_target           Target buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCDateToSqlTimestamp(
        const SQL_DATE_STRUCT* in_source,
        TDWTimestamp* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(out_target);

        if (!TDWDate::Validate(in_source->year, in_source->month, in_source->day))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTimestamp));
        memset(out_target, 0, sizeof(TDWTimestamp));
        out_target->Year = in_source->year;
        out_target->Month = in_source->month;
        out_target->Day = in_source->day;
    }


    /// @brief Convert the source time to an ASCII character string.
    ///
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_fraction          The fractional seconds of the source time.
    /// @param in_precision         The precision of the fractional seconds.
    /// @param in_target            The target buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertTimeToChar(
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_uint32 in_fraction,
        simba_int16 in_precision,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_isKeepTimeZeroFraction)
    {
        if (!TDWTime::Validate(in_hour, in_minute, in_second, in_fraction))
        {
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
            return;
        }

        simba_uint32 length;
        if (!in_precision || (!in_fraction && !in_isKeepTimeZeroFraction))
        {
            length = TIME_NO_FRAC_PREC_DISPLAY_SIZE + 1;
        }
        else
        {
            length = TIME_WITH_FRAC_PREC_DISPLAY_SIZE + in_precision + 1;
        }

        assert(CvtLength::IsLength(io_targetLength));
        const simba_uint32 capacity(static_cast<simba_uint32>(CvtLength::GetLength(io_targetLength)));

        // Set the length that would be used if there was no truncation, excluding the NULL
        // terminator.
        io_targetLength = CvtLength::MakeLength(length - 1);

        if (!in_target)
        {
            return;
        }

        if (length > capacity)
        {
            if ((length - in_precision) > capacity)
            {
                // There's not enough room to store the time as char.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());

                return;
            }

            // Some of the fractions will be truncated.
            in_precision -= static_cast<simba_int16>(length - capacity);
            length = capacity;
        }

        // Fill with zeros so that if a number is less than the set digits, it will be left-padded with
        // 0.
        memset(in_target, '0', length - 1);

        // Convert the number.
        NumberConverter::ConvertToString(in_hour, 2, in_target, false);
        in_target[2] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_minute, 2, in_target + 3, false);
        in_target[5] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_second, 3, in_target + 6);

        if (in_precision && (in_fraction || in_isKeepTimeZeroFraction))
        {
            in_target[8] = TDW_TIME_FRACTIONAL_SEPARATOR;

            simba_char buffer[TDW_TIME_MAX_FRACTION_PRECISION];
            memset(buffer, '0', sizeof(buffer));

            if (0 != in_fraction)
            {
                NumberConverter::ConvertToString(in_fraction, sizeof(buffer), buffer, false);
            }

            // Test if any non-zero digits are truncated.
            for (simba_size_t i = in_precision; i < TDW_TIME_MAX_FRACTION_PRECISION; ++i)
            {
                if ('0' != buffer[i])
                {
                    // A non-zero digit was truncated.
                    in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
                    break;
                }
            }

            // Copy over the fraction.
            simba_memcpy(in_target + 9, capacity - 9, buffer, in_precision);
            in_target[length - 1] = '\0';
        }
    }

    /// @brief Convert the source C time to a SQL ASCII character string.
    ///
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_target            The target character string buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimeToChar(
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        if (!TDWTime::Validate(in_hour, in_minute, in_second))
        {
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());

            return;
        }

        const simba_unsigned_native capacity(static_cast<simba_unsigned_native>(CvtLength::GetLength(io_targetLength)));

        // Set the length that would be used if there was no truncation
        io_targetLength = CvtLength::MakeLength(TIME_NO_FRAC_PREC_DISPLAY_SIZE);

        if (!in_target)
        {
            return;
        }
        else if (capacity < TIME_NO_FRAC_PREC_DISPLAY_SIZE)
        {
            // There's not enough room to store the time as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());

            return;
        }

        // Fill with zeros so that if a number is less than the set digits, it will be left-padded with 0.
        memset(in_target, '0', TIME_NO_FRAC_PREC_DISPLAY_SIZE);

        // Convert the number.
        NumberConverter::ConvertToString(in_hour, 2, in_target, false);
        in_target[2] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_minute, 2, in_target + 3, false);
        in_target[5] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_second, 2, in_target + 6, false);
    }

    /// @brief Convert the source time to a Unicode character string.
    ///
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_fraction          The fractional seconds of the source time.
    /// @param in_precision         The precision of the fractional seconds.
    /// @param in_target            The target character string buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_targetEncoding    The target Unicode encoding to convert to.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertTimeToWChar(
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_uint32 in_fraction,
        simba_int16 in_precision,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isKeepTimeZeroFraction)
    {
        char charBuff[TIME_WITH_FRAC_PREC_DISPLAY_SIZE + TDW_TIME_MAX_FRACTION_PRECISION + 1];
        charBuff[0] = '\0';

        const simba_uint8 codeUnitSize(EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding));

        simba_signed_native charBuffLength(
            simba_min(static_cast<simba_signed_native>(sizeof(charBuff)), io_targetLength / codeUnitSize));
        ConvertTimeToChar(
            in_hour,
            in_minute,
            in_second,
            in_fraction,
            in_precision,
            in_target ? charBuff : nullptr,
            charBuffLength,
            in_listener,
            in_isKeepTimeZeroFraction);

        if (!charBuff[0])
        {
            // Conversion to char failed
            return;
        }

        assert(charBuffLength < sizeof(charBuff));

        if (!in_target)
        {
            // Nothing else to do.
            return;
        }

        // Convert ASCII string to target encoding.
        if (UnicodeStringTypesConversion::ConvertFromChar(
            charBuff,
            static_cast<simba_int32>(charBuffLength),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
    }

    /// @brief Convert the source C time to a SQL Unicode character string.
    ///
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_target            The target character string buffer. (NOT OWN)
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_targetEncoding    The target Unicode encoding to convert to.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimeToWChar(
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener)
    {
        char buff[TIME_NO_FRAC_PREC_DISPLAY_SIZE];
        buff[0] = '\0';

        const simba_uint8 codeUnitSize(EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding));

        simba_signed_native length(simba_min(sizeof(buff), io_targetLength / codeUnitSize));
        ConvertCTimeToChar(in_hour, in_minute, in_second, buff, length, in_listener);

        if (!buff[0])
        {
            // ConvertCTimeToChar() failed
            return;
        }

        SIMBASSERT(length == sizeof(buff));

        // Convert ASCII string to target encoding.
        if (UnicodeStringTypesConversion::ConvertToSqlFromChar(
            buff,
            static_cast<simba_int32>(sizeof(buff)),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
    }

    /// @brief Convert the source SQL time to a target C time.
    ///
    /// @param in_source            Source time.
    /// @param out_target           Target C time structure buffer (NOT OWN).
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlTimeToCTime(
        const TDWTime* in_source,
        SQL_TIME_STRUCT* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(out_target);

        // Ensure the source is valid.
        if (!TDWTime::Validate(in_source->Hour, in_source->Minute, in_source->Second))
        {
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIME_STRUCT));
        out_target->hour = in_source->Hour;
        out_target->minute = in_source->Minute;
        out_target->second = in_source->Second;

        /* SQL_TIME_STRUCT cannot store fractional seconds. */
        if (in_source->Fraction > 0)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Convert the source C time to a target SQL time.
    ///
    /// @param in_source            Source time.
    /// @param out_target           Target C time structure buffer (NOT OWN).
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimeToSqlTime(
        const SQL_TIME_STRUCT* in_source,
        TDWTime* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(out_target);

        // Ensure the source is valid.
        if (!TDWTime::Validate(in_source->hour, in_source->minute, in_source->second))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIME_STRUCT));
        out_target->Hour = in_source->hour;
        out_target->Minute = in_source->minute;
        out_target->Second = in_source->second;
        out_target->Fraction = 0;
    }

    /// @brief Convert the source SQL time to a target C timestamp.
    ///
    /// @param in_time              Source time.
    /// @param out_target           Target C time structure buffer (NOT OWN).
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_targetPrecision   Precision of the target.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlTimeToCTimestamp(
        const TDWTime* in_time,
        SQL_TIMESTAMP_STRUCT* out_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(out_target);

        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIMESTAMP_STRUCT));

        /* Adjust the fractional seconds to fit in the precision of the target type. */
        simba_uint32 truncatedFraction = in_time->Fraction;
        const simba_uint32 truncated = truncatedFraction
            % static_cast<simba_uint32>(simba_pow10(TDW_TS_MAX_FRACTION_PRECISION - in_targetPrecision));

        if (0 != truncated)
        {
            truncatedFraction -= truncated;
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }

        memset(out_target, 0, sizeof(SQL_TIMESTAMP_STRUCT));

        out_target->hour = in_time->Hour;
        out_target->minute = in_time->Minute;
        out_target->second = in_time->Second;
        out_target->fraction = truncatedFraction;

        /* Set the date to the current date. */
        time_t now;
        time(&now);
        tm currentTime;
        simba_localtime(&currentTime, &now);

        out_target->year = static_cast<simba_uint16>(currentTime.tm_year + 1900);
        out_target->month = static_cast<simba_uint16>(currentTime.tm_mon + 1);
        out_target->day = static_cast<simba_uint16>(currentTime.tm_mday);

    }

    /// @brief Convert the source C time to a target SQL timestamp.
    ///
    /// @param in_time              Source time.
    /// @param out_target           Target C time structure buffer (NOT OWN).
    /// @param io_targetLength      Capacity of target buffer in input, length of converted
    ///                             data as output.
    /// @param in_targetPrecision   Precision of the target.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimeToSqlTimestamp(
        const SQL_TIME_STRUCT* in_time,
        TDWTimestamp* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(out_target);

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTimestamp));

        // Ensure the source is valid.
        if (!TDWTime::Validate(in_time->hour, in_time->minute, in_time->second))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        memset(out_target, 0, sizeof(TDWTimestamp));

        out_target->Hour = in_time->hour;
        out_target->Minute = in_time->minute;
        out_target->Second = in_time->second;

        // Set the date to the current date.
        time_t now;
        time(&now);
        tm currentTime;
        simba_localtime(&currentTime, &now);

        out_target->Year = static_cast<simba_uint16>(currentTime.tm_year + 1900);
        out_target->Month = static_cast<simba_uint16>(currentTime.tm_mon + 1);
        out_target->Day = static_cast<simba_uint16>(currentTime.tm_mday);
    }

    /// @brief Convert the source SQL timestamp to a C ASCII character string.
    ///
    /// @param in_year              The year of the source date.
    /// @param in_month             The month of the source date.
    /// @param in_day               The day of the source date.
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_fraction          The fractional seconds of the source time.
    /// @param in_precision         The precision of the fractional seconds.
    /// @param out_target           The target string buffer (NOT OWN).
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertTimestampToChar(
        simba_int16 in_year,
        simba_uint16 in_month,
        simba_uint16 in_day,
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_uint32 in_fraction,
        simba_int16 in_precision,
        simba_char* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_isKeepTimestampZeroFraction)
    {
        simba_signed_native length;
        if ((0 == in_precision) || ((0 == in_fraction) && !in_isKeepTimestampZeroFraction))
        {
            length = static_cast<simba_signed_native>(TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE) + 1;
        }
        else
        {
            length = static_cast<simba_signed_native>(TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + in_precision) + 1;
        }

        simba_uint8 negativeOffset = 0;
        if (0 > in_year)
        {
            // Add a space for the negative sign.
            negativeOffset = 1;
            ++length;
        }

        simba_signed_native capacity = io_targetLength;

        io_targetLength = CvtLength::MakeLength(length - 1);

        if (length > capacity)
        {
            if ((length - in_precision) > capacity)
            {
                // There's not enough room to store the timestamp as char.
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            // Some of the fractions will be truncated.
            in_precision -= static_cast<simba_int16>(length - capacity);
            length = capacity;
        }

        // Fill with zeros so that if a number is less than the set digits, it will be left-padded with
        // 0.
        memset(out_target, '0', length - 1);

        // Convert the number.
        if (0 > in_year)
        {
            // Add the negative sign.
            *out_target++ = '-';
            NumberConverter::ConvertToString(in_year * -1, 4, out_target, false);
        }
        else
        {
            NumberConverter::ConvertToString(in_year, 4, out_target, false);
        }

        out_target[4] = TDW_DATE_SEPARATOR;
        NumberConverter::ConvertToString(in_month, 2, out_target + 5, false);
        out_target[7] = TDW_DATE_SEPARATOR;
        NumberConverter::ConvertToString(in_day, 2, out_target + 8, false);
        out_target[10] = ' ';
        NumberConverter::ConvertToString(in_hour, 2, out_target + 11, false);
        out_target[13] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_minute, 2, out_target + 14, false);
        out_target[16] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_second, 3, out_target + 17);

        if (in_precision && (in_fraction || in_isKeepTimestampZeroFraction))
        {
            out_target[19] = TDW_TS_FRACTIONAL_SEPARATOR;

            simba_char buffer[TDW_TS_MAX_FRACTION_PRECISION];
            memset(buffer, '0', sizeof(buffer));

            if (in_fraction)
            {
                NumberConverter::ConvertToString(in_fraction, sizeof(buffer), buffer, false);
            }

            // Copy over the fraction.
            simba_memcpy(
                out_target + TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE,
                capacity - TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE,
                buffer,
                in_precision);
            out_target[length - 1 - negativeOffset] = '\0';
        }
    }

    /// @brief Convert the source C timestamp to a SQL ASCII character string.
    ///
    /// @param in_year              The year of the source date.
    /// @param in_month             The month of the source date.
    /// @param in_day               The day of the source date.
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_fraction          The fractional seconds of the source time.
    /// @param in_precision         The precision of the fractional seconds.
    /// @param out_target           The target string buffer (NOT OWN).
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimestampToChar(
        simba_int16 in_year,
        simba_uint16 in_month,
        simba_uint16 in_day,
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_uint32 in_fraction,
        simba_int16 in_precision,
        simba_char* out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_isKeepTimestampZeroFraction)
    {
        if ((!TDWDate::Validate(in_year, in_month, in_day)) ||
            (!TDWTime::Validate(in_hour, in_minute, in_second, in_fraction)))
        {
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
            return;
        }

        // Use to compute the actual length of the converted value.
        simba_signed_native length(0);

        // A fractional part is output if the precision is above 0 and the fraction is not 0 or we need to output zeros even when the 
        // fraction is zero. 
        // Then the length depends on the followings:
        // - If a fractional part is needed, a decimal digit character is needed and the length depends on the precision 
        //   (yyyy-mm-dd hh:mm:ss[.fff...]).
        // - If no fractional part is needed, the length is fixed (yyyy-mm-dd hh:mm:ss).
        const bool hasFraction((0 < in_precision) && (in_fraction || in_isKeepTimestampZeroFraction));
        if (hasFraction)
        {
            length = static_cast<simba_signed_native>(TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + in_precision);
        }
        else
        {
            length = static_cast<simba_signed_native>(TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE);
        }

        // If the year is negative, we need to add a minus sign (no plus sign is added from positive values).
        if (0 > in_year)
        {
            // Add a space for the negative sign.
            ++length;
        }

        // We need to verify if there is enough space to output the converted value. As this is a C to SQL conversion,
        // a truncation needs to be reported as a truncation error even if only the fractional part is truncated.
        const simba_signed_native capacity(io_targetLength);
        if (length > capacity)
        {
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
            return;
        }

        // Set the output length to the computed length of the output string.
        io_targetLength = CvtLength::MakeLength(length);

        // Fill with zeros so that if a number is less than the set digits, it will be left-padded with
        // 0.
        memset(out_target, '0', length);

        // Convert the number.
        if (0 > in_year)
        {
            // Add the negative sign.
            *out_target++ = '-';
            NumberConverter::ConvertToString(in_year * -1, 4, out_target, false);
        }
        else
        {
            NumberConverter::ConvertToString(in_year, 4, out_target, false);
        }

        out_target[4] = TDW_DATE_SEPARATOR;
        NumberConverter::ConvertToString(in_month, 2, out_target + 5, false);
        out_target[7] = TDW_DATE_SEPARATOR;
        NumberConverter::ConvertToString(in_day, 2, out_target + 8, false);
        out_target[10] = ' ';
        NumberConverter::ConvertToString(in_hour, 2, out_target + 11, false);
        out_target[13] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_minute, 2, out_target + 14, false);
        out_target[16] = TDW_TIME_SEPARATOR;
        NumberConverter::ConvertToString(in_second, 2, out_target + 17, false);

        // Output the fraction only if necessary.
        if (hasFraction)
        {
            out_target[19] = TDW_TS_FRACTIONAL_SEPARATOR;
            
            simba_uint32 in_fractionAdjusted = in_fraction;
            simba_int16 in_precisionAdjusted = in_precision;

            // If fraction is zero, no adjusting is needed. Just fill with zeros up to the original precision.
            // (This means ConversionUtilities::IsKeepTimestampZeroFraction() was true).
            if (0 != in_fraction)
            {
                // Remove trailing zeros to get the number of significant digits
                simba_uint8 numOfDigits = NumberConverter::GetNumberOfDigits(in_fraction);
                simba_int16 numTrailingZeros = 0;
                for (; (in_fractionAdjusted >= 10) && !(in_fractionAdjusted % 10); in_fractionAdjusted /= 10)
                {
                    numTrailingZeros++;
                }
                simba_int16 numFractionalDigits = numOfDigits - numTrailingZeros;

                // Adjust the fraction part based on the number of leading zeros it has (e.g. there are 3 in 2007-01-01 00:00:00.0001).
                // In this case, we adjust the actual precision to be the number of leading zeros plus the number of significant
                // digits in the fraction (i.e. 4 for the example case).
                simba_int16 leadingZeros = TDW_TS_MAX_FRACTION_PRECISION - numOfDigits;
                in_precisionAdjusted = leadingZeros + numFractionalDigits;
            }

            if (in_precisionAdjusted > in_precision)
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_FRACTIONAL_PRECISION());
                return;
            }

            NumberConverter::ConvertToString(in_fractionAdjusted, in_precisionAdjusted, out_target + 20, false);
            if (in_precisionAdjusted < in_precision)
            {
                // Keep zeros at the end (e.g. If the input is 2007-01-01 00:00:00.0001 and in_precision is 6,
                // we will add two '0' at the end)
                out_target[20 + in_precisionAdjusted] = '0';
                out_target[20 + in_precision] = '\0';
            }
        }
    }

    /// @brief Convert the source SQL timestamp to a C wide Unicode character string.
    ///
    /// @param in_year              The year of the source date.
    /// @param in_month             The month of the source date.
    /// @param in_day               The day of the source date.
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_fraction          The fractional seconds of the source time.
    /// @param in_precision         The precision of the fractional seconds.
    /// @param in_target            The target string buffer (NOT OWN).
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Target encoding.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertTimestampToWChar(
        simba_int16 in_year,
        simba_uint16 in_month,
        simba_uint16 in_day,
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_uint32 in_fraction,
        simba_int16 in_precision,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isKeepTimestampZeroFraction)
    {
        simba_char buffer[TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + TDW_TS_MAX_FRACTION_PRECISION + 2];
        buffer[0] = '\0';

        simba_signed_native charLen(static_cast<simba_signed_native>(sizeof(buffer)));
        ConvertTimestampToChar(
            in_year,
            in_month,
            in_day,
            in_hour,
            in_minute,
            in_second,
            in_fraction, 
            in_precision,
            buffer,
            charLen,
            in_listener,
            in_isKeepTimestampZeroFraction);

        if (!buffer[0])
        {
            // Conversion to char failed
            return;
        }

        assert(charLen < sizeof(buffer));

        // Set the length of the conversion as if there was enough space.
        const simba_uint8 codeUnitSize(EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding));

        // Convert ASCII string to target encoding.
        if (UnicodeStringTypesConversion::ConvertFromChar(
            buffer,
            static_cast<simba_uint32>(charLen),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
    }

    /// @brief Convert the source SQL timestamp to a C wide Unicode character string.
    ///
    /// @param in_year              The year of the source date.
    /// @param in_month             The month of the source date.
    /// @param in_day               The day of the source date.
    /// @param in_hour              The hour of the source time.
    /// @param in_minute            The minute of the source time.
    /// @param in_second            The second of the source time.
    /// @param in_fraction          The fractional seconds of the source time.
    /// @param in_precision         The precision of the fractional seconds.
    /// @param in_target            The target string buffer (NOT OWN).
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Target encoding.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimestampToWChar(
        simba_int16 in_year,
        simba_uint16 in_month,
        simba_uint16 in_day,
        simba_uint16 in_hour,
        simba_uint16 in_minute,
        simba_uint16 in_second,
        simba_uint32 in_fraction,
        simba_int16 in_precision,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener,
        bool in_isKeepTimestampZeroFraction)
    {
        simba_char buffer[TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + TDW_TS_MAX_FRACTION_PRECISION];
        buffer[0] = '\0';

        simba_signed_native charLen(static_cast<simba_signed_native>(sizeof(buffer)));
        ConvertCTimestampToChar(
            in_year,
            in_month,
            in_day,
            in_hour,
            in_minute,
            in_second,
            in_fraction,
            in_precision,
            buffer,
            charLen,
            in_listener,
            in_isKeepTimestampZeroFraction);

        if (!buffer[0])
        {
            // Conversion to char failed
            return;
        }

        assert(charLen <= sizeof(buffer));

        // Set the length of the conversion as if there was enough space.
        const simba_uint8 codeUnitSize(EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding));

        // Convert ASCII string to target encoding.
        if (UnicodeStringTypesConversion::ConvertFromChar(
            buffer,
            static_cast<simba_uint32>(charLen),
            in_target,
            io_targetLength,
            in_targetEncoding,
            false))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
    }

    /// @brief Convert the source SQL timestamp to a C timestamp.
    ///
    /// @param in_source            Source buffer.
    /// @param in_precision         Source precision.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlTimestampToCTimestamp(
        const TDWTimestamp* in_source,
        simba_int16 in_precision,
        SQL_TIMESTAMP_STRUCT* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIMESTAMP_STRUCT));

        // Directly copy the value.
        simba_memcpy(in_target, sizeof(SQL_TIMESTAMP_STRUCT), in_source, sizeof(SQL_TIMESTAMP_STRUCT));

        simba_uint32 truncated = in_target->fraction
            % static_cast<simba_uint32>(simba_pow10(TDW_TS_MAX_FRACTION_PRECISION - in_precision));

        if (0 != truncated)
        {
            // Warnings/errors are only reported if a non-zero digit was truncated.
            in_target->fraction -= truncated;
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Convert the source C timestamp to a SQL timestamp.
    ///
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimestampToSqlTimestamp(
        const SQL_TIMESTAMP_STRUCT* in_source,
        TDWTimestamp* in_target,
        simba_signed_native& io_targetLength,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        assert(in_source);

        if (!TDWTimestamp::Validate(
            in_source->year,
            in_source->month,
            in_source->day,
            in_source->hour,
            in_source->minute,
            in_source->second,
            in_source->fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TDWTimestamp));

        // Directly copy the value.
        static_assert(sizeof(*in_source) == sizeof(*in_target), "Invalid memcpy");
        simba_memcpy(in_target, sizeof(TDWTimestamp), in_source, sizeof(TDWTimestamp));

        simba_uint32 truncated = in_target->Fraction % static_cast<simba_uint32>(simba_pow10(
                TDW_TS_MAX_FRACTION_PRECISION - in_targetPrecision));

        if (0 != truncated)
        {
            // Warnings/errors are only reported if a non-zero digit was truncated.
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
        }
    }

    /// @brief Convert the source SQL timestamp to a C date type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlTimestampToCDate(
        const TDWTimestamp& in_source,
        SQL_DATE_STRUCT* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(SQL_DATE_STRUCT));

        in_target->year = in_source.Year;
        in_target->month = in_source.Month;
        in_target->day = in_source.Day;

        if ((0 != in_source.Hour) || (0 != in_source.Minute) || (0 != in_source.Second) || (0 != in_source.Fraction))
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Convert the source C timestamp to a SQL date type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimestampToSqlDate(
        const SQL_TIMESTAMP_STRUCT* in_source,
        TDWDate* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        if (!TDWTimestamp::Validate(
            in_source->year,
            in_source->month,
            in_source->day,
            in_source->hour,
            in_source->minute,
            in_source->second,
            in_source->fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        if ((0 != in_source->hour) || (0 != in_source->minute) || (0 != in_source->second) || (0 != in_source->fraction))
        {
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
            return;
        }

        io_targetLength = CvtLength::MakeLength(sizeof(TDWDate));

        in_target->Year = in_source->year;
        in_target->Month = in_source->month;
        in_target->Day = in_source->day;
    }

    /// @brief Convert the source SQL timestamp to a C time type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlTimestampToCTime(
        const TDWTimestamp& in_source,
        SQL_TIME_STRUCT* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        io_targetLength = CvtLength::MakeLength(sizeof(SQL_TIME_STRUCT));

        in_target->hour = in_source.Hour;
        in_target->minute = in_source.Minute;
        in_target->second = in_source.Second;

        if (0 != in_source.Fraction)
        {
            in_listener.Post(ConversionResult::MAKE_FRACTIONAL_TRUNCATION(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN));
        }
    }

    /// @brief Convert the source C timestamp to a SQL time type.
    ///
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_precision         Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCTimestampToSqlTime(
        const SQL_TIMESTAMP_STRUCT* in_source,
        TDWTime* in_target,
        simba_signed_native&,
        simba_int16 in_precision,
        IConversionListener& in_listener)
    {
        if (!TDWTimestamp::Validate(
            in_source->year,
            in_source->month,
            in_source->day,
            in_source->hour,
            in_source->minute,
            in_source->second,
            in_source->fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_DATETIME_FORMAT());
            return;
        }

        const simba_uint32 truncated = in_source->fraction %
            static_cast<simba_uint32>(simba_pow10(TDW_TIME_MAX_FRACTION_PRECISION - in_precision));

        if (0 != truncated)
        {
            // Note that this is an error when converting C->SQL, but a warning otherwise.
            in_listener.Post(ConversionResult::MAKE_DATETIME_FIELD_OVERFLOW());
            return;
        }

        in_target->Hour = in_source->hour;
        in_target->Minute = in_source->minute;
        in_target->Second = in_source->second;
        in_target->Fraction = in_source->fraction;
    }

}
}
}

#endif
