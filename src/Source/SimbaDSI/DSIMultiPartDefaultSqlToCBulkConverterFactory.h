// =========================================================================================================================
///  @file DSIMultiPartDefaultSqlToCBulkConverterFactory.h
///
///  Definition of the class DSIMultiPartDefaultSqlToCBulkConverterFactory.
///
///  Copyright (C) 2021 Simba Technologies Incorporated.
// =========================================================================================================================

#ifndef _SIMBA_DSI_DSIMULTIPARTDEFAULTSQLTOCBULKCONVERTERFACTORY_H_
#define _SIMBA_DSI_DSIMULTIPARTDEFAULTSQLTOCBULKCONVERTERFACTORY_H_

#include "AutoPtr.h"

#include "DSISqlToCBulkConverterFactoryForSqlRange.h"
#include "DSISqlToCBulkBuilderFuncGenerator.h"

namespace Simba
{
namespace DSI
{
    class IConnection;
}
namespace Support
{
    class IWarningListener;
    class ISqlToCBulkConverter;
    class SqlTypeMetadata;
    class SqlCTypeMetadata;
}
}

namespace Simba
{
namespace DSI
{
    /// @brief The default DSI factory class for creating SQL -> C bulk converters.
    ///        Note: The factory is split into two parts to work around some OS limit (e.g. centos5)
    ///        that does not allow large object file.
    template <template <TDWType SqlType, TDWType SqlCType> class BuilderFuncGenerator>
    class DSIMultiPartDefaultSqlToCBulkConverterFactory : public ISqlToCBulkConverterFactory
    {
        // Public ==========================================================================================================
        public:
        /// @brief Constructor.
        ///
        /// @param in_connection        The parent connection.
        DSIMultiPartDefaultSqlToCBulkConverterFactory(Simba::DSI::IConnection& in_connection);

        /// @brief Creates a new SQL -> C bulk converter.
        ///
        /// @param in_source            The source SqlTypeMetadata from which to convert.
        /// @param in_target            The target SqlCTypeMetadata to which to convert.
        /// @param in_warningListener   The IWarningListener to use for posting warnings.
        ///
        /// @return A new ISqlToCBulkConverter for the given source and target types, or a NULL
        ///         AutoPtr if the conversion is not supported. (OWN)
        AutoPtr<ISqlToCBulkConverter> Create(
            const SqlTypeMetadata& in_source,
            const SqlCTypeMetadata& in_target,
            IWarningListener& in_warningListener) const SIMBA_OVERRIDE;

        // Private =========================================================================================================
        private:
        // first part of the factory
        AutoPtr<DSISqlToCBulkConverterFactoryForSqlRange<BuilderFuncGenerator, TDW_SQL_MIN, TDW_SQL_FLOAT> > m_charToFloat;

        // second part of the factory
        AutoPtr<DSISqlToCBulkConverterFactoryForSqlRange<BuilderFuncGenerator, TDW_SQL_DOUBLE, TDW_SQL_MAX> > m_doubleToMax;
    };

}
}

#endif
