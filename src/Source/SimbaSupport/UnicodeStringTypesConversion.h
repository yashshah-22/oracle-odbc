// =================================================================================================
///  @file UnicodeStringTypesConversion.h
///
///  Definition of utility conversion functions used in common by various unicode string types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_UNICODE_STRINGTYPESCONVERSION_H_
#define _SIMBA_SUPPORT_UNICODE_STRINGTYPESCONVERSION_H_

#include "IConversionListener.h"
#include "SingleRowConversionListener.h"
#include "ConversionFunctors/CvtLength.h"
#include "TypeDefines.h"
#include "EncodingInfo.h"
#include "AutoArrayPtr.h"
#include "IWStringConverter.h"
#include "IWStreamConverter.h"
#include "ConversionUtilities.h"


namespace Simba
{
namespace Support
{
namespace UnicodeStringTypesConversion
{
    /// @brief Convert an ASCII string to a NUL-terminated unicode string.
    ///
    /// @param in_source            The source ASCII buffer. (NOT OWN)
    /// @param in_sourceLength      The length of the buffer in bytes.
    /// @param in_target            The target object. 
    /// @param io_targetLength      The length of the target.
    /// @param in_targetEncoding    The encoding of the target.
    ///
    /// @return true if an error occurred; false otherwise.
    inline bool ConvertFromChar(
        const simba_char* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        bool in_nullTerminate = true)
    {
        assert(in_source);

        // Save the output buffer capacity.
        simba_signed_native capacity = CvtLength::GetLength(io_targetLength);

        // Set the capacity of the target.
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        io_targetLength = CvtLength::MakeLength(static_cast<simba_signed_native>(in_sourceLength * codeUnitSize));

        if (!in_target)
        {
            return false;
        }

        //in_target.SetLength((in_sourceLength + 1) * codeUnitSize);

        // Convert from ASCII to a Unicode string.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        return !converter->ConvertFromASCIIString(
            in_source,
            static_cast<simba_int32>(in_sourceLength),
            in_target,
            static_cast<simba_int32>(capacity),
            in_targetEncoding,
            in_nullTerminate);
    }
    /// @brief Convert an ASCII string to a NUL-terminated unicode string.
    ///
    /// @param in_source            The source ASCII buffer. (NOT OWN)
    /// @param in_sourceLength      The length of the buffer in bytes.
    /// @param in_target            The target object. 
    /// @param io_targetLength      The length of the target.
    /// @param in_targetEncoding    The encoding of the target.
    ///
    /// @return true if an error occurred; false otherwise.
    inline bool ConvertToSqlFromChar(
        const simba_char* in_source,
        simba_uint32 in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding)
    {
        assert(in_source);

        // Save the output buffer capacity.
        simba_signed_native capacity = CvtLength::GetLength(io_targetLength);

        // Set the capacity of the target.
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        io_targetLength = CvtLength::MakeLength(static_cast<simba_signed_native>(in_sourceLength * codeUnitSize));

        if (!in_target)
        {
            return false;
        }

        //in_target.SetLength((in_sourceLength + 1) * codeUnitSize);

        // Convert from ASCII to a Unicode string.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        return !converter->ConvertFromASCIIString(
            in_source,
            static_cast<simba_int32>(in_sourceLength),
            in_target,
            static_cast<simba_int32>(capacity),
            in_targetEncoding,
            false);
    }

    /// @brief Convert a wide character string to the correct source encoding.
    /// 
    /// @param in_source            Source buffer.
    /// @param io_sourceLength      Source buffer length.
    /// @param in_sourceEncoding    The encoding of the source string.
    /// 
    /// @return                     The string with correct encoding.    
    inline AutoArrayPtr<simba_char> ConvertToChar(
        const simba_char* in_source,
        simba_signed_native in_sourceLength,
        const EncodingType& in_sourceEncoding)
    {

        // Allocate a buffer to hold the ASCII string.
        // +1 code unit for the NUL-terminator.
        AutoArrayPtr < simba_char > newSource(
            in_sourceLength / EncodingInfo::GetNumBytesInCodeUnit(in_sourceEncoding) + 1);

        // Convert from a wide character string to an ASCII string.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        if (!converter->ConvertToASCIIString(
            in_source,
            static_cast<simba_int32>(in_sourceLength),
            in_sourceEncoding,
            newSource.Get(),
            static_cast<simba_int32>(newSource.GetLength())))
        {
            // An error occurred, no value will be attached.
            newSource.Attach(NULL, 0);
        }

        return newSource;

    }

}
}
}

#endif
