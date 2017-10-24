// =================================================================================================
///  @file OCISTCDaySecondIntervalToBinaryCvt.cpp
///
///  Implementation of the class OCISTCDaySecondIntervalToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCDaySecondIntervalToBinaryCvt.h"

#include "SqlCData.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
ConversionResult* OCISTCDaySecondIntervalToBinaryCvt::Convert(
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
    in_target.SetConvertedLength(10);

    if (10 > static_cast<simba_unsigned_native>(in_target.GetMetadata()->GetCapacity()))
    {
        // There's not enough room to store it as binary. Note that this isn't the same as the spec,
        // but error here anyway to avoid having to alter the binary length.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set the length of the buffer.
    in_target.SetLength(10);

    TDWDaySecondInterval* interval = reinterpret_cast<TDWDaySecondInterval*>(in_source.GetBuffer());
    simba_int32 fraction = static_cast<simba_int32>(interval->Fraction);

    // TD only supports up to 6 precision for the interval, so truncate the additional precision.
    ConversionResult* result = NULL;
    if (6 > in_source.GetMetadata()->GetPrecision())
    {
        // Determine by how much the value needs to be adjusted.
        ub4 adjustment = static_cast<ub4>(simba_pow10(in_source.GetMetadata()->GetPrecision() - 6));

        // Check if a significant digit was truncated.
        if (0 != (fraction % adjustment))
        {
            if (interval->IsNegative)
            {
                result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
            }
            else
            {
                result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
            }
        }

        // Do the actual truncation.
        fraction /= adjustment;
    }

    // TODO: Deal with negative intervals?

    // Format is <secondsFrac:int><day:short><hour:short><minute:short>
    // Copy the values to the target.
    simba_byte* targetBuffer = reinterpret_cast<simba_byte*>(in_target.GetBufferAtOffset());
    *reinterpret_cast<simba_int32*>(targetBuffer) = (interval->Second * 1000000) + fraction;
    targetBuffer += sizeof(simba_int32);
    *reinterpret_cast<simba_int16*>(targetBuffer) = interval->Day;
    targetBuffer += sizeof(simba_int16);
    *reinterpret_cast<simba_int16*>(targetBuffer++) = interval->Hour;
    targetBuffer += sizeof(simba_int16);
    *reinterpret_cast<simba_int16*>(targetBuffer) = interval->Minute;

    return result;
}
