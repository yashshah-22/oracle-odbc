/// =================================================================================================
///  @file PrimitiveTypesConversion.h
///
///  Definition of utility conversion functions used in common by various primitive types (e.g. 
///  integer, float).
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================


#ifndef _SIMBA_SUPPORT_PRIMITIVE_TYPES_CONVERSION_H_
#define _SIMBA_SUPPORT_PRIMITIVE_TYPES_CONVERSION_H_


#include "ConversionFunctors/CvtLength.h"
#include "SingleRowConversionListener.h"
#include "NumericTypesConversion.h"
#include "NumberConverter.h"
#include "TypeDefines.h"
#include "TypedDataWrapperDefns.h"
#include "StringTypesConversion.h"


#include <limits>


namespace Simba
{
namespace Support
{
namespace PrimitiveTypesConversion
{
    // Helpers =====================================================================================
    ////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Converts integer types into string.
    ///
    /// After calling this function, io_targetBuffer points to the next position after converted value,
    /// and data is 0 in the case of success and positive otherwise.
    /// 
    /// @param io_targetBuffer      Reference of a pointer to the buffer. (NOT OWN)
    /// @param io_data              The integer value to be converted.
    /// @param in_targetBufferEnd   Pointer to the next position after buffer. (NOT OWN)
    ////////////////////////////////////////////////////////////////////////////////////////////////
    template<typename SourceT>
    inline void IntToCharHelper(
        simba_char*& io_targetBuffer,
        SourceT& io_data,
        const simba_char* in_targetBufferEnd)
    {
        assert(in_targetBufferEnd);

        do
        {
            *(io_targetBuffer++) = static_cast<simba_char>(io_data % 10 + '0');
            io_data /= 10;
        } while ((io_data > 0) && (io_targetBuffer < in_targetBufferEnd));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Reverses a string in place.
    ///
    /// @param in_reverseStart       Pointer to the beginning of the string. (inclusive) (NOT OWN)
    /// @param in_reverseEnd         Pointer to the end of the string. (inclusive) (NOT OWN)
    ////////////////////////////////////////////////////////////////////////////////////////////////
    inline void CharReverseHelper(simba_char* in_reverseStart, simba_char* in_reverseEnd)
    {
        assert(in_reverseStart);
        assert(in_reverseEnd);

        while (in_reverseStart < in_reverseEnd)
        {
            std::swap(*(in_reverseStart++), *(in_reverseEnd--));
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Converts the integer data into char assuming the target buffer is already set up.
    ///
    /// @tparam FROM_TYPE       Actual type of the source data
    /// @tparam FROM_CLASS      Class of the source data object
    /// @param in_source        Source data object. (NOT OWN)
    /// @param in_target        Target data buffer. (NOT OWN)
    /// @param in_capacity      Capacity of the target buffer.
    /// @param out_length       The length written to the buffer.
    ////////////////////////////////////////////////////////////////////////////////////////////////
    template<typename SourceT>
    inline bool ConvertIntToCharHelper(
        SourceT in_source,
        void* in_target,
        const simba_unsigned_native in_capacity,
        simba_signed_native& out_length,
        IConversionListener& in_listener)
    {
        simba_char* targetBuffer = reinterpret_cast<simba_char*>(in_target);

        if ((0 == in_capacity) || (NULL == targetBuffer))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return false;
        }

        simba_char* targetBufferStart = targetBuffer;
        simba_char* targetBufferEnd = targetBuffer + in_capacity;
        simba_int16 negative = 0;

        bool sourceIsSigned = std::numeric_limits<SourceT>::is_signed;

        if (sourceIsSigned)
        {
            if (0 == in_source)
            {
                *(targetBuffer++) = '0';
            }
            else if (0 > in_source)
            {
                negative = 1;
                *(targetBuffer++) = '-';

                while ((in_source < 0) && (targetBuffer < targetBufferEnd))
                {
                    *(targetBuffer++) = '0' - (in_source % 10);
                    in_source /= 10;
                }
            }
        }

        if ((!sourceIsSigned) || (0 < in_source))
        {
            IntToCharHelper(targetBuffer, in_source, targetBufferEnd);
        }

        out_length = static_cast<simba_uint32>(targetBuffer - targetBufferStart);

        // Checks if the buffer pointer reached the end without room for the null-terminator,
        // or in_source is still positive (ran out of buffer room)
        if ((targetBuffer == targetBufferEnd) || (0 < in_source))
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return false;
        }

        *targetBuffer = '\0';

        CharReverseHelper(targetBufferStart + negative, targetBuffer - 1);
        return true;

    }

    // @brief Convert SQL primitive type to C type when both data types are equivalent (i.e. 
    //        no range or other checks needed).
    //
    // @param in_source         Pointer to the source data.
    // @param in_sourceLength   Source length.
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    template <typename DataT>
    inline void ConvertIdentical(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength)
    {
        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));

