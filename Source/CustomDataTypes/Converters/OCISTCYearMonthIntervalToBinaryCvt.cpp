// =================================================================================================
///  @file OCISTCYearMonthIntervalToBinaryCvt.cpp
///
///  Implementation of the class OCISTCYearMonthIntervalToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCYearMonthIntervalToBinaryCvt.h"

#include "SqlCData.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
ConversionResult* OCISTCYearMonthIntervalToBinaryCvt::Convert(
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
    in_target.SetConvertedLength(4);

    if (4 > static_cast<simba_unsigned_native>(in_target.GetMetadata()->GetCapacity()))
    {
        // There's not enough room to store it as binary. Note that this isn't the same as the spec,
        // but error here anyway to avoid having to alter the binary length.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set the length of the buffer.
    in_target.SetLength(4);

    TDWYearMonthInterval* interval = reinterpret_cast<TDWYearMonthInterval*>(in_source.GetBuffer());

    // The TD format uses 2 bytes for the year, so check that it will fit.
    if (SIMBA_INT16_MAX < interval->Year)
    {
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    simba_byte* targetBuffer = reinterpret_cast<simba_byte*>(in_target.GetBufferAtOffset());

    if (interval->IsNegative)
    {
        if (0 == interval->Year)
        {
            // Negate the month, since the year is zero.
            *reinterpret_cast<simba_int16*>(targetBuffer) = static_cast<simba_int16>(interval->Year);
            *reinterpret_cast<simba_int16*>(targetBuffer + 2) = -static_cast<simba_int16>(interval->Month);
        }
        else
        {
            // Negate the year.
            *reinterpret_cast<simba_int16*>(targetBuffer) = -static_cast<simba_int16>(interval->Year);
            *reinterpret_cast<simba_int16*>(targetBuffer + 2) = static_cast<simba_int16>(interval->Month);
        }
    }
    else
    {
        *reinterpret_cast<simba_int16*>(targetBuffer) = static_cast<simba_int16>(interval->Year);
        *reinterpret_cast<simba_int16*>(targetBuffer + 2) = static_cast<simba_int16>(interval->Month);
    }

    return NULL;
}
