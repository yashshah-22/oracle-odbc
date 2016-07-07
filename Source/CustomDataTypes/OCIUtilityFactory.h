// =================================================================================================
///  @file OCIUtilityFactory.h
///
///  Definition of the class OCIUtilityFactory.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_TRUTILITYFACTORY_H_
#define _SIMBA_ORACLEOCI_TRUTILITYFACTORY_H_

#include "UtilityFactory.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief This class derives from UtilityFactory to return the proper Oracle factories and
    /// handlers.
    class OCIUtilityFactory : public UtilityFactory
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCIUtilityFactory();

        /// @brief Destructor.
        virtual ~OCIUtilityFactory();

        /// @brief Get the SqlConverterFactory.
        ///
        /// @return A SqlConverterFactory. (OWN)
        virtual AutoPtr<SqlConverterFactory> CreateSqlConverterFactory();

        /// @brief Get the SqlDataFactory.
        /// 
        /// @return A SqlDataFactory. (OWN)
        virtual AutoPtr<SqlDataFactory> CreateSqlDataFactory();

        /// @brief Get the SqlTypeMetadataFactory.
        ///
        /// @return A SqlTypeMetadataFactory. (OWN)
        virtual AutoPtr<SqlTypeMetadataFactory> CreateSqlTypeMetadataFactory();
    };
}
}

#endif
