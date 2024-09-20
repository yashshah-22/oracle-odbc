// =================================================================================================
///  @file CIntervalTypesConversion.h
///
///  Definition of utility conversion functions used in common by various character types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#include "TDWTypeToDataTypeMapping.h"

#include "AutoArrayPtr.h"
#include "CRTFunctionSafe.h"
#include "ConversionTargetSize.h"
#include "ConversionUtilities.h"
#include "ConversionFunctors/CvtLength.h"
#include "EncodingInfo.h"
#include "EncodingType.h"
#include "IConversionListener.h"
#include "IWStringConverter.h"
#include "NumberConverter.h"
#include "TDWDayHourInterval.h"
#include "TDWDayMinuteInterval.h"

namespace Simba
{
namespace Support
{
namespace CIntervalTypesConversion
{
    using namespace Simba::Support;

    simba_uint32 CheckIntervalLeadingPrecision(
        simba_uint64 in_value,
        bool,
        simba_unsigned_native in_precision,
        IConversionListener& in_listener)
    {
        const simba_uint8 numDigits = NumberConverter::GetNumberOfDigits(in_value);
        if ((numDigits > in_precision) || (in_value > SIMBA_UINT32_MAX))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_INVALID));

            return 0;
        }

        return static_cast<simba_uint32>(in_value);
    }

    // @brief Get from the generic C structure for interval the value corresponding to a specific C
    //        leading field.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The source interval structure.
    //
    // @return The value of the leading field inside the interval structure corresponding to the 
    //         specific C interval type.
    template <TDWType IntervalTypeTDW>
    simba_uint32 GetLeadingFieldValue(
        const typename TDWTypeMapping<IntervalTypeTDW>::DataType& in_source);

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_YEAR>(
        const TDWTypeMapping<TDW_C_INTERVAL_YEAR>::DataType& in_source)
    {
        return in_source.intval.year_month.year;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_YEAR_TO_MONTH>(
        const TDWTypeMapping<TDW_C_INTERVAL_YEAR_TO_MONTH>::DataType& in_source)
    {
        return in_source.intval.year_month.year;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_MONTH>(
        const TDWTypeMapping<TDW_C_INTERVAL_MONTH>::DataType& in_source)
    {
        return in_source.intval.year_month.month;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_DAY>(
        const TDWTypeMapping<TDW_C_INTERVAL_DAY>::DataType& in_source)
    {
        return in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_DAY_TO_HOUR>(
        const TDWTypeMapping<TDW_C_INTERVAL_DAY_TO_HOUR>::DataType& in_source)
    {
        return in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_DAY_TO_MINUTE>(
        const TDWTypeMapping<TDW_C_INTERVAL_DAY_TO_MINUTE>::DataType& in_source)
    {
        return in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_DAY_TO_SECOND>(
        const TDWTypeMapping<TDW_C_INTERVAL_DAY_TO_SECOND>::DataType& in_source)
    {
        return in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_HOUR>(
        const TDWTypeMapping<TDW_C_INTERVAL_HOUR>::DataType& in_source)
    {
        return in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_HOUR_TO_MINUTE>(
        const TDWTypeMapping<TDW_C_INTERVAL_HOUR_TO_MINUTE>::DataType& in_source)
    {
        return in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_HOUR_TO_SECOND>(
        const TDWTypeMapping<TDW_C_INTERVAL_HOUR_TO_SECOND>::DataType& in_source)
    {
        return in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_MINUTE>(
        const TDWTypeMapping<TDW_C_INTERVAL_MINUTE>::DataType& in_source)
    {
        return in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
        const TDWTypeMapping<TDW_C_INTERVAL_MINUTE_TO_SECOND>::DataType& in_source)
    {
        return in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_C_INTERVAL_SECOND>(
        const TDWTypeMapping<TDW_C_INTERVAL_SECOND>::DataType& in_source)
    {
        return in_source.intval.day_second.second;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_YEAR>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_YEAR>::DataType& in_source)
    {
        return in_source.Value;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_YEAR_TO_MONTH>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_YEAR_TO_MONTH>::DataType& in_source)
    {
        return in_source.Year;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_MONTH>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_MONTH>::DataType& in_source)
    {
        return in_source.Value;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_DAY>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& in_source)
    {
        return in_source.Value;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& in_source)
    {
        return in_source.Day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& in_source)
    {
        return in_source.Day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& in_source)
    {
        return in_source.Day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_HOUR>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& in_source)
    {
        return in_source.Value;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& in_source)
    {
        return in_source.Hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& in_source)
    {
        return in_source.Hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_MINUTE>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& in_source)
    {
        return in_source.Value;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& in_source)
    {
        return in_source.Minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    simba_uint32 GetLeadingFieldValue<TDW_SQL_INTERVAL_SECOND>(
        const TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& in_source)
    {
        return in_source.Second;
    }

    // @brief Generic template converting a C interval value to an ANSI character string.
    //        The generic template converts single field interval types. It needs to be 
    //        specialized for multi-field interval types.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  in_leadingPrecision  The interval precision defined into the C metadata associated
    //                              with the interval value - leading precision of the interval type ie. 
    //                              HH::MM::SS::ff leading precision is representing precision of HH
    // @param in_precision          The precision of the fraction part of the interval - in ie. 
    //                              HH::MM::SS::ff it is representing (::ff) precision 
    // @param  out_string           The array in which to output the value resulting from 
    //                              conversion.
    // @param  out_stringStart      An output pointer indicating where the converted value started
    //                              in the returned character array.
    // @param in_listener           Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template <TDWType IntervalTypeTDW>
    void ConvertCIntervalToAnsiCharArray(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener&,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<IntervalTypeTDW>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            simba_uint32(GetLeadingFieldValue<IntervalTypeTDW>(in_source)),
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_DAY_TO_HOUR>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener&,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_DAY_TO_HOUR>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.day,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the hour is greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_DAYHOUR_SEPARATOR;
        *bufferPtr = '0';

        // Convert the hour to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.hour, 3, bufferPtr);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_DAY_TO_MINUTE>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener&,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_DAY_TO_MINUTE>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.day,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the hour is greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_DAYHOUR_SEPARATOR;
        *bufferPtr = '0';

        // Convert the hour to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.hour, 3, bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the minute is greater than 9.
        bufferPtr += 2;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the minute to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.minute, 3, bufferPtr);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_DAY_TO_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_DAY_TO_SECOND>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.day,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the hour is greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_DAYHOUR_SEPARATOR;
        *bufferPtr = '0';

        // Convert the hour to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.hour, 3, bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the minute is greater than 9.
        bufferPtr += 2;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the minute to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.minute, 3, bufferPtr);

        // Set the second and separator, and a leading 0 that will be overwritten if the second is 
        // greater than 9.
        bufferPtr += 2;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the second to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.second, 3, bufferPtr);

        if (0 != in_precision)
        {
            // Set the fractions and separator, and leading 0s that may be overwritten.
            bufferPtr += 2;
            *(bufferPtr++) = TDW_SECONDFRACTION_SEPARATOR;
            memset(bufferPtr, '0', in_precision);

            simba_uint32 fraction = in_source.intval.day_second.fraction;
            simba_uint32 numberOfDigits = NumberConverter::GetNumberOfDigits(fraction);

            if (numberOfDigits > static_cast<simba_uint32>(in_precision))
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_FRACTIONAL_PRECISION());
                return;
            }

            // Convert the fraction to char.
            NumberConverter::ConvertUInt32ToString(
                fraction,
                in_precision + 1,
                bufferPtr);
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_HOUR_TO_MINUTE>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener&,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_HOUR_TO_MINUTE>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.hour,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the minute is greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the minute to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.minute, 3, bufferPtr);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_HOUR_TO_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_HOUR_TO_SECOND>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.hour,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the minute is greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the minute to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.minute, 3, bufferPtr);

        // Set the second and separator, and a leading 0 that will be overwritten if the second is 
        // greater than 9.
        bufferPtr += 2;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the second to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.second, 3, bufferPtr);

        if (0 != in_precision)
        {
            // Set the fractions and separator, and leading 0s that may be overwritten.
            bufferPtr += 2;
            *(bufferPtr++) = TDW_SECONDFRACTION_SEPARATOR;
            memset(bufferPtr, '0', in_precision);

            simba_uint32 fraction = in_source.intval.day_second.fraction;
            simba_uint32 numberOfDigits = NumberConverter::GetNumberOfDigits(fraction);

            if (numberOfDigits > static_cast<simba_uint32>(in_precision))
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_FRACTIONAL_PRECISION());
                return;
            }

            // Convert the fraction to char.
            NumberConverter::ConvertUInt32ToString(
                fraction,
                in_precision + 1,
                bufferPtr);
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.minute,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the second and separator, and a leading 0 that will be overwritten if the second is 
        // greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_HOURSECOND_SEPARATOR;
        *bufferPtr = '0';

        // Convert the second to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.day_second.second, 3, bufferPtr);

        if (0 != in_precision)
        {
            // Set the fractions and separator, and leading 0s that may be overwritten.
            bufferPtr += 2;
            *(bufferPtr++) = TDW_SECONDFRACTION_SEPARATOR;
            memset(bufferPtr, '0', in_precision);

            simba_uint32 fraction = in_source.intval.day_second.fraction;
            simba_uint32 numberOfDigits = NumberConverter::GetNumberOfDigits(fraction);

            if (numberOfDigits > static_cast<simba_uint32>(in_precision))
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_FRACTIONAL_PRECISION());
                return;
            }

            // Convert the fraction to char.
            NumberConverter::ConvertUInt32ToString(
                fraction,
                in_precision + 1,
                bufferPtr);
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_YEAR_TO_MONTH>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener&,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_YEAR_TO_MONTH>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.year_month.year,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        // Set the separator, and a leading 0 that will be overwritten if the hour is greater than 9.
        bufferPtr += in_leadingPrecision + 1;
        *(bufferPtr++) = TDW_YEARMONTH_SEPARATOR;
        *bufferPtr = '0';

        // Convert the hour to char.
        NumberConverter::ConvertUInt32ToString(in_source.intval.year_month.month, 3, bufferPtr);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void ConvertCIntervalToAnsiCharArray<TDW_C_INTERVAL_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        AutoArrayPtr<simba_char>& out_string,
        simba_char*& out_stringStart,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        // Allocate a large enough buffer to convert the interval to an ANSI string.
        out_string.Resize(ComputeCIntervalToSqlCharSize<TDW_C_INTERVAL_SECOND>(
            in_leadingPrecision, in_precision));

        simba_char* bufferPtr = out_string.Get();
        out_stringStart = GetLeadingIntervalField(
            in_source.intval.day_second.second,
            (SQL_TRUE == in_source.interval_sign),
            in_leadingPrecision,
            bufferPtr,
            static_cast<simba_uint16>(in_leadingPrecision + 2),
            in_isPaddingIntervalLeadingField);

        // Ensure there was no buffer underrun.
        assert(out_stringStart >= bufferPtr);

        if (0 != in_precision)
        {
            // Set the fractions and separator, and leading 0s that may be overwritten.
            bufferPtr += in_leadingPrecision + 1;
            *(bufferPtr++) = TDW_SECONDFRACTION_SEPARATOR;
            memset(bufferPtr, '0', in_precision);

            simba_uint32 fraction = in_source.intval.day_second.fraction;
            simba_uint32 numberOfDigits = NumberConverter::GetNumberOfDigits(fraction);

            if (numberOfDigits > static_cast<simba_uint32>(in_precision))
            {
                in_listener.Post(ConversionResult::MAKE_INVALID_FRACTIONAL_PRECISION());
                return;
            }

            // Convert the fraction to char.
            NumberConverter::ConvertUInt32ToString(
                fraction,
                in_precision + 1,
                bufferPtr);
        }
    }

    // @brief Generic template for validating a C interval value based on the interval precision
    //        coming from the metadata.
    //        The generic template validates single field interval types. It needs to be 
    //        specialized for multi-field interval types.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  in_leadingPrecision  The interval precision defined into the C metadata associated
    //                              with the interval value - leading precision of the interval type ie. 
    //                              HH::MM::SS::ff leading precision is representing precision of HH
    // @param in_listener           Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template <TDWType IntervalTypeTDW>
    inline bool ValidateCInterval(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        simba_unsigned_native value = GetLeadingFieldValue<IntervalTypeTDW>(in_source);
        
        if (!TDWSingleFieldInterval::Validate(simba_uint32(value)))
        {                                                                                             
            /* The interval is not valid. */                                                           
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(simba_unsigned_native(value)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }

        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_DAY_TO_HOUR>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWDayHourInterval::Validate(
                in_source.intval.day_second.day, 
                in_source.intval.day_second.hour))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }
        
        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
                                        simba_unsigned_native(in_source.intval.day_second.day)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_DAY_TO_MINUTE>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWDayMinuteInterval::Validate(
            in_source.intval.day_second.day,
            in_source.intval.day_second.hour,
            in_source.intval.day_second.minute))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.day_second.day)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_DAY_TO_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWDaySecondInterval::Validate(
            in_source.intval.day_second.day,
            in_source.intval.day_second.hour,
            in_source.intval.day_second.minute,
            in_source.intval.day_second.second,
            in_source.intval.day_second.fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.day_second.day)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWHourMinuteInterval::Validate(
            in_source.intval.day_second.hour,
            in_source.intval.day_second.minute))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.day_second.hour)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_HOUR_TO_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWHourSecondInterval::Validate(
            in_source.intval.day_second.hour,
            in_source.intval.day_second.minute,
            in_source.intval.day_second.second,
            in_source.intval.day_second.fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.day_second.hour)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWMinuteSecondInterval::Validate(
            in_source.intval.day_second.minute,
            in_source.intval.day_second.second,
            in_source.intval.day_second.fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.day_second.minute)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_YEAR_TO_MONTH>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWYearMonthInterval::Validate(
            in_source.intval.year_month.year,
            in_source.intval.year_month.month))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.year_month.year)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    inline bool ValidateCInterval<TDW_C_INTERVAL_SECOND>(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        IConversionListener& in_listener)
    {
        if (!TDWSecondInterval::Validate(
            in_source.intval.day_second.second,
            in_source.intval.day_second.fraction))
        {
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return false;
        }

        if (in_leadingPrecision < NumberConverter::GetNumberOfDigits(
            simba_unsigned_native(in_source.intval.day_second.second)))
        {
            in_listener.Post(ConversionResult::MAKE_INVALID_LEADING_PRECISION());
            return false;
        }
        return true;
    }

    // @brief Generic template for converting a C interval value to a SQL character.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  in_leadingPrecision  The interval precision defined into the C metadata associated
    //                              with the interval value - leading precision of the interval type ie. 
    //                              HH::MM::SS::ff leading precision is representing precision of HH
    // @param in_precision          The precision of the fraction part of the interval - in ie. 
    //                              HH::MM::SS::ff it is representing (::ff) precision 
    // @param in_target             The SQL target buffer.
    // @param io_targetLength       At input the size of the target buffer, at output the converted
    //                              length.
    // @param in_listener           Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template<TDWType IntervalTypeTDW>
    void ConvertCIntervalToSqlChar(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        simba_char* in_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        // Validate the C interval value based on the leading precision.
        if (!ValidateCInterval<IntervalTypeTDW>(
                in_source,
                in_leadingPrecision,
                in_listener))
        {
            return;
        }

        // Convert the interval value to an ANSI string.
        AutoArrayPtr<simba_char> buffer;
        simba_char* strValuePtr = NULL;
        ConvertCIntervalToAnsiCharArray<IntervalTypeTDW>(
            in_source, 
            in_leadingPrecision,
            in_precision,
            buffer, 
            strValuePtr,
            in_listener,
            in_isPaddingIntervalLeadingField);
        
        // SQL data should not contain any NULL terminator. It is therefore removed from the length
        // and never copied to the output buffer.
        simba_signed_native length = static_cast<simba_signed_native>(buffer.GetLength() - 
            (strValuePtr - buffer.Get())) - 1;

        // Check if there is enough space in the target buffer to fit the converted value.
        // If the target buffer is too small, post a truncation error and stop the processing as we
        // are doing a C to SQL conversion (no warning for that direction of conversion).
        if (length > io_targetLength)
        {
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
            return;
        }

        // Copy the value in the target buffer and set the output length accordingly.
        simba_memcpy(in_target, io_targetLength, strValuePtr, length);     
        io_targetLength = CvtLength::MakeLength(length);
    }

    // @brief Generic template for converting a C interval value to a SQL character.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  in_leadingPrecision  The interval precision defined into the C metadata associated
    //                              with the interval value - leading precision of the interval type ie. 
    //                              HH::MM::SS::ff leading precision is representing precision of HH
    // @param in_precision          The precision of the fraction part of the interval - in ie. 
    //                              HH::MM::SS::ff it is representing (::ff) precision 
    // @param in_target             The SQL target buffer.
    // @param in_targetEncoding    The target Unicode encoding to convert to.
    // @param io_targetLength       At input the size of the target buffer, at output the converted
    //                              length.
    // @param in_listener           Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template<TDWType IntervalTypeTDW>
    void ConvertCIntervalToSqlWChar(
        SQL_INTERVAL_STRUCT& in_source,
        simba_unsigned_native in_leadingPrecision,
        simba_int16 in_precision,
        wchar_t* in_target,
        EncodingType in_targetEncoding,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener,
        bool in_isPaddingIntervalLeadingField)
    {
        // Validate the C interval value based on the leading precision.
        if (!ValidateCInterval<IntervalTypeTDW>(
            in_source,
            in_leadingPrecision,
            in_listener))
        {
            return;
        }

        // Convert the interval value to an ANSI string.
        AutoArrayPtr<simba_char> buffer;
        simba_char* strValuePtr = NULL;
        ConvertCIntervalToAnsiCharArray<IntervalTypeTDW>(
            in_source,
            in_leadingPrecision,
            in_precision,
            buffer,
            strValuePtr,
            in_listener,
            in_isPaddingIntervalLeadingField);

        // SQL data should not contain any NULL terminator. It is therefore removed from the length
        // and never copied to the output buffer.
        simba_signed_native length = static_cast<simba_signed_native>(buffer.GetLength() -
            (strValuePtr - buffer.Get())) - 1;

        // Convert to database WCHAR encoding (NULL terminated).
        simba_uint8 codeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(in_targetEncoding);
        simba_signed_native wcharLength = length * codeUnitSize;

        simba_signed_native capacity = CvtLength::GetLength(io_targetLength);

        if (wcharLength > capacity)
        {
            // There's not enough room to store the interval as char.
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
            return;
        }

        // Convert ASCII string to target encoding.
        // The -1 in the source length is to remove the NUL-terminator.
        IWStringConverter* const converter = Platform::GetPlatform()->GetWStringConverter();
        if (!converter->ConvertFromASCIIString(
                strValuePtr,
                static_cast<simba_int32>(length),
                in_target,
                static_cast<simba_int32>(wcharLength),
                in_targetEncoding,
                false))
        {
            // There was not enough space in the target buffer, report an error.
            in_listener.Post(ConversionResult::MAKE_STRING_TRUNCATION_ERR());
            return;
        }

        // Set the converted length, excluding the NULL terminator.
        io_targetLength = CvtLength::MakeLength(wcharLength);
    }

    // @brief Generic template for converting a C interval value to a SQL integers.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  out_target           The SQL target buffer.
    // @param  io_targetLength      At input the size of the target buffer, at output the converted
    //                              length.
    // @param  in_listener          Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template<TDWType IntervalTypeTDW, TDWType IntegerTypeTDW>
    void ConvertCIntervalToSqlInteger(
        const SQL_INTERVAL_STRUCT& in_source,
        typename TDWTypeMapping<IntegerTypeTDW>::DataType& out_target,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // Disable the following warnings generated due to template arguments with numeric_limits.
        //  - 4018: Signed/unsigned comparison
        //  - 4127: Conditional expression is constant
        //  - 4146: Unary minus applied to unsigned type
        SIMBA_DISABLE_MSVC_WARNING_BEGIN(4018 4127 4146);
            // The Windows include files defines the max/min macros that are then wrongly used to 
            // replace the declaration of the max/min function from 
            // std::numeric_limits<>::max()/min(), meaning this latter is expected to be a function
            // taking two parameters. The max/min macro are undefined here to avoid this clash.
            #undef max
            #undef min

            /* Do the conversion, taking into account the sign. */
            const simba_uint32 value(GetLeadingFieldValue<IntervalTypeTDW>(in_source));
        
            if (SQL_TRUE == in_source.interval_sign)
            {  
                if (!std::numeric_limits<typename TDWTypeMapping<IntegerTypeTDW>::DataType>::is_signed ||
                    (simba_int64(std::numeric_limits<typename TDWTypeMapping<IntegerTypeTDW>::DataType>::min()) 
                        > (-1 * simba_int64(value))))
                {                                                                                          
                    /* Source was negative and the target is unsigned, or the source value was less than */
                    /* the minimum for the target. */                                                      
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_SMALL));
                }
                else
                {
                    out_target = -static_cast<typename TDWTypeMapping<IntegerTypeTDW>::DataType>(value);
                }
            }                                                                                          
            else
            {
                if ((std::numeric_limits<typename TDWTypeMapping<IntegerTypeTDW>::DataType>::digits <
                    std::numeric_limits<SQLUINTEGER>::digits) &&
                    (static_cast<SQLUINTEGER>(std::numeric_limits<typename TDWTypeMapping<IntegerTypeTDW>::DataType>::max())
                    < value))
                {
                    /* Source value was greater than the maximum for the target. */
                    in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE(CONV_OVERFLOW_TOO_LARGE));
                }
                else
                {
                    out_target = static_cast<typename TDWTypeMapping<IntegerTypeTDW>::DataType>(value);
                }
            }

            io_targetLength = sizeof(typename TDWTypeMapping<IntegerTypeTDW>::DataType);
        SIMBA_DISABLE_MSVC_WARNING_END();
    }


    // @brief Generic template for converting a C interval value to a SQL exact numeric.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  out_target           The SQL target buffer.
    // @param  in_targetWholeDigits The number of decimal digits which will fit into the target.
    // @param  io_targetLength      At input the size of the target buffer, at output the converted
    //                              length.
    // @param  in_listener          Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template<TDWType IntervalTypeTDW>
    void ConvertCIntervalToSqlExactNumeric(
        const SQL_INTERVAL_STRUCT& in_source,
        TDWExactNumericType& out_target,
        simba_uint32 in_targetWholeDigits,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        const simba_uint32 value(GetLeadingFieldValue<IntervalTypeTDW>(in_source));

        if (value && (NumberConverter::GetNumberOfDigits(value) > in_targetWholeDigits))
        {
            // There's not enough precision to store the interval value.
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
            return;
        }

        out_target = value;

        if (SQL_TRUE == in_source.interval_sign)
        {                                       
            out_target.Negate();                                                                      
        }                                                                                              
            
        io_targetLength = sizeof(TDWExactNumericType);
    }

    // @brief Generic template for converting a C interval second value to a SQL exact numeric.
    //
    // @tparam IntervalTypeTDW      The TDW type value identifying the interval type.
    // @param  in_source            The C interval value.
    // @param  in_sourceFractionalPrecision
    //                              The C interval fraction precision (
    //                              GetLengthOrIntervalPrecision() on the target metadata).
    // @param  out_target           The SQL target buffer.
    // @param  in_targetPrecision   The SQL target precision (GetPrecision() on the target metadata).
    // @param  in_targetScale       The SQL target scale.
    // @param  io_targetLength      At input the size of the target buffer, at output the converted
    //                              length.
    // @param  in_listener          Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    void ConvertCIntervalSecondToSqlExactNumeric(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        TDWExactNumericType& out_target,
        simba_int16 in_targetPrecision,
        simba_int16 in_targetScale,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        const simba_uint32 fractionInt(in_source.intval.day_second.fraction);
        const simba_int16 numFractionalDigits = (fractionInt == 0) ? 0 : NumberConverter::GetNumberOfDigits(fractionInt);
        if (numFractionalDigits > in_sourceFractionalPrecision)
        {
            // The interval is not valid.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
            return;
        }

        const simba_uint32 second(in_source.intval.day_second.second);
        const simba_uint32 sourceWholeDigits(NumberConverter::GetNumberOfDigits(second));
        const simba_uint32 targetWholeDigits(in_targetPrecision - in_targetScale);
        if ((sourceWholeDigits > targetWholeDigits) /* There's not enough precision to store the interval value. */ ||
            (numFractionalDigits > in_targetScale) /* Some of the fractional digits were truncated. This is an error for C->SQL. */)
        {
            in_listener.Post(ConversionResult::MAKE_NUMERIC_OUT_OF_RANGE());
        }
        else 
        {
            const simba_size_t MAX_DIGITS_IN_UINT64(20);
            if (in_sourceFractionalPrecision + NumberConverter::GetNumberOfDigits(second) <= MAX_DIGITS_IN_UINT64)
            {
                // Copy the value into the numeric struct. The value is stored as an unsigned number without
                // any scale information, so the seconds are shifted up to allow room for the fractions. If
                // the second interval was (Second=13, Fraction=54, targetScale=4), the value stored would be
                // 130054, since the seconds would be shifted left by four places.
                const simba_uint64 intVal((static_cast<simba_uint64>(second) * simba_pow10(in_sourceFractionalPrecision)) + fractionInt);
                out_target = TDWExactNumericType(intVal, in_sourceFractionalPrecision);

                // Set the scale, if it differs from the source fractional precision.
                if (in_targetScale != in_sourceFractionalPrecision)
                {
                    const bool truncated(out_target.SetScale(in_targetScale));
                    assert(!truncated);
                }
            }
            else
            {
                const TDWExactNumericType wholeDigits(second);
                const TDWExactNumericType fraction(fractionInt, in_sourceFractionalPrecision);

                out_target = wholeDigits + fraction;
            }

            // Set the sign for the numeric.
            if (SQL_TRUE == in_source.interval_sign)
            {
                out_target.Negate();
            }

            io_targetLength = sizeof(TDWExactNumericType);
        }
    }

    // @brief Generic template for transferring the relevant fields of a C interval value to a SQL
    //        intervals.
    //
    // @tparam SourceTypeTDW        The TDW type value identifying the source interval type.
    // @tparam TargetTypeTDW        The TDW type value identifying the target interval type.
    // @param  in_source            The C interval value.
    // @param  in_sourceFractionalPrecision         Seconds fractional precision of the source (GetPrecision() on the source metadata).
    // @param  in_sourceLeadingIntervalPrecision    Leading interval precision of the source (GetLengthOrIntervalPrecision() on the source metadata).
    // @param  out_target                           The SQL target buffer.
    // @param  in_targetFractionalPrecision         Seconds fractional precision of the target (GetPrecision() on the target metadata).
    // @param  in_targetLeadingIntervalPrecision    Leading interval precision of the target (GetLengthOrIntervalPrecision() on the target metadata).
    // @param  in_listener          Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template<TDWType SourceTypeTDW, TDWType TargetTypeTDW>
    void CopyFieldsCIntervalToSqlInterval(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native in_sourceLeadingIntervalPrecision,
        typename TDWTypeMapping<TargetTypeTDW>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener);

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to days.
        out_target.Value = in_source.intval.day_second.day;

        if (0 != in_source.intval.day_second.hour)
        {
            // The hours were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from DayToHour to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from DayToHour to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from DayToHour to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to hours.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to hours.
        out_target.Hour = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to hours.
        out_target.Hour = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR),
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to MinuteToSecond.
        out_target.Minute = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR),
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_HOUR, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToHour to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * SECONDS_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * SECONDS_PER_HOUR),
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to days.
        out_target.Value = in_source.intval.day_second.day;

        if ((0 != in_source.intval.day_second.hour) ||
            (0 != in_source.intval.day_second.minute))
        {
            // The hours were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;

        if (0 != in_source.intval.day_second.minute)
        {
            // The minutes were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from DayToMinute to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from DayToMinute to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to hours.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        if (0 != in_source.intval.day_second.minute)
        {
            // The minutes were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to HourMinute.
        out_target.Hour = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to HourMinute.
        out_target.Hour = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to MinuteToSecond.
        out_target.Minute = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_MINUTE, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToMinute to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * SECONDS_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * SECONDS_PER_HOUR) + (static_cast<simba_uint64>(in_source.intval.day_second.minute) * SECONDS_PER_MINUTE),
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to days.
        out_target.Value = in_source.intval.day_second.day;

        if ((0 != in_source.intval.day_second.hour) ||
            (0 != in_source.intval.day_second.minute) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The hours were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to DayToHour.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;

        if ((0 != in_source.intval.day_second.minute) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to DayToMinute.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to DayToSecond.
        out_target.Day = in_source.intval.day_second.day;
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to hours.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        if ((0 != in_source.intval.day_second.minute) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to HourMinute.
        out_target.Hour = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
        out_target.Minute = in_source.intval.day_second.minute;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to HourSecond.
        out_target.Hour = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY) + in_source.intval.day_second.hour,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
        out_target.Minute = in_source.intval.day_second.minute;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to MinuteToSecond.
        out_target.Minute = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY_TO_SECOND, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from DayToSecond to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.day) * SECONDS_PER_DAY) + (static_cast<simba_uint64>(in_source.intval.day_second.hour) * SECONDS_PER_HOUR) + (static_cast<simba_uint64>(in_source.intval.day_second.minute) * SECONDS_PER_MINUTE) + in_source.intval.day_second.second,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }




    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from days to days.
        out_target.Value = in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from days to days.
        out_target.Day = in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from days to days.
        out_target.Day = in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from days to days.
        out_target.Day = in_source.intval.day_second.day;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from days to hours.
        out_target.Value = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from days to hours.
        out_target.Hour = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from days to hours.
        out_target.Hour = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.day) * HOURS_PER_DAY,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from days to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from days to minutes.
        out_target.Minute = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.day) * MINUTES_PER_DAY,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_DAY, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from days to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.day) * SECONDS_PER_DAY,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToMinute to days.
        out_target.Value = in_source.intval.day_second.hour / HOURS_PER_DAY;

        if ((0 != (in_source.intval.day_second.hour % HOURS_PER_DAY)) ||
            (0 != in_source.intval.day_second.minute))
        {
            // The hours were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToMinute to DayToHour.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;

        if (0 != in_source.intval.day_second.minute)
        {
            // The minutes were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from HourToMinute to DayToHour.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from HourToMinute to DayToHour.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToMinute to hours.
        out_target.Value = in_source.intval.day_second.hour;

        if (0 != in_source.intval.day_second.minute)
        {
            // The minutes were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from HourToMinute to HourMinute.
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from HourToMinute to HourMinute.
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from HourToMinute to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from HourToMinute to MinuteToSecond.
        out_target.Minute = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_MINUTE, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from HourToMinute to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.hour) * SECONDS_PER_HOUR) + (static_cast<simba_uint64>(in_source.intval.day_second.minute) * SECONDS_PER_MINUTE),
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to days.
        out_target.Value = in_source.intval.day_second.hour / HOURS_PER_DAY;

        if ((0 != (in_source.intval.day_second.hour % HOURS_PER_DAY)) ||
            (0 != in_source.intval.day_second.minute) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The hours, minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to DayToHour.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;

        if ((0 != in_source.intval.day_second.minute) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to DayToMinute.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
        out_target.Minute = in_source.intval.day_second.minute;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to DayToSecond.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
        out_target.Minute = in_source.intval.day_second.minute;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to hours.
        out_target.Value = in_source.intval.day_second.hour;

        if ((0 != in_source.intval.day_second.minute) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to HourMinute.
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to HourSecond.
        out_target.Hour = in_source.intval.day_second.hour;
        out_target.Minute = in_source.intval.day_second.minute;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to MinuteToSecond.
        out_target.Minute = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR) + in_source.intval.day_second.minute,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR_TO_SECOND, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from HourToSecond to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.hour) * SECONDS_PER_HOUR) + (static_cast<simba_uint64>(in_source.intval.day_second.minute) * SECONDS_PER_MINUTE) + in_source.intval.day_second.second,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }




    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from hours to days.
        out_target.Value = in_source.intval.day_second.hour / HOURS_PER_DAY;

        if (0 != (in_source.intval.day_second.hour % HOURS_PER_DAY))
        {
            // The hours were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from hours to DayToHour/DayToMinute/DayToSecond.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from hours to DayToHour/DayToMinute/DayToSecond.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from hours to DayToHour/DayToMinute/DayToSecond.
        out_target.Day = in_source.intval.day_second.hour / HOURS_PER_DAY;
        out_target.Hour = in_source.intval.day_second.hour % HOURS_PER_DAY;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from hours to hours.
        out_target.Value = in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from hours to hours.
        out_target.Hour = in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from hours to hours.
        out_target.Hour = in_source.intval.day_second.hour;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from hours to minutes.
        out_target.Value = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from hours to MinuteToSecond.
        out_target.Minute = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.hour) * MINUTES_PER_HOUR,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_HOUR, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from hours to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.hour) * SECONDS_PER_HOUR,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to days.
        out_target.Value = in_source.intval.day_second.minute / MINUTES_PER_DAY;

        if ((0 != (in_source.intval.day_second.minute % MINUTES_PER_DAY)) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The hours, minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to DayToHour.
        out_target.Day = in_source.intval.day_second.minute / MINUTES_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.minute % MINUTES_PER_DAY;
        out_target.Hour = value / MINUTES_PER_HOUR;

        if ((0 != (value % MINUTES_PER_HOUR)) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to DayToMinute.
        out_target.Day = in_source.intval.day_second.minute / MINUTES_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.minute % MINUTES_PER_DAY;
        out_target.Hour = value / MINUTES_PER_HOUR;
        out_target.Minute = value % MINUTES_PER_HOUR;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to DayToSecond.
        out_target.Day = in_source.intval.day_second.minute / MINUTES_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.minute % MINUTES_PER_DAY;
        out_target.Hour = value / MINUTES_PER_HOUR;
        out_target.Minute = value % MINUTES_PER_HOUR;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to hours.
        out_target.Value = in_source.intval.day_second.minute / MINUTES_PER_HOUR;

        if ((0 != (in_source.intval.day_second.minute % MINUTES_PER_HOUR)) ||
            (0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The minutes, seconds, or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to HourMinute.
        out_target.Hour = in_source.intval.day_second.minute / MINUTES_PER_HOUR;
        out_target.Minute = in_source.intval.day_second.minute % MINUTES_PER_HOUR;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to HourSecond.
        out_target.Hour = in_source.intval.day_second.minute / MINUTES_PER_HOUR;
        out_target.Minute = in_source.intval.day_second.minute % MINUTES_PER_HOUR;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to minutes.
        out_target.Value = in_source.intval.day_second.minute;

        if ((0 != in_source.intval.day_second.second) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to MinuteToSecond.
        out_target.Minute = in_source.intval.day_second.minute;
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE_TO_SECOND, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from MinuteToSecond to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.day_second.minute) * SECONDS_PER_MINUTE) + in_source.intval.day_second.second,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from minutes to days.
        out_target.Value = in_source.intval.day_second.minute / MINUTES_PER_DAY;

        if (0 != (in_source.intval.day_second.minute % MINUTES_PER_DAY))
        {
            // The hours were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from minutes to DayToHour/DayToMinute/DayToSecond.
        out_target.Day = in_source.intval.day_second.minute / MINUTES_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.minute % MINUTES_PER_DAY;
        out_target.Hour = value / MINUTES_PER_HOUR;

        if (0 != (value % MINUTES_PER_HOUR))
        {
            // The minutes were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from minutes to DayToHour/DayToMinute/DayToSecond.
        out_target.Day = in_source.intval.day_second.minute / MINUTES_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.minute % MINUTES_PER_DAY;
        out_target.Hour = value / MINUTES_PER_HOUR;
        out_target.Minute = value % MINUTES_PER_HOUR;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from minutes to DayToHour/DayToMinute/DayToSecond.
        out_target.Day = in_source.intval.day_second.minute / MINUTES_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.minute % MINUTES_PER_DAY;
        out_target.Hour = value / MINUTES_PER_HOUR;
        out_target.Minute = value % MINUTES_PER_HOUR;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from minutes to hours.
        out_target.Value = in_source.intval.day_second.minute / MINUTES_PER_HOUR;

        if (0 != (in_source.intval.day_second.minute % MINUTES_PER_HOUR))
        {
            // The minutes were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from minutes to HourToMinute/HourToSecond.
        out_target.Hour = in_source.intval.day_second.minute / MINUTES_PER_HOUR;
        out_target.Minute = in_source.intval.day_second.minute % MINUTES_PER_HOUR;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from minutes to HourToMinute/HourToSecond.
        out_target.Hour = in_source.intval.day_second.minute / MINUTES_PER_HOUR;
        out_target.Minute = in_source.intval.day_second.minute % MINUTES_PER_HOUR;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from minutes to minutes.
        out_target.Value = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from minutes to minutes.
        out_target.Minute = in_source.intval.day_second.minute;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MINUTE, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from minutes to seconds.
        out_target.Second = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.day_second.minute) * SECONDS_PER_MINUTE,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MONTH, TDW_SQL_INTERVAL_YEAR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_YEAR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from months to years.
        out_target.Value = in_source.intval.year_month.month / MONTHS_PER_YEAR;

        if (0 != (in_source.intval.year_month.month % MONTHS_PER_YEAR))
        {
            // The months were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MONTH, TDW_SQL_INTERVAL_YEAR_TO_MONTH>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_YEAR_TO_MONTH>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from months to YearToMonth.
        out_target.Year = in_source.intval.year_month.month / MONTHS_PER_YEAR;
        out_target.Month = in_source.intval.year_month.month % MONTHS_PER_YEAR;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_MONTH, TDW_SQL_INTERVAL_MONTH>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MONTH>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from months to months.
        out_target.Value = in_source.intval.year_month.month;
    }




    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_DAY>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to days.
        out_target.Value = in_source.intval.day_second.second / SECONDS_PER_DAY;

        if ((0 != (in_source.intval.day_second.second % SECONDS_PER_DAY)) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_DAY_TO_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to DayToHour.
        out_target.Day = in_source.intval.day_second.second / SECONDS_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.second % SECONDS_PER_DAY;
        out_target.Hour = value / SECONDS_PER_HOUR;

        if ((0 != (value % SECONDS_PER_HOUR)) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_DAY_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to DayToMinute.
        out_target.Day = in_source.intval.day_second.second / SECONDS_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.second % SECONDS_PER_DAY;
        out_target.Hour = value / SECONDS_PER_HOUR;
        value %= SECONDS_PER_HOUR;
        out_target.Minute = value / SECONDS_PER_MINUTE;

        if ((0 != (value % SECONDS_PER_MINUTE)) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_DAY_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_DAY_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to DayToSecond.
        out_target.Day = in_source.intval.day_second.second / SECONDS_PER_DAY;
        SQLUINTEGER value = in_source.intval.day_second.second % SECONDS_PER_DAY;
        out_target.Hour = value / SECONDS_PER_HOUR;
        value %= SECONDS_PER_HOUR;
        out_target.Minute = value / SECONDS_PER_MINUTE;
        out_target.Second = value % SECONDS_PER_MINUTE;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_HOUR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to hours.
        out_target.Value = in_source.intval.day_second.second / SECONDS_PER_HOUR;

        if ((0 != (in_source.intval.day_second.second % SECONDS_PER_HOUR)) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_HOUR_TO_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to HourMinute.
        out_target.Hour = in_source.intval.day_second.second / SECONDS_PER_HOUR;
        SQLUINTEGER value = in_source.intval.day_second.second % SECONDS_PER_HOUR;
        out_target.Minute = value / SECONDS_PER_MINUTE;

        if ((0 != (value % SECONDS_PER_MINUTE)) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_HOUR_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_HOUR_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to HourSecond.
        out_target.Hour = in_source.intval.day_second.second / SECONDS_PER_HOUR;
        SQLUINTEGER value = in_source.intval.day_second.second % SECONDS_PER_HOUR;
        out_target.Minute = value / SECONDS_PER_MINUTE;
        out_target.Second = value % SECONDS_PER_MINUTE;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_MINUTE>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to minutes.
        out_target.Value = in_source.intval.day_second.second / SECONDS_PER_MINUTE;

        if ((0 != (in_source.intval.day_second.second % SECONDS_PER_MINUTE)) ||
            (0 != in_source.intval.day_second.fraction))
        {
            // The seconds or fractions were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_MINUTE_TO_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MINUTE_TO_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to MinuteToSecond.
        out_target.Minute = in_source.intval.day_second.second / SECONDS_PER_MINUTE;
        out_target.Second = in_source.intval.day_second.second % SECONDS_PER_MINUTE;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_SECOND, TDW_SQL_INTERVAL_SECOND>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_SECOND>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from seconds to seconds.
        out_target.Second = in_source.intval.day_second.second;

        // This converts in_source's fraction to an equivalent value with the target's precision.
        out_target.Fraction = CTSConvertFractionalSeconds(
            in_source.intval.day_second.fraction,
            in_sourceFractionalPrecision,
            in_targetFractionalPrecision,
            in_listener);
    }




    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_YEAR_TO_MONTH, TDW_SQL_INTERVAL_YEAR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_YEAR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener& in_listener)
    {
        // Convert from YearToMonth to years.
        out_target.Value = in_source.intval.year_month.year;

        if (0 != in_source.intval.year_month.month)
        {
            // The months were truncated.
            in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW());
        }
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_YEAR_TO_MONTH, TDW_SQL_INTERVAL_YEAR_TO_MONTH>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_YEAR_TO_MONTH>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from YearToMonth to YearToMonth.
        out_target.Year = in_source.intval.year_month.year;
        out_target.Month = in_source.intval.year_month.month;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_YEAR_TO_MONTH, TDW_SQL_INTERVAL_MONTH>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MONTH>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from YearToMonth to months.
        out_target.Value = CheckIntervalLeadingPrecision(
            (static_cast<simba_uint64>(in_source.intval.year_month.year) * MONTHS_PER_YEAR) + in_source.intval.year_month.month,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_YEAR, TDW_SQL_INTERVAL_YEAR>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_YEAR>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from years to years.
        out_target.Value = in_source.intval.year_month.year;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_YEAR, TDW_SQL_INTERVAL_YEAR_TO_MONTH>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_YEAR_TO_MONTH>::DataType& out_target,
        simba_int16,
        simba_unsigned_native,
        IConversionListener&)
    {
        // Convert from years to YearToMonth.
        out_target.Year = in_source.intval.year_month.year;
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    template <>
    void CopyFieldsCIntervalToSqlInterval<TDW_C_INTERVAL_YEAR, TDW_SQL_INTERVAL_MONTH>(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16,
        simba_unsigned_native,
        TDWTypeMapping<TDW_SQL_INTERVAL_MONTH>::DataType& out_target,
        simba_int16,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        IConversionListener& in_listener)
    {
        // Convert from years to months.
        out_target.Value = CheckIntervalLeadingPrecision(
            static_cast<simba_uint64>(in_source.intval.year_month.year) * MONTHS_PER_YEAR,
            (in_source.interval_sign == SQL_TRUE),
            in_targetLeadingIntervalPrecision,
            in_listener);
    }

    // @brief Generic template for converting a C interval value to a SQL intervals.
    //
    // @tparam SourceTypeTDW                        The TDW type value identifying the source interval type.
    // @tparam TargetTypeTDW                        The TDW type value identifying the target interval type.
    // @param  in_source                            The C interval value.
    // @param  in_sourceFractionalPrecision         Seconds fractional precision of the source (GetPrecision() on the source metadata).
    // @param  in_sourceLeadingIntervalPrecision    Leading interval precision of the source (GetLengthOrIntervalPrecision() on the source metadata).
    // @param  out_target                           The SQL target buffer.
    // @param  in_targetFractionalPrecision         Seconds fractional precision of the target (GetPrecision() on the target metadata).
    // @param  in_targetLeadingIntervalPrecision    Leading interval precision of the target (GetLengthOrIntervalPrecision() on the target metadata).
    // @param  io_targetLength      At input the size of the target buffer, at output the converted
    //                              length.
    // @param  in_listener          Listener in which to post possible conversion error/warning
    //                              (only one per conversion is allowed).
    //
    // @return An output character array where the converted value is stored.
    template<TDWType SourceTypeTDW, TDWType TargetTypeTDW>
    void ConvertCIntervalToSqlInterval(
        const SQL_INTERVAL_STRUCT& in_source,
        simba_int16 in_sourceFractionalPrecision,
        simba_unsigned_native in_sourceLeadingIntervalPrecision,
        typename TDWTypeMapping<TargetTypeTDW>::DataType& out_target,
        simba_int16 in_targetFractionalPrecision,
        simba_unsigned_native in_targetLeadingIntervalPrecision,
        simba_signed_native& io_targetLength,
        IConversionListener& in_listener)
    {
        // Reset the target and copy the sign.
        memset(&out_target, 0, sizeof(typename TDWTypeMapping<TargetTypeTDW>::DataType));
        out_target.IsNegative = (SQL_TRUE == in_source.interval_sign);

        // Do the conversion.
        CopyFieldsCIntervalToSqlInterval<SourceTypeTDW, TargetTypeTDW>(
            in_source,
            in_sourceFractionalPrecision,
            in_sourceLeadingIntervalPrecision,
            out_target,
            in_targetFractionalPrecision,
            in_targetLeadingIntervalPrecision,
            in_listener);

        // Set the target size.
        io_targetLength = sizeof(typename TDWTypeMapping<TargetTypeTDW>::DataType);

        // Ensure there's enough precision. Check after the actual assignment to avoid having to do
        // the multiplication more than once or use a temporary variable. This is fine since the
        // result is undefined if there isn't enough precision.
        if (NumberConverter::GetNumberOfDigits(GetLeadingFieldValue<TargetTypeTDW>(out_target)) > 
            in_targetLeadingIntervalPrecision)
        {
            // Digits are truncated due to precision.
            if (SQL_TRUE == in_source.interval_sign)
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
        }
    }
}
}
}
