// =================================================================================================
///  @file OCISTCTimestampToBinaryCvt.cpp
///
///  Implementation of the class OCISTCTimestampToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCTimestampToBinaryCvt.h"

#include "OCICustomTimestamp.h"
#include "OCITimestampBuffer.h"
#include "SqlCData.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
ConversionResult* OCISTCTimestampToBinaryCvt::Convert(SqlData& in_source, SqlCData& in_target)
{
    if (in_source.IsNull())
    {
        in_target.SetNull(true);
        return false;
    }

    in_target.SetNull(false);

    // Set the length the value would occupy before truncation.
    in_target.SetConvertedLength(10);

    if (10 > static_cast<simba_unsigned_native>(in_target.GetMetadata()->GetCapacity()))
    {
        // There's not enough room to store it as binary. Note that this isn't the same as the spec,
        // but error here anyway to avoid having to alter the binary length.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set the length of the buffer, including the length indicator.
    in_target.SetLength(10);

    const OCITimestampBuffer* timestamp = 
        reinterpret_cast<OCICustomTimestamp*>(&in_source)->GetInternalBuffer();
    OCIDateTime* srcBuffer = *reinterpret_cast<OCIDateTime**>(timestamp->m_dataBuffer);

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

    // Format is <secondsFrac:int><year:short><month:byte><day:byte><hour:byte><minute:byte>

    // TD only supports up to 6 precision for timestamp, so truncate the additional precision.
    ConversionResult* result = NULL;
    if (6 > in_source.GetMetadata()->GetPrecision())
    {
        // Determine by how much the value needs to be adjusted.
        ub4 adjustment = static_cast<ub4>(simba_pow10(in_source.GetMetadata()->GetPrecision() - 6));

        // Check if a significant digit was truncated.
        if (0 != (fraction % adjustment))
        {
            result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
        }

        // Do the actual truncation.
        fraction /= adjustment;
    }

    // Copy the values to the target.
    simba_byte* targetBuffer = reinterpret_cast<simba_byte*>(in_target.GetBufferAtOffset());
    *reinterpret_cast<simba_int32*>(targetBuffer) = (second * 1000000) + fraction;
    targetBuffer += sizeof(simba_int32);
    *reinterpret_cast<simba_int16*>(targetBuffer) = year;
    targetBuffer += sizeof(simba_int16);
    *reinterpret_cast<simba_byte*>(targetBuffer++) = month;
    *reinterpret_cast<simba_byte*>(targetBuffer++) = day;
    *reinterpret_cast<simba_byte*>(targetBuffer++) = hour;
    *reinterpret_cast<simba_byte*>(targetBuffer) = minute;

    return result;
}
