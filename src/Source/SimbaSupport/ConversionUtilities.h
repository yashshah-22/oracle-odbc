// =================================================================================================
///  @file ConversionUtilities.h
///
///  Definition of the class ConversionUtilities.
///
///  Copyright (C) 2010-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_CONVERSIONUTILITIES_H_
#define _SIMBA_SUPPORT_CONVERSIONUTILITIES_H_

#include "Simba.h"

#include "AutoArrayPtr.h"
#include "AutoPtr.h"
#include "EncodingInfo.h"
#include "IConversionListener.h"
#include "IWStreamConverter.h"
#include "IWStreamConverterFactory.h"
#include "IWStringConverter.h"
#include "NumberConverter.h"
#include "Platform.h"
#include "SqlData.h"
#include "SqlCData.h"
#include "SqlCTypeMetadata.h"
#include "TypedDataWrapperDefns.h"  // For TypeConversionResult enum


namespace Simba
{
namespace Support
{
    class IWarningListener;
    struct ExtendedConversionParams;
}
}

namespace Simba
{
namespace Support
{
    #define EXPONENTIAL_CHAR 'e'

    // The number of bytes at a maximum needed to store a simba_int64 with a null terminator.
    #define SIMBA_INT64_CHAR_BUFFER_SIZE 21

    /// @brief Check the source to determine if it's null, and set the target.
    ///
    /// @param SOURCE       The source SqlData or SqlCData object.
    /// @param TARGET       The target SqlData or SqlCData object.
    #define CHECK_RETURN_NULL(SOURCE, TARGET)                                                      \
    {                                                                                              \
        if ((SOURCE).IsNull())                                                                     \
        {                                                                                          \
            (TARGET).SetNull(true);                                                                \
            return NULL;                                                                           \
        }                                                                                          \
        else                                                                                       \
        {                                                                                          \
            (TARGET).SetNull(false);                                                               \
        }                                                                                          \
    }

    /// @brief Returns capacity of a SQL data object.
    ///
    /// @param in_data      SQL data object
    ///
    /// @return The capacity of its buffer in number of bytes.
    inline simba_unsigned_native GetCapacity(const SqlData& in_data)
    {
        return in_data.GetLength();
    }

    /// @brief Returns capacity of a SQL C data object.
    ///
    /// @param in_data      SQL C data object
    ///
    /// @return The capacity of its buffer in number of bytes.
    inline simba_unsigned_native GetCapacity(const SqlCData& in_data)
    {
        SIMBASSERT(in_data.GetMetadata());

        return in_data.GetMetadata()->GetCapacity();
    }

    inline bool IsBufferValid(const SqlData& in_data)
    {
        UNUSED(in_data);

        return true;
    }

    inline bool IsBufferValid(const SqlCData& in_data)
    {
        return in_data.IsBufferValid();
    }

    /// @brief Returns a pointer to the buffer of a SQL data object.
    ///
    /// @param in_data      SQL data object
    ///
    /// @return Pointer to the buffer.
    inline void* GetBuffer(SqlData& in_data)
    {
        return in_data.GetBuffer();
    }

    /// @brief Returns a pointer to the buffer of a SQL C data object.
    ///
    /// @param in_data      SQL C data object
    ///
    /// @return Pointer to the buffer.
    inline void* GetBuffer(SqlCData& in_data)
    {
        return in_data.GetBufferAtOffset();
    }

    /// @brief Returns the encoding of the given object.
    ///
    /// @param in_data      SQL data object
    ///
    /// @return The data encoding.
    inline EncodingType GetEncoding(SqlData& in_data)
    {
        return in_data.GetMetadata()->GetEncoding();
    }

    /// @brief Returns the encoding of the given object.
    ///
    /// @param in_data      SQL C data object
    ///
    /// @return The data encoding.
    inline EncodingType GetEncoding(SqlCData& in_data)
    {
        return in_data.GetMetadata()->GetEncoding();
    }

    /// @brief Sets the length of the buffer on the given object.
    ///
    /// @param in_data      SQL data object
    /// @param in_length    Length to set (must be equal or above 0).
    inline void SetLength(SqlData& in_data, simba_uint32 in_length)
    {
        in_data.SetLength(in_length);
    }

    /// @brief Does nothing to avoid calling SetLength on a SQL C data object.
    ///
    /// @param in_data      SQL C data object
    /// @param in_length    Length to set (must be equal or above 0).
    inline void SetLength(SqlCData& in_data, simba_uint32 in_length)
    {
        // Do nothing.
        UNUSED(in_data);
        UNUSED(in_length);
    }

    /// @brief Helper function to convert from char/wchar types to char/wchar types.
    ///
    /// @param in_sourceBuffer          The source buffer. (NOT OWN)
    /// @param in_sourceBufferLength    The source buffer length.
    /// @param in_sourceEncoding        The source buffer encoding.
    /// @param io_targetBuffer          The target buffer. (NOT OWN). If NULL, this method will
    ///                                 always return NULL.
    /// @param in_targetBufferLength    The target buffer length, only used if io_targetBuffer
    ///                                 is not NULL.
    /// @param in_targetEncoding        The target buffer encoding.
    /// @param out_copiedLength         The length of the converted data copied to io_targetBuffer. (NOT OWN)
    /// @param out_convertedLength      The total length of the converted data, not counting the NULL terminator.
    ///                                 If no truncation occurred, this will be the same as out_copiedLength (NOT OWN)
    /// @param in_nulTerminate          Should the destination data be nul terminated.
    /// @param io_converter             AutoPtr to store the converter in for caching for reuse.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    inline ConversionResult* ConvertCharHelper(
        void* in_sourceBuffer,
        simba_signed_native in_sourceBufferLength,
        EncodingType in_sourceEncoding,
        void* io_targetBuffer,
        simba_signed_native in_targetBufferLength,
        EncodingType in_targetEncoding,
        simba_signed_native* out_copiedLength,
        simba_signed_native* out_convertedLength,
        bool in_nulTerminate,
        AutoPtr<IWStreamConverter>& io_converter)
    {
        SIMBASSERT(out_copiedLength);

        // Should have enough space for at least the null terminator, if it has been requested.
        SIMBASSERT(!io_targetBuffer ||
            !in_nulTerminate ||
            (EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding) <= in_targetBufferLength));

