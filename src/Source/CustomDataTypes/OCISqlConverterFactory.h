// =================================================================================================
///  @file OCISqlConverterFactory.h
///
///  Definition of the class OCISqlConverterFactory.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISQLCONVERTERFACTORY_H_
#define _SIMBA_ORACLEOCI_OCISQLCONVERTERFACTORY_H_

#include "OracleOCI.h"
#include "SqlConverterFactory.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief This class derives from SqlConverterFactory to provide custom conversions for
    /// selected data types.
    class OCISqlConverterFactory : public SqlConverterFactory
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_useTDBinaryConverters Flag indicating whether or not TD binary converters
        ///                                 should be returned.
        OCISqlConverterFactory(bool in_useTDBinaryConverters);

        /// @brief Destructor.
        virtual ~OCISqlConverterFactory();

    // Protected ===================================================================================
    protected:
        /// @brief Creates a new SqlToCConverter.
        /// 
        /// @param in_source                The source SqlData from which to convert.
        /// @param in_target                The target SqlCData to which to convert.
        /// @param in_warningListener       The IWarningListener to use for posting warnings. 
        ///                                 (NOT OWN)
        /// 
        /// @return A new ISqlToCConverter for the given source and target types. (OWN)
        virtual AutoPtr<ISqlToCConverter> CreateNewCustomSqlToCConverter(
            const SqlData& in_source,
            const SqlCData& in_target,
            IWarningListener* in_warningListener);

    // Private =====================================================================================
    private:
        // Flag indicating whether or not TD binary converters should be returned.
        bool m_useTDBinaryConverters;
    };
}
}

#endif
