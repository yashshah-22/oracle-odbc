// =================================================================================================
///  @file OCISimpleResultSet.cpp
///
///  Implementation of the class OCISimpleResultSet
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISimpleResultSet.h"

#include "EncodingInfo.h"
#include "IColumn.h"
#include "OCIBLOBBuffer.h"
#include "OCIBufferHelpers.h"
#include "OCICLOBBuffer.h"
#include "OCICustomNumeric.h"
#include "OCICustomTimestamp.h"
#include "OCIInternalBuffer.h"
#include "OCINumericBuffer.h"
#include "OCIStatement.h"
#include "OCITimestampBuffer.h"
#include "OCIVarLengthBuffer.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISimpleResultSet::OCISimpleResultSet(
    ILogger* in_log,
    DSIResultSetColumns* in_columns, 
    OCIContext* in_context,
    simba_uint16 in_arrayFetchRows,
    OCIStatement* in_statement) :
        DSISimpleResultSet(),
        m_currentRowContext(OCICurrentRowContext()),
        m_statement(in_statement),
        m_columns(in_columns),
        m_context(in_context),
        m_ociArrayFetchRows(in_arrayFetchRows),
        m_log(in_log)
{
    const simba_uint16 columnCount = m_columns->GetColumnCount();
    m_userDataTypes.reserve(columnCount);
    
    for (simba_uint16 i = 0; i < columnCount; ++i)
    {
        IColumn* column = m_columns->GetColumn(i);
        SqlTypeMetadata* metadata = column->GetMetadata();

        // Cache the user data type for the column, for use during data retrieval.
        m_userDataTypes.push_back(metadata->GetUserDataType());
    }

    // Remove this call if we can unbind columns in OCI.
    CreateBuffersForOCI();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISimpleResultSet::~OCISimpleResultSet()
{
    // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISimpleResultSet::HasRowCount()
{
    return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_unsigned_native OCISimpleResultSet::GetRowCount()
{
    return ROW_COUNT_UNKNOWN;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IColumns* OCISimpleResultSet::GetSelectColumns()
{
    return m_columns.Get();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISimpleResultSet::Move(DSIDirection in_direction, simba_signed_native in_offset)
{

     ENTRANCE_LOG(m_log, "Simba::OracleOCI", "OCISimpleResultSet", "MoveToNextRow");
     assert(DSI_DIR_NEXT == in_direction);

     

     // If the buffers have been created and all rows in the buffer have been retrieved, 
     // indicate there are no more cached rows and move the row pointer of the buffer 
     // to the beginning of the buffer again. Otherwise, continue moving the row pointer of the 
     // buffer to the next row position as long as there are rows in the buffer.
    if (NULL != m_currentRowContext.m_currentBuffer)
    {
        if (m_currentRowContext.m_currentRowInBuffer >= 
            (m_currentRowContext.m_currentBuffer->m_numRows - 1)) 
        {
            m_currentRowContext.m_currentBuffer->m_hasCachedRows = false;

            for (int columnNum = 0; columnNum < m_columns->GetColumnCount(); columnNum++)
            {
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[columnNum]->ResetToFirstBufferPosition();
            }
        }
        else  if (m_currentRowContext.m_currentBuffer->m_numRows > 0) 
        {
            for (int columnNum = 0; columnNum < m_columns->GetColumnCount(); columnNum++)
            {
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[columnNum]->MoveToNextRow();
            }
        }
    }
    // Initialize the two buffers for forward buffering and array fetching 
    // before starting the fetch thread if the fetch thread has not started.
    if (m_fetchThread.IsNull())
    {
        m_rowBuffer = new OCIRowSetBuffer(m_rowData);
        m_emptyBuffer = new OCIRowSetBuffer(m_emptyData);
        m_fetchThread.Attach(new OCIFetchThread(
            m_context, 
            m_statement, 
            m_rowBuffer.Get(), 
            m_emptyBuffer.Get(), 
            m_columns.Get(), 
            m_ociArrayFetchRows, 
            m_log));
        m_fetchThread->Start();

        if (!m_fetchThread->GetNextBuffer(m_currentRowContext.m_currentBuffer))
        {
            return false;
        }
    }
    else if (++m_currentRowContext.m_currentRowInBuffer >= 
        m_currentRowContext.m_currentBuffer->m_numRows)
    {
        if (!m_fetchThread->GetNextBuffer(m_currentRowContext.m_currentBuffer))
        {
            // No more rows.
            return false;
        }
        // Point the cursor to the first row of this new set of result data.
        m_currentRowContext.m_currentRowInBuffer = 0;
    }
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISimpleResultSet::RetrieveData(
    simba_uint16 in_column, 
    SqlData* in_data,
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    assert((in_column >= 0) && (in_column < m_columns->GetColumnCount()));


    if (-1 == 
        m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetRowIndicatorArrayAt(
        m_currentRowContext.m_currentRowInBuffer))
    {
        in_data->SetNull(true);
        return false;
    }

    switch (in_data->GetMetadata()->GetTDWType())
    {
        case TDW_SQL_WCHAR:
        case TDW_SQL_CHAR:
        {
             return AttachVarLengthData(
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column], 
                in_data, 
                in_offset,
                in_maxSize, 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetCellLengthArrayAt(
                m_currentRowContext.m_currentRowInBuffer));
        }

        case TDW_SQL_VARCHAR:
        case TDW_SQL_LONGVARCHAR:
        {

             if (SQLT_CLOB == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCICLOBBuffer*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer())->ConvertToLongVarchar(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            return AttachVarLengthData(
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column], 
                in_data, 
                in_offset,
                in_maxSize, 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetCellLengthArrayAt(
                m_currentRowContext.m_currentRowInBuffer));
        }

        case TDW_SQL_UINTEGER:
        {
            memcpy(in_data->GetBuffer(), 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer(), 
                sizeof(simba_uint32));
            return false;
        }

        case TDW_SQL_SINTEGER:
        {
            memcpy(in_data->GetBuffer(), 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer(), 
                sizeof(simba_int32));
            return false;
        }

        case TDW_SQL_REAL:
        {
            memcpy(in_data->GetBuffer(), 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer(), 
                sizeof(simba_double32));
            return false;
        }

        case TDW_SQL_FLOAT:
        case TDW_SQL_DOUBLE:
        {
            memcpy(in_data->GetBuffer(), 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer(), 
                sizeof(simba_double64));
            return false;
        }

        case TDW_SQL_WVARCHAR:
        case TDW_SQL_WLONGVARCHAR:
        {
            if (SQLT_CLOB == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCICLOBBuffer*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer())->ConvertToWLongVarchar(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            return AttachVarLengthData(
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column], 
                in_data, 
                in_offset, 
                in_maxSize,
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetCellLengthArrayAt(
                m_currentRowContext.m_currentRowInBuffer));
        }

        case TDW_SQL_DECIMAL:
        case TDW_SQL_NUMERIC:
        {
            reinterpret_cast<OCICustomNumeric*>(in_data)->SetInternalBuffer(
                reinterpret_cast<OCINumericBuffer*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]));

            return false;
        }

        case TDW_SQL_BINARY:
        case TDW_SQL_VARBINARY:
        case TDW_SQL_LONGVARBINARY:
        {
            if (SQLT_BLOB == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCIBLOBBuffer*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column])->ConvertToLongVarbinary(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            if (SQLT_BFILEE == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCIBLOBBuffer*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column])->ConvertBFileToLongVarbinary(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            return AttachVarLengthData(
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column], 
                in_data,
                in_offset, 
                in_maxSize, 
                m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetCellLengthArrayAt(
                m_currentRowContext.m_currentRowInBuffer));
        }

        case TDW_SQL_TYPE_TIMESTAMP:
        {
            reinterpret_cast<OCICustomTimestamp*>(in_data)->SetInternalBuffer(
                reinterpret_cast<OCITimestampBuffer*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]));
            return false;
        }

        case TDW_SQL_INTERVAL_DAY_TO_SECOND:
        {
            TDWDaySecondInterval* targetBuffer = reinterpret_cast<TDWDaySecondInterval*>(in_data->GetBuffer());

            // Note: These casts are necessary on Linux.
            targetBuffer->Set(
                reinterpret_cast<simba_char*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer()), 
                static_cast<simba_size_t>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetCellLengthArrayAt(
                m_currentRowContext.m_currentRowInBuffer)),
                in_data->GetMetadata()->GetLengthOrIntervalPrecision(),
                in_data->GetMetadata()->GetPrecision(),
                true);

            return false;
        }

        case TDW_SQL_INTERVAL_YEAR_TO_MONTH:
        {
            TDWYearMonthInterval* targetBuffer = reinterpret_cast<TDWYearMonthInterval*>(in_data->GetBuffer());
            
            // Note: These casts are necessary on Linux.
            targetBuffer->Set(
                reinterpret_cast<simba_char*>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetBuffer()), 
                static_cast<simba_size_t>(m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column]->GetCellLengthArrayAt(
                m_currentRowContext.m_currentRowInBuffer)),
                in_data->GetMetadata()->GetLengthOrIntervalPrecision(),
                true);

            return false;
        }

        default:
        {
            OCITHROWGEN("SqlTypeNotSupported");
            return false;
        }            
    }
}

