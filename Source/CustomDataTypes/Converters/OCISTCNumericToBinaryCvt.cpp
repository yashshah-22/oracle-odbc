// =================================================================================================
///  @file OCISTCNumericToBinaryCvt.cpp
///
///  Implementation of the class OCISTCNumericToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCNumericToBinaryCvt.h"

#include "OCICustomNumeric.h"
#include "SqlCData.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
template <typename T>
ConversionResult* OCISTCNumericToBinaryCvt<T>::Convert(SqlData& in_source, SqlCData& in_target)
{
    if (in_source.IsNull())
    {
        in_target.SetNull(true);
        return false;
    }

    in_target.SetNull(false);

    // Set the length the value would occupy before truncation.
    in_target.SetConvertedLength(sizeof(T));

    if (sizeof(T) > static_cast<simba_unsigned_native>(in_target.GetMetadata()->GetCapacity()))
    {
        // There's not enough room to store it as binary. Note that this isn't the same as the spec,
        // but error here anyway to avoid having to alter the binary length.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set the length of the buffer.
    in_target.SetLength(sizeof(T));

    const simba_byte* buffer = reinterpret_cast<OCICustomNumeric*>(&in_source)->GetInternalBuffer();
    assert(buffer);

    // Get the length of the value, minus the sign/scale byte.
    simba_uint8 length = *buffer - 1;

    // Next byte is the Exponent. The MSB is the sign bit: 1 for positive numbers, 0 for
    // negative numbers.
    const simba_uint8 sign = *(++buffer) & 128;

    // Get the base-100 digit for the exponent.
    simba_int8 scale = *reinterpret_cast<const simba_int8*>(buffer);

    // Get the target pointer and reset it.
    T* targetBuffer = reinterpret_cast<T*>(in_target.GetBufferAtOffset());
    *targetBuffer = 0;

    // Accumulate the values from the Oracle numeric.
    if (sign)
    {
        // Positive values.
        while (length--)
        {
            *targetBuffer += ((*(++buffer) / 10u) % 10u);
            *targetBuffer += ((*buffer - 1) % 10u);
        }
    }
    else
    {
        // Negative values.
        while (length--)
        {
            simba_byte temp = 101u - *(++buffer);
            *targetBuffer += ((temp / 10u) % 10u);
            *targetBuffer += (temp % 10u);
        }

        *targetBuffer *= -1;
    }

    return NULL;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
template <>
ConversionResult* OCISTCNumericToBinaryCvt<simba_byte*>::Convert(
    SqlData& in_source, 
    SqlCData& in_target)
{
    if (in_source.IsNull())
    {
        in_target.SetNull(true);
        return false;
    }

    in_target.SetNull(false);

    // Set the length the value would occupy before truncation.
    in_target.SetConvertedLength(SQL_MAX_NUMERIC_LEN);

    if (SQL_MAX_NUMERIC_LEN > static_cast<simba_unsigned_native>(in_target.GetMetadata()->GetCapacity()))
    {
        // There's not enough room to store it as binary. Note that this isn't the same as the spec,
        // but error here anyway to avoid having to alter the binary length.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set the length of the buffer.
    in_target.SetLength(SQL_MAX_NUMERIC_LEN);

    TDWExactNumericType* numeric = reinterpret_cast<TDWExactNumericType*>(in_source.GetBuffer());
    simba_byte* targetBuffer = reinterpret_cast<simba_byte*>(in_target.GetBufferAtOffset());

    // Zero out the bytes that won't be set in the memcpy.
    memset(targetBuffer, 0, SQL_MAX_NUMERIC_LEN);

    // What about the sign?
    // Copy over the actual value.
    //memcpy(targetBuffer, numeric->Word, (numeric->Size - 1) * sizeof(simba_uint16));
    simba_uint32 buffer[SQL_MAX_NUMERIC_LEN];
    simba_uint64 size = ((SQL_MAX_NUMERIC_LEN - 1) * sizeof(simba_uint32));
    numeric->GetByteArray(buffer, size);
    memcpy(targetBuffer, buffer, size);
    

    return NULL;
}

// Template Instantiations =========================================================================
// MAINTENANCE NOTE:
// Template instantiations _MUST_ come after the definition for portability reasons.
namespace Simba
{
namespace OracleOCI
{
    template class OCISTCNumericToBinaryCvt<simba_byte>;
    template class OCISTCNumericToBinaryCvt<simba_int16>;
    template class OCISTCNumericToBinaryCvt<simba_int32>;
    template class OCISTCNumericToBinaryCvt<simba_int64>;
}
}
