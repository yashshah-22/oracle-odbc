// =================================================================================================
///  @file IntervalToIntervalTypesConversion.h
///
///  Definition of utility conversion functions used in common by various interval types.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_INTERVAL_TO_INTERVAL_TYPES_CONVERSION_H_
#define _SIMBA_SUPPORT_INTERVAL_TO_INTERVAL_TYPES_CONVERSION_H_

#include "IntervalToOtherTypesConversion.h"
#include "TDWTypeToDataTypeMapping.h"

namespace Simba
{
namespace Support
{
namespace IntervalToIntervalTypesConversion
{
    /// @brief Check if the number was truncated by comparing the number of digits with the 
    ///        target precision.
    /// 
    /// @param in_isNegative            Whether the source if negative or not.
    /// @param in_value                 The value to check for truncation.
    /// @param in_precision             The precision of the value.
    /// @param in_listener              Object that will hold warnings or errors.
    inline void CheckTruncation(
        bool in_isNegative,
        simba_uint32 in_value,
        simba_unsigned_native in_precision,
        IConversionListener& in_listener)
    {
        if (NumberConverter::GetNumberOfDigits(in_value) > in_precision)
        {
            // Digits are truncated due to precision.
            if (in_isNegative)
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_SMALL));
            }
            else
            {
                in_listener.Post(ConversionResult::MAKE_INTERVAL_FIELD_OVERFLOW(CONV_OVERFLOW_TOO_LARGE));
            }
        }
    }

    /// @brief Copy metadata from a SQL interval to a C interval.
    /// 
    /// @param in_source            Source SQL interval.
    /// @param in_targetType        Type of target C interval.
    /// @param in_target            Target C interval.
    /// @param in_setType              Should the type be set or not(was already set)
    template <class SourceT>
    inline void SetIntervalMetadata(
        const SourceT* in_source,
        SQLINTERVAL in_targetType,
        SQL_INTERVAL_STRUCT* in_target,
        bool in_setType)
    {
        //check if we already set target type, if not set it now
        //since we are reusing some template functions, we want to avoid setting the type 
        // to type that comes from last used templated function
        if (in_setType)
        {
            in_target->interval_type = in_targetType;
        }

        in_target->interval_sign = (in_source->IsNegative) ? SQL_TRUE : SQL_FALSE;
    }

    /// @brief Convert an interval type to interval type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <TDWType SourceT, TDWType TargetT>
    inline void ConvertIntervals(
        const typename TDWTypeMapping<SourceT>::DataType* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType = true);

    /// @brief Convert an interval type to interval type.
    /// 
    /// @param in_source            Source buffer.
    /// @param in_target            Target buffer.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <TDWType SourceT, TDWType TargetT>
    inline void ConvertIntervals(
        const typename TDWTypeMapping<SourceT>::DataType* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType = true);

    /// @brief Convert a SQL day interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from days to hours.
        in_target->intval.day_second.day = in_source->Value;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY, in_target, in_setType);
    }

    /// @brief Convert a SQL day hour interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_DAY > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to days.
        in_target->intval.day_second.day = in_source->Day;

        SetIntervalMetadata<TDWDayHourInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if (0 != in_source->Hour)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day minute interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_DAY > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to days.
        in_target->intval.day_second.day = in_source->Day;

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if ((0 != in_source->Hour) ||
            (0 != in_source->Minute))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day second interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_DAY > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to days.
        in_target->intval.day_second.day = in_source->Day;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if ((0 != in_source->Hour) ||
            (0 != in_source->Minute) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour minute interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_DAY > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to days.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if ((0 != in_source->Hour % HOURS_PER_DAY) ||
            (0 != in_source->Minute))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour second interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_DAY > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to days.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if ((0 != in_source->Hour % HOURS_PER_DAY) ||
            (0 != in_source->Minute) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_DAY > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from hours to days.
        in_target->intval.day_second.day = in_source->Value / HOURS_PER_DAY;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if (0 != in_source->Value % HOURS_PER_DAY)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute second interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_DAY > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to days.
        in_target->intval.day_second.day = in_source->Minute / MINUTES_PER_DAY;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if ((0 != (in_source->Minute % MINUTES_PER_DAY)) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_DAY > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to days.
        in_target->intval.day_second.day = in_source->Value / MINUTES_PER_DAY;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if (0 != (in_source->Value % MINUTES_PER_DAY))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL second interval to a C day interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_DAY > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to days.
        in_target->intval.day_second.day = in_source->Second / SECONDS_PER_DAY;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_DAY, in_target, in_setType);

        if ((0 != (in_source->Second % SECONDS_PER_DAY)) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.hour = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_HOUR;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day hour interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to DayToHour.
        in_target->intval.day_second.day = in_source->Day;
        in_target->intval.day_second.hour = in_source->Hour;

        SetIntervalMetadata<TDWDayHourInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.hour,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL day minute interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToMinute to DayToHour.
        in_target->intval.day_second.day = in_source->Day;
        in_target->intval.day_second.hour = in_source->Hour;

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if (0 != in_source->Minute)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day second interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to DayToHour.
        in_target->intval.day_second.day = in_source->Day;
        in_target->intval.day_second.hour = in_source->Hour;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if ((0 != in_source->Minute) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour minute interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to DayToHour.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;
        in_target->intval.day_second.hour = in_source->Hour % HOURS_PER_DAY;

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if (0 != in_source->Minute)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour second interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to DayToHour.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;
        in_target->intval.day_second.hour = in_source->Hour % HOURS_PER_DAY;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if ((0 != in_source->Minute) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from hours to days and hours.
        in_target->intval.day_second.day = in_source->Value / HOURS_PER_DAY;
        in_target->intval.day_second.hour = in_source->Value % HOURS_PER_DAY;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);
    }

    /// @brief Convert a SQL minute second interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to DayToHour.
        in_target->intval.day_second.day = in_source->Minute / MINUTES_PER_DAY;

        const simba_uint32 minutesRoundedToDay = in_source->Minute % MINUTES_PER_DAY;
        in_target->intval.day_second.hour = minutesRoundedToDay / MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if ((0 != (minutesRoundedToDay % MINUTES_PER_HOUR)) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to days and hours.
        in_target->intval.day_second.day = in_source->Value / MINUTES_PER_DAY;

        const simba_uint32 minutesRoundedToDay = in_source->Value % MINUTES_PER_DAY;
        in_target->intval.day_second.hour = minutesRoundedToDay / MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if (0 != (minutesRoundedToDay % MINUTES_PER_HOUR))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL second interval to a C day hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_DAY_TO_HOUR > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to day and hours.
        in_target->intval.day_second.day = in_source->Second / SECONDS_PER_DAY;

        const simba_uint32 secondsRoundedToDay = in_source->Second % SECONDS_PER_DAY;
        in_target->intval.day_second.hour = secondsRoundedToDay / SECONDS_PER_HOUR;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_DAY_TO_HOUR, in_target, in_setType);

        if ((0 != (secondsRoundedToDay % SECONDS_PER_HOUR)) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_MINUTE;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day hour interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_MINUTE;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_DAY_TO_HOUR>(
            in_source, in_target, in_targetPrecision, in_listener, false);
    }

    /// @brief Convert a SQL day minute interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToMinute to DayToMinute.
        in_target->intval.day_second.day = in_source->Day;
        in_target->intval.day_second.hour = in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL day second interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to DayToMinute.
        in_target->intval.day_second.day = in_source->Day;
        in_target->intval.day_second.hour = in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour minute interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to DayToMinute.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;
        in_target->intval.day_second.hour = in_source->Hour % HOURS_PER_DAY;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL hour second interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to DayToMinute.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;
        in_target->intval.day_second.hour = in_source->Hour % HOURS_PER_DAY;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {

        in_target->intval.day_second.minute = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_MINUTE;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_DAY_TO_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL minute second interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to DayToMinute.
        in_target->intval.day_second.day = in_source->Minute / MINUTES_PER_DAY;

        const simba_uint32 minutesRoundedToDay = in_source->Minute % MINUTES_PER_DAY;
        in_target->intval.day_second.hour = minutesRoundedToDay / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = minutesRoundedToDay % MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to days and hours.
        in_target->intval.day_second.day = in_source->Value / MINUTES_PER_DAY;

        const simba_uint32 minutesRoundedToDay = in_source->Value % MINUTES_PER_DAY;
        in_target->intval.day_second.hour = minutesRoundedToDay / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = minutesRoundedToDay % MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL second interval to a C day minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_DAY_TO_MINUTE > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to day, hours, and minutes.
        in_target->intval.day_second.day = in_source->Second / SECONDS_PER_DAY;

        const simba_uint32 secondsRoundedToDay = in_source->Second % SECONDS_PER_DAY;
        in_target->intval.day_second.hour = secondsRoundedToDay / SECONDS_PER_HOUR;

        const simba_uint32 secondsRoundedToHour = secondsRoundedToDay % SECONDS_PER_HOUR;
        in_target->intval.day_second.minute = secondsRoundedToHour / SECONDS_PER_MINUTE;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_DAY_TO_MINUTE, in_target, in_setType);

        if ((0 != (secondsRoundedToHour % SECONDS_PER_MINUTE)) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.hour = 0;
        in_target->intval.day_second.minute = 0;
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_SECOND;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_DAY>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day hour interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_SECOND;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_DAY_TO_HOUR>(
            in_source, in_target, in_targetPrecision, in_listener, false);
    }

    /// @brief Convert a SQL day minute interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day second interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to DayToMinute.
        in_target->intval.day_second.day = in_source->Day;
        in_target->intval.day_second.hour = in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_DAY_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL hour minute interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_DAY_TO_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL hour second interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to DayToMinute.
        in_target->intval.day_second.day = in_source->Hour / HOURS_PER_DAY;
        in_target->intval.day_second.hour = in_source->Hour % HOURS_PER_DAY;
        in_target->intval.day_second.minute = in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_DAY_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL hour interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_DAY_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_DAY_TO_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL minute second interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to DayToMinute.
        in_target->intval.day_second.day = in_source->Minute / MINUTES_PER_DAY;

        const simba_uint32 minutesRoundedToDay = in_source->Minute % MINUTES_PER_DAY;
        in_target->intval.day_second.hour = minutesRoundedToDay / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = minutesRoundedToDay % MINUTES_PER_HOUR;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_DAY_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL minute interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to days and hours.
        in_target->intval.day_second.day = in_source->Value / MINUTES_PER_DAY;

        const simba_uint32 minutesRoundedToDay = in_source->Value % MINUTES_PER_DAY;
        in_target->intval.day_second.hour = minutesRoundedToDay / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = minutesRoundedToDay % MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_DAY_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL second interval to a C day second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_DAY_TO_SECOND > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to day, hours, and minutes.
        in_target->intval.day_second.day = in_source->Second / SECONDS_PER_DAY;

        const simba_uint32 secondsRoundedToDay = in_source->Second % SECONDS_PER_DAY;
        in_target->intval.day_second.hour = secondsRoundedToDay / SECONDS_PER_HOUR;

        const simba_uint32 secondsRoundedToHour = secondsRoundedToDay % SECONDS_PER_HOUR;
        in_target->intval.day_second.minute = secondsRoundedToHour / SECONDS_PER_MINUTE;
        in_target->intval.day_second.second = secondsRoundedToHour % SECONDS_PER_MINUTE;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_DAY_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL day interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_HOUR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from days to hours.
        in_target->intval.day_second.hour = in_source->Value * HOURS_PER_DAY;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);
    }

    /// @brief Convert a SQL day hour interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_HOUR > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to hours.
        in_target->intval.day_second.hour = (in_source->Day * HOURS_PER_DAY) + in_source->Hour;

        SetIntervalMetadata<TDWDayHourInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);
    }

    /// @brief Convert a SQL day minute interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_HOUR > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToMinute to hours.
        in_target->intval.day_second.hour = (in_source->Day * HOURS_PER_DAY) + in_source->Hour;

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if (0 != in_source->Minute)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day second interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_HOUR > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to hours.
        in_target->intval.day_second.hour = (in_source->Day * HOURS_PER_DAY) + in_source->Hour;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if ((0 != in_source->Minute) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }


    /// @brief Convert a SQL hour minute interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_HOUR > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to hours.
        in_target->intval.day_second.hour = in_source->Hour;

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if (0 != in_source->Minute)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour second interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_HOUR > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to hours.
        in_target->intval.day_second.hour = in_source->Hour;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if ((0 != in_source->Minute) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_HOUR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from hours to hours.
        in_target->intval.day_second.hour = in_source->Value;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);
    }

    /// @brief Convert a SQL minute second interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_HOUR > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to hours.
        in_target->intval.day_second.hour = in_source->Minute / MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if ((0 != (in_source->Minute % MINUTES_PER_HOUR)) ||
            (0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_HOUR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to hours.
        in_target->intval.day_second.hour = in_source->Value / MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if (0 != (in_source->Value % MINUTES_PER_HOUR))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL second interval to a C hour interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_HOUR > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to hours.
        in_target->intval.day_second.hour = in_source->Second / SECONDS_PER_HOUR;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_HOUR, in_target, in_setType);

        if ((0 != (in_source->Second % SECONDS_PER_HOUR)) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from days to minutes.
        in_target->intval.day_second.minute = in_source->Value * MINUTES_PER_DAY;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL day hour interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_MINUTE > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to minutes.
        in_target->intval.day_second.minute = (in_source->Day * MINUTES_PER_DAY) +
            (in_source->Hour * MINUTES_PER_HOUR);

        SetIntervalMetadata<TDWDayHourInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL day minute interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_MINUTE > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToMinute to minutes.
        in_target->intval.day_second.minute = (in_source->Day * MINUTES_PER_DAY) +
            (in_source->Hour * MINUTES_PER_HOUR) +
            in_source->Minute;

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL day second interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_MINUTE > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to minutes.
        in_target->intval.day_second.minute = (in_source->Day * MINUTES_PER_DAY) +
            (in_source->Hour * MINUTES_PER_HOUR) +
            in_source->Minute;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour minute interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_MINUTE > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to minutes.
        in_target->intval.day_second.minute = (in_source->Hour * MINUTES_PER_HOUR) +
            in_source->Minute;

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL hour second interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_MINUTE > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to minutes.
        in_target->intval.day_second.minute = (in_source->Hour * MINUTES_PER_HOUR) +
            in_source->Minute;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from hours to minutes.
        in_target->intval.day_second.minute = in_source->Value * MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL minute second interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_MINUTE > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to minutes.
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to minutes.
        in_target->intval.day_second.minute = in_source->Value;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL second interval to a C minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_MINUTE > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to minutes.
        in_target->intval.day_second.minute = in_source->Second / SECONDS_PER_MINUTE;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_MINUTE, in_target, in_setType);

        if ((0 != (in_source->Second % SECONDS_PER_MINUTE)) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day hour interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day minute interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day second interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to minutes.
        in_target->intval.day_second.minute = (in_source->Day * MINUTES_PER_DAY) +
            (in_source->Hour * MINUTES_PER_HOUR) +
            in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_MINUTE_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL hour minute interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL hour second interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to minutes.
        in_target->intval.day_second.minute = (in_source->Hour * MINUTES_PER_HOUR) +
            in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_MINUTE_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL hour interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL minute second interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to minutes.
        in_target->intval.day_second.minute = in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_MINUTE_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL minute interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_MINUTE_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL second interval to a C minute second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_MINUTE_TO_SECOND > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to minutes and seconds.
        in_target->intval.day_second.minute = in_source->Second / SECONDS_PER_MINUTE;
        in_target->intval.day_second.second = in_source->Second % SECONDS_PER_MINUTE;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_MINUTE_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL day interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_MINUTE;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day hour interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_MINUTE;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day minute interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToMinute to HourToMinute.
        in_target->intval.day_second.hour = (in_source->Day * HOURS_PER_DAY) + in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL day second interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to HourToMinute.
        in_target->intval.day_second.hour = (in_source->Day * HOURS_PER_DAY) + in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour minute interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to HourToMinute.
        in_target->intval.day_second.hour = in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL hour second interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to HourToMinute.
        in_target->intval.day_second.hour = in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL hour interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_MINUTE;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL minute second interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to HourToMinute.
        in_target->intval.day_second.hour = in_source->Minute / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = in_source->Minute % MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);

        if ((0 != in_source->Second) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL minute interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to hours and minutes.
        in_target->intval.day_second.hour = in_source->Value / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = in_source->Value % MINUTES_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);
    }

    /// @brief Convert a SQL second interval to a C hour minute interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_HOUR_TO_MINUTE > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to hours and minutes.
        in_target->intval.day_second.hour = in_source->Second / SECONDS_PER_HOUR;

        const simba_uint32 secondsRoundedToHour = in_source->Second % SECONDS_PER_HOUR;
        in_target->intval.day_second.minute = secondsRoundedToHour / SECONDS_PER_MINUTE;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_HOUR_TO_MINUTE, in_target, in_setType);

        if ((0 != (secondsRoundedToHour % SECONDS_PER_MINUTE)) ||
            (0 != in_source->Fraction))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL day interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day hour interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day minute interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_HOUR_TO_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL day second interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to HourToSecond.
        in_target->intval.day_second.hour = (in_source->Day * HOURS_PER_DAY) + in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_HOUR_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL hour minute interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_HOUR_TO_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL hour second interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to HourToSecond.
        in_target->intval.day_second.hour = in_source->Hour;
        in_target->intval.day_second.minute = in_source->Minute;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_HOUR_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL hour interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.minute = 0;
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_HOUR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL minute second interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to HourToSecond.
        in_target->intval.day_second.hour = in_source->Minute / MINUTES_PER_HOUR;
        in_target->intval.day_second.minute = in_source->Minute % MINUTES_PER_HOUR;
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_HOUR_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL minute interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.day_second.second = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_HOUR_TO_SECOND;
        }
        ConvertIntervals<TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_HOUR_TO_MINUTE>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL second interval to a C hour second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_HOUR_TO_SECOND > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to hours and minutes.
        in_target->intval.day_second.hour = in_source->Second / SECONDS_PER_HOUR;

        const simba_uint32 secondsRoundedToHour = in_source->Second % SECONDS_PER_HOUR;
        in_target->intval.day_second.minute = secondsRoundedToHour / SECONDS_PER_MINUTE;
        in_target->intval.day_second.second = secondsRoundedToHour % SECONDS_PER_MINUTE;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_HOUR_TO_SECOND, in_target, in_setType);
    }

    /// @brief Convert a SQL day interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY, TDW_C_INTERVAL_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from days to seconds.
        in_target->intval.day_second.second = in_source->Value * SECONDS_PER_DAY;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL day hour interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_HOUR, TDW_C_INTERVAL_SECOND > (
        const TDWDayHourInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToHour to seconds.
        in_target->intval.day_second.second = (in_source->Day * SECONDS_PER_DAY) +
            (in_source->Hour * SECONDS_PER_HOUR);

        SetIntervalMetadata<TDWDayHourInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL day minute interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_MINUTE, TDW_C_INTERVAL_SECOND > (
        const TDWDayMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToMinute to seconds.
        in_target->intval.day_second.second = (in_source->Day * SECONDS_PER_DAY) +
            (in_source->Hour * SECONDS_PER_HOUR) +
            (in_source->Minute * SECONDS_PER_MINUTE);

        SetIntervalMetadata<TDWDayMinuteInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL day second interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_DAY_TO_SECOND, TDW_C_INTERVAL_SECOND > (
        const TDWDaySecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from DayToSecond to seconds.
        in_target->intval.day_second.second = (in_source->Day * SECONDS_PER_DAY) +
            (in_source->Hour * SECONDS_PER_HOUR) +
            (in_source->Minute * SECONDS_PER_MINUTE) +
            in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWDaySecondInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL hour minute interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_MINUTE, TDW_C_INTERVAL_SECOND > (
        const TDWHourMinuteInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToMinute to seconds.
        in_target->intval.day_second.second = (in_source->Hour * SECONDS_PER_HOUR) +
            (in_source->Minute * SECONDS_PER_MINUTE);

        SetIntervalMetadata<TDWHourMinuteInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL hour second interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR_TO_SECOND, TDW_C_INTERVAL_SECOND > (
        const TDWHourSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from HourToSecond to seconds.
        in_target->intval.day_second.second = (in_source->Hour * SECONDS_PER_HOUR) +
            (in_source->Minute * SECONDS_PER_MINUTE) +
            in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWHourSecondInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL hour interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_HOUR, TDW_C_INTERVAL_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from hours to seconds.
        in_target->intval.day_second.second = in_source->Value * SECONDS_PER_HOUR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL minute second interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE_TO_SECOND, TDW_C_INTERVAL_SECOND > (
        const TDWMinuteSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from MinuteToSecond to seconds.
        in_target->intval.day_second.second = (in_source->Minute * SECONDS_PER_MINUTE) +
            in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWMinuteSecondInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL minute interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MINUTE, TDW_C_INTERVAL_SECOND > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from minutes to seconds.
        in_target->intval.day_second.second = in_source->Value * SECONDS_PER_MINUTE;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL second interval to a C second interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_targetPrecision   Target precision.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_SECOND, TDW_C_INTERVAL_SECOND > (
        const TDWSecondInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        simba_unsigned_native in_targetPrecision,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from seconds to seconds.
        in_target->intval.day_second.second = in_source->Second;
        in_target->intval.day_second.fraction = in_source->Fraction;

        SetIntervalMetadata<TDWSecondInterval>(in_source, SQL_IS_SECOND, in_target, in_setType);

        CheckTruncation(
            in_source->IsNegative,
            in_target->intval.day_second.second,
            in_targetPrecision,
            in_listener);
    }

    /// @brief Convert a SQL year interval to a C year interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_YEAR, TDW_C_INTERVAL_YEAR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from years to years.
        in_target->intval.year_month.year = in_source->Value;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_YEAR, in_target, in_setType);
    }

    /// @brief Convert a SQL year interval to a C year month interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_YEAR, TDW_C_INTERVAL_YEAR_TO_MONTH > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        in_target->intval.year_month.month = 0;
        if (in_setType)
        {
            in_target->interval_type = SQL_IS_YEAR_TO_MONTH;
        }

        ConvertIntervals<TDW_SQL_INTERVAL_YEAR, TDW_C_INTERVAL_YEAR>(
            in_source, in_target, in_listener, false);
    }

    /// @brief Convert a SQL year interval to a C month interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_YEAR, TDW_C_INTERVAL_MONTH > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from years to months.
        in_target->intval.year_month.month = in_source->Value * MONTHS_PER_YEAR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_MONTH, in_target, in_setType);
    }

    /// @brief Convert a SQL year month interval to a C year interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_YEAR_TO_MONTH, TDW_C_INTERVAL_YEAR > (
        const TDWYearMonthInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from YearToMonth to years.
        in_target->intval.year_month.year = in_source->Year;

        SetIntervalMetadata<TDWYearMonthInterval>(in_source, SQL_IS_YEAR, in_target, in_setType);

        if (0 != in_source->Month)
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL year month interval to a C year month interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_YEAR_TO_MONTH, TDW_C_INTERVAL_YEAR_TO_MONTH > (
        const TDWYearMonthInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from YearToMonth to years.
        in_target->intval.year_month.year = in_source->Year;
        in_target->intval.year_month.month = in_source->Month;

        SetIntervalMetadata<TDWYearMonthInterval>(in_source, SQL_IS_YEAR_TO_MONTH, in_target, in_setType);
    }

    /// @brief Convert a SQL year month interval to a C month interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_YEAR_TO_MONTH, TDW_C_INTERVAL_MONTH > (
        const TDWYearMonthInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from YearToMonth to months.
        in_target->intval.year_month.month = (in_source->Year * MONTHS_PER_YEAR) + in_source->Month;

        SetIntervalMetadata<TDWYearMonthInterval>(in_source, SQL_IS_MONTH, in_target, in_setType);
    }

    /// @brief Convert a SQL month interval to a C year interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MONTH, TDW_C_INTERVAL_YEAR > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener& in_listener,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from months to years and months.
        in_target->intval.year_month.year = in_source->Value / MONTHS_PER_YEAR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_YEAR, in_target, in_setType);

        if (0 != (in_source->Value % MONTHS_PER_YEAR))
        {
            IntervalToOtherTypesConversion::PostFractionalTruncationWarning(in_source->IsNegative, in_listener);
        }
    }

    /// @brief Convert a SQL month interval to a C year month interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MONTH, TDW_C_INTERVAL_YEAR_TO_MONTH > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from months to years and months.
        in_target->intval.year_month.year = in_source->Value / MONTHS_PER_YEAR;
        in_target->intval.year_month.month = in_source->Value % MONTHS_PER_YEAR;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_YEAR_TO_MONTH, in_target, in_setType);
    }

    /// @brief Convert a SQL month interval to a C month interval.
    /// 
    /// @param in_source            Source interval.
    /// @param in_target            Target interval.
    /// @param in_listener          Object that will hold warnings or errors.
    /// @param in_setType           Should the type be set or not(was already set)
    template <>
    inline void ConvertIntervals <
        TDW_SQL_INTERVAL_MONTH, TDW_C_INTERVAL_MONTH > (
        const TDWSingleFieldInterval* in_source,
        SQL_INTERVAL_STRUCT* in_target,
        IConversionListener&,
        bool in_setType)
    {
        assert(in_target);
        assert(in_source);

        // Convert from months to months.
        in_target->intval.year_month.month = in_source->Value;

        SetIntervalMetadata<TDWSingleFieldInterval>(in_source, SQL_IS_MONTH, in_target, in_setType);
    }

}
}
}

#endif /* _SIMBA_SUPPORT_INTERVAL_TO_INTERVAL_TYPES_CONVERSION_H_ */
