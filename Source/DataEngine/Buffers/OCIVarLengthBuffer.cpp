// =================================================================================================
///  @file OCIVarLengthBuffer.cpp
///
///  Implementation of the Class OCIVarLengthBuffer
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIVarLengthBuffer.h"

#include "SqlTypeMetadata.h"

using namespace Simba::OracleOCI;

namespace
{
    // Used to cap the buffer size at max size of any non LOB/LONG type column in Oracle.
    const simba_uint32 MAX_BUFF_SIZE = 8000;
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIVarLengthBuffer::OCIVarLengthBuffer(
    SqlTypeMetadata* in_sqlMeta, 
    simba_uint32 in_columnSize, 
    simba_uint32 in_rowSize) : 
        OCIInternalBuffer()
{
    switch (in_sqlMeta->GetSqlType())
    {
        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
        {
            m_length = (in_columnSize + 1) * OCI_MAX_NUM_BYTES_PER_CHAR;
            m_ociDataType = SQLT_STR;
            break;
        }

        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
        {
            m_length = (in_columnSize + 1) * OCI_MAX_NUM_BYTES_PER_CHAR;
            m_ociDataType = SQLT_STR;
            break;
        }

        case SQL_BINARY:
        {
            m_length = in_columnSize;
            m_ociDataType = SQLT_BIN;
            break;
        }

        case SQL_VARBINARY:
        case SQL_LONGVARBINARY:
        {
            m_length = in_columnSize;

            if (SQLT_BIN == in_sqlMeta->GetUserDataType())
            {
                // RAW data is reported as SQL_VARBINARY but should be fetched as fixed binary.
                m_ociDataType = SQLT_BIN;
            }
            else
            {
                m_ociDataType = SQLT_LVB;
            }

            break;
        }

        case SQL_REAL:
        {
            m_length = sizeof(simba_double32);
            m_ociDataType = SQLT_BFLOAT;
            break;
        }

        case SQL_FLOAT:
        case SQL_DOUBLE:
        {
            m_length = sizeof(simba_double64);
            m_ociDataType = SQLT_BDOUBLE;
            break;
        }

        default:
        {
            // Miscellaneous types. It's possible to bind non-character and binary types as strings.
            // Intervals are an example.
            m_length = in_columnSize;
            m_ociDataType = SQLT_STR;
            break;
        }
    }
    // Cap the buffer size for any non LOB/LONG type column in Oracle.
    if(!in_sqlMeta->IsLOBType() || in_sqlMeta->GetUserDataType() == SQLT_LBI)
        m_length = simba_min(MAX_BUFF_SIZE, m_length);
    m_moveLength = m_length;
    m_dataBuffer = new simba_byte[m_length  * in_rowSize];
    m_bufferAtRow = m_dataBuffer;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIVarLengthBuffer::~OCIVarLengthBuffer()
{
    ; // Do nothing.
}
