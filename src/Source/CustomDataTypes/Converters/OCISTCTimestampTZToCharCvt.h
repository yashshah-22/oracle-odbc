/// =================================================================================================
///  @file OCISTCTimestampTZToCharCvt.h
///
///  Definition of the class OCISTCTimestampTZToCharCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTCTIMESTAMPTZTOCHARCVT_H_
#define _SIMBA_ORACLEOCI_OCISTCTIMESTAMPTZTOCHARCVT_H_

#include "OracleOCI.h"

#include "ISqlToCConverter.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Class for converting Oracle TIMESTAMP with timezone data type to SQL_C char types.
    ///
    /// @tparam StringT indicates the type of character to convert to, simba_char* or wchar_t* for
    ///                 unicode types.
    template <typename StringT>
    class OCISTCTimestampTZToCharCvt :  public ISqlToCConverter
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCISTCTimestampTZToCharCvt() {}

        /// @brief Destructor.
        virtual ~OCISTCTimestampTZToCharCvt() {}

        /// @brief Converts the source data from the source SQL type to the target SQL_C type.
        /// 
        /// @param in_source            The source SqlData from which to convert.
        /// @param in_target            The target SqlCData to which to convert.
        ///
        /// @return Pointer to a type conversion result, or NULL in case of success.
        virtual ConversionResult* Convert(SqlData& in_source, SqlCData& in_target);
    };

    /// Template partial specialization.
    //
    // MAINTENANCE NOTE:
    // 1. This is necessary for portability reasons.
    // 2. "virtual" keyword _MUST_ not be present.
    template <>
    ConversionResult* OCISTCTimestampTZToCharCvt<simba_char*>::Convert(
        SqlData& in_source, 
        SqlCData& in_target);
    template <>
    ConversionResult* OCISTCTimestampTZToCharCvt<wchar_t*>::Convert(
        SqlData& in_source, 
        SqlCData& in_target);
}
}

#endif
