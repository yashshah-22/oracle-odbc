/// =================================================================================================
///  @file OCISTCNumericToCharCvt.h
///
///  Definition of the class OCISTCNumericToCharCvt.
///
///  Copyright (C) 2012-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTCNUMERICTOCHARCVT_H_
#define _SIMBA_ORACLEOCI_OCISTCNUMERICTOCHARCVT_H_

#include "OracleOCI.h"

#include "ISqlToCConverter.h"
#include <vector>

namespace Simba
{
namespace Support
{
    class SqlCTypeMetadata;
}
}

namespace Simba
{
namespace OracleOCI
{
    /// @brief Class for converting Oracle NUMBER data types to SQL_C_ char types.
    class OCISTCNumericToCharCvt :  public ISqlToCConverter
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCISTCNumericToCharCvt() : m_targetMeta(NULL), m_codeUnitSize(1) {}

        /// @brief Destructor.
        virtual ~OCISTCNumericToCharCvt() {}

        /// @brief Converts the source data from the source SQL type to the target SQL_C type.
        /// 
        /// @param in_source            The source SqlData from which to convert.
        /// @param in_target            The target SqlCData to which to convert.
        ///
        /// @return Pointer to a type conversion result, or NULL in case of success.
        virtual ConversionResult* Convert(SqlData& in_source, SqlCData& in_target);

    // Private ====================================================================================
    private:
        // Buffer for temporary char data. Only used for SQL_C_WCHAR conversion.
        std::vector<simba_char> m_asciiBuffer;

        // The cached pointer to the target metadata, used for determining when to change the code
        // unit size. (NOT OWN)
        SqlCTypeMetadata* m_targetMeta;

        // The cached code unit size.
        simba_int32 m_codeUnitSize;
    };
}
}

#endif
