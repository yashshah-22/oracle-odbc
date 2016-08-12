// =================================================================================================
///  @file OCICLOBBuffer.cpp
///
///  Implementation of the Class OCICLOBBuffer
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCICLOBBuffer.h"

#include "IResult.h"
#include "OCIContext.h"
#include "EncodingInfo.h"
#include "SqlData.h"

#ifndef PLATFORM_DARWIN
#include <cstring>
#endif

using namespace Simba::DSI;
using namespace Simba::OracleOCI;

namespace
{
// Helpers =========================================================================================
#ifdef PLATFORM_DARWIN
////////////////////////////////////////////////////////////////////////////////////////////////////
// @brief Find the length of the specified string up to a max length.
//
// @param in_str                            The string.
// @param in_maxLen                         The max length.
//
// @return The max length.
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint32 strnlen(const simba_char* in_str, simba_uint32 in_maxLen)
{
    simba_uint32 len = 0;
    for (; in_maxLen > len; ++len)
    {
        if ('\0' == *in_str)
        {
            break;
        }
    }
    return len;
}
#endif
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Convert from CLOB to char.
/// 
/// @param io_data                          The target SqlData object. (NOT OWN)
/// @param io_offset                        The offset into the source data, in bytes.
/// @param in_maxSize                       The maximum size of the source data to read, in bytes.
/// @param in_totalNumCharsAvailable        The total number of characters available to retrieve for
///                                         the current cell.
/// @param in_totalNumCharsFetched          The number of characters fetched so far for the current
///                                         cell.
/// @param in_context                       The OCIContext to make calls on. (NOT OWN)
/// @param in_dataBuffer                    The source data buffer. (NOT OWN)
///
/// @return True if there is more data; false otherwise.
////////////////////////////////////////////////////////////////////////////////////////////////////
template <ub2 CharSetT, ub1 CharSetFormT> 
inline bool ConvertFromCLOB(
    SqlData* io_data,
    simba_signed_native in_offset,
    simba_signed_native in_maxSize,
    oraub8& in_totalNumCharsAvailable,
    oraub8& in_totalNumCharsFetched,
    OCIContext* in_context,
    simba_byte* in_dataBuffer,
    bool in_isWide)
{
    sword err = 0;

    // Initialize to prepare for fetching the new cell.
    if (0 == in_offset)
    {
        in_totalNumCharsFetched = 0;

        err = OCILobGetLength2(
            in_context->m_svcHandle, 
            in_context->m_errorHandle, 
            *reinterpret_cast<OCILobLocator**>(in_dataBuffer), 
            &in_totalNumCharsAvailable);
        CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

        if (0 >= in_totalNumCharsAvailable)
        {
            // Match the Oracle ODBC driver and if there is 0 bytes of data, report it as NULL.
            io_data->SetLength(0);
            return false;
        }
    }

    // The maximum number of bytes of data left to retrieve.
    oraub8 maxBytesLeft = 
        (in_totalNumCharsAvailable - in_totalNumCharsFetched) * OCI_MAX_NUM_BYTES_PER_CHAR;

    // Determine how much to fetch, using the minimum of the available data length and the
    // maximum fetch size.
    oraub8 bufferSize = ((RETRIEVE_ALL_DATA != in_maxSize) && (maxBytesLeft > in_maxSize)) ?
        in_maxSize :
        maxBytesLeft;

    // Set the max length that'll be fetched.
    io_data->SetLength(static_cast<simba_uint32>(bufferSize));

    // Initialize the buffer by memsetting to 0 so that we can determine the fetched data length in
    // bytes later on using strnlen. The length in byte is needed to adjust the SQLData length.
    memset(io_data->GetBuffer(), 0, bufferSize);

    oraub8 fetchSizeInNumChar = bufferSize / OCI_MAX_NUM_BYTES_PER_CHAR;

    // Fetch at least one character.
    fetchSizeInNumChar = (0 == fetchSizeInNumChar) ? 1 : fetchSizeInNumChar;

    // Fetch the data from the CLOB.
    err = OCILobRead2(
        in_context->m_svcHandle, 
        in_context->m_errorHandle, 
        *reinterpret_cast<OCILobLocator**>(in_dataBuffer), 
        NULL, 
        &fetchSizeInNumChar, 
        in_totalNumCharsFetched + 1, 
        io_data->GetBuffer(), 
        bufferSize, 
        OCI_ONE_PIECE, 
        NULL, 
        NULL, 
        CharSetT, 
        CharSetFormT);
    CHK_OCI_SUCCESS(in_context->m_errorHandle, err);
    
    // Adjust the SQLData length with the actual number of bytes of data fetched.
    if (in_isWide)
    {
        io_data->SetLength(
            simba_wstring::WideCharStringLength(reinterpret_cast<const wchar_t*>(io_data->GetBuffer()), static_cast<simba_uint32>(maxBytesLeft)) * sizeof(WCHAR));
    }
    else
    {
        io_data->SetLength(
            strnlen(
                reinterpret_cast<const simba_char*>(io_data->GetBuffer()),
                static_cast<simba_uint32>(bufferSize)));
    }
    in_totalNumCharsFetched += fetchSizeInNumChar;

    // Check if there are more data.
    return in_totalNumCharsFetched < in_totalNumCharsAvailable;
}
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCICLOBBuffer::OCICLOBBuffer(OCIContext* in_context, simba_uint16 in_rowSize) : 
    OCIInternalBuffer(), 
    m_context(in_context),
    m_totalNumCharsAvailable(0),
    m_numCharsFetched(0)
{
    m_numRows = in_rowSize;
    m_moveLength = sizeof(OCILobLocator**);
    m_dataBuffer = new simba_byte[m_moveLength * in_rowSize];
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
        m_totalNumCharsAvailable,
        m_numCharsFetched,
        m_context, 
        m_bufferAtRow,
        false);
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
        m_totalNumCharsAvailable,
        m_numCharsFetched,
        m_context, 
        m_bufferAtRow,
        true);
}
