// =================================================================================================
///  @file OCISimpleResultSet.h
///
///  Definition of the class OCISimpleResultSet
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISIMPLERESULTSET_H_
#define _SIMBA_ORACLEOCI_OCISIMPLERESULTSET_H_

#include "OracleOCI.h"

#include "AutoPtr.h"
#include "AutoVector.h"
#include "DSIResultSetColumns.h"
#include "DSISimpleResultSet.h"
#include "OCIFetchThread.h"
#include "OCIInternalBuffer.h"
#include "SqlData.h"

#define OCI_MAX_DESCRIPTOR_32_BIT 1000000

namespace Simba
{
namespace OracleOCI
{
    struct OCIContext;
    class OCIStatement;
}
}

namespace Simba
{
namespace OracleOCI
{

    enum SimpleResultType
    {
        // Simple resultset, fetch multiple rows at a time.
        RT_SIMPLE,

        // Non Array Simple resultset, fetch single row at a time.
        RT_NONARRAYSIMPLE,

        // Resultset is yet to be determined.
        RT_UNDETERMINED
    };

    /// @brief OracleOCI implementation for IResult.
    class OCISimpleResultSet : public Simba::DSI::DSISimpleResultSet
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_log                   The log to use for logging. (NOT OWN)
        /// @param in_columns               The columns for this result set. (OWN)
        /// @param in_context               The OCIContext. (NOT OWN)
        /// @param in_rowSize               Size of 1 row excluding lob columns.
        /// @param in_bufferMemoryLimit     Optional upper limit for the amount of bytes the driver's buffers 
        ///                                 are to be bound by.
        /// @param in_withQuery             With component of the select query used to obtain LOB size
        /// @param in_selectEndQuery        Select query after from clause used to obtain LOB size
        /// @param in_selectColumnNameMap   Map containing column names and their alias.
        /// @param in_timestampFlag         Flag to determine if the column is of type timestamp
        /// @param in_isComplexQuery        Flag to determine if its a complex query.
        /// @param in_statement             The statement which created this result set. (NOT OWN)
        OCISimpleResultSet(
            ILogger* in_log,
            Simba::DSI::DSIResultSetColumns* in_columns, 
            OCIContext* in_context,
            simba_uint32 in_rowSize,
            simba_uint32 in_bufferMemoryLimit,
            simba_string in_withQuery,
            simba_string in_selectEndQuery,
            std::map<simba_string, simba_string>& in_selectColumnNameMap,
            bool in_timestampFlag,
            bool in_isComplexQuery,
            OCIStatement* in_statement);

        /// @brief Destructor.
        virtual ~OCISimpleResultSet();

        /// @brief Returns the row count.
        ///
        /// @return The row count, or Simba::DSI::IResult::ROW_COUNT_UNKNOWN if the row count is 
        ///         unknown.
        virtual simba_unsigned_native GetRowCount();

        /// @brief Retrieves an IColumns* which can provide access to column metadata for each 
        /// columns in the result. (NOT OWN)
        ///
        /// May return NULL if there are no columns associated with the result.
        ///
        /// @return IColumns reference that provides access to column metadata. (NOT OWN)
        virtual Simba::DSI::IColumns* GetSelectColumns();

        /// @brief Determine if the number of rows in the result set is known.
        ///
        /// @return True if the number of rows in the result set is known; false otherwise.
        virtual bool HasRowCount();

        /// @brief Traverses the result set. 
        /// 
        /// Different CursorTypes correspond to support for different sets of values of 
        /// in_direction.
        ///
        /// It is expected that the IResult's internal cursor is positioned before the 
        /// start of the result set before the first Move().
        /// 
        /// @param in_direction     Direction to traverse the result set
        /// @param in_offset        Used for certain directions to indicate an offset from a 
        ///                         relative position.
        ///
        /// @exception DSIException if the direction is not supported.
        ///
        /// @return true if there are more rows left, false otherwise.
        virtual bool Move(
            Simba::DSI::DSIDirection in_direction, 
            simba_signed_native in_offset);

