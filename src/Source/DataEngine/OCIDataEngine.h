// =================================================================================================
///  @file OCIDataEngine.h
///
///  Definition of the class OCIDataEngine.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIDATAENGINE_H_
#define _SIMBA_ORACLEOCI_OCIDATAENGINE_H_

#include "OracleOCI.h"
#include "DSIDataEngine.h"
//#include "OCIStatementCache.h"

#define OCI_DESCRIPTOR_ALLOCATOR 6

namespace Simba
{
namespace DSI
{
    class DSIResultSetColumns;
}
namespace Support
{
    class SqlTypeMetadata;
}
namespace OracleOCI
{
    struct OCIContext;
}
}
namespace Simba
{
    namespace OracleOCI
    {
        class OCIConnection;
     //   class OCIStatementCache;
    }
}

namespace Simba
{
namespace OracleOCI
{
    /// @brief OCIDataEngine derived from DSIDataEngine.
    class OCIDataEngine : public Simba::DSI::DSIDataEngine
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_statement             The parent IStatement. (NOT OWN)
        /// @param in_context               The OCIContext. (NOT OWN)
        OCIDataEngine(Simba::DSI::IStatement* in_statement, OCIContext* in_context);

        /// @brief Destructor.
        ~OCIDataEngine();

        /// @brief Makes a new IResult* which contains a metadata data source and filters to filter 
        /// out rows in the metadata table that are not needed.
        ///
        /// @param in_metadataTableID       Identifier to create the appropriate metadata table.
        /// @param in_filterValues          Filters to be applied to the metadata table.
        /// @param in_escapeChar            Escape character used in filtering.
        /// @param in_identifierQuoteChar   Quote identifier, which is the quotation mark that this 
        ///                                 filter recognizes.
        /// @param in_filterAsIdentifier    Indicates if string filters are treated as identifiers.
        ///                                 If in_metadataID is true, string filters are treated as 
        ///                                 identifiers.  Otherwise, filters are not treated as 
        ///                                 identifiers.
        ///
        /// @return New IResult reference that contains a metadata data source and filters out 
        /// data not needed. (OWN)
        virtual Simba::DSI::DSIMetadataSource* MakeNewMetadataTable(
            Simba::DSI::DSIMetadataTableID in_metadataTableID, 
            Simba::DSI::DSIMetadataRestrictions& in_restrictions,
            const std::vector<Simba::DSI::DSIMetadataFilter*>& in_filters,
            const simba_wstring& in_escapeChar,
            const simba_wstring& in_identifierQuoteChar,
            bool in_filterAsIdentifier);

        /// @brief Prepares the given SQL-string for execution.  
        ///
        /// An IQueryExecutor is returned, which will be used to handle query execution.  The 
        /// provided SQL-string will have already have been converted to the underlying 
        /// datasource's native syntax.
        /// 
        /// Will always either return a valid IQueryExecutor, or throw an exception.
        /// 
        /// This method will take the native SQL query and send it to the server as a request.  
        /// It will get the response from the server then interpret the response.  From the response 
        /// it gets from the server, it may construct the query executor by providing it with an 
        /// IResults* upon construction.  The IResults* is simply a container holding IResult* that
        /// describes each result generated from the query.
        ///
        /// Otherwise, it may throw an appropriate exception according to the response from the 
        /// server.
        /// 
        /// @param in_sqlQuery              The SQL string to prepare.
        ///
        /// @return IQueryExecutor reference that is used to handle query execution. (OWN)
        /*virtual Simba::DSI::IQueryExecutor* Prepare(const simba_wstring& in_sqlQuery);*/
        AutoPtr<Simba::DSI::IQueryExecutor>
            Prepare(const simba_wstring& in_sqlQuery, bool in_willCallPopulateParams) override;

    // Private =====================================================================================
    private:

        /// @brief Function to return the size of a row for a set of columns
        ///
        /// @param in_columnSize     The size of the data column.
        /// @param out_timestampFlag The flag to determine if the column is of type timestamp
        ///
        /// @return the size of rows for a column.
        simba_uint32 GetRowSize(Simba::DSI::DSIResultSetColumns* in_columns,bool &out_timestampFlag) const;

        /// @brief Function to return the cell size of a valength buffer relative to sqlType.
        ///
        /// @param in_sqlType        The sql type of the buffer.
        /// @param in_columnSize     The size of the data column.
        ///
        /// @return Size of cell for the sqlType passed in.
        simba_int16 GetVarLengthBufferCellSize(simba_int16 in_sqlType, simba_uint32 in_columnSize) const;

        /// @brief Utility function for retrieving the metadata for a datatype.
        /// 
        /// @param in_type                  The data type identifier.
        /// @param in_columnHdl             The column handle. (NOT OWN)
        ///
        /// @return The SqlTypeMetadata for the given type. (OWN)
        SqlTypeMetadata* GetTypeMetadata(simba_uint16 in_type, OCIParam* in_columnHdl);

        /// @brief This utility function constructs the select list metadata columns for Select
        /// statements.
        ///
        /// @return The columns for the result set. (OWN)
        Simba::DSI::DSIResultSetColumns* MakeSelectListMDColumns();

        // The OCI context. (NOT OWN)
        OCIContext* m_context;

        OCIConnection* m_connection;

        // Connection settings.
        const OCISettings& m_settings;

        //// Create object of Statement caching
        //OCIStatementCache* m_cache;
    };
}
}

#endif
