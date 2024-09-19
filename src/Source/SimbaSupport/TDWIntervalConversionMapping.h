// =================================================================================================
///  @file TDWIntervalConversionMapping.h
///
///  Templates defining the mapping between TDW C types and interval types used
///  to store the related value.
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_TDWTYPETOINTERVALMAPPING_H_
#define _SIMBA_SUPPORT_TDWTYPETOINTERVALMAPPING_H_

#include "TypedDataWrapperDefns.h"

namespace Simba
{
namespace Support
{
    // Generic template to define a mapping between a TDW type and the actual data type.
    // The specialized version of the mapping needs to include a type definition following this
    // template:
    // typedef <data type corresponding to TDW enumarated type> DataType;
    template<TDWType TYPE_ENUM>
    struct TDWIntervalConversionMapping;

    // Macro defining the structure to create for each TDW mapping.
    #define TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_TYPE, DATA_TYPE) \
    template<> struct TDWIntervalConversionMapping<TDW_TYPE> { typedef DATA_TYPE DataType; };

    // C types mapping.
    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_DAY, TDWSingleFieldInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_DAY_TO_HOUR, TDWDayHourInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_DAY_TO_MINUTE, TDWDayMinuteInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_DAY_TO_SECOND, TDWDaySecondInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_HOUR, TDWSingleFieldInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_HOUR_TO_MINUTE, TDWHourMinuteInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_HOUR_TO_SECOND, TDWHourSecondInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_MINUTE, TDWSingleFieldInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_MINUTE_TO_SECOND, TDWMinuteSecondInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_MONTH, TDWSingleFieldInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_SECOND, TDWSecondInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_YEAR, TDWSingleFieldInterval)

    TDW_INTERVAL_CONV_MAPPING_DEFINITION(TDW_C_INTERVAL_YEAR_TO_MONTH, TDWYearMonthInterval)
}
}


#endif