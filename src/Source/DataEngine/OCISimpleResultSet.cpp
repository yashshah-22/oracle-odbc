// =================================================================================================
///  @file OCISimpleResultSet.cpp
///
///  Implementation of the class OCISimpleResultSet
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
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

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISimpleResultSet::OCISimpleResultSet(
    ILogger* in_log,
    DSIResultSetColumns* in_columns, 
    OCIContext* in_context,
    simba_uint32 in_rowSize,
    simba_uint32 in_bufferMemoryLimit,
    simba_string in_withQuery,
    simba_string in_selectEndQuery,
    std::map<simba_string, simba_string>& in_selectColumnNameMap,
    bool in_timestampFlag,
    bool in_isComplexQuery,
    OCIStatement* in_statement) :
        DSISimpleResultSet(),
        m_currentRowContext(OCICurrentRowContext()),
        m_statement(in_statement),
        m_columns(in_columns),
        m_context(in_context),
        m_rowSize(in_rowSize),
        m_bufferMemoryLimit(in_bufferMemoryLimit),
        m_ociArrayFetchRows(1),
        m_selectEndQuery(in_selectEndQuery),
        m_withQuery(in_withQuery),
        m_log(in_log),
        m_resultType(RT_UNDETERMINED),
        m_timestampFlag(in_timestampFlag),
        m_lobIndex(0)
{
    const simba_uint16 columnCount = m_columns->GetColumnCount();
    m_userDataTypes.reserve(columnCount);
    m_tdwTypes.reserve(columnCount);

    for (simba_uint16 i = 0; i < columnCount; ++i)
    {
        IColumn* column = m_columns->GetColumn(i);
        const SqlTypeMetadata& metadata = m_columns->GetColumn(i)->GetMetadata();
       /* AutoPtr<SqlTypeMetadata>metadata;*/
        // Cache the user data type for the column, for use during data retrieval.
        m_userDataTypes.push_back(metadata.GetUserDataType());
        m_tdwTypes.push_back(metadata.GetTDWType());

        if (metadata.IsLOBType() && m_resultType == RT_UNDETERMINED)
        {
            if (m_userDataTypes[i] == SQLT_BFILEE || m_userDataTypes[i] == SQLT_LBI)
            {
                // The size for the above types cannot be calculated using dbms_lob.getlength() and 
                // hence fetch 1 row at a time.
                // Long RAW is deprecated and BFile is not currently supported by out driver.
                // ToDo: Fix BFile support
                m_resultType = RT_NONARRAYSIMPLE;
                m_lobNames.clear();
                m_isCharLob.clear();
            }
            else if (in_isComplexQuery)
            {
                // We fetch LOB data for complex query using LOB locator i.e. 1 row at a time.
                m_resultType = RT_NONARRAYSIMPLE;
            }
            else
            {
                simba_wstring lobName;
                column->GetName(lobName);
                std::map<simba_string, simba_string>::const_iterator itr;
                if (!in_selectColumnNameMap.empty() && ((itr = in_selectColumnNameMap.find(lobName.GetAsPlatformString())) != in_selectColumnNameMap.end()))
                {
                    m_lobNames.push_back(itr->second);
                }
                else
                {
                    m_lobNames.push_back(lobName.GetAsPlatformString());
                }
                m_isCharLob.push_back(metadata.IsAnyCharacterType());
            }
        }
    }

    // lobNames being empty and m_resultType = RT_UNDETERMINED implies there are no lob columns
    if (m_lobNames.empty() && m_resultType == RT_UNDETERMINED)
    {
        m_resultType = RT_SIMPLE;
        SetFetchRowsSize();
    }
    else if(!m_lobNames.empty())
    {
        m_lobSize.reserve(m_lobNames.size());
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISimpleResultSet::~OCISimpleResultSet()
{
    if (!m_fetchThread.IsNull())
    {
        // Make sure that any running fetch thread is terminated properly if the table is being
        // destroyed.
        m_fetchThread->Stop();
        m_fetchThread->Join();
    }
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
#ifdef _DEBUG
     ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCISimpleResultSet", "Move");
#endif
     assert(DSI_DIR_NEXT == in_direction);

     if (RT_UNDETERMINED == m_resultType)
     {
         // Determine the result type which helps us determine if we are to fetch 1 row at time
         // or if we can fetch multiple rows at a time.
         LobFetchSize();
     }

     if (RT_SIMPLE == m_resultType)
     {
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
                 const simba_uint16 numColumns = m_tdwTypes.size();

                 for (simba_uint16 columnNum = 0; columnNum < numColumns; ++columnNum)
                 {
                     m_currentRowContext.m_currentBuffer->m_rowSetBuffer[columnNum]->ResetToFirstBufferPosition();
                 }
             }
             else if (0 < m_currentRowContext.m_currentBuffer->m_numRows)
             {
                 const simba_uint16 numColumns = m_tdwTypes.size();
                 for (simba_uint16 columnNum = 0; columnNum < numColumns; ++columnNum)
                 {
                     m_currentRowContext.m_currentBuffer->m_rowSetBuffer[columnNum]->MoveToNextRow();
                 }
             }
         }
         // Initialize the two buffers for forward buffering and array fetching 
         // before starting the fetch thread if the fetch thread has not started.
         if (m_fetchThread.IsNull())
         {
             CreateBuffersForOCI();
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
                 CHK_OCI_SUCCESS(m_context->m_errorHandle, m_fetchThread->GetErrorCode());
                 return false;
             }
         }
         else if (m_currentRowContext.m_currentBuffer != NULL && (++m_currentRowContext.m_currentRowInBuffer >= m_currentRowContext.m_currentBuffer->m_numRows))
         {
             if (!m_fetchThread->GetNextBuffer(m_currentRowContext.m_currentBuffer))
             {
                 // No more rows.
                 CHK_OCI_SUCCESS(m_context->m_errorHandle, m_fetchThread->GetErrorCode());
                 return false;
             }

             // Point the cursor to the first row of this new set of result data.
             m_currentRowContext.m_currentRowInBuffer = 0;
         }
     }
     else
     {
         if(m_rowData.empty())
            BindColumnsForLOB();
         sword err = OCIStmtFetch2(
             m_context->m_stmtHandle,
             m_context->m_errorHandle,
             1,
             OCI_FETCH_NEXT,
             0,
             OCI_DEFAULT);
         CheckStmtExecute(m_context->m_errorHandle, err, m_statement->GetWarningListener());

         return (OCI_NO_DATA != err);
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

    OCIInternalBuffer* ociBuffer;
    int rowNumIndex;
    if (RT_SIMPLE == m_resultType)
    {
        ociBuffer = m_currentRowContext.m_currentBuffer->m_rowSetBuffer[in_column];
        rowNumIndex = m_currentRowContext.m_currentRowInBuffer;
    }
    else
    {
        ociBuffer = m_rowData[in_column];
        rowNumIndex = 0;
    }
    
    if (OCI_IND_NULL == ociBuffer->GetRowIndicatorArrayAt(rowNumIndex))
    {
        in_data->SetNull(true);
        return false;
    }
    else {
        in_data->SetNull(false);
    }

    assert(m_tdwTypes[in_column] == in_data->GetMetadata()->GetTDWType());
    switch (m_tdwTypes[in_column])
    {
        case TDW_SQL_WCHAR:
        case TDW_SQL_CHAR:
        {
             return AttachVarLengthData(
                ociBuffer, 
                in_data, 
                in_offset,
                in_maxSize, 
                ociBuffer->GetCellLengthArrayAt(rowNumIndex));
        }

        case TDW_SQL_VARCHAR:
        case TDW_SQL_LONGVARCHAR:
        {
            if (SQLT_CLOB == m_userDataTypes[in_column])
            {
                if (m_resultType == RT_NONARRAYSIMPLE)
                    return reinterpret_cast<OCICLOBBuffer*>(ociBuffer)->ConvertToLongVarchar(
                        in_data,
                        in_offset,
                        in_maxSize);
                else
                {
                    return SetVarLengthData(
                        ociBuffer,
                        in_data,
                        in_offset,
                        in_maxSize,
                        ociBuffer->GetCellLengthArrayAt(rowNumIndex));
                }
            }

            return AttachVarLengthData(
                ociBuffer, 
                in_data, 
                in_offset,
                in_maxSize, 
                ociBuffer->GetCellLengthArrayAt(rowNumIndex));
        }

        case TDW_SQL_UINTEGER:
        {
            memcpy(in_data->GetBuffer(), ociBuffer->GetBuffer(), sizeof(simba_uint32));
            return false;
        }

        case TDW_SQL_SINTEGER:
        {
            memcpy(in_data->GetBuffer(), ociBuffer->GetBuffer(), sizeof(simba_int32));
            return false;
        }

        case TDW_SQL_REAL:
        {
            memcpy(in_data->GetBuffer(), ociBuffer->GetBuffer(), sizeof(simba_double32));
            return false;
        }

        case TDW_SQL_FLOAT:
        case TDW_SQL_DOUBLE:
        {
            memcpy(in_data->GetBuffer(), ociBuffer->GetBuffer(), sizeof(simba_double64));
            return false;
        }

        case TDW_SQL_WVARCHAR:
        case TDW_SQL_WLONGVARCHAR:
        {
            if (SQLT_CLOB == m_userDataTypes[in_column])
            {
                if (m_resultType == RT_NONARRAYSIMPLE)
                {
                    return reinterpret_cast<OCICLOBBuffer*>(ociBuffer)->ConvertToWLongVarchar(
                        in_data,
                        in_offset,
                        in_maxSize);
                }
                else
                {
                    return SetVarLengthData(
                        ociBuffer,
                        in_data,
                        in_offset,
                        in_maxSize,
                        ociBuffer->GetCellLengthArrayAt(rowNumIndex));
                }
            }

            return AttachVarLengthData(
                ociBuffer, 
                in_data, 
                in_offset, 
                in_maxSize,
                ociBuffer->GetCellLengthArrayAt(rowNumIndex));
        }

        case TDW_SQL_DECIMAL:
        case TDW_SQL_NUMERIC:
        {
            reinterpret_cast<OCICustomNumeric*>(in_data)->SetInternalBuffer(
                reinterpret_cast<OCINumericBuffer*>(ociBuffer));

            return false;
        }

        case TDW_SQL_BINARY:
        case TDW_SQL_VARBINARY:
        case TDW_SQL_LONGVARBINARY:
        {
            if (SQLT_BLOB == m_userDataTypes[in_column])
            {               
                if (m_resultType == RT_NONARRAYSIMPLE)
                {
                    return reinterpret_cast<OCIBLOBBuffer*>(ociBuffer)->ConvertToLongVarbinary(
                        in_data,
                        in_offset,
                        in_maxSize);
                }
                else
                {
                    return SetVarLengthData(
                        ociBuffer,
                        in_data,
                        in_offset + OCI_T_LBI_LLENGTH,
                        in_maxSize,
                        ociBuffer->GetCellLengthArrayAt(rowNumIndex) + OCI_T_LBI_LLENGTH);
                }
            }

            if (SQLT_BFILEE == m_userDataTypes[in_column])
            {
                if (m_resultType == RT_NONARRAYSIMPLE)
                {
                    return reinterpret_cast<OCIBLOBBuffer*>(ociBuffer)->ConvertBFileToLongVarbinary(
                        in_data,
                        in_offset,
                        in_maxSize);
                }

                else
                {
                    return SetVarLengthData(
                        ociBuffer,
                        in_data,
                        in_offset + OCI_T_LBI_LLENGTH,
                        in_maxSize,
                        ociBuffer->GetCellLengthArrayAt(rowNumIndex) + OCI_T_LBI_LLENGTH);
                }
            }

            if (SQLT_LBI == m_userDataTypes[in_column])
            {
                /* For LONG RAW column, Oracle return as LONG VARRAW data type,
                which contains length data in the first four bytes.
                skip the first four bytes to retrieve the real data.
                */
                return AttachVarLengthData(
                    m_rowData[in_column],
                    in_data,
                    in_offset + OCI_T_LBI_LLENGTH,
                    in_maxSize,
                    ociBuffer->GetCellLengthArrayAt(rowNumIndex) + OCI_T_LBI_LLENGTH);
            }

            return AttachVarLengthData(
                ociBuffer, 
                in_data,
                in_offset, 
                in_maxSize, 
                ociBuffer->GetCellLengthArrayAt(m_currentRowContext.m_currentRowInBuffer));
        }

        case TDW_SQL_TYPE_TIMESTAMP:
        {
            reinterpret_cast<OCICustomTimestamp*>(in_data)->SetInternalBuffer(
                reinterpret_cast<OCITimestampBuffer*>(ociBuffer));
            return false;
        }

        case TDW_SQL_INTERVAL_DAY_TO_SECOND:
        {
            TDWDaySecondInterval* targetBuffer = reinterpret_cast<TDWDaySecondInterval*>(in_data->GetBuffer());

            // Note: These casts are necessary on Linux.
            targetBuffer->Set(
                reinterpret_cast<simba_char*>(ociBuffer->GetBuffer()), 
                static_cast<simba_size_t>(ociBuffer->GetCellLengthArrayAt(
                    rowNumIndex)),
                in_data->GetMetadata()->GetLength(),
                in_data->GetMetadata()->GetPrecision(),
                true);

            return false;
        }

        case TDW_SQL_INTERVAL_YEAR_TO_MONTH:
        {
            TDWYearMonthInterval* targetBuffer = reinterpret_cast<TDWYearMonthInterval*>(in_data->GetBuffer());
            
            // Note: These casts are necessary on Linux.
            targetBuffer->Set(
                reinterpret_cast<simba_char*>(ociBuffer->GetBuffer()), 
                static_cast<simba_size_t>(ociBuffer->GetCellLengthArrayAt(
                    rowNumIndex)),
                in_data->GetMetadata()->GetLength(),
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

    m_rowData.DeleteClear();

    if(RT_SIMPLE == m_resultType)
        m_emptyData.DeleteClear();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISimpleResultSet::MoveToNextRow()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCISimpleResultSet", "MoveToNextRow");

    return true;
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISimpleResultSet::CreateBuffersForOCI()
{
    // Create new OCI data buffers and allocate the necessary memory.
    const simba_uint16 columnCount = m_tdwTypes.size();
    m_rowData.reserve(columnCount);
    m_emptyData.reserve(columnCount);

    for (simba_uint16 i = 0; i < columnCount; ++i)
    {
        IColumn* column = m_columns->GetColumn(i);
        const SqlTypeMetadata& metadata = m_columns->GetColumn(i)->GetMetadata();

        simba_uint64 lobSize = 0;
        if (metadata.IsLOBType())
            lobSize = m_lobSize[m_lobIndex++];

        // Cell buffer hasn't been created yet, so create it.
        OCIInternalBuffer* data = CreateOCIDataBuffer(
            m_context, 
            const_cast<SqlTypeMetadata*>(&metadata),
            metadata.GetColumnSize(),
            m_ociArrayFetchRows,
            m_resultType,
            lobSize);
        m_rowData.push_back(data);
        OCIInternalBuffer* emptyData = CreateOCIDataBuffer(m_context,
            const_cast<SqlTypeMetadata*>(&metadata),
            metadata.GetColumnSize(),
            m_ociArrayFetchRows,
            m_resultType,
            lobSize);
        m_emptyData.push_back(emptyData);
     }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISimpleResultSet::LobFetchSize()
{
    simba_string query = "";
    if (!m_withQuery.empty())
    {
        query = m_withQuery;
    }
    query += "select ";
    int lobColumnCount = m_lobNames.size();
    for (simba_uint16 i = 0; i < lobColumnCount; ++i)
    {
        query = query + "max(dbms_lob.getlength(\"" + m_lobNames[i] + "\")) ";
        if (i < lobColumnCount - 1)
            query = query + ",";
    }
    query = query + "from " + m_selectEndQuery;

    // If prepare or execute fails, fall back to fetching through lob locator.
    OCIStmt* stmt;
    sword errCode = OCIStmtPrepare2(
        m_context->m_svcHandle,
        &stmt,
        m_context->m_errorHandle,
        reinterpret_cast<const text*>(query.c_str()),
        static_cast<ub4>(query.length()),
        NULL,
        0,
        OCI_NTV_SYNTAX,
        OCI_DEFAULT);
    if (OCI_ERROR == errCode)
    {
        errCode = OCIStmtRelease(stmt, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        m_resultType = RT_NONARRAYSIMPLE;
        return;
    }

    errCode = OCIStmtExecute(
        m_context->m_svcHandle,
        stmt,
        m_context->m_errorHandle,
        0,
        0,
        NULL,
        NULL,
        32);
    if (OCI_ERROR == errCode)
    {
        errCode = OCIStmtRelease(stmt, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        m_resultType = RT_NONARRAYSIMPLE;
        return;
    }

    OCIDefine* def = NULL;
    simba_uint64 *lobSizes = new simba_uint64[lobColumnCount];
    int size = sizeof(lobSizes[0]);
    for (simba_uint16 i = 0; i < lobColumnCount; ++i)
    {
        // Set default values for LOB size, since null LOB doesn't edit memory.
        if (m_isCharLob[i])
        {
            lobSizes[i] = 0;
        }
        else
        {
            // First 4 bytes are contain size followed by data.
            lobSizes[i] = OCI_T_LBI_LLENGTH;
        }
        errCode = OCIDefineByPos(
            stmt,
            &def,
            m_context->m_errorHandle,
            (i + 1),
            &(lobSizes[i]),
            size,
            SQLT_INT,
            NULL,
            NULL,
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
    }

    errCode = OCIStmtFetch2(
        stmt,
        m_context->m_errorHandle,
        1,
        OCI_FETCH_NEXT,
        0,
        OCI_DEFAULT);
    CheckStmtFetch(m_context->m_errorHandle, errCode, m_statement->GetWarningListener());

    errCode = OCIStmtRelease(stmt, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    for (simba_uint16 i = 0; i < lobColumnCount; ++i)
    {
        if (m_isCharLob[i])
        {
            // The multiplier will be added while creating the buffer so we don't need to add it here.
            // However we will need to add it to calculate the number of rows to be fetched.
            m_lobSize.push_back(lobSizes[i]);
            m_rowSize += (lobSizes[i] + 1) * OCI_MAX_NUM_BYTES_PER_CHAR;
        }
        else
        {
            // If its not char implies its binary and within binary lobs the first 4 bytes are its
            // size followed by the data.
            m_lobSize.push_back(lobSizes[i] + OCI_T_LBI_LLENGTH);
            m_rowSize += lobSizes[i];
        }
        
    }

    SetFetchRowsSize();

    // Deallocate memory for local variables
    delete[] lobSizes;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISimpleResultSet::BindColumnsForLOB()
{
    const simba_uint16 columnCount = m_columns->GetColumnCount();
    m_rowData.reserve(columnCount);

    // Retrieve metadata of each column
    for (simba_uint16 i = 0; i < columnCount; ++i)
    {
        IColumn* column = m_columns->GetColumn(i);
        const SqlTypeMetadata& metadata = m_columns->GetColumn(i)->GetMetadata();

        // Cell buffer hasn't been created yet, so create it and initialize the indicators
        OCIInternalBuffer* data = CreateOCIDataBuffer(m_context, const_cast<SqlTypeMetadata*>(&metadata), metadata.GetColumnSize(), (simba_int16)1, m_resultType, 0);
        data->InitializeIndicators(1);
        m_rowData.push_back(data);
        OCIDefine* def = NULL;

        sword err = OCIDefineByPos2(
            m_context->m_stmtHandle,
            &def,
            m_context->m_errorHandle,
            (i + 1),
            data->GetBuffer(),
            data->GetLength(),
            data->GetOCIType(),
            data->GetFirstRowIndicatorElement(),
            data->GetFirstCellLengthElement(),
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

        // For OCI, we need to set the character set to UTF16 explicitly for nchar columns.
        // Reference: http://docs.oracle.com/cd/B10500_01/server.920/a96529/ch6.htm#1005368
        if (metadata.IsWideCharacterType())
        {
            ub2 csid = OCI_UTF16ID;
            sword errCode = OCIAttrSet(
                def,
                OCI_HTYPE_DEFINE,
                &csid,
                0,
                OCI_ATTR_CHARSET_ID,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

            ub1 cform = SQLCS_NCHAR;
            errCode = OCIAttrSet(
                def,
                static_cast<ub4>(OCI_HTYPE_DEFINE),
                &cform,
                0,
                OCI_ATTR_CHARSET_FORM,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISimpleResultSet::SetFetchRowsSize()
{
    simba_uint32 singleBufferSize = m_bufferMemoryLimit / 2;
    m_ociArrayFetchRows = singleBufferSize / m_rowSize;

    // m_ociArrayFetchRows = 0 indicates that we dont have sufficient memory for double buffering and hence
    // fetch 1 row at time using the entire buffer.
    if (0 == m_ociArrayFetchRows)
    {
        m_resultType = RT_NONARRAYSIMPLE;
        m_ociArrayFetchRows = 1;
    }
    else
        m_resultType = RT_SIMPLE;

    // OCI 12.2 32bit is not able to deallocate over 1.1 million descriptors 
#if (0 == PLATFORM_IS_64_BIT)
    if (m_timestampFlag == true)
    {
        if (m_ociArrayFetchRows > OCI_MAX_DESCRIPTOR_32_BIT)
        {
            m_ociArrayFetchRows = OCI_MAX_DESCRIPTOR_32_BIT;
        }
    }
#endif
}
