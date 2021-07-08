// =================================================================================================
///  @file OCIInternalBuffer.h
///
///  Definition of the Abstract class OCIInternalBuffer
///
///  Copyright (C) 2006-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIINTERNALBUFFER_H_
#define _SIMBA_ORACLEOCI_OCIINTERNALBUFFER_H_

#include "OracleOCI.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief An abstract class for wrapping data bound to OCI data retrieval.
    class OCIInternalBuffer
    {
    // Public ======================================================================================
    public:
        /// @brief Destructor.
        virtual ~OCIInternalBuffer()
        {
            delete [] m_dataBuffer;
        }

        /// @brief Retrieve a pointer to the data retrieved from OCI.
        ///
        /// @return A pointer to the data retrieved from OCI. (NOT OWN)
        simba_byte* GetBuffer() const
        {
            return m_bufferAtRow;
        }

        /// @brief Returns the cell length of the respective cell.
        ///
        /// @param in_cell                           The index in the vector corresponding to the cell.
        ///
        /// @return unsigned short representation of the cell length.
        ub2 GetCellLengthArrayAt(simba_uint32 in_cell) const
        {
            return m_cellLengths[in_cell];
        }

        /// @brief Returns a pointer to the first element of the cell length indicator vector.
        ///
        /// @return Pointer to the first element of the cell length indicator vector.
        ub2* GetFirstCellLengthElement()
        {
            return &m_cellLengths[0];
        }

        /// @brief Returns a pointer to the first element of the row indicator vector.
        ///
        /// @return Pointer to the first element of the row indicator vector.
        sb2* GetFirstRowIndicatorElement()
        {
            return &m_rowIndicator[0];
        }

        /// @brief Returns length of the buffer in # of bytes. This will be the value set using 
        ///        SetLength() for variable-length types, and a constant value for fixed-length 
        ///        types.
        ///
        /// @return The length of the buffer in # of bytes.
        simba_uint32 GetLength() const
        {
            return m_length;
        }

        /// @brief Returns the data type used when binding data to OCI.
        ///
        /// @return the data type used when binding data to OCI.
        ub2 GetOCIType() const
        {
            return m_ociDataType;
        }

        /// @brief Returns the row indicator of the respective row.
        ///
        /// @param in_row                            The index in the vector corresponding to the row.
        ///
        /// @return signed short representation of the row indicator.
        sb2 GetRowIndicatorArrayAt(simba_uint32 in_row) const
        {
            return m_rowIndicator[in_row];
        }

        /// @brief Allocate memory for row and cell length indicators.
        void InitializeIndicators(simba_uint32 in_arrayFetchRows)
        {
            m_rowIndicator.resize(in_arrayFetchRows);
            m_cellLengths.resize(in_arrayFetchRows);
        }

        /// @brief Moves the current row position pointer forward in the buffer.
        void MoveToNextRow()
        {
            m_bufferAtRow += m_moveLength;
        }

        /// @brief Resets the current row position pointer to the beginning of the buffer.
        void ResetToFirstBufferPosition()
        {
            m_bufferAtRow = m_dataBuffer;
        }

    // Protected ===================================================================================
    protected:
        /// @brief Constructor.
        OCIInternalBuffer() : 
            m_ociDataType(SQL_UNKNOWN_TYPE), 
            m_length(0),
            m_moveLength(0),
            m_dataBuffer(NULL),
            m_bufferAtRow(NULL),
            m_numRows(0)
        {
            ; // Do nothing.
        }

        // The type of the data for use when binding to OCI. Default is zero.
        ub2 m_ociDataType;

        // The length of the type in bytes.
        simba_uint32 m_length;

        // The number of bytes to move for each MoveToNextRow() call, not the same as m_length.
        // Note that this _MUST BE SET_ by the subclasses.
        simba_size_t m_moveLength;

        // The buffer for the type. (OWN)
        simba_byte* m_dataBuffer;

        // The current row position in the buffer. (OWN)
        simba_byte* m_bufferAtRow;

        // Holds the indicator variables for each cell for a given row. Used for array fetching only.
        std::vector<sb2> m_rowIndicator;

        // Holds the array of lengths for each cell for a given row. Used for array fetching only.
        std::vector<ub2> m_cellLengths;

        // Holds the number of rows to be fetched into this buffer.
        simba_uint32  m_numRows;

    // Private =====================================================================================
    private:
        /// @brief  Hidden copy constructor.
        OCIInternalBuffer(const OCIInternalBuffer&);

        /// @brief  Hidden assignment operator.
        OCIInternalBuffer& operator=(const OCIInternalBuffer&);
    };
}
}

#endif
