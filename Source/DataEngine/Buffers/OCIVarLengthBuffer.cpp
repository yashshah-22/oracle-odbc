// =================================================================================================
///  @file OCIVarLengthBuffer.cpp
///
///  Implementation of the Class OCIVarLengthBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIVarLengthBuffer.h"

#include "EncodingInfo.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIVarLengthBuffer::OCIVarLengthBuffer(
    simba_int16 in_sqlType, 
    simba_uint32 in_columnSize, 
    simba_uint16 in_rowSize) : 
    OCIInternalBuffer()
{
    switch (in_sqlType)
    {
        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
        {
            m_length = in_columnSize + 1;
            m_ociDataType = SQLT_STR;
            break;
        }

        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
        {
            m_length = (in_columnSize + 1) * 
                EncodingInfo::GetNumBytesInCodeUnit(simba_wstring::GetDatabaseWCharEncoding());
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
            m_ociDataType = SQLT_LVB;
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

    m_dataBuffer = new simba_byte[m_length  * in_rowSize];
    m_bufferAtRow = m_dataBuffer;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIVarLengthBuffer::~OCIVarLengthBuffer()
{
    ; // Do nothing.
}

void OCIVarLengthBuffer::MoveToNextRow()
{
    m_bufferAtRow = m_bufferAtRow + m_length;
}
