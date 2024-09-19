// =================================================================================================
///  @file BitTypesConversion.h
///
///  Implementation of the Class BitTypesConversion.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_BITTYPECONVERSION_H_
#define _SIMBA_SUPPORT_BITTYPECONVERSION_H_

#include "IConversionListener.h"
#include "ConversionUtilities.h"
#include "UnicodeStringTypesConversion.h"

namespace Simba
{
namespace Support
{
namespace BitTypesConversion
{
#define BIT_ARRAY_SIZE 2 // bit + '\0'
#define BIT_SIZE 1
    /// @brief Convert a SQL bit to a C character type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToChar(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        if (BIT_ARRAY_SIZE > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Convert the bit to char.
            simba_char* targetBuffer = static_cast<simba_char*> (in_target);

            targetBuffer[0] = (0 == in_bit) ? '0' : '1';
            targetBuffer[1] = '\0';
        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = CvtLength::MakeLength(BIT_SIZE); // Ignore '\0'
    }

    
    /// @brief Convert a C bit to a SQL character type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCToSqlChar(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // target length needs to be at least 1, not including '\0'  
        if (1 > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            // Convert the bit to char.
            simba_char* targetBuffer = static_cast<simba_char*> (in_target);

            targetBuffer[0] = (0 == in_bit) ? '0' : '1';
        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = CvtLength::MakeLength(BIT_SIZE);
    }

    /// @brief Convert a bit to a wide character type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToWChar(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener)
    {
        // Convert the bit to char. We don't need room for the NUL-terminator.
        simba_char targetBuffer[BIT_SIZE];
        targetBuffer[0] = (0 == in_bit) ? '0' : '1';

        if (UnicodeStringTypesConversion::ConvertFromChar(
            targetBuffer,
            static_cast<simba_int32> (BIT_SIZE),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }
    }

    /// @brief Convert a C bit to a SQL wide character type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    /// @param in_targetEncoding    Encoding of the driver manager that will be used to convert 
    ///                             result from ASCII.
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertCToSqlWChar(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        const EncodingType& in_targetEncoding,
        IConversionListener& in_listener)
    {
        // Convert the bit to char. We don't need room for the NUL-terminator.
        simba_char targetBuffer[BIT_SIZE];
        targetBuffer[0] = (0 == in_bit) ? '0' : '1';

        if (UnicodeStringTypesConversion::ConvertToSqlFromChar(
            targetBuffer,
            static_cast<simba_int32> (BIT_SIZE),
            in_target,
            io_targetLength,
            in_targetEncoding))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }
    }

    /// @brief Convert a bit to a numeric type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToNumeric(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {

        // Get expected length of the numeric struct.
        const simba_signed_native NUMERIC_LENGTH =
            CvtLength::MakeLength(sizeof(SQL_NUMERIC_STRUCT));

        if (NUMERIC_LENGTH > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            SQL_NUMERIC_STRUCT* numeric = static_cast<SQL_NUMERIC_STRUCT*> (in_target);

            // Zero out data.
            memset(numeric, 0, NUMERIC_LENGTH); // Can we just zero out numeric->val?

            numeric->sign = 1;
            numeric->scale = 0;
            numeric->precision = 1;

            numeric->val[0] = in_bit;
        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = NUMERIC_LENGTH;
    }

    /// @brief Convert a bit to an exact numeric type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    inline void ConvertToExactNumeric(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {

        const simba_signed_native EXACT_NUMERIC_LENGTH =
            CvtLength::MakeLength(sizeof(TDWExactNumericType));

        if (EXACT_NUMERIC_LENGTH > CvtLength::GetLength(io_targetLength))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            TDWExactNumericType numeric(in_bit);
            *static_cast<TDWExactNumericType*> (in_target) = numeric;
        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = EXACT_NUMERIC_LENGTH;

    }

    /// @brief Convert a bit to a primitive type.
    /// 
    /// @param in_bit               Bit to convert.
    /// @param in_target            Target buffer.
    /// @param io_targetLength      Target buffer length.
    ///
    /// @param in_listener          Object that will hold warnings or errors.
    template <typename DestT>
    inline void ConvertToPrimitive(
        const simba_byte& in_bit,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {

        const simba_signed_native DEST_TYPE_SIZE = CvtLength::MakeLength(sizeof(DestT));

        if (DEST_TYPE_SIZE > io_targetLength)
        {
            // There's not enough room to store the bit as the destination type.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else
        {
            *static_cast<DestT*> (in_target) = in_bit;
        }

        // Set the target length to the expected size even if conversion wasn't successful.
        io_targetLength = DEST_TYPE_SIZE;

    }
}
}
}

#endif