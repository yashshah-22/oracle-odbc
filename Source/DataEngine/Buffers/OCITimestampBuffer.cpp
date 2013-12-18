// =================================================================================================
///  @file OCITimestampBuffer.cpp
///
///  Implementation of the Class OCITimestampBuffer
///
///  Copyright (C) 2009-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCITimestampBuffer.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCITimestampBuffer::OCITimestampBuffer(
    OCIContext* in_context, 
    TimestampType in_type, 
    simba_uint16 in_rowSize) :
        OCIInternalBuffer(), 
        m_context(in_context),
        m_type(in_type)
{
    m_numRows = in_rowSize;
    // NOTE: m_dataBuffer will be treated as an OCIDateTime**.
    m_dataBuffer = new simba_byte[(sizeof(OCIDateTime**) * in_rowSize)];
    m_bufferAtRow = m_dataBuffer;

    // Alloc a descriptor for each cell corresponding to a new row in this buffer.
    switch (in_type)
    {
        case TS_NORMAL:
        {
            sword err = OCIArrayDescriptorAlloc(
                in_context->m_envHandle,
                reinterpret_cast<void**>(m_dataBuffer),
                OCI_DTYPE_TIMESTAMP,
                m_numRows,
                0,
                0);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            m_ociDataType = SQLT_TIMESTAMP;
            break;
        }

        case TS_TIMEZONE:
        {
            sword err = OCIArrayDescriptorAlloc(
                in_context->m_envHandle,
                reinterpret_cast<void**>(m_dataBuffer),
                OCI_DTYPE_TIMESTAMP_TZ,
                m_numRows,
                0,
                0);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            m_ociDataType = SQLT_TIMESTAMP_TZ;
            break;
        }

        case TS_LOCALTIMEZONE:
        {
            sword err = OCIArrayDescriptorAlloc(
                in_context->m_envHandle,
                reinterpret_cast<void**>(m_dataBuffer),
                SQLT_TIMESTAMP_LTZ,
                m_numRows,
                0,
                0);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            m_ociDataType = SQLT_TIMESTAMP_LTZ;
            break;
        }

        default:
        {
            assert(false);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCITimestampBuffer::~OCITimestampBuffer()
{
    // Free all descriptors allocated for the cells in each row.
    switch (m_type)
    {
        case TS_NORMAL:
        {
            sword err = OCIArrayDescriptorFree(
                reinterpret_cast<void**>(m_dataBuffer), 
                OCI_DTYPE_TIMESTAMP);
            assert(OCI_SUCCESS == err);
            
            break;
        }

        case TS_TIMEZONE:
        {
            sword err = OCIArrayDescriptorFree(
                reinterpret_cast<void**>(m_dataBuffer), 
                OCI_DTYPE_TIMESTAMP_TZ);
            assert(OCI_SUCCESS == err);

            break;
        }

        case TS_LOCALTIMEZONE:
        {
            sword err = OCIArrayDescriptorFree(
                reinterpret_cast<void**>(m_dataBuffer), 
                OCI_DTYPE_TIMESTAMP_LTZ);
            assert(OCI_SUCCESS == err);

            break;
        }

        default:
        {
            assert(false);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITimestampBuffer::ConvertFromTimestamp(const TDWTimestamp& in_timestamp)
{
    sword err = OCIDateTimeConstruct(
        m_context->m_envHandle,
        m_context->m_errorHandle,
        *reinterpret_cast<OCIDateTime**>(m_dataBuffer),
        static_cast<sb2>(in_timestamp.Year),
        static_cast<ub1>(in_timestamp.Month),
        static_cast<ub1>(in_timestamp.Day),
        static_cast<ub1>(in_timestamp.Hour),
        static_cast<ub1>(in_timestamp.Minute),
        static_cast<ub1>(in_timestamp.Second),
        static_cast<ub4>(in_timestamp.Fraction),
        NULL,
        0);

    CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITimestampBuffer::MoveToNextRow()
{
    m_bufferAtRow = m_bufferAtRow + sizeof(OCIDateTime**);
}