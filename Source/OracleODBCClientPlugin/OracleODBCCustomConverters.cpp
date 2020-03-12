//==================================================================================================
///  @file OracleODBCCustomConverters.cpp
///
///  Implementation of the class OracleODBCCustomConverters
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
//==================================================================================================

#include "OracleODBCCustomConverters.h"
//#include "ORCLCharDoubleType.h"
#include <stdio.h>
#include "ErrorException.h"

namespace
{
    const int32_t g_conv[] = { 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1 };
    const int MAX_FRACTION_PRECISION = sizeof(g_conv) / sizeof(g_conv[0]);
}

///////////////////////////////////////////////////////////////////////////////////////////////////
int ORCLDateToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const TDWExactNumericType& in_source,
    int16_t in_sourcePrecision)
{/*
    bool isBC = in_source.Year < 0;

    size_t lengthNeeded; // (don't include null terminator in needed length)
    if (in_source.Year > 9999)
    {
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            "9999-12-31");
    }
    else
    {
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            isBC ? "%.2hu-%.2hu-%.2hu BC" : "%.2hu-%.2hu-%.2hu",
            isBC ? (-1 * in_source.Year) : in_source.Year,
            in_source.Month,
            in_source.Day);
    }

    if (in_targetBufferLength <= lengthNeeded)
    {
        out_targetLength = in_targetBufferLength - 1;
        return PGO_CONV_CHAR_TRUNCATION;
    }
    out_targetLength = lengthNeeded;*/
    return ORCL_CONV_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
int ORCLTimeToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const TDWExactNumericType& in_source,
    int16_t in_sourcePrecision)
{
    /*size_t lengthNeeded; // (don't include null terminator in needed length)
    if (in_source.Fraction == 0)
    {
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            "%.2hu:%.2hu:%.2hu",
            in_source.Hour,
            in_source.Minute,
            in_source.Second);
    }
    else
    {
        // Remove trailing zeros from milliseconds
        simba_uint32 fraction = in_source.Fraction;
        while (fraction % 10 == 0 && fraction != 0) {
            fraction /= 10;
        }
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            "%.2hu:%.2hu:%.2hu.%.u",
            in_source.Hour,
            in_source.Minute,
            in_source.Second,
            fraction);
    }

    if (in_targetBufferLength <= lengthNeeded)
    {
        out_targetLength = in_targetBufferLength - 1;
        return PGO_CONV_CHAR_TRUNCATION;
    }
    out_targetLength = lengthNeeded;*/
    return ORCL_CONV_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
int ORCLTimeStampToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const TDWTimestamp& in_source,
    int16_t in_sourcePrecision)
{
    /*bool isBC = in_source.Year < 0;

    size_t lengthNeeded; // (don't include null terminator in needed length)
    if (in_source.Year > 9999)
    {
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            "9999-12-31 00:00:00");
    }
    else if (in_source.Fraction == 0)
    {
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            isBC ? "%.2hu-%.2hu-%.2hu %.2hu:%.2hu:%.2hu BC" : "%.2hu-%.2hu-%.2hu %.2hu:%.2hu:%.2hu",
            isBC ? (-1 * in_source.Year) : in_source.Year,
            in_source.Month,
            in_source.Day,
            in_source.Hour,
            in_source.Minute,
            in_source.Second);
    }
    else
    {
        // Remove trailing zeros from milliseconds
        simba_uint32 fraction = in_source.Fraction;
        while (fraction % 10 == 0 && fraction != 0) {
            fraction /= 10;
        }
        lengthNeeded = snprintf(in_target,
            in_targetBufferLength,
            isBC ? "%.2hu-%.2hu-%.2hu %.2hu:%.2hu:%.2hu.%.u BC" : "%.2hu-%.2hu-%.2hu %.2hu:%.2hu:%.2hu.%.u",
            isBC ? (-1 * in_source.Year) : in_source.Year,
            in_source.Month,
            in_source.Day,
            in_source.Hour,
            in_source.Minute,
            in_source.Second,
            fraction);
    }

    if (in_targetBufferLength <= lengthNeeded)
    {
        out_targetLength = in_targetBufferLength - 1;
        return PGO_CONV_CHAR_TRUNCATION;
    }
    out_targetLength = lengthNeeded;*/
    return ORCL_CONV_SUCCESS;
}


