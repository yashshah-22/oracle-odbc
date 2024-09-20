// =================================================================================================
///  @file DateTimeIntervalTypeMapping.h
///
///  Templates defining the mapping between interval date/time TDW types and the SQL value that 
///  represents their part of the date/time (e.g. TDW_C_INTERVAL_DAY mapped to SQL_IS_DAY).
///
///  Copyright (C) 2015 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_DATETIME_INTERVAL_TYPE_MAPPING_H_
#define _SIMBA_SUPPORT_DATETIME_INTERVAL_TYPE_MAPPING_H_


#include "TypedDataWrapperDefns.h"


namespace Simba
{
namespace Support
{
    /// @brief Generic template to define a mapping between a TDW type and the actual data type.
    /// The specialized version of the mapping needs to include a type definition following this
    /// template:
    /// typedef <data type corresponding to TDW enumarated type> DataType;
    template<TDWType TYPE_ENUM>
    struct DateTimeIntervalTypeMapping;

    /// @brief Macro defining the structure to create for each TDW mapping.
    #define DATE_TIME_INTERVAL_MAPPING_DEFINITION(MAPPING_TYPE, INTERVAL_NAME)              \
    template<>                                                                              \
    struct DateTimeIntervalTypeMapping<TDW_ ## MAPPING_TYPE ## _INTERVAL_ ## INTERVAL_NAME> \
    {                                                                                       \
        static const SQLINTERVAL INTERVAL = SQL_IS_ ## INTERVAL_NAME;                       \
    };

    /// @brief Macro defining the structure for SQL and C mappings.
    #define SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(INTERVAL_NAME)                    \
        DATE_TIME_INTERVAL_MAPPING_DEFINITION(SQL, INTERVAL_NAME)                           \
        DATE_TIME_INTERVAL_MAPPING_DEFINITION(C, INTERVAL_NAME)                           

    // SQL & C types mapping.
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(DAY)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(DAY_TO_HOUR)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(DAY_TO_MINUTE)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(DAY_TO_SECOND)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(HOUR)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(HOUR_TO_MINUTE)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(HOUR_TO_SECOND)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(MINUTE)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(MINUTE_TO_SECOND)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(MONTH)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(SECOND)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(YEAR)
    SQLANDC_DATE_TIME_INTERVAL_MAPPING_DEFINITION(YEAR_TO_MONTH)
}
}


#endif /* _SIMBA_SUPPORT_DATETIME_INTERVAL_TYPE_MAPPING_H_ */