// =================================================================================================
///  @file BinaryTypesConversion.h
///
///  Definition of utility conversion functions used in common by various binary types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_BINARYTYPECONVERSION_H_
#define _SIMBA_SUPPORT_BINARYTYPECONVERSION_H_

#include "IConversionListener.h"
#include "ConversionUtilities.h"
#include "ConversionFunctors/CvtLength.h"
#include "SupportException.h"
#include "TypeConverter.h"

namespace Simba
{
namespace Support
{
namespace BinaryTypesConversion
{
    /// @brief Convert a binary type to a character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToChar(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // Determine if there is truncation.
        simba_signed_native numChars = in_sourceLength * 2;

        const simba_signed_native originalTargetLength = io_targetLength;

        // Set the target length to the expected size even if the result was truncated.
        io_targetLength = CvtLength::MakeLength(numChars);

        if ((numChars + 1) > CvtLength::GetLength(originalTargetLength))
        {
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());

            // Use the shorter length, with a space for the NULL terminator.
            numChars = (0 < originalTargetLength) ? (originalTargetLength - 1) : originalTargetLength;
        }

        // Get a pointer to the target and source.
        simba_char* targetPtr = static_cast<simba_char*>(in_target);
        assert(targetPtr);
        const simba_byte* const sourcePtr = static_cast<const simba_byte*>(in_source);
        assert(sourcePtr);

        // We always convert an even number of bytes.
        // https://msdn.microsoft.com/en-us/library/ms713559%28v=vs.85%29.aspx
        const simba_unsigned_native numBytes = numChars / 2;
        TypeConverter::ConvertToHexString(sourcePtr, numBytes, targetPtr);

        // NULL terminate the string.
        targetPtr[numChars] = '\0';
    }

    /// @brief Convert a binary to a wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToWChar(
        const void* in_source,
        const simba_signed_native& in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener)
    {
        // Determine if there is truncation.
        simba_signed_native numChars = in_sourceLength * 2;

        const simba_uint8 CODE_UNIT_SIZE = 
            EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        simba_signed_native wcharLength = CODE_UNIT_SIZE * (numChars + 1);
            
        const simba_signed_native originalTargetLength = io_targetLength;

        // Set the length of the conversion as if there was enough space, excluding the NULL.
        io_targetLength = CvtLength::MakeLength(wcharLength - CODE_UNIT_SIZE);

        bool bufferTooSmall = false;

        if (wcharLength > CvtLength::GetLength(originalTargetLength))
        {
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION());
                
            // Recompute the number of characters to convert and wide character length.
            wcharLength = originalTargetLength;
            numChars = ((originalTargetLength - CODE_UNIT_SIZE) / CODE_UNIT_SIZE) & 0xFFFFFFFE;
            bufferTooSmall = true;
        }

        // Get a pointer to the target and source.
        // The target buffer does not need to be NULL-terminated.
        AutoArrayPtr<simba_char> sourceAsAsciiBuffer(numChars);
        simba_char* sourceAsAsciiPtr = sourceAsAsciiBuffer.Get();
        const simba_byte* sourcePtr = static_cast<const simba_byte*>(in_source);
        assert(sourcePtr);

        // We always convert an even number of bytes.
        // https://msdn.microsoft.com/en-us/library/ms713559%28v=vs.85%29.aspx
        const simba_unsigned_native numBytes = numChars / 2;
        TypeConverter::ConvertToHexString(sourcePtr, numBytes, sourceAsAsciiPtr);

        // Convert ASCII string to target encoding.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        if (!converter->ConvertFromASCIIString(
            sourceAsAsciiBuffer.Get(),
            static_cast<simba_int32> (numChars),
            in_target,
            static_cast<simba_int32> (wcharLength),
            in_targetEncoding,
            true))
        {
            assert(bufferTooSmall);
        }

    }

}
}
}

#endif