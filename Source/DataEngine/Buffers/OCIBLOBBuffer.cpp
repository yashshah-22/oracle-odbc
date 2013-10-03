// =================================================================================================
///  @file OCIBLOBBuffer.cpp
///
///  Implementation of the Class OCIBLOBBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIBLOBBuffer.h"

#include "IResult.h"
#include "OCIContext.h"
#include "SqlData.h"
#include "SqlTypeMetadata.h"

using namespace Simba::DSI;
using namespace Simba::OracleOCI;

namespace
{
// Helpers =========================================================================================
/// @brief Helper class to automatically close a BFile handle.
struct AutoCloseBFileHandle
{
    // The OCIContext to make calls on. (NOT OWN)
    OCIContext* m_context;

    // The OCILocator object. (NOT OWN)
    simba_byte* m_locator;

    /// @brief Constructor.
    ///
    /// @param in_context   The OCIContext to make calls on. (NOT OWN)
    /// @param in_locator   The OCILocator object. (NOT OWN)
    AutoCloseBFileHandle(OCIContext* in_context, simba_byte* in_locator) :
        m_context(in_context),
        m_locator(in_locator)
    {
        ; // Do nothing.
    }

    /// @brief Destructor.
    ~AutoCloseBFileHandle()
    {
        sword err = OCILobFileClose(
            m_context->m_svcHandle,
            m_context->m_errorHandle,
            reinterpret_cast<OCILobLocator*>(m_locator));

        // Don't throw an exception here, since it's a destructor.
        assert(OCI_SUCCESS == err);
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Convert from BLOB to binary.
/// 
/// @param io_data          The target SqlData object. (NOT OWN)
/// @param in_offset        The offset into the source data, in bytes.
/// @param in_maxSize       The maximum size of the source data to read, in bytes.
/// @param in_context       The OCIContext to make calls on. (NOT OWN)
/// @param in_dataBuffer    The source data buffer. (NOT OWN)
///
/// @return True if there is more data; false otherwise.
////////////////////////////////////////////////////////////////////////////////////////////////////
inline bool ConvertFromBLOB(
    SqlData* io_data, 
    simba_signed_native in_offset,
    simba_signed_native in_maxSize,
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

    // Adjust the available data for the amount of offset.
    availableDataLength -= in_offset;

    // Determine how much to fetch, using the minimum of the available data length and the
    // maximum fetch size.
    oraub8 fetchLength = ((RETRIEVE_ALL_DATA != in_maxSize) && (availableDataLength > in_maxSize)) ?
        in_maxSize :
        availableDataLength;

    // Set the length that'll be fetched.
    io_data->SetLength(static_cast<simba_uint32>(fetchLength));

    // Fetch the data from the LOB.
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
        0, 
        0);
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
OCIBLOBBuffer::OCIBLOBBuffer(SqlTypeMetadata* in_metadata, OCIContext* in_context, simba_uint16 in_rowSize) : 
    OCIInternalBuffer(), 
    m_context(in_context)
{
    m_numRows = in_rowSize;
    m_dataBuffer = new simba_byte[(sizeof(OCILobLocator**) * in_rowSize)];
    m_bufferAtRow = m_dataBuffer;

    switch (in_metadata->GetUserDataType())
    {
        case SQLT_BLOB:
        {
            sword err = OCIArrayDescriptorAlloc(
                in_context->m_envHandle,
                reinterpret_cast<void**>(m_dataBuffer),
                OCI_DTYPE_LOB,
                m_numRows,
                0,
                0);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            m_ociDataType = SQLT_BLOB;
            break;
        }

        case SQLT_BFILEE:
        {
            sword err = OCIArrayDescriptorAlloc(
                in_context->m_envHandle,
                reinterpret_cast<void**>(m_dataBuffer),
                OCI_DTYPE_FILE,
                m_numRows,
                0,
                0);
            CHK_OCI_SUCCESS(in_context->m_errorHandle, err);

            m_ociDataType = SQLT_BFILEE;
            break;
        }

        default:
        {
            assert(false);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIBLOBBuffer::~OCIBLOBBuffer()
{
    // Error checking?
    if (SQLT_BFILEE == m_ociDataType)
    {
        sword err = OCIArrayDescriptorFree(reinterpret_cast<void**>(m_dataBuffer), OCI_DTYPE_FILE);
        assert(OCI_SUCCESS == err);
    }
    else
    {
        sword err = OCIArrayDescriptorFree(reinterpret_cast<void**>(m_dataBuffer), OCI_DTYPE_LOB);
        assert(OCI_SUCCESS == err);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIBLOBBuffer::ConvertBFileToLongVarbinary(
    SqlData* io_data, 
    simba_signed_native in_offset,
    simba_signed_native in_maxSize)
{
    sword err = OCILobFileOpen( 
        m_context->m_svcHandle, 
        m_context->m_errorHandle,
        reinterpret_cast<OCILobLocator*>(m_bufferAtRow),
        OCI_FILE_READONLY);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
    AutoCloseBFileHandle autoClose(m_context, m_bufferAtRow);

    return ConvertFromBLOB(io_data, in_offset, in_maxSize, m_context, m_bufferAtRow);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIBLOBBuffer::ConvertToLongVarbinary(
    SqlData* io_data, 
    simba_signed_native in_offset,
    simba_signed_native in_maxSize)
{
    return ConvertFromBLOB(io_data, in_offset, in_maxSize, m_context, m_bufferAtRow);
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIBLOBBuffer::MoveToNextRow()
{
    m_bufferAtRow = m_bufferAtRow + sizeof(OCILobLocator**);
}