        if (io_converter.IsNull() || !io_converter->CanConvert(in_sourceEncoding, in_targetEncoding))
        {
            IWStreamConverterFactory* converterFactory = Platform::GetPlatform()->GetWStreamConverterFactory();
            io_converter = converterFactory->MakeNewWStreamConverter(
                in_sourceEncoding,
                in_targetEncoding,
                in_nulTerminate);
        }
        else
        {
            io_converter->ReInitialize();
        }

        io_converter->SetSource(reinterpret_cast<simba_byte*>(in_sourceBuffer), in_sourceBufferLength);

        ConversionResult* result = NULL;
        if (io_targetBuffer)
        {
            io_converter->SetTarget(reinterpret_cast<simba_byte*>(io_targetBuffer), in_targetBufferLength);
            *out_copiedLength = io_converter->Convert(true);

            if (io_converter->HasTargetDataLeft())
            {
                result = ConversionResult::STRING_TRUNCATION_CONV_RESULT();
            }

            if (out_convertedLength)
            {
                *out_convertedLength = *out_copiedLength;
            }
        }
        else
        {
            *out_copiedLength = 0;

            if (out_convertedLength)
            {
                *out_convertedLength = 0;
            }
        }

        if (out_convertedLength && io_converter->HasTargetDataLeft())
        {
            // Now we have to convert anything remaining to find out the total length of the converted data.
            simba_byte scratchBuffer[1024];
            const simba_signed_native nullTerminatorBytes =
                in_nulTerminate ? EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding) : 0;
            for (;;)
            {
                io_converter->SetTarget(scratchBuffer, sizeof(scratchBuffer));

                if (SOURCE_FINISHED != io_converter->Convert(false))
                {
                    *out_convertedLength += sizeof(scratchBuffer) - nullTerminatorBytes;
                }
                else
                {
                    *out_convertedLength += io_converter->Convert(true);
                    break;
                }
            }
        }

        return result;
    }

    /// @brief Macro to make calling the convert interval function easier.
    ///
    /// @param in_source        The source SqlData to convert.
    /// @param io_target        The target SqlCData to convert to.
    /// @param TDW_CLASS        The interval class to convert from.
    /// @param LEADING_FIELD    The leading field of the SQL_INTERVAL_STRUCT to check for precision.
    /// @param INTERVAL_TYPE    The type of the interval being converted to.
    /// @param in_functor       The functor to perform the actual conversion.
    ///
    /// @return The result of the conversion; NULL if no error occurred.
    #define CALL_INTERVAL_CONVERT_STC(in_source, io_target, TDW_CLASS, LEADING_FIELD, INTERVAL_TYPE, in_functor)\
        SQL_INTERVAL_STRUCT* interval =                                                            \
            reinterpret_cast<SQL_INTERVAL_STRUCT*> (io_target.GetBufferAtOffset());                \
        return ConvertInterval<INTERVAL_TYPE>(                                                     \
            reinterpret_cast<TDW_CLASS*> (in_source.GetBuffer()),                                  \
            io_target,                                                                             \
            interval,                                                                              \
            interval->intval.LEADING_FIELD,                                                        \
            in_functor);

    /// @brief Helper function to convert from single field intervals to other interval types, in
    /// the direction of SQL to C.
    ///
    /// Note that the supplied functor should return any error code due to trailing field
    /// truncation.
    ///
    /// @param in_source        The source data to convert. (NOT OWN)
    /// @param io_target        The target data container to convert to.
    /// @param io_targetData    The target data to convert to. (NOT OWN)
    /// @param in_leadingField  The leading interval field to check for precision.
    /// @param in_functor       The functor to perform the conversion.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    ///
    /// TDWIntervalT is the source TDW*Interval type.
    /// IntervalTypeT is the target SQLINTERVAL enum value.
    /// FunctorT is the type of the functor to use. It should be picked up from in_functor and
    /// shouldn't need to be specified.
    template <SQLINTERVAL IntervalTypeT, class TDWIntervalT, class FunctorT>
    ConversionResult* ConvertInterval(
        TDWIntervalT* in_source,
        SqlCData& io_target,
        SQL_INTERVAL_STRUCT* io_targetData,
        const SQLUINTEGER& in_leadingField,
        FunctorT& in_functor)
    {
        // Get pointers to the source and target data.
        SIMBASSERT(io_targetData);
        SIMBASSERT(in_source);

        io_target.SetConvertedLength(sizeof(SQL_INTERVAL_STRUCT));

        if (sizeof(SQL_INTERVAL_STRUCT) > static_cast<simba_size_t> (io_target.GetMetadata()->GetCapacity()))
        {
            // There's not enough room to store the interval.
            return ConversionResult::NUMERIC_OUT_OF_RANGE_CONV_RESULT();
        }

        // Reset the target.
        memset(io_targetData, 0, sizeof(SQL_INTERVAL_STRUCT));
        io_targetData->interval_type = IntervalTypeT;
        io_targetData->interval_sign = (in_source->IsNegative) ? SQL_TRUE : SQL_FALSE;

        // Convert the type.
        ConversionResult* result = in_functor(in_source, io_targetData);

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do the
        // multiplication more than once or use a temporary variable. This is fine since the result
        // is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(static_cast<simba_uint32> (in_leadingField)) >
            io_target.GetMetadata()->GetLengthOrIntervalPrecision())
        {
            // Digits are truncated due to precision.
            delete result;
            if (in_source->IsNegative)
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_SMALL);
            }
            else
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_LARGE);
            }
        }

        return result;
    }

    /// @brief Macro to make calling the convert interval function easier.
    ///
    /// @param in_source        The source SqlCData to convert.
    /// @param io_target        The target SqlData to convert to.
    /// @param TDW_CLASS        The interval class to convert to.
    /// @param LEADING_FIELD    The leading field of the SQL_INTERVAL_STRUCT to check for precision.
    /// @param in_functor       The functor to perform the actual conversion.
    ///
    /// @return The result of the conversion; NULL if no error occurred.
    #define CALL_INTERVAL_CONVERT_CTS(in_source, io_target, TDW_CLASS, LEADING_FIELD, in_functor)  \
        SQL_INTERVAL_STRUCT* source =                                                              \
            reinterpret_cast<SQL_INTERVAL_STRUCT*> (in_source.GetBufferAtOffset());                \
        TDW_CLASS* interval = reinterpret_cast<TDW_CLASS*> (io_target.GetBuffer());                \
        return ConvertInterval(                                                                    \
            source,                                                                                \
            io_target,                                                                             \
            interval,                                                                              \
            interval->LEADING_FIELD,                                                               \
            in_functor);

    /// @brief Helper function to convert from single field intervals to other interval types, in
    /// the direction of C to SQL.
    ///
    /// Note that the supplied functor should return any error code due to trailing field
    /// truncation.
    ///
    /// @param in_source        The source data to convert. (NOT OWN)
    /// @param io_target        The target data container to convert to.
    /// @param io_targetData    The target data to convert to. (NOT OWN)
    /// @param in_leadingField  The leading interval field to check for precision.
    /// @param in_functor       The functor to perform the conversion.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    ///
    /// TDWIntervalT is the target TDW*Interval type.
    /// FunctorT is the type of the functor to use.
    template <class TDWIntervalT, class FunctorT>
    inline ConversionResult* ConvertInterval(
        SQL_INTERVAL_STRUCT* in_source,
        SqlData& io_target,
        TDWIntervalT* io_targetData,
        const simba_uint32& in_leadingField,
        FunctorT& in_functor)
    {
        // Get pointers to the source and target data.
        SIMBASSERT(io_targetData);
        SIMBASSERT(in_source);

        // Reset the target.
        memset(io_targetData, 0, sizeof(TDWIntervalT));
        io_targetData->IsNegative = (SQL_TRUE == in_source->interval_sign);

        // Convert the type.
        ConversionResult* result = in_functor(in_source, io_targetData);
        io_target.SetConvertedLength(sizeof(TDWIntervalT));

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do the
        // multiplication more than once or use a temporary variable. This is fine since the result
        // is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(in_leadingField) >
            io_target.GetMetadata()->GetLengthOrIntervalPrecision())
        {
            // Digits are truncated due to precision.
            delete result;
            if (SQL_TRUE == in_source->interval_sign)
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_SMALL);
            }
            else
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_LARGE);
            }
        }

        return result;
    }

    /// @brief Macro to make calling the convert interval function easier.
    ///
    /// @param in_source        The source SqlData to convert.
    /// @param SOURCE_CLASS     The interval class to convert from.
    /// @param io_target        The target SqlData to convert to.
    /// @param TARGET_CLASS     The interval class to convert to.
    /// @param LEADING_FIELD    The leading field of the TDW*Interval to check for precision.
    /// @param in_functor       The functor to perform the actual conversion.
    ///
    /// @return The result of the conversion; NULL if no error occurred.
    #define CALL_INTERVAL_CONVERT_STS(in_source, SOURCE_CLASS, io_target, TARGET_CLASS, LEADING_FIELD, in_functor)  \
        SOURCE_CLASS* source = reinterpret_cast<SOURCE_CLASS*> (in_source.GetBuffer());            \
        TARGET_CLASS* interval = reinterpret_cast<TARGET_CLASS*> (io_target.GetBuffer());          \
        return ConvertInterval(                                                                    \
            source,                                                                                \
            io_target,                                                                             \
            interval,                                                                              \
            interval->LEADING_FIELD,                                                               \
            in_functor);

    /// @brief Helper function to convert from single field intervals to other interval types, in
    /// the direction of SQL to SQL.
    ///
    /// Note that the supplied functor should return any error code due to trailing field
    /// truncation.
    ///
    /// @param in_sourceData    The source data to convert. (NOT OWN)
    /// @param io_target        The target data container to convert to.
    /// @param io_targetData    The target data to convert to. (NOT OWN)
    /// @param in_leadingField  The leading interval field to check for precision.
    /// @param in_functor       The functor to perform the conversion.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    ///
    /// SourceIntervalT is the source TDW*Interval class type.
    /// DestIntervalT is the target TDW*Interval class type.
    /// FunctorT is the type of the functor to use.
    template <class SourceIntervalT, class DestIntervalT, class FunctorT>
    inline ConversionResult* ConvertInterval(
        SourceIntervalT* in_sourceData,
        SqlData& io_target,
        DestIntervalT* io_targetData,
        const simba_uint32& in_leadingField,
        FunctorT& in_functor)
    {
        // Assert pointers to the source and target data.
        SIMBASSERT(in_sourceData);
        SIMBASSERT(io_targetData);

        // Reset the target.
        memset(io_targetData, 0, sizeof(DestIntervalT));
        io_targetData->IsNegative = in_sourceData->IsNegative;

        // Convert the type.
        ConversionResult* result = in_functor(in_sourceData, io_targetData);
        io_target.SetConvertedLength(sizeof(DestIntervalT));

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do
        // the multiplication more than once or use a temporary variable. This is fine since the
        // result is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(in_leadingField) >
            io_target.GetMetadata()->GetLengthOrIntervalPrecision())
        {
            // Digits are truncated due to precision.
            delete result;
            if (in_sourceData->IsNegative)
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_SMALL);
            }
            else
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_LARGE);
            }
        }

        return result;
    }

    /// @brief Macro to make calling the convert interval with seconds function easier.
    ///
    /// @param in_source        The source SqlData to convert.
    /// @param io_target        The target SqlCData to convert to.
    /// @param TDW_CLASS        The interval class to convert from.
    /// @param LEADING_FIELD    The leading field of the SQL_INTERVAL_STRUCT to check for precision.
    /// @param INTERVAL_TYPE    The type of the interval being converted to.
    /// @param in_functor       The functor to perform the actual conversion.
    ///
    /// @return The result of the conversion; NULL if no error occurred.
    #define CALL_INTERVAL_CONVERT_SECONDS_STC(in_source, io_target, TDW_CLASS, LEADING_FIELD, INTERVAL_TYPE, in_functor)\
        SQL_INTERVAL_STRUCT* interval =                                                            \
            reinterpret_cast<SQL_INTERVAL_STRUCT*> (io_target.GetBufferAtOffset());                \
        return ConvertIntervalWithSeconds<INTERVAL_TYPE>(                                          \
            in_source,                                                                             \
            reinterpret_cast<TDW_CLASS*> (in_source.GetBuffer()),                                  \
            io_target,                                                                             \
            interval,                                                                              \
            interval->intval.LEADING_FIELD,                                                        \
            in_functor);

    /// @brief Helper function to convert from intervals with seconds to other interval types with
    /// seconds, in the direction of SQL to C.
    ///
    /// Note that the supplied functor should return any error code due to trailing field
    /// truncation. This function will only check the precision of the fractional seconds.
    ///
    /// @param in_source        The source data container to convert.
    /// @param in_sourceData    The source data to convert. (NOT OWN)
    /// @param io_target        The target data container to convert to.
    /// @param io_targetData    The target data to convert to. (NOT OWN)
    /// @param in_leadingField  The leading interval field to check for precision.
    /// @param in_functor       The functor to perform the conversion.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    ///
    /// TDWIntervalT is the source TDW*Interval type.
    /// IntervalTypeT is the target SQLINTERVAL enum value.
    /// FunctorT is the type of the functor to use. It should be picked up from in_functor and
    /// shouldn't need to be specified.
    template <SQLINTERVAL IntervalTypeT, class TDWIntervalT, class FunctorT>
    ConversionResult* ConvertIntervalWithSeconds(
        SqlData& in_source,
        TDWIntervalT* in_sourceData,
        SqlCData& io_target,
        SQL_INTERVAL_STRUCT* io_targetData,
        const SQLUINTEGER& in_leadingField,
        FunctorT& in_functor)
    {
        // Get pointers to the source and target data.
        SIMBASSERT(io_targetData);
        SIMBASSERT(in_sourceData);

        // Reset the target.
        memset(io_targetData, 0, sizeof(SQL_INTERVAL_STRUCT));
        io_targetData->interval_type = IntervalTypeT;
        io_targetData->interval_sign = (in_sourceData->IsNegative) ? SQL_TRUE : SQL_FALSE;

        // Convert the type.
        AutoPtr<ConversionResult> result(in_functor(in_sourceData, io_targetData));

        // Fix seconds fraction precision, if the conversion was successful.
        if (result.IsNull())
        {
            simba_int16 sourcePrecision = in_source.GetMetadata()->GetPrecision();
            simba_int16 targetPrecision = io_target.GetMetadata()->GetPrecision();

            if (sourcePrecision > targetPrecision)
            {
                simba_uint32 adjustFactor =
                    static_cast<simba_uint32>(simba_pow10(sourcePrecision - targetPrecision));

                // If the part of fraction being removed is non-zero, it is truncated.
                if (0 != (io_targetData->intval.day_second.fraction % adjustFactor))
                {
                    if (in_sourceData->IsNegative)
                    {
                        result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                    }
                    else
                    {
                        result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                    }
                }

                io_targetData->intval.day_second.fraction /= adjustFactor;
            }
            else if (sourcePrecision < targetPrecision)
            {
                io_targetData->intval.day_second.fraction *=
                    static_cast<simba_uint32>(simba_pow10(targetPrecision - sourcePrecision));
            }
        }

        io_target.SetConvertedLength(sizeof(SQL_INTERVAL_STRUCT));

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do the
        // multiplication more than once or use a temporary variable. This is fine since the result
        // is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(static_cast<simba_uint32> (in_leadingField)) >
            io_target.GetMetadata()->GetLengthOrIntervalPrecision())
        {
            // Leading digits are truncated due to precision.
            if (in_sourceData->IsNegative)
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_SMALL);
            }
            else
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_LARGE);
            }
        }

        // Check the precision of the fractions field.
        if (NumberConverter::GetNumberOfDigits(static_cast<simba_uint32> (io_targetData->intval.day_second.fraction)) >
            io_target.GetMetadata()->GetPrecision())
        {
            // Fractional seconds are truncated due to precision.
            if (!result.IsNull())
            {
                // Allow any returned error/warning to take precedence over the fractional
                // truncation warning.
                return result.Detach();
            }

            // Check if anything is actually truncated.
            simba_uint32 divisor = static_cast<simba_uint32>(simba_pow10(
                TDW_INTERVAL_MAX_FRACTION_PRECISION - io_target.GetMetadata()->GetPrecision()));
            if (0 != (io_targetData->intval.day_second.fraction % divisor))
            {
                if (in_sourceData->IsNegative)
                {
                    return ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                }
                else
                {
                    return ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                }
            }
        }

        return result.Detach();
    }

    /// @brief Macro to make calling the convert interval with seconds function easier.
    ///
    /// @param in_source        The source SqlCData to convert.
    /// @param io_target        The target SqlData to convert to.
    /// @param TDW_CLASS        The interval class to convert to.
    /// @param LEADING_FIELD    The leading field of the SQL_INTERVAL_STRUCT to check for precision.
    /// @param in_functor       The functor to perform the actual conversion.
    ///
    /// @return The result of the conversion; NULL if no error occurred.
    #define CALL_INTERVAL_CONVERT_SECONDS_CTS(in_source, io_target, TDW_CLASS, LEADING_FIELD, in_functor)  \
        TDW_CLASS* interval = reinterpret_cast<TDW_CLASS*> (io_target.GetBuffer());                \
        return ConvertIntervalWithSeconds(                                                         \
            in_source,                                                                             \
            io_target,                                                                             \
            interval,                                                                              \
            interval->LEADING_FIELD,                                                               \
            in_functor);

    /// @brief Helper function to convert from single field intervals to other interval types, in
    /// the direction of C to SQL.
    ///
    /// Note that the supplied functor should return any error code due to trailing field
    /// truncation.
    ///
    /// @param in_source        The source data to convert. (NOT OWN)
    /// @param io_target        The target data container to convert to.
    /// @param io_targetData    The target data to convert to. (NOT OWN)
    /// @param in_leadingField  The leading interval field to check for precision.
    /// @param in_functor       The functor to perform the conversion.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    ///
    /// TDWIntervalT is the target TDW*Interval type.
    /// FunctorT is the type of the functor to use.
    template <class TDWIntervalT, class FunctorT>
    ConversionResult* ConvertIntervalWithSeconds(
        SqlCData& in_source,
        SqlData& io_target,
        TDWIntervalT* io_targetData,
        const simba_uint32& in_leadingField,
        FunctorT& in_functor)
    {
        // Get pointers to the source and target data.
        SIMBASSERT(io_targetData);

        SQL_INTERVAL_STRUCT* source =
            reinterpret_cast<SQL_INTERVAL_STRUCT*> (in_source.GetBufferAtOffset());

        // Reset the target.
        memset(io_targetData, 0, sizeof(TDWIntervalT));
        io_targetData->IsNegative = (SQL_TRUE == source->interval_sign);

        // Convert the type.
        ConversionResult* result = in_functor(
            source,
            io_targetData,
            in_source.GetMetadata()->GetPrecision());   // Precision of source C type.

        // Fix seconds fraction precision, if the conversion was successful.
        if (NULL == result)
        {
            simba_int16 sourcePrecision = in_source.GetMetadata()->GetPrecision();
            simba_int16 targetPrecision = io_target.GetMetadata()->GetPrecision();

            if (sourcePrecision > targetPrecision)
            {
                /// MAINTENANCE NOTE: It is unclear if this should cause a 22015 error.
                /// The specs at http://msdn.microsoft.com/en-us/library/ms716492(v=VS.85).aspx
                /// does not clarify this case, since it may imply that a 22015 is returned
                /// only if a whole field is lost because of interval types difference.
                io_targetData->Fraction /=
                    static_cast<simba_uint32>(simba_pow10(sourcePrecision - targetPrecision));
            }
            else if (sourcePrecision < targetPrecision)
            {
                io_targetData->Fraction *=
                    static_cast<simba_uint32>(simba_pow10(targetPrecision - sourcePrecision));
            }
        }

        io_target.SetConvertedLength(sizeof(TDWIntervalT));

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do the
        // multiplication more than once or use a temporary variable. This is fine since the result
        // is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(in_leadingField) >
            io_target.GetMetadata()->GetLengthOrIntervalPrecision())
        {
            // Digits are truncated due to precision.
            delete result;
            if (SQL_TRUE == source->interval_sign)
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_SMALL);
            }
            else
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_LARGE);
            }
        }

        // Check the precision of the fractions field.
        if (NumberConverter::GetNumberOfDigits(io_targetData->Fraction) >
            io_target.GetMetadata()->GetPrecision())
        {
            // Fractional seconds are truncated due to precision.
            if (NULL != result)
            {
                // Allow any returned error/warning to take precedence over the fractional
                // truncation warning.
                return result;
            }

            if (io_targetData->IsNegative)
            {
                // The fractional component was rounded down.
                return ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
            }
            else
            {
                // The fractional component was rounded up.
                return ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
            }
        }

        return result;
    }

    /// @brief Macro to make calling the convert interval with seconds function easier.
    ///
    /// @param in_source        The source SqlCData to convert.
    /// @param SOURCE_CLASS     The interval class to convert from.
    /// @param io_target        The target SqlData to convert to.
    /// @param TARGET_CLASS     The interval class to convert to.
    /// @param LEADING_FIELD    The leading field of the TDW*Interval to check for precision.
    /// @param in_functor       The functor to perform the actual conversion.
    ///
    /// @return The result of the conversion; NULL if no error occurred.
    #define CALL_INTERVAL_CONVERT_SECONDS_STS(in_source, SOURCE_CLASS, io_target, TARGET_CLASS, LEADING_FIELD, in_functor)  \
        TARGET_CLASS* interval = reinterpret_cast<TARGET_CLASS*> (io_target.GetBuffer());          \
        return ConvertIntervalWithSeconds<SOURCE_CLASS>(                                           \
            in_source,                                                                             \
            io_target,                                                                             \
            interval,                                                                              \
            interval->LEADING_FIELD,                                                               \
            in_functor);

    /// @brief Helper function to convert from single field intervals to other interval types, in
    /// the direction of SQL to SQL.
    ///
    /// Note that the supplied functor should return any error code due to trailing field
    /// truncation.
    ///
    /// @param in_source        The source data to convert. (NOT OWN)
    /// @param io_target        The target data container to convert to.
    /// @param io_targetData    The target data to convert to. (NOT OWN)
    /// @param in_leadingField  The leading interval field to check for precision.
    /// @param in_functor       The functor to perform the conversion.
    ///
    /// @return Pointer to a type conversion result, or NULL in case of success. (OWN)
    ///
    /// SourceIntervalT is the source TDW*Interval class type.
    /// DestIntervalT is the target TDW*Interval class type.
    /// FunctorT is the type of the functor to use.
    template <class SourceIntervalT, class DestIntervalT, class FunctorT>
    ConversionResult* ConvertIntervalWithSeconds(
        SqlData& in_source,
        SqlData& io_target,
        DestIntervalT* io_targetData,
        const simba_uint32& in_leadingField,
        FunctorT& in_functor)
    {
        // Get pointers to the source and target data.
        SIMBASSERT(io_targetData);

        SourceIntervalT* source = reinterpret_cast<SourceIntervalT*> (in_source.GetBuffer());

        // Reset the target.
        memset(io_targetData, 0, sizeof(DestIntervalT));
        io_targetData->IsNegative = source->IsNegative;

        // Convert the type.
        AutoPtr<ConversionResult> result(in_functor(source, io_targetData));

        // Fix seconds fraction precision, if the conversion was successful.
        if (result.IsNull())
        {
            simba_int16 sourcePrecision = in_source.GetMetadata()->GetPrecision();
            simba_int16 targetPrecision = io_target.GetMetadata()->GetPrecision();

            if (sourcePrecision > targetPrecision)
            {
                simba_uint32 adjustFactor =
                    static_cast<simba_uint32>(simba_pow10(sourcePrecision - targetPrecision));

                // If the part of fraction being removed is non-zero, it is truncated.
                if (0 != (io_targetData->Fraction % adjustFactor))
                {
                    if (source->IsNegative)
                    {
                        result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
                    }
                    else
                    {
                        result = ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
                    }
                }

                io_targetData->Fraction /= adjustFactor;
            }
            else if (sourcePrecision < targetPrecision)
            {
                io_targetData->Fraction *=
                    static_cast<simba_uint32>(simba_pow10(targetPrecision - sourcePrecision));
            }
        }

        io_target.SetConvertedLength(sizeof(DestIntervalT));

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do the
        // multiplication more than once or use a temporary variable. This is fine since the result
        // is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(in_leadingField) >
            io_target.GetMetadata()->GetLengthOrIntervalPrecision())
        {
            // Digits are truncated due to precision.
            if (source->IsNegative)
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_SMALL);
            }
            else
            {
                return ConversionResult::INTERVAL_FIELD_OVERFLOW_CONV_RESULT(CONV_OVERFLOW_TOO_LARGE);
            }
        }

        // Check the precision of the fractions field.
        if (NumberConverter::GetNumberOfDigits(io_targetData->Fraction) >
            io_target.GetMetadata()->GetPrecision())
        {
            // Fractional seconds are truncated due to precision.
            if (!result.IsNull())
            {
                // Allow any returned error/warning to take precedence over the fractional
                // truncation warning.
                return result.Detach();
            }

            if (source->IsNegative)
            {
                return ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_UP);
            }
            else
            {
                return ConversionResult::FRACTIONAL_TRUNCATION_CONV_RESULT(CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN);
            }
        }

        return result.Detach();
    }

    /// @brief Convert the contents of a simba_wstring to a variable-length SqlData with the
    /// correct encoding. The ownership strategy must be TDW_BUFFER_OWNED.
    ///
    /// @param in_string            The input simba_wstring.
    /// @param io_data              The SqlData to write to.
    void ConvertWStringToSqlData(const simba_wstring& in_string, SqlData& io_data);

    /// @brief Convert a unicode string to a NUL-terminated ASCII string.
    ///
    /// @param in_sourceBuffer      The source unicode buffer. (NOT OWN)
    /// @param in_sourceLength      The length of the buffer in bytes.
    /// @param in_sourceEncoding    The encoding of the source.
    ///
    /// @return The converted NUL-terminated string; NULL if an error occurred. (OWN)
    inline AutoArrayPtr<simba_char> ToAsciiString(
        void* in_sourceBuffer,
        simba_uint32 in_sourceLength,
        EncodingType in_sourceEncoding)
    {
        SIMBASSERT(in_sourceBuffer);

        // Allocate a buffer to hold the ASCII string.
        // +1 code unit for the NUL-terminator.
        AutoArrayPtr<simba_char> buffer(
            in_sourceLength / EncodingInfo::GetNumBytesInCodeUnit(in_sourceEncoding) + 1);

        // Convert from wchar to an ASCII string.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        if (!converter->ConvertToASCIIString(
                in_sourceBuffer,
                in_sourceLength,
                in_sourceEncoding,
                buffer.Get(),
                static_cast<simba_int32>(buffer.GetLength())))
        {
            // An error occurred, no value will be attached.
            buffer.Attach(NULL, 0);
        }

        return buffer;
    }

    /// @brief Convert an ASCII string to a NUL-terminated unicode string.
    ///
    /// @param in_sourceBuffer      The source ASCII buffer. (NOT OWN)
    /// @param in_sourceLength      The length of the buffer in bytes.
    /// @param in_target            The target object. This will be NUL-terminated if successful.
    ///
    /// @return true if an error occurred; false otherwise.
    template <typename TO_CLASS>
    inline bool ToUnicodeString(
        simba_char* in_source,
        simba_uint32 in_sourceLength,
        TO_CLASS& in_target,
        bool in_nullTerminate = true)
    {
        SIMBASSERT(in_source);

        // Set the capacity of the target.
        EncodingType targetEncoding = GetEncoding(in_target);
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(targetEncoding);
        in_target.SetConvertedLength(
            static_cast<simba_signed_native>(in_sourceLength * codeUnitSize));
        SetLength(in_target, (in_nullTerminate ? ((in_sourceLength + 1) * codeUnitSize) : (in_sourceLength * codeUnitSize)) );

        if (!IsBufferValid(in_target))
        {
            return false;
        }

        // Convert from ASCII to a Unicode string.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        if (!converter->ConvertFromASCIIString(
                in_source,
                static_cast<simba_int32>(in_sourceLength),
                GetBuffer(in_target),
                static_cast<simba_int32>(GetCapacity(in_target)),
                targetEncoding,
                in_nullTerminate))
        {
            // An error occurred, no value will be attached.
            return true;
        }

        return false;
    }

    /// @brief Returns the number of significant digits for approximate data types.
    ///
    /// @return The number of maximum significant digits.
    template <typename T>
    inline simba_uint16 GetSigDigits()
    {
        return 15;
    }

    /// @brief Returns the number of significant digits for simba_double32 approximate data types.
    ///
    /// @return The number of maximum significant digits.
    template <>
    inline simba_uint16 GetSigDigits<simba_double32>()
    {
        return 7;
    }

    /// @brief Converts the given interval fraction seconds value to an equivalent value with
    /// at most TDW_INTERVAL_MAX_FRACTION_PRECISION. This function is to be used for the C to SQL direction.
    ///
    /// in_precision _MUST_ be > 0. We do not check for this in this function for optimization.
    ///
    /// @param in_secs      Fractional seconds component of an interval data type.
    /// @param in_precision The precision of the given io_secs.
    ///
    /// @return The converted fractional seconds.
    inline SQLUINTEGER CTSConvertFractionalSeconds(
        SQLUINTEGER in_secs,
        simba_int16 in_sourcePrecision,
        simba_int16 in_targetPrecision,
        IConversionListener& in_listener)
    {
        if ((in_sourcePrecision < 0) || (in_targetPrecision < 0))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));
            return 0;
        }
        else if (!in_sourcePrecision)
        {
            if (in_secs > 0)
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));
            }

            return 0;
        }
        else if (!in_targetPrecision && (in_secs > 0))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));

            return 0;
        }
        else if (in_sourcePrecision == in_targetPrecision)
        {
            return in_secs;
        }
        else if (in_sourcePrecision < in_targetPrecision)
        {
            const simba_int16 powerOfTenDifference = in_targetPrecision - in_sourcePrecision;
            const simba_uint64 multiplier = simba_pow10(powerOfTenDifference);
            
            if ((multiplier > SIMBA_UINT32_MAX) || (SIMBA_UINT32_MAX / multiplier >= in_secs))
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));

                return 0;
            }

            return in_secs * static_cast<SQLUINTEGER>(multiplier);
        }
        else
        {
            // in_sourcePrecision > in_targetPrecision
            const simba_int16 powerOfTenDifference = in_sourcePrecision - in_targetPrecision;
            const simba_uint64 divisor = simba_pow10(powerOfTenDifference);

            if (in_secs % divisor)
            {
                // We're truncating.
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));

                return 0;
            }

            return static_cast<SQLUINTEGER>(in_secs / divisor);
        }
    }

    /// @brief Provides utility functions for ISqlConverter*s.
    class ConversionUtilities
    {
    // Public ======================================================================================
    public:
        /// @brief Takes in the result of a new ConversionFunction and processes it.
        ///
        /// Posts warnings when appropriate, and throws exceptions if appropriate.
        ///
        /// @param in_warningListener       The IWarningListener to use for posting warnings.
        ///                                 (NOT OWN)
        /// @param in_conversionResult      The result from a new conversion function. (OWN)
        /// @param in_column                The column where the error happened. 1-based index.
        /// @param in_row                   The row where the error happened. 1-based index.
        ///
        /// @exception SupportException if the result indicates that a failure has occurred.
        static inline void CheckConversionResult(
            IWarningListener* in_warningListener,
            ConversionResult* in_conversionResult,
            simba_int16 in_column = UNKNOWN_COLUMN_NUMBER,
            simba_signed_native in_row = UNKNOWN_ROW_NUMBER)
        {
            SIMBASSERT(in_conversionResult);

            // Ensure the conversion result is destroyed.
            AutoPtr<ConversionResult> conversionResult(in_conversionResult);

            CheckConversionResultUnsafe(
                in_warningListener,
                conversionResult.Get(),
                in_column,
                in_row);
        }

        /// @brief Takes in the result of a new ConversionFunction and processes it.
        ///
        /// Posts warnings when appropriate, and throws exceptions if appropriate.
        ///
        /// Note that this function will NOT clean up the ConversionResult object that is passed in.
        ///
        /// @param in_warningListener       The IWarningListener to use for posting warnings.
        ///                                 (NOT OWN)
        /// @param in_conversionResult      The result from a new conversion function. (NOT OWN)
        /// @param in_column                The column where the error happened. 1-based index.
        /// @param in_row                   The row where the error happened. 1-based index.
        ///
        /// @exception SupportException if the result indicates that a failure has occurred.
        static void CheckConversionResultUnsafe(
            IWarningListener* in_warningListener,
            const ConversionResult* in_conversionResult,
            simba_int16 in_column = UNKNOWN_COLUMN_NUMBER,
            simba_signed_native in_row = UNKNOWN_ROW_NUMBER);

        /// @brief Get if interval leading fields should be padded with zeros to the leading
        /// precision when converting to string.
        ///
        /// @return True to pad; false otherwise.
        static bool IsPaddingIntervalLeadingField()
        {
            return s_padIntervalLeadingField;
        }

        /// @brief Get if a zero fractional seconds for timestamp data should be displayed
        /// when converting to string.
        ///
        /// @return True to show the fractional seconds; false otherwise.
        static bool IsKeepTimestampZeroFraction()
        {
            return s_keepZeroTimestampFraction;
        }

        /// @brief Get if a zero fractional seconds for timestamp data should be displayed
        /// when converting to string.
        ///
        /// @return True to show the fractional seconds; false otherwise.
        static bool IsKeepTimeZeroFraction()
        {
            return s_keepZeroTimeFraction;
        }

        /// @brief Set if the leading 0 of an exact numeric string should be kept or not.
        ///
        /// @param in_keepLeadingZero       True to keep the leading zero; false otherwise.
        static void SetNumericToStringKeepLeadingZero(bool in_keepLeadingZero)
        {
            s_keepNumstringLeadingZero = in_keepLeadingZero;
        }

        /// @brief Set if trailing 0's are truncated if the exact numeric value is equivalent to 0
        /// when displaying the string representation of a numeric.
        ///
        /// Note that trailing 0's would only be stripped if the value is equivalent to 0.
        /// For example, the value 0.000 would be stripped to 0.
        /// However, 1.000 would remain as 1.000 since the value is not equivalent to 0.
        ///
        /// @param in_truncateZeroDecimal   True to truncate the zero decimal digit part; false
        ///                                 otherwise.
        static void SetNumericToStringTruncateZero(bool in_truncateZero)
        {
            s_numstringTruncateZero = in_truncateZero;
        }

        /// @brief Set if interval leading fields should be padded with zeros to the leading
        /// precision when converting to string.
        ///
        /// @param in_shouldPad             True to pad; false otherwise.
        static void SetPaddingIntervalLeadingField(bool in_shouldPad)
        {
            s_padIntervalLeadingField = in_shouldPad;
        }

        /// @brief Set if the fractional seconds of an timestamp string should be kept when zero.
        ///
        /// @param in_keepLeadingZero       True to keep the leading zero; false otherwise.
        static void SetKeepZeroTimestampFractionalSeconds(bool in_keepZeroTimestampFractionalSeconds)
        {
            s_keepZeroTimestampFraction = in_keepZeroTimestampFractionalSeconds;
        }

        /// @brief Set if the fractional seconds of an time string should be kept when zero.
        ///
        /// @param in_keepLeadingZero       True to keep the leading zero; false otherwise.
        static void SetKeepZeroTimeFractionalSeconds(bool in_keepZeroTimeFractionalSeconds)
        {
            s_keepZeroTimeFraction = in_keepZeroTimeFractionalSeconds;
        }

        /// @brief Set if to use the standard library strtod method or optimized atod in tools
        /// library to convert a string to double. 
        /// 
        /// @param in_UseStdlibStrtod  True to use the standard library strtod method.
        static void SetUseStdlibStrtod(bool in_UseStdlibStrtod)
        {
            s_UseStdlibStrtod = in_UseStdlibStrtod;
        }

        /// @brief Get if the leading 0 of an exact numeric string should be kept or not.
        ///
        /// @return True to keep the leading zero; false otherwise.
        static bool ShouldNumericToStringKeepLeadingZero()
        {
            return s_keepNumstringLeadingZero;
        }

        /// @brief Get if trailing 0's are truncated if the exact numeric value is equivalent to 0
        /// when displaying the string representation of a numeric.
        ///
        /// Note that trailing 0's would only be stripped if the value is equivalent to 0.
        /// For example, the value 0.000 would be stripped to 0.
        /// However, 1.000 would remain as 1.000 since the value is not equivalent to 0.
        ///
        /// @return True to truncate the zero decimal digit part; false otherwise.
        static bool ShouldNumericToStringTruncateZero()
        {
            return s_numstringTruncateZero;
        }

        /// @brief Get if to use the standard library strtod method or optimized atod in tools
        /// library to convert a string to double. 
        /// 
        /// @return True to use the standard library strtod method.
        static bool ShouldUseStdlibStrtod()
        {
            return s_UseStdlibStrtod;
        }

    // Private =====================================================================================
    private:
        /// @brief Constructor.
        ConversionUtilities() {}

        // Static flag indicating if the leading field of an interval should be padded with zeros
        // to the leading precision or not.
        static bool s_padIntervalLeadingField;

        // Static flag indicating if the leading zero of a numeric should be kept when converting
        // an exact numeric to string.
        static bool s_keepNumstringLeadingZero;

        // Static flag indicating if the trailing zeros of a numeric should be kept when converting
        // an exact numeric to string.
        static bool s_numstringTruncateZero;

        // Static flag indicating if a zero value for a timestamp fractional seconds should be
        // kept when converting to string.
        static bool s_keepZeroTimestampFraction;

        // Static flag indicating if a zero value for a time fractional seconds should be
        // kept when converting to string.
        static bool s_keepZeroTimeFraction;

        // Static flag indicating Whether to use the standard library strtod (String to double), or
        // the new optimized atod in tools library.
        static bool s_UseStdlibStrtod;
    };

    /// @brief Check if the leading precision is smaller than the actual precision of the leading
    /// value.
    ///
    /// @param in_leadingPrecision  The precision of the leading value.
    /// @param in_leadingValue      The leading value.
    #define CHECK_LEADING_PRECISION(in_leadingPrecision, in_leadingValue)                          \
    {                                                                                              \
        if ((in_leadingPrecision) < NumberConverter::GetNumberOfDigits(in_leadingValue))           \
        {                                                                                          \
            return ConversionResult::INVALID_LEADING_PRECISION_CONV_RESULT();                      \
        }                                                                                          \
    }

    /// @brief Get the character representation of the simba_int64 source, padded to the
    /// leading precision.
    ///
    /// @param in_source            The source to retrieve the value to convert from.
    /// @param in_leadingPrecison   The precision to pad the number to.
    /// @param io_buffer            The buffer to write to. NUL-terminated. (NOT OWN)
    /// @param in_bufferLength      The length of io_buffer in bytes.
    ///
    /// @return The pointer to the start of the string. NUL-terminated. (NOT OWN)
    simba_char* GetLeadingIntervalField(
        simba_uint32 in_source,
        bool in_isNegative,
        simba_unsigned_native in_leadingPrecision,
        simba_char* io_buffer,
        simba_uint16 in_bufferLength,
        bool in_isPaddingIntervalLeadingField);

    /// @brief By-pass all leading space and look for a '+' or '-' sign to determine if it could be
    ///        a positive (default if no sign is found) or negative number.
    ///
    /// This function moves the given pointer and length past the possible leading space and sign 
    /// characters. This does NOT check if the remaining part of the string is a number.
    /// 
    /// @param io_sourceBuffer      The source data buffer. (NOT OWN)
    /// @param io_sourceLength      The length in bytes of in_sourceBuffer.
    ///
    /// @return True if the number is considered as positive, false otherwise.
    bool LTrimAndGetSign(const simba_char*& io_sourceBuffer, simba_size_t& io_sourceLength);

    /// @brief By-pass all leading space and look for a '+' or '-' sign to determine if it could be
    ///        a positive (default if no sign is found) or negative number.
    ///
    /// This function moves the given pointer and length past the possible leading space and sign 
    /// characters. This does NOT check if the remaining part of the string is a number.
    /// 
    /// @param io_sourceBuffer      The source data buffer. (NOT OWN)
    /// @param io_sourceLength      The length in bytes of in_sourceBuffer.
    ///
    /// @return True if the number is considered as positive, false otherwise.
    inline bool LTrimAndGetSign(simba_char*& io_sourceBuffer, simba_size_t& io_sourceLength)
    {
        const char* constPtr = io_sourceBuffer;
        bool sign = LTrimAndGetSign(constPtr, io_sourceLength);
        io_sourceBuffer = const_cast<char*>(constPtr);
        return sign;
    }
}
}

#endif
