// =================================================================================================
///  @file VariableTypesConversion.h
///
///  Definition of utility conversion functions used in common by various variable types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_VARIABLETYPECONVERSION_H_
#define _SIMBA_SUPPORT_VARIABLETYPECONVERSION_H_

#include "CRTFunctionSafe.h"
#include "ConversionFunctors/CvtLength.h"
#include "ConversionUtilities.h"
#include "IConversionListener.h"

namespace Simba
{
namespace Support
{
namespace VariableTypesConversion
{
    /// @brief Convert a SQL data to a C data when they are both of identical variable types.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertSqlToCIdent(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        const simba_signed_native length(CvtLength::GetLength(in_sourceLength));
        if (NULL != in_target)
        {
            if (length > io_targetLength)
            {
                simba_memcpy(in_target, io_targetLength, in_source, io_targetLength);

                in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
            }
            else
            {
                simba_memcpy(in_target, io_targetLength, in_source, length);

                if (CvtLength::IsTruncated(in_sourceLength))
                {
                    in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
                }
            }
        }
        // Set target length to expected length, ignoring truncation.
        io_targetLength = CvtLength::MakeLength(length);
    }

    /// @brief Convert a C data to a SQL data when they are both of identical variable types.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCToSqlIdent(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        assert(in_source);

        const simba_signed_native length(CvtLength::GetLength(in_sourceLength));
        if (NULL != in_target)
        {
            if (length > io_targetLength)
            {
                // The output buffer is smaller than the input one.
                // Set the target data to indicate that a truncation is occurring. For C to SQL 
                // conversion, the output length should indicate the length of the data that was
                // actually copied in the target.
                simba_memcpy(in_target, io_targetLength, in_source, io_targetLength);
                io_targetLength = CvtLength::MakeTruncated(io_targetLength);

                in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
            }
            else
            {
                // The output buffer is large enough to contain the input data, so no truncation 
                // has occurred.
                simba_memcpy(in_target, io_targetLength, in_source, length);
                io_targetLength = CvtLength::MakeLength(length);
            }
        }
        else
        {
            // There is no target so nothing was copied.
            io_targetLength = CvtLength::MakeLength(0);
        }
    }
}
}
}

#endif