///////////////////////////////////////////////////////////////////////////////////////////////////
// Precision used for float is 6
// https://www.postgresql.org/docs/11/datatype-numeric.html
// https://docs.aws.amazon.com/redshift/latest/dg/r_Numeric_types201.html
int ORCLFloatToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const simba_double32 in_source,
    int16_t in_sourcePrecision)
{
    /*size_t lengthNeeded;
    if (in_source == std::numeric_limits<double>::infinity())
    {
        lengthNeeded = snprintf(
            in_target,
            in_targetBufferLength,
            REDSHIFT_MAX_DOUBLE);
    }
    else
    {
        lengthNeeded = snprintf(
            in_target,
            in_targetBufferLength,
            "%.6g",
            in_source);
    }
    if (in_targetBufferLength <= lengthNeeded)
    {
        out_targetLength = in_targetBufferLength - 1;
        return PGO_CONV_CHAR_TRUNCATION;
    }
    out_targetLength = lengthNeeded;*/
    return ORCL_CONV_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Precision used for double is 15
// https://www.postgresql.org/docs/11/datatype-numeric.html
// https://docs.aws.amazon.com/redshift/latest/dg/r_Numeric_types201.html
int ORCLDoubleToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const simba_double64 in_source,
    int16_t in_sourcePrecision)
{
    /*size_t lengthNeeded;
    if (in_source == std::numeric_limits<double>::infinity())
    {
        lengthNeeded = snprintf(
            in_target,
            in_targetBufferLength,
            REDSHIFT_MAX_DOUBLE);
    }
    else
    {
        lengthNeeded = snprintf(
            in_target,
            in_targetBufferLength,
            "%.15g",
            in_source);
    }
    if (in_targetBufferLength <= lengthNeeded)
    {
        out_targetLength = in_targetBufferLength - 1;
        return PGO_CONV_CHAR_TRUNCATION;
    }
    out_targetLength = lengthNeeded;*/
    return ORCL_CONV_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
int ConvertStringToDate(
    const char* in_source,
    size_t in_sourceLength,
    int16_t in_sourcePrecision,
    TDWExactNumericType& io_target)
{
    /*int maxLength = 10;
    int yearMonthSeparatorIndex = 4;
    int monthDaySeparatorIndex = 7;

    if ('-' == in_source[0])
    {
        yearMonthSeparatorIndex++;
        monthDaySeparatorIndex++;
        in_sourceLength--;
    }
    if (NULL == in_source || 10 > in_sourceLength)
    {
        return PGO_CONV_INVALID_DATETIME_FORMAT;
    }

    // Check whether date has BC Era specified 
    if (('B' == in_source[in_sourceLength - 2]) &&
        ('C' == in_source[in_sourceLength - 1]))
    {
        io_target.Year *= -1;
        maxLength += 2;
    }

    if (maxLength < in_sourceLength)
    {
        return PGO_CONV_INVALID_DATETIME_OVERFLOW;
    }

    // Validate the length and then the separators.
    if ((TDW_DATE_SEPARATOR != in_source[yearMonthSeparatorIndex]) ||
        (TDW_DATE_SEPARATOR != in_source[monthDaySeparatorIndex]))
    {
        return PGO_CONV_INVALID_DATETIME_FORMAT;
    }

    // Perform the actual conversion.
    bool wasConversionSuccessful =
        NumberConverter::ConvertFourDigitStringToInteger(in_source, io_target.Year) &&
        NumberConverter::ConvertTwoDigitStringToInteger(in_source + yearMonthSeparatorIndex + 1, io_target.Month) &&
        NumberConverter::ConvertTwoDigitStringToInteger(in_source + monthDaySeparatorIndex + 1, io_target.Day);

    if (!wasConversionSuccessful)
    {
        return PGO_CONV_INVALID_DATETIME_FORMAT;
    }*/

    return ORCL_CONV_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
int ConvertStringToTimestamp(
    const char* in_source,
    size_t in_sourceLength,
    int16_t in_sourcePrecision,
    TDWTimestamp& io_target)

{
    /*if (NULL == in_source || 7 > in_sourceLength)
    {
        // The value is NULL or there is not enough to determine if the value is a date or 
        // timestamp.
        return PGO_CONV_INVALID_DATETIME_FORMAT;
    }

    // Check whether timestamp has BC Era specified 
    bool isBCEra = false;

    if (('B' == in_source[in_sourceLength - 2]) &&
        ('C' == in_source[in_sourceLength - 1]))
    {
        in_sourceLength = in_sourceLength - 3;
        isBCEra = true;
    }

    // Check whether timestamp has timezone specified 
    if (('+' == in_source[in_sourceLength - 3]) ||
        ('-' == in_source[in_sourceLength - 3]))
    {
        in_sourceLength = in_sourceLength - 3;
    }

    // Does this timestamp value have a date component?
    if (TDW_DATE_SEPARATOR == in_source[4])
    {
        // Verify the length of the date component.
        simba_uint8 dateLength = 10u;
        if (dateLength > in_sourceLength)
        {
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }

        // Validate the date separators.
        if ((TDW_DATE_SEPARATOR != in_source[4]) ||
            (TDW_DATE_SEPARATOR != in_source[7]))
        {
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }

        const simba_char* const yearStart = in_source;
        const simba_char* const monthStart = in_source + 5;
        const simba_char* const dayStart = in_source + 8;

        // Perform the actual conversion.
        bool wasConversionSuccessful =
            NumberConverter::ConvertFourDigitStringToInteger(yearStart, io_target.Year) &&
            NumberConverter::ConvertTwoDigitStringToInteger(monthStart, io_target.Month) &&
            NumberConverter::ConvertTwoDigitStringToInteger(dayStart, io_target.Day);

        if (!wasConversionSuccessful)
        {
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }

        if (wasConversionSuccessful && isBCEra)
        {
            io_target.Year *= -1;
        }

        // Adjust the length now that the date has been extracted.
        in_sourceLength -= dateLength;
        in_source += dateLength;

        if (0 == in_sourceLength)
        {
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }
        else if (' ' != *in_source)
        {
            // There are still characters left (a time section) but no space separator.
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }

        // Skip over the space.
        in_sourceLength--;
        in_source++;
    }
    else
    {
        return PGO_CONV_INVALID_DATETIME_FORMAT;
    }

    // Does this timestamp have an optional time section?
    if (0u < in_sourceLength)
    {
        if ((8u > in_sourceLength) || (18u < in_sourceLength))
        {
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }

        // Validate the separators first.
        if ((TDW_TIME_SEPARATOR != in_source[2]) ||
            (TDW_TIME_SEPARATOR != in_source[5]))
        {
            return PGO_CONV_INVALID_DATETIME_FORMAT;
        }

        // Perform the actual conversion.
        bool wasConversionSuccessful =
            NumberConverter::ConvertTwoDigitStringToInteger(in_source, io_target.Hour) &&
            NumberConverter::ConvertTwoDigitStringToInteger(in_source + 3, io_target.Minute) &&
            NumberConverter::ConvertTwoDigitStringToInteger(in_source + 6, io_target.Second);

        // Check if there is a fraction.
        if (8u < in_sourceLength)
        {
            if (TDW_TS_FRACTIONAL_SEPARATOR == in_source[8])
            {
                // Check whether the value after the separator is valid.
                // It should be composed of only digits.

                const simba_char* const fractionStart = in_source + 9;
                const simba_size_t fractionLength = in_sourceLength - 9;

                for (simba_size_t i = 0; i < fractionLength; ++i)
                {
                    if (!NumberConverter::IsDigit(fractionStart[i]))
                    {
                        return ORCL_CONV_INVALID_DATETIME_FORMAT;
                    }
                }

                try
                {
                    io_target.Fraction = NumberConverter::ConvertStringToUInt32(
                        fractionStart,
                        fractionLength,
                        false);

                    // If the number of fractional digits was less than 9, multiply by 10 repeatedly
                    // to convert to nanoseconds.
                    io_target.Fraction *= static_cast<simba_uint32>(simba_pow10<simba_uint32>(
                        static_cast<simba_uint32>(18u - in_sourceLength)));
                }
                catch (ErrorException&)
                {
                    wasConversionSuccessful = false;
                }
            }
            else
            {
                // There is some invalid ending to the timestamp string.
                wasConversionSuccessful = false;
            }
        }
        else
        {
            // Default to 0 for the fraction.
            io_target.Fraction = 0u;
        }

        if (!wasConversionSuccessful)
        {
            return ORCL_CONV_INVALID_DATETIME_FORMAT;
        }
    }
    else
    {
        // Set the time portion to all zeroes.
        io_target.Hour = 0;
        io_target.Minute = 0;
        io_target.Second = 0;
        io_target.Fraction = 0;
    }
    */
    return ORCL_CONV_SUCCESS;
}