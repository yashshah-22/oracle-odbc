// =================================================================================================
///  @file OCISTCRealToBinaryCvt.cpp
///
///  Implementation of the class OCISTCRealToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISTCRealToBinaryCvt.h"

#include "SqlCData.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
ConversionResult* OCISTCRealToBinaryCvt::Convert(SqlData& in_source, SqlCData& in_target)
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

    // Upcast to a 64bit approximate numeric.
    *reinterpret_cast<simba_double64*>(in_target.GetBufferAtOffset()) =
        *reinterpret_cast<simba_double32*>(in_source.GetBuffer());

    return NULL;
}
