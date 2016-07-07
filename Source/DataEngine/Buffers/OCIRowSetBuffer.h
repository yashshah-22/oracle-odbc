//==================================================================================================
///  @file OCIRowSetBuffer.h
///
///  Definition of the Class OCIRowSetBuffer
///
///  Copyright (C) 2013 Simba Technologies Incorporated
//==================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIROWSETBUFFER_H_
#define _SIMBA_ORACLEOCI_OCIROWSETBUFFER_H_

#include "Simba.h"
#include "OCIInternalBuffer.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief The structure for storing result set rows fetched from the Oracle database.
    struct OCIRowSetBuffer
    {
        /// @brief Constructor.
        OCIRowSetBuffer() :
            m_currentRowNumber(0),
            m_numRows(0),
            m_serverHasMoreRows(true),
            m_hasCachedRows(false)
        {
            ; // Do nothing.
        }

        /// @brief Override constructor.
        ///
        /// Used to pass in a buffer that is being used.
        OCIRowSetBuffer(const std::vector<OCIInternalBuffer*>& in_rowSetBuffer) :
            m_rowSetBuffer(in_rowSetBuffer),
            m_currentRowNumber(0),
            m_numRows(0),
            m_serverHasMoreRows(true),
            m_hasCachedRows(false)
        {
            ; // Do nothing.
        } 

        // The buffer used if successfully connect to an Oracle database. (NOT OWN)
        std::vector<OCIInternalBuffer*> m_rowSetBuffer;

        // The current row number in the buffer.
        simba_size_t m_currentRowNumber;

        // The number of rows in the buffer.
        simba_size_t m_numRows;

        // Indicate whether there are more rows waiting to be fetched from the Oracle database.
        bool m_serverHasMoreRows;

        // Indicate whether or not the buffer has any cached rows.
        bool m_hasCachedRows;
    };

    /// @brief Contains information about the current buffer being used by the application thread.
    struct OCICurrentRowContext
    {
        /// Constructor to initialize some of the fields
        OCICurrentRowContext() :
            m_currentBuffer(NULL),
            m_currentRowInBuffer(0)
        {
            ; // Do nothing.
        }

        // Not equal operator for OCICurrentRowContext struct
        bool operator!=(const OCICurrentRowContext* lhs)
        {
            return lhs != this;
        }

        /// The current chunk of the result set data. (NOT OWN)
        OCIRowSetBuffer* m_currentBuffer;

        /// The index of the current row in the chunk of result set data.
        simba_unsigned_native m_currentRowInBuffer;
    };
}
}

#endif