// =================================================================================================
///  @file OCISTCCharToBinaryCvt.cpp
///
///  Implementation of the class OCISTCCharToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCCharToBinaryCvt.h"

#include "SqlCData.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
ConversionResult* OCISTCCharToBinaryCvt::Convert(SqlData& in_source, SqlCData& in_target)
{
    if (in_source.IsNull())
    {
        in_target.SetNull(true);
        return false;
    }

    in_target.SetNull(false);

    // This is highly specific to TD, and should probably not be here for long types.
    simba_unsigned_native rawLength = in_source.GetLength();
    assert(rawLength <= SIMBA_UINT16_MAX);

    // Include the +2 for the length indicator.
    simba_unsigned_native binaryLength = rawLength + 2;

    // Set the length the value would occupy before truncation.
    in_target.SetConvertedLength(binaryLength);

    if (binaryLength > static_cast<simba_unsigned_native>(in_target.GetMetadata()->GetCapacity()))
    {
        // There's not enough room to store it as binary. Note that this isn't the same as the spec,
        // but error here anyway to avoid having to alter the binary length.
        return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
    }

    // Set the length of the buffer, including the length indicator.
    in_target.SetLength(binaryLength);
    simba_byte* targetBuffer = reinterpret_cast<simba_byte*>(in_target.GetBufferAtOffset());

    // Copy the length indicator.
    *reinterpret_cast<simba_uint16*>(targetBuffer) = static_cast<simba_uint16>(rawLength);

    // Copy the actual data.
    memcpy(targetBuffer + sizeof(simba_uint16), in_source.GetBuffer(), rawLength);

    return NULL;
}
