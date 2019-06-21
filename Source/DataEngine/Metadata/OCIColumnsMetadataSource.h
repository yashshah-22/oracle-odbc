// =================================================================================================
///  @file OCIColumnsMetadataSource.h
///
///  Definition of the class OCIColumnsMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCICOLUMNSMETADATASOURCE_H_
#define _SIMBA_ORACLEOCI_OCICOLUMNSMETADATASOURCE_H_

#include "OCIAbstractColumnMetadataSource.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Metadata source for column information about the database.
    class OCIColumnsMetadataSource : public OCIAbstractColumnMetadataSource
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_restrictions      Restrictions that may be applied to the metadata table
        /// @param in_context           The OCI context. (NOT OWN)
        /// @param in_isODBC3x          Flag indicating the driver is in ODBC 3x mode or not.
        /// @param in_settings          The settings for the connection to use.
        /// @param in_logger            The Logger. (NOT OWN)
        OCIColumnsMetadataSource(
            Simba::DSI::DSIMetadataRestrictions& in_restrictions,
            OCIContext* in_context,
            bool in_isODBC3x,
            const OCISettings& in_settings,
            ILogger* in_logger);

        /// @brief Destructor.
        virtual ~OCIColumnsMetadataSource();

        /// @brief Fills in in_data with data for the given column in the current row. 
        /// 
        /// The target column is identified by in_columnTag which can be found in 
        /// DSIMetadataColumnIdentifierDefns.h
        ///
        /// @param in_columnTag         Identifier that identifies a column.
        /// @param in_data              Holds a buffer to store the requested data. (NOT OWN)
        /// @param in_offset            Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize           Maximum number of bytes of data to return in in_data.
        /// 
        /// @return True if there is more data; false otherwise.
        virtual bool GetMetadata(
            Simba::DSI::DSIOutputMetadataColumnTag in_columnTag,
            SqlData* in_data, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

    // Private =====================================================================================
    private:
        /// @brief Generate the query based on search keywords.
        ///
        /// @param in_restrictions      The restrictions to use to create the query.
        void GenerateQuery(Simba::DSI::DSIMetadataRestrictions& in_restrictions);
        
        /// @brief Retrieve metadata about tables and store them in the member data variables (for
        /// the provided rows limit)
        void InitializeData();

        // The current schema name in the list.
        OCIWVarCharColumn m_schemaName;

        // The current table name in the list.
        OCIWVarCharColumn m_tableName;

        // The current column name in the list.
        OCIWVarCharColumn m_columnName;

        // The maximum length in bytes or number of characters depending on the char semantics.
        IntCell m_charLength;

        // The current data length in the list.
        IntCell m_dataLength;

        // The current data precision in the list.
        IntCell m_dataPrecision;

        // The current data scale in the list.
        IntCell m_dataScale;

        // The current nullable in the list.
        IntCell m_nullable;

        // The current is nullable in the list.
        OCIWVarCharColumn m_isNullable;

        // The current column id in the list.
        IntCell m_columnID;
    };
}
}

#endif
