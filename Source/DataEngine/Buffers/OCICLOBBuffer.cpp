// =================================================================================================
///  @file OCICLOBBuffer.cpp
///
///  Implementation of the Class OCICLOBBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#include "OCICLOBBuffer.h"

#include "IResult.h"
#include "OCIContext.h"
#include "EncodingInfo.h"
#include "SqlData.h"

using namespace Simba::DSI;
using namespace Simba::OracleOCI;

namespace
{
// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Convert from CLOB to char.
/// 
/// @param io_data          The target SqlData object. (NOT OWN)
/// @param io_offset        The offset into the source data, in characters.
/// @param in_maxSize       The maximum size of the source data to read, in bytes.
/// @param in_context       The OCIContext to make calls on. (NOT OWN)
/// @param in_dataBuffer    The source data buffer. (NOT OWN)
///
/// @return True if there is more data; false otherwise.
////////////////////////////////////////////////////////////////////////////////////////////////////
template <ub2 CharSetT, ub1 CharSetFormT> 
inline bool ConvertFromCLOB(
    SqlData* io_data, 
    simba_signed_native in_offset,
    simba_signed_native in_maxSize,
    simba_uint8 in_codeUnitSize,
    OCIContext* in_context,
    simba_byte* in_dataBuffer)
{
    // Length of the whole data in bytes.
    oraub8 availableDataLength = 0;

    sword err = OCILobGetLength2(
        in_context->m_svcHandle, 
        in_context->m_errorHandle, 
        *reinterpret_cast<OCILobLocator**>(in_dataBuffer), 
        &availableDataLength);
    CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

    // Available data length is in characters, transform to bytes.
    availableDataLength *= in_codeUnitSize;

    // Adjust the available data for the amount of offset, which is in bytes.
    availableDataLength -= in_offset;

    // Determine how much to fetch, using the minimum of the available data length and the
    // maximum fetch size.
    oraub8 fetchLength = ((RETRIEVE_ALL_DATA != in_maxSize) && (availableDataLength > in_maxSize)) ?
        in_maxSize :
        availableDataLength;

    if (0 >= fetchLength)
    {
        // Match the Oracle ODBC driver and if there is 0 bytes of data, report it as NULL.
        io_data->SetNull(true);
        return false;
    }

    // Set the length that'll be fetched.
    io_data->SetLength(static_cast<simba_uint32>(fetchLength));

    // in_offset is in bytes, but is expected to be in characters, so convert it to characters.
    in_offset /= in_codeUnitSize;

    // Fetch the data from the CLOB.
    err = OCILobRead2(
        in_context->m_svcHandle, 
        in_context->m_errorHandle, 
        *reinterpret_cast<OCILobLocator**>(in_dataBuffer), 
        &fetchLength, 
        0, 
        in_offset + 1, 
        io_data->GetBuffer(), 
        fetchLength, 
        OCI_ONE_PIECE, 
        NULL, 
        NULL, 
        CharSetT, 
        CharSetFormT);
    CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

    // Check to ensure the amount that was fetched was correct.
    assert(fetchLength == 
        (((RETRIEVE_ALL_DATA != in_maxSize) && (availableDataLength > in_maxSize)) ? in_maxSize : availableDataLength));

    // Note that fetchLength will have been altered to be the amount of data read, so check if
    // there is more data available than was fetched.
    return (fetchLength < availableDataLength);
}
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCICLOBBuffer::OCICLOBBuffer(OCIContext* in_context, simba_uint16 in_rowSize) : 
    OCIInternalBuffer(), 
    m_context(in_context),
    m_wCharCodeUnitSize(EncodingInfo::GetNumBytesInCodeUnit(simba_wstring::GetDatabaseWCharEncoding()))
{
    m_numRows = in_rowSize;
    m_dataBuffer = new simba_byte[(sizeof(OCILobLocator**) * in_rowSize)];
    m_bufferAtRow = m_dataBuffer;

    sword err = OCIArrayDescriptorAlloc(
        in_context->m_envHandle,
        reinterpret_cast<void**>(m_dataBuffer),
        OCI_DTYPE_LOB,
        m_numRows,
        0,
        0);
    CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

    m_ociDataType = SQLT_CLOB;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCICLOBBuffer::~OCICLOBBuffer()
{
    // Error checking?
    sword err = OCIArrayDescriptorFree(reinterpret_cast<void**>(m_dataBuffer), OCI_DTYPE_LOB);
    assert(OCI_SUCCESS == err);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCICLOBBuffer::ConvertToLongVarchar(
    SqlData* io_data, 
    simba_signed_native in_offset,
    simba_signed_native in_maxSize)
{
    return ConvertFromCLOB<OCI_UTF8ID, SQLCS_IMPLICIT>(
        io_data, 
        in_offset, 
        in_maxSize, 
        1,
        m_context, 
        m_bufferAtRow);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCICLOBBuffer::ConvertToWLongVarchar(
    SqlData* io_data, 
    simba_signed_native in_offset,
    simba_signed_native in_maxSize)
{
    return ConvertFromCLOB<OCI_UTF16ID, SQLCS_NCHAR>(
        io_data, 
        in_offset, 
        in_maxSize, 
        m_wCharCodeUnitSize,
        m_context, 
        m_bufferAtRow);
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCICLOBBuffer::MoveToNextRow()
{
    m_bufferAtRow = m_bufferAtRow + sizeof(OCILobLocator**);
}
