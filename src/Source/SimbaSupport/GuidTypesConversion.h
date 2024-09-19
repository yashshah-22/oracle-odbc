// =================================================================================================
///  @file GuidTypesConversion.h
///
///  Definition of utility conversion functions used in common by various GUID types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_GUIDTYPECONVERSION_H_
#define _SIMBA_SUPPORT_GUIDTYPECONVERSION_H_

#include "CRTFunctionSafe.h"
#include "ConversionFunctors/CvtLength.h"
#include "IConversionListener.h"
#include "TypeDefines.h"
#include "UnicodeStringTypesConversion.h"

namespace Simba
{
namespace Support
{
namespace GuidTypesConversion
{
    /// @brief Convert a GUID type to a character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertGuidToChar(
        const void* in_source,
        const simba_signed_native&,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {

        // Determine if there is truncation.
        if ((GUID_DISPLAY_SIZE + 1) > io_targetLength)
        {
            // There's not enough room to store the GUID as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        const TDWGuid* sourceGuid = static_cast<const TDWGuid*>(in_source);
        sourceGuid->ToCharArray(in_target, true);

        // Set the target length to the expected size even if the result was truncated.
        io_targetLength = CvtLength::MakeLength(GUID_DISPLAY_SIZE);
    }

    /// @brief Convert a C GUID type to a Sql character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertGuidToSqlChar(
        const void* in_source,
        const simba_signed_native&,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // Determine if there is truncation.
        if ((GUID_DISPLAY_SIZE) > io_targetLength)
        {
            // There's not enough room to store the GUID as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        const TDWGuid* sourceGuid = static_cast<const TDWGuid*>(in_source);
        sourceGuid->ToCharArray(in_target, false);

        // Set the target length to the expected size even if the result was truncated.
        io_targetLength = CvtLength::MakeLength(GUID_DISPLAY_SIZE);

    }

    /// @brief Convert a GUID to a wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertGuidToWChar(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener)
    {
        const simba_uint8 CODE_UNIT_SIZE = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        simba_signed_native wcharLength = CODE_UNIT_SIZE * (GUID_DISPLAY_SIZE + 1);

        if (wcharLength > CvtLength::GetLength(io_targetLength))
        {
            // There's not enough room to store the GUID as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        simba_char buffer[GUID_DISPLAY_SIZE];
        const TDWGuid* sourceGuid = static_cast<const TDWGuid*>(in_source);
        sourceGuid->ToCharArray(buffer, false);

        // Convert ASCII string to target encoding.
        if (UnicodeStringTypesConversion::ConvertFromChar(
            buffer,
            static_cast<simba_int32>(GUID_DISPLAY_SIZE),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }
    }

    /// @brief Convert a C GUID to a Sql wide character type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_sourceLength      Source buffer length.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertGuidToSqlWChar(
        const void* in_source,
        const simba_signed_native&,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener)
    {
        const simba_uint8 CODE_UNIT_SIZE = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        simba_signed_native wcharLength = CODE_UNIT_SIZE * GUID_DISPLAY_SIZE;

        if (wcharLength > CvtLength::GetLength(io_targetLength))
        {
            // There's not enough room to store the GUID as char.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        simba_char buffer[GUID_DISPLAY_SIZE];
        const TDWGuid* sourceGuid = static_cast<const TDWGuid*>(in_source);
        sourceGuid->ToCharArray(buffer, false);

        // Convert ASCII string to target encoding.
        if (UnicodeStringTypesConversion::ConvertToSqlFromChar(
            buffer,
            static_cast<simba_int32>(GUID_DISPLAY_SIZE),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }
    }

    /// @brief Convert a SQL GUID to a C GUID type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    inline void ConvertSqlGuidToCGuid(
        const TDWGuid* in_source,
        SQLGUID* in_target,
        simba_signed_native& io_targetLength)
    {
        // Set the target length to the expected size even if the result was truncated.
        io_targetLength = CvtLength::MakeLength(sizeof(SQLGUID));

        if (NULL != in_target)
        {
            in_target->Data1 = in_source->Data1;
            in_target->Data2 = in_source->Data2;
            in_target->Data3 = in_source->Data3;
            simba_memcpy(in_target->Data4, sizeof(in_target->Data4), in_source->Data4, TDW_GUID_NUM_DATA4_BYTES);
        }
    }

    /// @brief Convert a C GUID to a SQL GUID type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    inline void ConvertCGuidToSqlGuid(
        const SQLGUID* in_source,
        TDWGuid* in_target,
        simba_signed_native& io_targetLength)
    {
        assert(in_target);

        // Set the target length to the expected size even if the result was truncated.
        io_targetLength = CvtLength::MakeLength(sizeof(TDWGuid));

        in_target->Data1 = in_source->Data1;
        in_target->Data2 = in_source->Data2;
        in_target->Data3 = in_source->Data3;
        simba_memcpy(in_target->Data4, sizeof(in_target->Data4), in_source->Data4, TDW_GUID_NUM_DATA4_BYTES);
        in_target->IsValid = true;
    }

}
}
}

#endif