        /// @brief Fills in in_data with a chunk of data for the given column in the current row. 
        /// 
        /// Overrides DSISimpleResultSet's implementation to avoid extra virtual function
        /// call to GetData().
        /// 
        /// The SqlTypeMetadata* used by in_data is the same SqlTypeMetadata* exposed by 
        /// the IColumn describing the column.
        ///
        /// The following procedure should be implemented by this method:
        ///
        ///     - if the data is null, call in_data->SetNull(true). in_offset and in_maxSize can 
        ///       be ignored
        ///
        ///     - if the data is not of a character or binary type, then the value should be 
        ///       copied into the pointer returned by in_data->GetBuffer(). in_offset and 
        ///       in_maxSize can be ignored
        ///
        ///     - if the data is of a character or binary type:
        ///         - in_offset specifies the starting point to copy data from, in # of bytes
        ///           from the start of that piece of data
        ///             - in_offset must be aligned properly to the start of a data element
        ///         - in_maxSize indicates the maximum number of bytes to copy
        ///             - if in_maxSize is RETRIEVE_ALL_DATA, it means that the whole piece of 
        ///               data should be copied
        ///         - the size of the data chunk being copied should be set with 
        ///             in_data->SetLength()
        ///             - this length is the number of full elements copied
        ///             - if there's only room for a partial element at the end, it does not 
        ///               need to be copied, and should not be included in the SetLength() length
        ///             - calling SetLength() must be done before copying data in, because it 
        ///               modifies the size of the data buffer
        ///         - the chunk of data starting at in_offset which is at a maximum in_size 
        ///           bytes long should be copied into the pointer returned by 
        ///           in_data->GetBuffer(). 
        ///             - null termination is not necessary, though for character data the buffer 
        ///               has extra room available at the end for a null terminator
        ///
        /// @param in_column        A column index. The first column uses index 0.
        /// @param in_data          Holds a buffer to store the requested data. (NOT OWN)
        /// @param in_offset        Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize       Maximum number of bytes of data to returning in in_data.
        ///
        /// @return True if there is more data; false otherwise.
        virtual bool RetrieveData(
            simba_uint16 in_column,
            SqlData* in_data,
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

    // Protected ================================================================================== 
    protected:
        /// @brief Clean up memory by closing the cursor.
        /// 
        /// Called from CloseCursor() to ensure that the ResultSet performs any special 
        /// handling and that it clears associated memory.
        virtual void DoCloseCursor();

        /// @brief Called from Move() to indicate that the cursor should now be moved to the next 
        /// row.
        ///
        /// @return True if there are more rows in the ResultSet; false otherwise.
        virtual bool MoveToNextRow();
    
    // Private =====================================================================================
    private:
        /// @brief Create new OCI data buffers for retrieval from OCI. Allocate memory for OCI data if necessary.
        void CreateBuffersForOCI();

        /// @brief Sets m_ociArrayFetchRows based on the max size of the lob columns and determines
        ///        the result type.
        void LobFetchSize();

        /// @brief Bind columns for retrieval from OCI for Non array Simple ResultSet. Allocate memory for OCI 
        ///        data if necessary.
        void BindColumnsForLOB();

        /// @brief Calculates and set number of rows to be fetched.
        void SetFetchRowsSize();

        // The statement which created this result set. (NOT OWN).
        OCIStatement* m_statement;

        // The columns in this result. (OWN)
        AutoPtr<Simba::DSI::DSIResultSetColumns> m_columns;

        // The data engine context. (NOT OWN)
        OCIContext* m_context;

        // Log. (NOT OWN)
        ILogger* m_log;

        // Information about the columns in the result set.
        OCICurrentRowContext m_currentRowContext;

        // Fetch thread used for retrieving results. (OWN)
        AutoPtr<OCIFetchThread> m_fetchThread;
        
        // Holds the SqlDatas for each cell for a given row. The SqlData*s are OWNed.
        // This is the initial buffer to cache into.
        AutoVector<OCIInternalBuffer> m_rowData;

        // Holds the SqlDatas for each cell for a given row.  The SqlData*s are OWNed.
        // This buffer is initially empty and may never be used if all request rows fit 
        // in the first buffer
        AutoVector<OCIInternalBuffer> m_emptyData;

        // RowSetBuffer object corresponding to the first buffer used for result caching. (OWN)
        AutoPtr<OCIRowSetBuffer> m_rowBuffer;

        // RowSetBuffer object corresponding to the initially empty buffer. (OWN)
        AutoPtr<OCIRowSetBuffer> m_emptyBuffer;

        // Cached user data types for use during data retrieval.
        std::vector<simba_uint16> m_userDataTypes;

        // Cached TDW types for use during data retrieval.
        std::vector<TDWType> m_tdwTypes;

        // Size of 1 row.
        simba_uint64 m_rowSize;

        // Number of rows in the buffer to allocate for array fetching.
        simba_uint32 m_ociArrayFetchRows;

        // Optional upper limit for the amount of bytes the driver's buffers are to be bound by.
        simba_uint32 m_bufferMemoryLimit;

        // Name of lob columns whose size has to be calculated.
        std::vector<simba_string> m_lobNames;

        // Indicates if lob column is any char type
        std::vector<bool> m_isCharLob;

        // Max size of each lob column
        std::vector<simba_uint64> m_lobSize;

        // Current index of lob column
        simba_uint16 m_lobIndex;

        // Select query after from clause used to obtain LOB size
        simba_string m_selectEndQuery;

        // With component of the select query used to obtain LOB size
        simba_string m_withQuery;

        // Type of the result set.
        SimpleResultType m_resultType;

        // The flag to determine if the column is of type timestamp
        bool m_timestampFlag;
    };
}
}

#endif
