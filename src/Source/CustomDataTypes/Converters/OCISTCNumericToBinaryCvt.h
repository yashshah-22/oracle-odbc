/// =================================================================================================
///  @file OCISTCNumericToBinaryCvt.h
///
///  Definition of the class OCISTCNumericToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTCNUMERICTOBINARYCVT_H_
#define _SIMBA_ORACLEOCI_OCISTCNUMERICTOBINARYCVT_H_

#include "OracleOCI.h"

#include "ISqlToCConverter.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Class for converting numeric types to Teradata binary format.
    ///
    /// @tparam T indicates the target binary size, depending on precision one of:
    ///     - simba_byte    precision [1-2]
    ///     - simba_int16   precision [3-4]
    ///     - simba_int32   precision [5-9]
    ///     - simba_int64   precision [10-18]
    ///     - simba_byte*   precision [19-38]
    template <typename T>
    class OCISTCNumericToBinaryCvt :  public ISqlToCConverter
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCISTCNumericToBinaryCvt() {}

        /// @brief Destructor.
        virtual ~OCISTCNumericToBinaryCvt() {}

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
    ConversionResult* OCISTCNumericToBinaryCvt<simba_byte*>::Convert(
        SqlData& in_source, 
        SqlCData& in_target);
}
}

#endif
