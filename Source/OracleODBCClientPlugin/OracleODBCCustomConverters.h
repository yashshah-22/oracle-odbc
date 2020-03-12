// =================================================================================================
///  @file OracleODBCCustomConverters.h
///
///  Definition of the class OracleODBCCustomConverters
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _ORCLCUSTOMCONVERTERS_H_
#define _ORCLCUSTOMCONVERTERS_H_

//#include "TDWDate.h"
//#include "TDWTime.h"
#include "TDWTimestamp.h"
#include "TDWExactNumericType.h"

#include <stdint.h>
#include <sql.h>
#include <sqlext.h>

#define ORCL_CONV_SUCCESS                                 0
#define ORCL_CONV_INVALID_DATETIME_FORMAT                 1
#define ORCL_CONV_INVALID_DATETIME_VALUE                  2
#define ORCL_CONV_INVALID_DATETIME_OVERFLOW               3
#define ORCL_CONV_FRACTIONAL_TRUNCATION_ROUNDED_DOWN      111
#define ORCL_CONV_CHAR_TRUNCATION                         222
#define ORCL_CONV_INVALID_CHAR_VAL_FOR_CAST               333

const char REDSHIFT_MAX_DOUBLE[] = "1.79769313486232e+308";
const std::string REDSHIFT_MAX_DOUBLE_STR = "1.79769313486232e+308";
const simba_double64 UNROUNDED_MAX_DOUBLE = 1.7976931348623157e+308;


/// @brief A function that will convert dates to string
///
/// @param in_target                    The char buffer to print to. (NOT OWN)
/// @param in_targetBufferLength        The size of the char buffer to print to.
/// @param out_targetLength             The length written to the char buffer.
/// @param in_source                    The date to convert.
/// @param in_sourcePrecision           The precision for the data type.
int ORCLDateToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const TDWExactNumericType& in_source,
    int16_t in_sourcePrecision
);

/// @brief A function that will convert time to string
///
/// @param in_target                    The char buffer to print to. (NOT OWN)
/// @param in_targetBufferLength        The size of the char buffer to print to.
/// @param out_targetLength             The length written to the char buffer.
/// @param in_source                    The time to convert.
/// @param in_sourcePrecision           The precision for the data type.
int ORCLTimeToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const TDWExactNumericType& in_source,
    int16_t in_sourcePrecision
);

/// @brief A function that will convert timestamps to string
///
/// @param in_target                    The char buffer to print to. (NOT OWN)
/// @param in_targetBufferLength        The size of the char buffer to print to.
/// @param out_targetLength             The length written to the char buffer.
/// @param in_source                    The timestamp to convert.
/// @param in_sourcePrecision           The precision for the data type.
int ORCLTimeStampToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const TDWTimestamp& in_source,
    int16_t in_sourcePrecision
);

/// @brief A function that will convert floats to string
///
/// @param in_target                    The char buffer to print to. (NOT OWN)
/// @param in_targetBufferLength        The size of the char buffer to print to.
/// @param out_targetLength             The length written to the char buffer.
/// @param in_source                    The double to convert.
/// @param in_sourcePrecision           The precision for the data type.
int ORCLFloatToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const simba_double32 in_source,
    int16_t in_sourcePrecision
);

/// @brief A function that will convert doubles to string
///
/// @param in_target                    The char buffer to print to. (NOT OWN)
/// @param in_targetBufferLength        The size of the char buffer to print to.
/// @param out_targetLength             The length written to the char buffer.
/// @param in_source                    The double to convert.
/// @param in_sourcePrecision           The precision for the data type.
int ORCLDoubleToCCharCVT(
    char* in_target,
    size_t in_targetBufferLength,
    size_t& out_targetLength,
    const simba_double64 in_source,
    int16_t in_sourcePrecision
);

/// @brief A function that will convert strings to date.
///
/// @param in_strValue      The string value to convert. (NOT OWN)
/// @param in_length        The number of characters in in_strValue.
/// @param in_precision     The target seconds precision.
/// @param out_time         Output converted time
int ConvertStringToDate(
    const char* in_source,
    size_t in_sourceLength,
    int16_t in_sourcePrecision,
    TDWExactNumericType& io_target
);

/// @brief A function that will convert strings to time types.
///
/// @param in_strValue      The string value to convert. (NOT OWN)
/// @param in_length        The number of characters in in_strValue.
/// @param in_precision     The target seconds precision.
/// @param out_time         Output converted time
int ConvertStringToTimestamp(
    const char* in_source,
    size_t in_sourceLength,
    int16_t in_sourcePrecision,
    TDWTimestamp& io_target
);

#endif // _ORCLCUSTOMCONVERTERS_H_
