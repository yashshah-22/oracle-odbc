// =================================================================================================
///  @file OCISTCTimestampTZToCharCvt.cpp
///
///  Implementation of the class OCISTCTimestampTZToCharCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCTimestampTZToCharCvt.h"

#include "AutoArrayPtr.h"
#include "EncodingInfo.h"
#include "IWStringConverter.h"
#include "OCICustomTimestamp.h"
#include "OCITimestampBuffer.h"
#include "NumberConverter.h"
#include "SqlCData.h"
#include "TypeDefines.h"

using namespace Simba::OracleOCI;

namespace Simba
{
namespace OracleOCI
{
// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
template <typename StringT>
ConversionResult* OCISTCTimestampTZToCharCvt<StringT>::Convert(
    SqlData& in_source, 
    SqlCData& in_target)
{
    assert(false);
    return NULL;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
template <>
ConversionResult* OCISTCTimestampTZToCharCvt<simba_char*>::Convert(
    SqlData& in_source, 
    SqlCData& in_target)
{
    if (in_source.IsNull())
    {
        in_target.SetNull(true);
        return false;
    }

    in_target.SetNull(false);

    const OCITimestampBuffer* timestamp = 
        reinterpret_cast<OCICustomTimestamp*>(&in_source)->GetInternalBuffer();
    assert(timestamp);

    simba_uint32 length = 0;
    const simba_int16 precision = in_source.GetMetadata()->GetPrecision();

    if (0 == precision)
    {
        length = TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE + 8;
    }
    else
    {
        length = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + precision + 8;
    }

    OCIDateTime* srcBuffer = *reinterpret_cast<OCIDateTime**>(timestamp->m_bufferAtRow);

    // Fetch the date section of the timestamp.
    sb2 year;
    ub1 month;
    ub1 day;

    sword err = OCIDateTimeGetDate(
        timestamp->m_context->m_envHandle,
        timestamp->m_context->m_errorHandle,
        srcBuffer,
        &year,
        &month,
        &day);
    CHK_OCI_SUCCESS(timestamp->m_context->m_errorHandle, err);

    // Fetch the time section of the timestamp.
    ub1 hour;
    ub1 minute;
    ub1 second;
    ub4 fraction;

    err = OCIDateTimeGetTime(
        timestamp->m_context->m_envHandle,
        timestamp->m_context->m_errorHandle,
        srcBuffer,
        &hour,
        &minute,
        &second,
        &fraction);
    CHK_OCI_SUCCESS(timestamp->m_context->m_errorHandle, err);

    simba_uint8 negativeOffset = 0;
    if (0 > year)
    {
        // Add a space for the negative sign.
        negativeOffset = 1;
        ++length;
    }

    // Set the length that would be used if there was no truncation, excluding the NULL terminator.
    in_target.SetConvertedLength(length - 1);

    simba_uint32 capacity = static_cast<simba_uint32>(in_target.GetMetadata()->GetCapacity());

    if (length > capacity)
    {
        // There's not enough room to store the timestamp as char. Don't do fractional truncation
        // as the timezone would be truncated.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set actual length.
    in_target.SetLength(length);

    simba_char* targetBuffer = reinterpret_cast<simba_char*>(in_target.GetBufferAtOffset());

    // Fill with zeros so that if a number is less than the set digits, it will be left-padded with
    // 0.
    memset(targetBuffer, '0', length - 1);

    // Convert the number.
    if (0 > year)
    {
        // Add the negative sign.
        *targetBuffer++ = '-';
        NumberConverter::ConvertToString(year * -1, 5, targetBuffer);
    }
    else
    {
        NumberConverter::ConvertToString(year, 5, targetBuffer);
    }

    targetBuffer[4] = TDW_DATE_SEPARATOR;
    NumberConverter::ConvertToString(month, 3, targetBuffer + 5);
    targetBuffer[7] = TDW_DATE_SEPARATOR;
    NumberConverter::ConvertToString(day, 3, targetBuffer + 8);
    targetBuffer[10] = ' ';
    NumberConverter::ConvertToString(hour, 3, targetBuffer + 11);
    targetBuffer[13] = TDW_TIME_SEPARATOR;
    NumberConverter::ConvertToString(minute, 3, targetBuffer + 14);
    targetBuffer[16] = TDW_TIME_SEPARATOR;
    NumberConverter::ConvertToString(second, 3, targetBuffer + 17);

    // Update the target pointer.
    targetBuffer += 19;

    ConversionResult* result = NULL;

    // Copy the fraction over.
    if (0 != precision)
    {
        targetBuffer[0] = TDW_TS_FRACTIONAL_SEPARATOR;

        simba_char buffer[TDW_TS_MAX_FRACTION_PRECISION + 1];
        memset(buffer, '0', TDW_TS_MAX_FRACTION_PRECISION);

        NumberConverter::ConvertToString(fraction, TDW_TS_MAX_FRACTION_PRECISION + 1, buffer);

        // Test if any non-zero digits are truncated.
        for (simba_size_t i = precision; i < TDW_TS_MAX_FRACTION_PRECISION; ++i)
        {
            if ('0' != buffer[i])
            {
                // A non-zero digit was truncated.
                result = ConversionResult::STRING_TRUNCATION_CONV_RESULT();
                break;
            }
        }

        // Copy over the fraction.
        memcpy(targetBuffer + 1, buffer, precision);
        targetBuffer += precision;
    }

    // Get the timezone offset.
    sb1 hourOffset;
    sb1 minuteOffset;
    err = OCIDateTimeGetTimeZoneOffset(
        timestamp->m_context->m_envHandle,
        timestamp->m_context->m_errorHandle,
        srcBuffer,
        &hourOffset,
        &minuteOffset);
    CHK_OCI_SUCCESS(timestamp->m_context->m_errorHandle, err);

    // Set the space before the timezone.
    *(targetBuffer++) = ' ';

    // Set the sign when the hour is zero but the minute is positive.
    if (0 > hourOffset)
    {
        *(targetBuffer++) = '-';
        hourOffset *= -1;
    }
    else if ((0 == hour) && (0 > minuteOffset))
    {
        *(targetBuffer++) = '-';
        minuteOffset *= -1;
    }
    else
    {
        *(targetBuffer++) = '+';
    }

    // Set the timezone information.
    memset(targetBuffer, '0', 5);
    NumberConverter::ConvertToString<simba_int8>(hourOffset, 3, targetBuffer);
    targetBuffer[2] = ':';
    NumberConverter::ConvertToString<simba_int8>(minuteOffset, 3, targetBuffer + 3);

    return result;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
template <>
ConversionResult* OCISTCTimestampTZToCharCvt<wchar_t*>::Convert(
    SqlData& in_source, 
    SqlCData& in_target)
{
    if (in_source.IsNull())
    {
        in_target.SetNull(true);
        return false;
    }

    in_target.SetNull(false);

    const OCITimestampBuffer* timestamp = 
        reinterpret_cast<OCICustomTimestamp*>(&in_source)->GetInternalBuffer();
    assert(timestamp);

    simba_uint32 length = 0;
    const simba_int16 precision = in_source.GetMetadata()->GetPrecision();

    if (0 == precision)
    {
        length = TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE + 8;
    }
    else
    {
        length = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + precision + 8;
    }

    OCIDateTime* srcBuffer = *reinterpret_cast<OCIDateTime**>(timestamp->m_bufferAtRow);

    // Fetch the date section of the timestamp.
    sb2 year;
    ub1 month;
    ub1 day;

    sword err = OCIDateTimeGetDate(
        timestamp->m_context->m_envHandle,
        timestamp->m_context->m_errorHandle,
        srcBuffer,
        &year,
        &month,
        &day);
    CHK_OCI_SUCCESS(timestamp->m_context->m_errorHandle, err);

    // Fetch the time section of the timestamp.
    ub1 hour;
    ub1 minute;
    ub1 second;
    ub4 fraction;

    err = OCIDateTimeGetTime(
        timestamp->m_context->m_envHandle,
        timestamp->m_context->m_errorHandle,
        srcBuffer,
        &hour,
        &minute,
        &second,
        &fraction);
    CHK_OCI_SUCCESS(timestamp->m_context->m_errorHandle, err);

    simba_uint8 negativeOffset = 0;
    if (0 > year)
    {
        // Add a space for the negative sign.
        negativeOffset = 1;
        ++length;
    }

    EncodingType targetEncoding = in_target.GetMetadata()->GetEncoding();
    simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(targetEncoding);
    simba_unsigned_native wCharLength = length * codeUnitSize;

    // Set the length that would be used if there was no truncation, excluding the NULL terminator.
    in_target.SetConvertedLength(wCharLength - codeUnitSize);

    simba_uint32 capacity = static_cast<simba_uint32>(in_target.GetMetadata()->GetCapacity());

    if (wCharLength > capacity)
    {
        // There's not enough room to store the timestamp as char. Don't do fractional truncation
        // as the timezone would be truncated.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set actual length.
    in_target.SetLength(wCharLength);

    // Create a target buffer with space for the null terminator.
    AutoArrayPtr<simba_char> targetBufferPtr(length);
    simba_char* targetBuffer = targetBufferPtr.Get();

    // Fill with zeros so that if a number is less than the set digits, it will be left-padded with
    // 0.
    memset(targetBuffer, '0', length - 1);

    // Convert the number.
    if (0 > year)
    {
        // Add the negative sign.
        *targetBuffer++ = '-';
        NumberConverter::ConvertToString(year * -1, 5, targetBuffer);
    }
    else
    {
        NumberConverter::ConvertToString(year, 5, targetBuffer);
    }

    targetBuffer[4] = TDW_DATE_SEPARATOR;
    NumberConverter::ConvertToString(month, 3, targetBuffer + 5);
    targetBuffer[7] = TDW_DATE_SEPARATOR;
    NumberConverter::ConvertToString(day, 3, targetBuffer + 8);
    targetBuffer[10] = ' ';
    NumberConverter::ConvertToString(hour, 3, targetBuffer + 11);
    targetBuffer[13] = TDW_TIME_SEPARATOR;
    NumberConverter::ConvertToString(minute, 3, targetBuffer + 14);
    targetBuffer[16] = TDW_TIME_SEPARATOR;
    NumberConverter::ConvertToString(second, 3, targetBuffer + 17);

    // Update the target pointer.
    targetBuffer += 19;

    ConversionResult* result = NULL;

    // Copy the fraction over.
    if (0 != precision)
    {
        targetBuffer[0] = TDW_TS_FRACTIONAL_SEPARATOR;

        simba_char buffer[TDW_TS_MAX_FRACTION_PRECISION + 1];
        memset(buffer, '0', TDW_TS_MAX_FRACTION_PRECISION);

        NumberConverter::ConvertToString(fraction, TDW_TS_MAX_FRACTION_PRECISION + 1, buffer);

        // Test if any non-zero digits are truncated.
        for (simba_size_t i = precision; i < TDW_TS_MAX_FRACTION_PRECISION; ++i)
        {
            if ('0' != buffer[i])
            {
                // A non-zero digit was truncated.
                result = ConversionResult::STRING_TRUNCATION_CONV_RESULT();
                break;
            }
        }

        // Copy over the fraction.
        memcpy(targetBuffer + 1, buffer, precision);
        targetBuffer += precision;
    }

    // Get the timezone offset.
    sb1 hourOffset;
    sb1 minuteOffset;
    err = OCIDateTimeGetTimeZoneOffset(
        timestamp->m_context->m_envHandle,
        timestamp->m_context->m_errorHandle,
        srcBuffer,
        &hourOffset,
        &minuteOffset);
    CHK_OCI_SUCCESS(timestamp->m_context->m_errorHandle, err);

    // Set the space before the timezone.
    *(targetBuffer++) = ' ';

    // Set the sign when the hour is zero but the minute is positive.
    if (0 > hourOffset)
    {
        *(targetBuffer++) = '-';
        hourOffset *= -1;
    }
    else if ((0 == hour) && (0 > minuteOffset))
    {
        *(targetBuffer++) = '-';
        minuteOffset *= -1;
    }
    else
    {
        *(targetBuffer++) = '+';
    }

    // Set the timezone information.
    memset(targetBuffer, '0', 5);
    NumberConverter::ConvertToString<simba_int8>(hourOffset, 3, targetBuffer);
    targetBuffer[2] = ':';
    NumberConverter::ConvertToString<simba_int8>(minuteOffset, 3, targetBuffer + 3);

    // Convert ASCII string to target encoding.
    // The -1 in the source length is to remove the NUL-terminator.
    IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
    converter->ConvertFromASCIIString(
        targetBufferPtr.Get(), 
        length - 1, 
        in_target.GetBufferAtOffset(), 
        static_cast<simba_int32>(wCharLength), 
        targetEncoding);

    return result;
}

}
}
