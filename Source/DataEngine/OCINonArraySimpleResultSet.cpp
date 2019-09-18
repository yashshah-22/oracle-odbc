// =================================================================================================
///  @file OCINonArraySimpleResultSet.cpp
///
///  Implementation of the class OCINonArraySimpleResultSet
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCINonArraySimpleResultSet.h"

#include "EncodingInfo.h"
#include "IColumn.h"
#include "OCIBLOBBuffer.h"
#include "OCIBufferHelpers.h"
#include "OCICLOBBuffer.h"
#include "OCIConnection.h"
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
OCINonArraySimpleResultSet::OCINonArraySimpleResultSet(
    ILogger* in_log,
    DSIResultSetColumns* in_columns, 
    OCIContext* in_context,
    OCIStatement* in_statement) :
        DSISimpleResultSet(),
        m_statement(in_statement),
        m_columns(in_columns),
        m_context(in_context),
        m_log(in_log),
        m_rowIndicator(m_columns->GetColumnCount(), 0),
        m_cellLengths(m_columns->GetColumnCount(), 0),
        m_settings(reinterpret_cast<OCIConnection*>(in_statement->GetParentConnection())->GetSettings())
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
    BindColumnsForOCI();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCINonArraySimpleResultSet::~OCINonArraySimpleResultSet()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCINonArraySimpleResultSet::HasRowCount()
{
    return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_unsigned_native OCINonArraySimpleResultSet::GetRowCount()
{
    return ROW_COUNT_UNKNOWN;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IColumns* OCINonArraySimpleResultSet::GetSelectColumns()
{
    return m_columns.Get();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCINonArraySimpleResultSet::Move(DSIDirection in_direction, simba_signed_native in_offset)
{
    assert(DSI_DIR_NEXT == in_direction);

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

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCINonArraySimpleResultSet::RetrieveData(
    simba_uint16 in_column, 
    SqlData* in_data,
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    assert((in_column >= 0) && (in_column < m_columns->GetColumnCount()));

    if (OCI_IND_NULL == m_rowIndicator[in_column])
    {
        in_data->SetNull(true);
        return false;
    }
    else {
        in_data->SetNull(false);
    }

    switch (in_data->GetMetadata()->GetTDWType())
    {
        case TDW_SQL_WCHAR:
        case TDW_SQL_CHAR:
        {
            return AttachVarLengthData(
                m_rowData[in_column], 
                in_data, 
                in_offset, 
                in_maxSize, 
                m_cellLengths[in_column]);
        }

        case TDW_SQL_VARCHAR:
        case TDW_SQL_LONGVARCHAR:
        {
            if (SQLT_CLOB == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCICLOBBuffer*>(m_rowData[in_column])->ConvertToLongVarchar(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            return AttachVarLengthData(
                m_rowData[in_column], 
                in_data, 
                in_offset, 
                in_maxSize, 
                m_cellLengths[in_column]);
        }

        case TDW_SQL_UINTEGER:
        {
            memcpy(in_data->GetBuffer(), m_rowData[in_column]->GetBuffer(), sizeof(simba_uint32));
            return false;
        }

        case TDW_SQL_SINTEGER:
        {
            memcpy(in_data->GetBuffer(), m_rowData[in_column]->GetBuffer(), sizeof(simba_int32));
            return false;
        }

        case TDW_SQL_REAL:
        {
            memcpy(in_data->GetBuffer(), m_rowData[in_column]->GetBuffer(), sizeof(simba_double32));
            return false;
        }

        case TDW_SQL_FLOAT:
        case TDW_SQL_DOUBLE:
        {
            memcpy(in_data->GetBuffer(), m_rowData[in_column]->GetBuffer(), sizeof(simba_double64));
            return false;
        }

        case TDW_SQL_WVARCHAR:
        case TDW_SQL_WLONGVARCHAR:
        {
            if (SQLT_CLOB == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCICLOBBuffer*>(m_rowData[in_column])->ConvertToWLongVarchar(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            return AttachVarLengthData(
                m_rowData[in_column], 
                in_data, 
                in_offset, 
                in_maxSize,
                m_cellLengths[in_column]);
        }

        case TDW_SQL_DECIMAL:
        case TDW_SQL_NUMERIC:
        {
            reinterpret_cast<OCICustomNumeric*>(in_data)->SetInternalBuffer(
                reinterpret_cast<OCINumericBuffer*>(m_rowData[in_column]));
            return false;
        }

        case TDW_SQL_BINARY:
        case TDW_SQL_VARBINARY:
        case TDW_SQL_LONGVARBINARY:
        {
            if (SQLT_BLOB == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCIBLOBBuffer*>(m_rowData[in_column])->ConvertToLongVarbinary(
                    in_data, 
                    in_offset, 
                    in_maxSize);
            }

            if (SQLT_BFILEE == m_userDataTypes[in_column])
            {               
                return reinterpret_cast<OCIBLOBBuffer*>(m_rowData[in_column])->ConvertBFileToLongVarbinary(
                    in_data, 
                    in_offset, 
                    in_maxSize);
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
                    m_cellLengths[in_column] + OCI_T_LBI_LLENGTH);
            }

            return AttachVarLengthData(
                m_rowData[in_column], 
                in_data,
                in_offset, 
                in_maxSize, 
                m_cellLengths[in_column]);
        }

        case TDW_SQL_TYPE_TIMESTAMP:
        {
            reinterpret_cast<OCICustomTimestamp*>(in_data)->SetInternalBuffer(
                reinterpret_cast<OCITimestampBuffer*>(m_rowData[in_column]));
            return false;
        }

        case TDW_SQL_INTERVAL_DAY_TO_SECOND:
        {
            TDWDaySecondInterval* targetBuffer = reinterpret_cast<TDWDaySecondInterval*>(in_data->GetBuffer());

            // Note: These casts are necessary on Linux.
            targetBuffer->Set(
                reinterpret_cast<simba_char*>(m_rowData[in_column]->GetBuffer()), 
                static_cast<simba_size_t>(m_cellLengths[in_column]),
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
                reinterpret_cast<simba_char*>(m_rowData[in_column]->GetBuffer()), 
                static_cast<simba_size_t>(m_cellLengths[in_column]),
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
void OCINonArraySimpleResultSet::DoCloseCursor()
{
    // Calling OCIStmtFetch and passing 0 as the third parameter will cancel the cursor. 
    sword err = OCIStmtFetch2(
        m_context->m_stmtHandle, 
        m_context->m_errorHandle, 
        0, 
        OCI_FETCH_NEXT, 
        0, 
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

    m_rowData.DeleteClear();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCINonArraySimpleResultSet::MoveToNextRow()
{
    // This should never be called, since Move() is overridden.
    assert(false);
    return false;
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCINonArraySimpleResultSet::BindColumnsForOCI()
{
    const simba_uint16 columnCount = m_columns->GetColumnCount();
    m_rowData.reserve(columnCount);

    // Retrieve metadata of each column
    for (simba_uint16 i = 0; i < columnCount; ++i)
    {
        IColumn* column = m_columns->GetColumn(i);
        SqlTypeMetadata* metadata = column->GetMetadata();

        // Cell buffer hasn't been created yet, so create it.
        OCIInternalBuffer* data = CreateOCIDataBuffer(m_context, metadata, column->GetColumnSize(), (simba_int16) 1);
        m_rowData.push_back(data);
        OCIDefine* def = NULL;

        sword err = OCIDefineByPos(
            m_context->m_stmtHandle, 
            &def, 
            m_context->m_errorHandle, 
            (i + 1), 
            data->GetBuffer(), 
            data->GetLength(), 
            data->GetOCIType(), 
            &(m_rowIndicator[i]), 
            &(m_cellLengths[i]), 
            0, 
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

        // Setting OCI_ATTR_CHARSET_ID of the define handle to the characterset ID of DataSource.
        // By default it is set to OCI_AL32UTF8 by the OCIEnvNlsCreate.
        if (m_settings.m_charactersetID != OCI_AL32UTF8)
        {
            err = OCIAttrSet(
                def,
                OCI_HTYPE_DEFINE,
                (void*)&m_settings.m_charactersetID,
                0,
                OCI_ATTR_CHARSET_ID,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
        }

        // For OCI, we need to set the character set to UTF16 explicitly for nchar columns.
        // Reference: http://docs.oracle.com/cd/B10500_01/server.920/a96529/ch6.htm#1005368
        if (metadata->IsWideCharacterType())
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

