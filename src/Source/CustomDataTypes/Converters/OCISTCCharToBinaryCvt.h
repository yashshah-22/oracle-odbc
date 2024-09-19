/// =================================================================================================
///  @file OCISTCCharToBinaryCvt.h
///
///  Definition of the class OCISTCCharToBinaryCvt.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTCCHARTOBINARYCVT_H_
#define _SIMBA_ORACLEOCI_OCISTCCHARTOBINARYCVT_H_

#include "OracleOCI.h"

#include "ISqlToCConverter.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Class for converting character types to Teradata binary format.
    class OCISTCCharToBinaryCvt :  public ISqlToCConverter
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCISTCCharToBinaryCvt() {}

        /// @brief Destructor.
        virtual ~OCISTCCharToBinaryCvt() {}

        /// @brief Converts the source data from the source SQL type to the target SQL_C type.
        /// 
        /// @param in_source            The source SqlData from which to convert.
        /// @param in_target            The target SqlCData to which to convert.
        ///
        /// @return Pointer to a type conversion result, or NULL in case of success.
        virtual ConversionResult* Convert(SqlData& in_source, SqlCData& in_target);
    };
}
}

#endif
