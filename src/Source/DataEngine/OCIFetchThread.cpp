//==================================================================================================
///  @file OCIFetchThread.cpp
///
///  Implementation of the class OCIFetchThread.
///
///  Copyright (C) 2013 Simba Technologies Incorporated.
//==================================================================================================

#include "OCIFetchThread.h"

#include "AutoSemaphoreUp.h"
#include "IColumn.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIFetchThread::OCIFetchThread(
    OCIContext* in_context, 
    OCIStatement* in_statement, 
    OCIRowSetBuffer* in_rowBuffer, 
    OCIRowSetBuffer* in_emptyBuffer, 
    Simba::DSI::DSIResultSetColumns* in_columns, 
    simba_uint32 in_arrayFetchRows, 
    ILogger* in_logger) :
        Thread(),
        m_context(in_context),
        m_statement(in_statement),
        m_logger(in_logger),
        m_bufferFetchIndex(0),
        m_bufferCacheIndex(0),
        m_hasCachedRows(false),
        m_currentNumFetchedRows(0),
        m_columns(in_columns),
        m_ociArrayFetchRows(in_arrayFetchRows)
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIFetchThread", "OCIFetchThread");
    m_cachedBuffers[0] = *in_rowBuffer;
    m_cachedBuffers[1] = *in_emptyBuffer;
    m_columnCount = m_columns->GetColumnCount();
    m_fetchBufferSemaphore.Up();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIFetchThread::~OCIFetchThread()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIFetchThread::GetNextBuffer(OCIRowSetBuffer*& out_buffer)
{
    // If the thread is still running, then continue only if there is a buffer available.
    if (IsRunning())
    {
        m_cacheBufferSemaphore.Down();
    }

    // Get the next buffer.
    assert(m_bufferFetchIndex < 2);
    out_buffer = &m_cachedBuffers[m_bufferFetchIndex];
    assert(out_buffer);

    // Ensure that there are more rows.
    if (!out_buffer->m_serverHasMoreRows)
    {
        return false;
    }

    // Switch to the next buffer for the next buffer fetch
    m_bufferFetchIndex = (m_bufferFetchIndex + 1) % 2;

    // Only allow the thread to switch back to the other buffer if the buffers have been switched
    // and the next write to the buffer selected will not overwrite data that has yet to be read.
    if (m_bufferFetchIndex == m_bufferCacheIndex)
    {
        m_fetchBufferSemaphore.Up();
    }

    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
sword OCIFetchThread::GetErrorCode()
{
    return m_errorCode;
}

// Protected =======================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIFetchThread::DoExecute()
{
    while (IsRunning())
    {
        // Wait for a buffer to be available.
        m_fetchBufferSemaphore.Down();

        if (!IsRunning())
        {
            break;
        }

        // Using an AutoSemaphoreUp to make sure that the signal is sent 
        // to indicate that a buffer is free at this point.
        AutoSemaphoreUp autoSemaphoreUp(m_cacheBufferSemaphore);
 
        // Initialize the row and cell length indicator members. Bind the array columns,
        // and handle NCHAR columns before fetching the rows from the Oracle database.
        for (simba_uint16 i = 0; i < m_columnCount; ++i)
        {
        
            m_cachedBuffers[m_bufferCacheIndex].m_rowSetBuffer[i]->InitializeIndicators(
                m_ociArrayFetchRows);

            IColumn* column = m_columns->GetColumn(i);
            const SqlTypeMetadata& metadata = m_columns->GetColumn(i)->GetMetadata();
            /*SqlTypeMetadata* metadata = column->GetMetadata();*/
            //AutoPtr<SqlTypeMetadata>metadata;

            OCIDefine* def = NULL;

            m_errorCode = OCIDefineByPos2(
                m_context->m_stmtHandle, 
                &def, 
                m_context->m_errorHandle, 
                (i + 1), 
                m_cachedBuffers[m_bufferCacheIndex].m_rowSetBuffer[i]->GetBuffer(), 
                m_cachedBuffers[m_bufferCacheIndex].m_rowSetBuffer[i]->GetLength(), 
                m_cachedBuffers[m_bufferCacheIndex].m_rowSetBuffer[i]->GetOCIType(), 
                m_cachedBuffers[m_bufferCacheIndex].m_rowSetBuffer[i]->GetFirstRowIndicatorElement(), 
                m_cachedBuffers[m_bufferCacheIndex].m_rowSetBuffer[i]->GetFirstCellLengthElement(), 
                0, 
                OCI_DEFAULT);
            if (m_errorCode != OCI_SUCCESS)
            {
                ErrorCleanup("OCIDefineByPos", m_errorCode);
                return;
            }

        // For OCI, we need to set the character set to UTF16 explicitly for nchar columns.
        // Reference: http://docs.oracle.com/cd/B10500_01/server.920/a96529/ch6.htm#1005368
            if (metadata.IsWideCharacterType())
            {
                ub2 csid = OCI_UTF16ID;
                m_errorCode = OCIAttrSet(
                    def,
                    OCI_HTYPE_DEFINE,
                    &csid,
                    0,
                    OCI_ATTR_CHARSET_ID,
                    m_context->m_errorHandle);
                if (m_errorCode != OCI_SUCCESS)
                {
                    ErrorCleanup("OCIAttrSet-ID", m_errorCode);
                    return;
                }

                ub1 cform = SQLCS_NCHAR;
                m_errorCode = OCIAttrSet(
                    def,
                    static_cast<ub4>(OCI_HTYPE_DEFINE),
                    &cform,
                    0,
                    OCI_ATTR_CHARSET_FORM,
                    m_context->m_errorHandle);
                if (m_errorCode != OCI_SUCCESS)
                {
                    ErrorCleanup("OCIAttrSet-Form", m_errorCode);
                    return;
                }
            }
        }

        // If the current buffer being used does not have any cached rows, check if we 
        // fetched at least 1 row previously, but the last known number of fetched rows 
        // was less than the maximum number of rows allowed in the buffer; this means that the last
        // fetch to retrieve the data has already been performed; the fetch thread is stopped here.
        // Otherwise, continue fetching rows into the local buffer.  Set the member variables
        // of the current buffer accordingly to indicate whether the buffer has cached rows,
        // and whether the server has more rows to be retrieved.  If the current buffer already 
        // had cached rows, then increment the current row number variable.  If the server has no 
        // more rows left to retrieve, stop the thread.  Otherwise, set the cache buffer index
        // variable correctly for the next buffer switch.
        if (!m_cachedBuffers[m_bufferCacheIndex].m_hasCachedRows)
        {
            if ((m_currentNumFetchedRows < m_ociArrayFetchRows) && 
                (m_currentNumFetchedRows > 0))
            {
                m_cachedBuffers[m_bufferCacheIndex].m_serverHasMoreRows = false;
                Stop();
                return;
            }

            try
            {
                m_errorCode = OCIStmtFetch2(
                    m_context->m_stmtHandle,
                    m_context->m_errorHandle,
                    m_ociArrayFetchRows,
                    OCI_FETCH_NEXT,
                    0,
                    OCI_DEFAULT);
                if (!CheckStmtFetch(m_context->m_errorHandle, m_errorCode, m_statement->GetWarningListener()))
                {
                    ErrorCleanup("OCIStmtFetch2", m_errorCode);
                    return;
                }

                m_errorCode = OCIAttrGet(
                    m_context->m_stmtHandle,
                    OCI_HTYPE_STMT,
                    (void*)&m_currentNumFetchedRows,
                    NULL,
                    OCI_ATTR_ROWS_FETCHED,
                    m_context->m_errorHandle);
                if (m_errorCode != OCI_SUCCESS)
                {
                    ErrorCleanup("OCIAttrGet", m_errorCode);
                    return;
                }
                
            }
            catch (ErrorException& e)
            {
                if (m_statement->GetWarningListener())
                {
                    m_statement->GetWarningListener()->PostError(e);
                }

                // Stop the fetch.
                m_currentNumFetchedRows = 0;
            }
      
            m_cachedBuffers[m_bufferCacheIndex].m_numRows = m_currentNumFetchedRows;

            if (m_currentNumFetchedRows > 0)
            { 
                m_cachedBuffers[m_bufferCacheIndex].m_hasCachedRows = true;
                m_cachedBuffers[m_bufferCacheIndex].m_serverHasMoreRows = true;
            }
            else
            {
                m_cachedBuffers[m_bufferCacheIndex].m_serverHasMoreRows = false;
            }
        }
        else
        {
            m_cachedBuffers[m_bufferCacheIndex].m_currentRowNumber++;
            m_cachedBuffers[m_bufferCacheIndex].m_serverHasMoreRows = true;
        }

        if (!m_cachedBuffers[m_bufferCacheIndex].m_serverHasMoreRows)
        {
            Stop();
        }
        else
        {
            m_bufferCacheIndex = (m_bufferCacheIndex + 1) % 2;
            assert(m_bufferCacheIndex < 2);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIFetchThread::DoStop()
{
    // If the thread is stopped, ensure that it won't be stuck in the DoExecute() loop.
    m_fetchBufferSemaphore.Up();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIFetchThread::ErrorCleanup(const simba_string& fnName, sword rc)
{
    m_logger->LogFunctionEntrance(LOG_NAMESPACE, "OCIFetchThread", "ErrorCleanup");
    m_logger->LogTrace(LOG_NAMESPACE, "OCIFetchThread", "ErrorCleanup", "FnName = %s and rc = %d", fnName.c_str(), rc);
    m_currentNumFetchedRows = 0;
    m_cachedBuffers[m_bufferCacheIndex].m_numRows = m_currentNumFetchedRows;
    m_cachedBuffers[m_bufferCacheIndex].m_serverHasMoreRows = false;
    Stop();
}
