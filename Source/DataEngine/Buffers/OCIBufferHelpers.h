//==================================================================================================
///  @file OCIBufferHelpers.h
///
///  Definition of the Class OCIFetchThread
///
///  Copyright (C) 2013-2014 Simba Technologies Incorporated
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIBUFFERHELPERS_H_
#define _SIMBA_ORACLEOCI_OCIBUFFERHELPERS_H_

#include "OCISimpleResultSet.h"
#include "OCIBLOBBuffer.h"
#include "OCICLOBBuffer.h"
#include "OCICustomNumeric.h"
#include "OCICustomTimestamp.h"
#include "OCIInternalBuffer.h"
#include "OCINumericBuffer.h"
#include "OCIStatement.h"
#include "OCITimestampBuffer.h"
#include "OCIVarLengthBuffer.h"

using namespace Simba::DSI;

namespace Simba
{
namespace OracleOCI
{
    // Helpers =====================================================================================
    ////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Inline helper function to attach variable length data from the given
    /// source buffer to the given destination buffer.
    /// 
    /// @param in_source    The source buffer. (NOT OWN)
    /// @param in_dest      The target SqlData. (NOT OWN)
    /// @param in_offset    Number of bytes in the data to skip before copying into in_data.
    /// @param in_maxSize   Maximum number of bytes of data to return in in_data.
    /// @param in_length    The length, in bytes, to copy from in_source to in_dest. in_length _MUST_
    ///                     be the full length of the source data (in_offset has not been subtracted
    ///                     yet).
    /// 
    /// @return True if the data was truncated, false otherwise.
    ////////////////////////////////////////////////////////////////////////////////////////////////
    inline bool AttachVarLengthData(
        OCIInternalBuffer* in_source, 
        SqlData* in_dest, 
        simba_signed_native in_offset,
        simba_signed_native in_maxSize,
        simba_size_t in_length)
    {
        // Simply attach the buffer since the source and destination buffers have the
        // same encoding and the same lifetime
        const simba_uint32 dataLengthAvailable = static_cast<simba_uint32>(in_length - in_offset);
        if ((in_maxSize == RETRIEVE_ALL_DATA) ||
            (in_maxSize >= dataLengthAvailable))
        {
            // Retrieve all the data for the column.
            in_dest->AttachBuffer(in_source->GetBuffer() + in_offset, dataLengthAvailable);
            
            return false;
        }

        in_dest->AttachBuffer(
            in_source->GetBuffer() + in_offset, 
            static_cast<simba_uint32>(in_maxSize));

        return true;
    }

    /// @brief Inline helper function to set variable length data from the given
    /// source buffer to the given destination buffer.
    /// 
    /// @param in_source    The source buffer. (NOT OWN)
    /// @param in_dest      The target SqlData. (NOT OWN)
    /// @param in_offset    Number of bytes in the data to skip before copying into in_data.
    /// @param in_maxSize   Maximum number of bytes of data to return in in_data.
    /// @param in_length    The length, in bytes, to copy from in_source to in_dest. in_length _MUST_
    ///                     be the full length of the source data (in_offset has not been subtracted
    ///                     yet).
    /// 
    /// @return True if the data was truncated, false otherwise.
    ////////////////////////////////////////////////////////////////////////////////////////////////
    inline bool SetVarLengthData(
        OCIInternalBuffer* in_source,
        SqlData* in_dest,
        simba_signed_native in_offset,
        simba_signed_native in_maxSize,
        simba_size_t in_length)
    {
        const simba_uint32 dataLengthAvailable = static_cast<simba_uint32>(in_length - in_offset);
        if ((in_maxSize == RETRIEVE_ALL_DATA) ||
            (in_maxSize >= dataLengthAvailable))
        {
            // Retrieve all the data for the column.
            in_dest->SetLength(dataLengthAvailable);
            memcpy(in_dest->GetBuffer(), in_source->GetBuffer() + in_offset, dataLengthAvailable);

            return false;
        }

        in_dest->SetLength(in_maxSize);
        memcpy(in_dest->GetBuffer(), in_source->GetBuffer() + in_offset, in_maxSize);
        // ToDo: Check if we have to adjust length based on wchar(mulitple by code units) vs char
        // Check if m_cellLengths return size in bytes or char.

        return true;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    /// @brief Create the internal OCI buffers used for data retrieval.
    ///
    /// @param in_context       The context for allocating descriptors on. (NOT OWN)
    /// @param in_metadata      The metadata to use to create a OCIInternalBuffer. (NOT OWN)
    /// @param in_columnSize    The column size. Only used for variable-length types.
    /// @param in_rowSize       Number of rows to create in each buffer.
    /// @param in_resultType    The type of the result set
    /// @param in_lobSize       The size of a lob column in bytes
    /// 
    /// @return The OCIInternalBuffer for the given SqlTypeMetadata; NULL if the given type is not
    ///         supported by the DSII. (OWN)
    ////////////////////////////////////////////////////////////////////////////////////////////////
    inline OCIInternalBuffer* CreateOCIDataBuffer(
        OCIContext* in_context, 
        SqlTypeMetadata* in_metadata, 
        simba_uint32 in_columnSize,
        simba_uint32 in_rowSize,
        SimpleResultType in_resultType,
        simba_uint64 in_lobSize)
    {
        switch (in_metadata->GetUserDataType())
        {
            case SQLT_NUM:
            {
                return new OCINumericBuffer(in_metadata, in_rowSize);
            }

            case SQLT_TIMESTAMP_LTZ:
            {
                return new OCITimestampBuffer(in_context, TS_LOCALTIMEZONE, in_rowSize);
            }

            case SQLT_TIMESTAMP_TZ:
            {
                return new OCITimestampBuffer(in_context, TS_TIMEZONE, in_rowSize);
            }

            case SQLT_TIMESTAMP:
            case SQLT_DATE:
            {
                return new OCITimestampBuffer(in_context, TS_NORMAL, in_rowSize);
            }

            case SQLT_INTERVAL_DS:
            case SQLT_INTERVAL_YM:
            {
                return new OCIVarLengthBuffer(in_metadata, 50, in_rowSize);
            }

            case SQLT_CLOB:
            {
                if(in_resultType == RT_SIMPLE)
                    return new OCIVarLengthBuffer(in_metadata, in_lobSize, in_rowSize);
                else
                    return new OCICLOBBuffer(in_context, in_rowSize);
            }

            case SQLT_BLOB:
            case SQLT_BFILEE:
            {
                if (in_resultType == RT_SIMPLE)
                    return new OCIVarLengthBuffer(in_metadata, in_lobSize, in_rowSize);
                else
                    return new OCIBLOBBuffer(in_metadata, in_context, in_rowSize);
            }

            default:
            {
                return new OCIVarLengthBuffer(in_metadata, in_columnSize, in_rowSize);
            }
        }
    }
 }
 }

#endif