//==================================================================================================
///  @file OCIFetchThread.h
///
///  Definition of the Class OCIFetchThread
///
///  Copyright (C) 2013 Simba Technologies Incorporated
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIFETCHTHREAD_H_
#define _SIMBA_ORACLEOCI_OCIFETCHTHREAD_H_

#include "OracleOCI.h"

#include "AutoPtr.h"
#include "DSIResultSetColumns.h"
#include "OCIContext.h"
#include "OCIRowSetBuffer.h"
#include "OCIStatement.h"
#include "Semaphore.h"
#include "SqlData.h"
#include "Thread.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief This class represents a thread that continually fetches result set rows in bulk 
    /// into an array from an Oracle database.  It is also responsible to ensure that it always 
    /// writes to one buffer while the application thread reads from another.
    class OCIFetchThread : public Thread
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_context                                  The data engine context. (NOT OWN)
        /// @param in_statement                                The statement that created the result set. (NOT OWN)
        /// @param in_rowBuffer                                Initial data buffer created to begin storing results into. (NOT OWN)
        /// @param in_emptyBuffer                              Data buffer created to store more results into if the initial data buffer is full. (NOT OWN)
        /// @param in_rowIndicator                             Holds the indicator variables for each cell for a given row.
        /// @param in_cellLengths                              Holds the array of lengths for each cell for a given row.
        /// @param in_columns                                  The columns in this result. (NOT OWN)
		/// @param in_arrayFetchRows						   The number of rows in the fetch buffer.
        /// @param in_logger                                   The Logger. (NOT OWN)
        OCIFetchThread(
            OCIContext* in_context, 
            OCIStatement* in_statement, 
            OCIRowSetBuffer* in_rowBuffer, 
            OCIRowSetBuffer* in_emptyBuffer, 
            Simba::DSI::DSIResultSetColumns* in_columns, 
            simba_uint32 in_arrayFetchRows, 
            ILogger* in_logger);
    
        /// @brief Desctructor.
        virtual ~OCIFetchThread(void);

        /// @brief Switches the buffer/buffer index indicating which buffer that the result data 
        ///        is being read from by the application thread, and which buffer that the result
        ///        data is being written to by the fetch thread.
        ///
        /// @param out_buffer                    The buffer to use next to read more data.
        ///
        /// @return Boolean value indicating whether or not the database server 
        ///         has more rows to be retrieved.
        bool GetNextBuffer(OCIRowSetBuffer*& out_buffer);

        /// @brief Gets error code returned by OCI function, to be used by ResultSet
        ///
        /// @return sword value containing the errorcode
        sword GetErrorCode();

        // Protected ===================================================================================
        protected:
            /// @brief Parses rows retrieved from the Oracle database.
            void DoExecute();

            /// @brief Stops thread execution.
            void DoStop();

        // Private =====================================================================================
        private:
            /// @brief Incase OCI function returns error then cleanup Fetchthread
            ///
            void ErrorCleanup(const simba_string& fnName,sword rc);

            // The data engine context. (NOT OWN)
            OCIContext* m_context;

            // The statement that created the result set. (NOT OWN)
            OCIStatement* m_statement;

            // The logger. (NOT OWN)
            ILogger* m_logger;

            // The current chunk of result set data.  Two buffers; one for the fetch thread
            // to write into, and another for the application to read from.
            OCIRowSetBuffer m_cachedBuffers[2];

            // The index of the buffer to retrieve.
            simba_uint16 m_bufferFetchIndex;

            // The index of the buffer to cache into.
            simba_uint16 m_bufferCacheIndex;

            // Semaphore to track the number of buffers to fetch.
            Semaphore m_fetchBufferSemaphore;

            // Semaphore to track the number of buffers to cache.
            Semaphore m_cacheBufferSemaphore;

            // Boolean value of whether or not cached rows are present for the application thread to process.
            bool m_hasCachedRows;

            // Number of fetched rows from most recent fetch statement.
            int m_currentNumFetchedRows;

            // The columns in this result. (Not OWN)
            Simba::DSI::DSIResultSetColumns* m_columns;

            // Column Count
            simba_uint16 m_columnCount;

            // Number of rows in the buffer to allocate for array fetching.
            simba_uint32 m_ociArrayFetchRows;

            // Error code returned by OCI
            sword m_errorCode;
    };
}
}

#endif