        io_targetLength = CvtLength::MakeLength(sizeof(DataT));

        if (in_target)
        {
			simba_memcpy(in_target, sizeof(DataT), in_source, sizeof(DataT));
        }
    }

    // @brief Convert SQL primitive type to C type when the target has a lower maximum than the
    //        source.
    //
    // @param in_source         Pointer to the source data.
    // @param in_sourceLength   Source length.
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename SourceT, typename TargetT>
    inline void ConvertWithMax(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // The Windows include files defines the max/min macros that are then wrongly used to 
        // replace the declaration of the max/min function from 
        // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
        // taking two parameters. The max/min macro are undefined here to avoid this clash.
#undef max

        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));
        assert(std::numeric_limits<SourceT>::is_integer);
        assert(std::numeric_limits<TargetT>::is_integer);

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        // Maximum range checking.
        SourceT sourceValue = *static_cast<const SourceT*>(in_source);
        if (static_cast<SourceT>(std::numeric_limits<TargetT>::max()) < sourceValue)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }

        if (in_target)
        {
			//Note: in_target pointer can be non-aligned as it can come from application, so casting it to Primitive type TargetT*
			//      and assigning a value can cause an error on some platforms where alignment is needed for
			//       primitive types. So, instead use a temporary value of type TargetT to do the implicit conversion
			//       from type SourceT, then do the memcopy.
			TargetT targetValueAligned = static_cast<TargetT>(sourceValue);
			simba_memcpy(in_target, sizeof(TargetT), &targetValueAligned, sizeof(TargetT));
        }
    }

    // @brief Convert SQL primitive type to C type when the target has a higher minimum than the
    //        source.
    //
    // @param in_source         Pointer to the source data.
    // @param in_sourceLength   Source length.
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename SourceT, typename TargetT>
    inline void ConvertWithMin(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // The Windows include files defines the min macro that is then wrongly used to replace the 
        // declaration of the min function from std::numeric_limits<>::min(), meaning this latter is 
        // expected as a function with two parameters.
        // This min macro is undefined here to avoid this clash.
#undef min

        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));
        assert(std::numeric_limits<SourceT>::is_integer);
        assert(std::numeric_limits<TargetT>::is_integer);

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        // Minimum range checking.
        SourceT sourceValue = *static_cast<const SourceT*>(in_source);
        if (static_cast<SourceT>(std::numeric_limits<TargetT>::min()) > sourceValue)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        if (in_target)
        {
			//Note: in_target pointer can be non-aligned as it can come from application, so casting it to Primitive type TargetT*
			//      and assigning a value can cause an error on some platforms where alignment is needed for
			//       primitive types. So, instead use a temporary value of type TargetT to do the implicit conversion
			//       from type SourceT, then do the memcopy.
			TargetT targetValueAligned = static_cast<TargetT>(sourceValue);
			simba_memcpy(in_target, sizeof(TargetT), &targetValueAligned, sizeof(TargetT));
        }
    }

    // @brief Convert SQL primitive type to C type with range check.
    //
    // @param in_source         Pointer to the source data.
    // @param in_sourceLength   Source length.
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename SourceT, typename TargetT>
    inline void ConvertWithRange(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // The Windows include files defines the max/min macros that are then wrongly used to
        // replace the declaration of the max/min function from 
        // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
        // taking two parameters. The max/min macro are undefined here to avoid this clash.
#undef min
#undef max

        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));
        assert(std::numeric_limits<SourceT>::is_integer);
        assert(std::numeric_limits<TargetT>::is_integer);

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));
        SourceT sourceValue = *static_cast<const SourceT*>(in_source);

        // Maximum range checking.            
        if (static_cast<SourceT>(std::numeric_limits<TargetT>::max()) < sourceValue)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }

        // Minimum range checking.            
        if (static_cast<SourceT>(std::numeric_limits<TargetT>::min()) > sourceValue)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        if (in_target)
        {
			//Note: in_target pointer can be non-aligned as it can come from application, so casting it to Primitive type TargetT*
			//      and assigning a value can cause an error on some platforms where alignment is needed for
			//       primitive types. So, instead use a temporary value of type TargetT to do the implicit conversion
			//       from type SourceT, then do the memcopy.
			TargetT targetValueAligned = static_cast<TargetT>(sourceValue);
			simba_memcpy(in_target, sizeof(TargetT), &targetValueAligned, sizeof(TargetT));
        }
    }

    // @brief Convert SQL primitive type to C bit type
    //
    // @param in_source         Source data.
    // @param out_bitValue      Output value after conversion to bit.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename T>
    inline void ConvertIntToBit(
        T in_source,
        simba_byte& out_bitValue,
        IConversionListener& in_listener)
    {
        if (1 < in_source)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
            return;
        }
        else if (0 > in_source)
        {
            in_listener.Post(
                ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
            return;
        }

        out_bitValue = static_cast<simba_byte>(in_source);
    }

    // @brief Convert SQL primitive type to C char type
    //
    // @param in_source         Pointer to the source data.        
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename SourceT>
    inline void ConvertIntToChar(
        const void* in_source,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        simba_signed_native length = 0;

        if (in_target)
        {
            ConvertIntToCharHelper<SourceT>(
                *static_cast<const SourceT*>(in_source),
                in_target,
                io_targetLength,
                length,
                in_listener);
        }
        else
        {
            simba_char scratch[BIGINT_DISPLAY_SIZE + 1];
            ConvertIntToCharHelper<SourceT>(
                *static_cast<const SourceT*>(in_source),
                scratch,
                sizeof(scratch),
                length,
                in_listener);
        }

        io_targetLength = CvtLength::MakeLength(length);
    }

    // @brief Convert SQL primitive type to C wchar type
    //
    // @param in_source         Pointer to the source data.        
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename SourceT>
    inline void ConvertIntToWChar(
        const void* in_source,
        simba_uint32 ,
        void* in_target,
        simba_signed_native& io_targetLength,
        EncodingType in_targetEncoding,
        IConversionListener& in_listener)
    {
        // Convert to an ASCII string.
        simba_char asciiBuffer[BIGINT_DISPLAY_SIZE + 1];
        simba_signed_native length = 0;
        if (ConvertIntToCharHelper<SourceT>(
            *static_cast<const SourceT*>(in_source),
            asciiBuffer,
            BIGINT_DISPLAY_SIZE + 1,
            length,
            in_listener))
        {
            // Convert to a Unicode string.
            if (UnicodeStringTypesConversion::ConvertFromChar(
                asciiBuffer,
                static_cast<simba_uint32>(length),
                in_target,
                io_targetLength,
                in_targetEncoding))
            {
                in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
                return;
            }

            io_targetLength = CvtLength::MakeLength(io_targetLength);
        }
    }

    template <typename SourceT>
    inline void ConvertIntToNumeric(
        const void* in_source,
        void* in_target,
        simba_int16 in_targetPrecision,
        simba_int16 in_targetScale,
        IConversionListener& in_listener)
    {
        assert(in_source);
        SourceT sourceValue = *static_cast<const SourceT*>(in_source);
        TDWExactNumericType senNumeric = sourceValue;
        NumericTypesConversion::ConvertToExactNumeric(
            &senNumeric,
            static_cast<SQL_NUMERIC_STRUCT*>(in_target),
            in_targetPrecision,
            in_targetScale,
            in_listener);
    }

    // @brief Convert SQL primitive/approx.num type to C approx.num/primitive type when the target has a lower maximum than the
    //        source.
    //
    // @param in_source         Pointer to the source data.
    // @param in_sourceLength   Source length.
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    // @param in_listener       Listener in which to post possible conversion error/warning 
    //                          (only one per conversion is allowed).
    template <typename SourceT, typename TargetT>
    inline void ConvertApproxNumToApproxNum(
        const void* in_source,
        simba_signed_native in_sourceLength,
        void* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener&)
    {
        assert(in_source);
        assert(!CvtLength::IsNull(in_sourceLength));

        io_targetLength = CvtLength::MakeLength(sizeof(TargetT));

        if (in_target)
        {
            *static_cast<TargetT*>(in_target) =
                static_cast<TargetT>(*static_cast<const SourceT*>(in_source));
        }
    }

    // @brief Convert a C bit value to a SQL fixed type value.
    //
    // @param in_source         Pointer to the source data.
    // @param in_target         Pointer to target data.
    // @param io_targetLength   Target length before (input) and after (output) conversion.
    template <TDWType SqlTargetTDW>
    inline void ConvertCBitToSqlFixedTypes(
        const void* in_source,
        void* in_target,
        simba_signed_native& io_targetLength)
    {
        io_targetLength = CvtLength::MakeLength(
            sizeof(typename TDWTypeMapping<SqlTargetTDW>::DataType));
        *reinterpret_cast<typename TDWTypeMapping<SqlTargetTDW>::DataType*>(in_target) =
            *reinterpret_cast<const simba_byte*>(in_source);
    }
}
}
}


#endif /* _SIMBA_SUPPORT_PRIMITIVE_TYPES_CONVERSION_H_ */
