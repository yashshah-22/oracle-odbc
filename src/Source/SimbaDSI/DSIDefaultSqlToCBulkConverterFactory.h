// =================================================================================================
///  @file DSIDefaultSqlToCBulkConverterFactory.h
///
///  Definition of DSIDefaultSqlToCBulkConverterFactory.
///
///  Copyright (C) 2021 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_DSIDEFAULTSQLTOCBULKCONVERTERFACTORY_H_
#define _SIMBA_SUPPORT_DSIDEFAULTSQLTOCBULKCONVERTERFACTORY_H_

#include "DSISqlToCBulkConverterFactory.h"
#include "DSISqlToCBulkBuilderFuncGenerator.h"

namespace Simba
{
namespace DSI
{
    class IConnection;;
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief A helper function initializing SQL to C bulk converter factory from TDW_SQL_MIN to TDW_SQL_FLOAT.
    ///
    /// @param in_connection      The connection.
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    DSISqlToCBulkConverterFactoryForSqlRange<Impl::DefaultSqlToCBulkBuilderFuncGenerator, TDW_SQL_MIN, TDW_SQL_FLOAT>*
    InitializeDSIDefaultSqlToCBulkConverterFactory_CharToFloat(IConnection& in_connection);

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief A helper function initializing SQL to C bulk converter factory from TDW_SQL_DOUBLE to TDW_SQL_MAX.
    ///
    /// @param in_connection      The connection.
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    DSISqlToCBulkConverterFactoryForSqlRange<Impl::DefaultSqlToCBulkBuilderFuncGenerator, TDW_SQL_DOUBLE, TDW_SQL_MAX>*
        InitializeDSIDefaultSqlToCBulkConverterFactory_DoubleToMax(IConnection& in_connection);
}
}

#endif
