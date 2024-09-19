// =================================================================================================
///  @file FixedTypesConversion.h
///
///  Definition of utility conversion functions used in common by various fixed types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_FIXEDTYPECONVERSION_H_
#define _SIMBA_SUPPORT_FIXEDTYPECONVERSION_H_

#include "CRTFunctionSafe.h"
#include "ConversionFunctors/CvtLength.h"
#include "ConversionUtilities.h"
#include "IConversionListener.h"

namespace Simba
{
namespace Support
{
namespace FixedTypesConversion
{ 
    /// @brief Get the size of an attribute in a given type.
    /// @param T    Structure type.
    /// @param F    Public attribute in T.
#define member_sizeof(T,F) sizeof(((T *)0)->F)

    /// @brief Compute the size of a SQL_TIME value.
    /// The serialized size of SQL_TIME is the sum of the sizes of its members.
    /// This is done instead of a straight memcpy to avoid padding issues.
#define TIME_BINARY_SIZE (member_sizeof(TDWTime, Hour) + member_sizeof(TDWTime, Minute) + member_sizeof(TDWTime, Second) + member_sizeof(TDWTime, Fraction))

    /// @brief Class containing helper functions and function templates aimed to convert 
    /// to/from fixed length type values.

    /// @brief Convert a fixed type to a binary type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename SourceT>
    inline void ConvertToBinary(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(!CvtLength::IsNull(in_sourceLength));

        if (static_cast<simba_signed_native>(sizeof(SourceT)) > io_targetLength)
        {
            // There's not enough room to store the bit as binary.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Set the length of the data we're about to copy.
            io_targetLength = CvtLength::MakeLength(sizeof(SourceT));

            // Copy the data from the source to target buffer.
            simba_memcpy(in_target, sizeof(SourceT), in_source, io_targetLength);
        }
    }

    /// @brief Convert a fixed type to a TDWTime type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToTDWTime(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(!CvtLength::IsNull(in_sourceLength));

        simba_signed_native capacity = io_targetLength;
        if (TIME_BINARY_SIZE > io_targetLength)
        {
            // There's not enough room to store the time as binary.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Set the length of the data we're about to copy.
            io_targetLength = CvtLength::MakeLength(TIME_BINARY_SIZE);

            // Copy the data from the source to target buffer.
            const TDWTime& sourceBuff = *reinterpret_cast<const TDWTime*>(in_source);
            simba_byte* targetBuff = reinterpret_cast<simba_byte*>(in_target);
            simba_memcpy(targetBuff, capacity, &sourceBuff.Hour, sizeof(sourceBuff.Hour));
            targetBuff += sizeof(sourceBuff.Hour);
            capacity -= sizeof(sourceBuff.Hour);
            simba_memcpy(targetBuff, capacity, &sourceBuff.Minute, sizeof(sourceBuff.Minute));
            targetBuff += sizeof(sourceBuff.Minute);
            capacity -= sizeof(sourceBuff.Minute);
            simba_memcpy(targetBuff, capacity, &sourceBuff.Second, sizeof(sourceBuff.Second));
            targetBuff += sizeof(sourceBuff.Second);
            capacity -= sizeof(sourceBuff.Second);
            simba_memcpy(targetBuff, capacity, &sourceBuff.Fraction, sizeof(sourceBuff.Fraction));
        }

    }

}
}
}

#endif