// Protected =======================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISimpleResultSet::DoCloseCursor()
{
    
    if (!m_fetchThread.IsNull())
    {
        m_fetchThread->Stop();
        m_fetchThread->Join();
        m_fetchThread.Attach(NULL);
    }

    // Calling OCIStmtFetch and passing 0 as the third parameter will cancel the cursor. 
    sword err = OCIStmtFetch2(
        m_context->m_stmtHandle, 
        m_context->m_errorHandle, 
        0, 
        OCI_FETCH_NEXT, 
        0, 
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

    if (!m_rowBuffer.IsNull())
    {
        m_rowBuffer->m_numRows = 0;
        m_rowBuffer->m_currentRowNumber = 0;
        m_rowBuffer->m_hasCachedRows = false;
        m_rowBuffer->m_serverHasMoreRows = true;
        m_rowBuffer->m_rowSetBuffer.clear();
    }

    if (!m_emptyBuffer.IsNull())
    {
        m_emptyBuffer->m_numRows = 0;
        m_emptyBuffer->m_currentRowNumber = 0;
        m_emptyBuffer->m_hasCachedRows = false;
        m_emptyBuffer->m_serverHasMoreRows = true;
        m_emptyBuffer->m_rowSetBuffer.clear();
    }

    if (m_currentRowContext != NULL)
    {
        m_currentRowContext.m_currentBuffer = NULL;
        m_currentRowContext.m_currentRowInBuffer = 0;
    }

}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISimpleResultSet::MoveToNextRow()
{
    ENTRANCE_LOG(m_log, "Simba::OracleOCI", "OCISimpleResultSet", "MoveToNextRow");

    return true;
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISimpleResultSet::CreateBuffersForOCI()
{
    // Create new OCI data buffers and allocate the necessary memory.
    const simba_uint16 columnCount = m_columns->GetColumnCount();
    m_rowData.reserve(columnCount);
    m_emptyData.reserve(columnCount);

     for (simba_uint16 i = 0; i < columnCount; ++i)
    {
         IColumn* column = m_columns->GetColumn(i);
        SqlTypeMetadata* metadata = column->GetMetadata();

        // Cell buffer hasn't been created yet, so create it.
        OCIInternalBuffer* data = CreateOCIDataBuffer(
            m_context, 
            metadata, 
            column->GetColumnSize(), 
            m_ociArrayFetchRows);
        OCIInternalBuffer* emptyData = CreateOCIDataBuffer(m_context,
            metadata, 
            column->GetColumnSize(),
            m_ociArrayFetchRows);
        m_emptyData.push_back(emptyData);
        m_rowData.push_back(data);
     }
}
