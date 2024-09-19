// =================================================================================================
///  @file RowlistWriter.h
///
///  Definition of the Class RowlistWriter
///
///  Copyright (C) 2019 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_DSI_ROWLISTWRITER_H_
#define _SIMBA_DSI_ROWLISTWRITER_H_

#include "Simba.h"
#include "tools.h"


namespace Simba
{
namespace DSI
{
    /// @brief This class is a helper class to write data to a RowList
    ///        A block refers to a view stored in the rowlist.
    class RowlistWriter
    {
    // Public ==========================================================================================
    public:
        /// @brief Constructor.  
        /// 
        /// @param in_rowlist               The rowlist.
        /// @param in_rowform               The rowform.
        /// @param in_hintBlockSize         The hint block size
        /// @param in_validCurrentRowBuffer Whether caller maintains the data buffer for all the columns 
        ///                                 of the current row to be written
        RowlistWriter(
            RowList& in_rowlist, 
            RowForm& in_rowform, 
            simba_uint32 in_hintBlockSize,
            bool in_callerKeepRowBuffer);

        /// @brief Destructor.
        ~RowlistWriter();

        /// @brief Add the current row to the rowlist.
        ///  
        /// @return true if the row filled a block (which is then flushed)
        bool AddRow();

        /// @brief Flush the data written so far in the current block
        void FlushDataBlock();

        /// @brief Write a column with the in_valueLength amount of data to the write buffer.  
        /// 
        /// @param in_column           The column number.
        /// @param in_sqlData          The SqlData.
        /// @param in_valueLength      The length of data.
        void WriteDataToBuffer(
            simba_uint16 in_column,
            SqlData& in_sqlData,
            simba_uint32 in_valueLength);

        /// @brief Clear the rowlist.
        void Clear();

        /// @brief Get the total number of rows in the rowlist.  
        /// 
        /// @return the number of rows.
        simba_uint64 GetRowCount() const { return m_rowCount; }

        // Private =========================================================================================
    private:

        // Clears the write buffer for next write.
        void ClearWriteBuffer();

        // the rowform for each row
        RowForm& m_rowform;

        // rowlist holding all the rows
        RowList& m_rowlist;

        // the write buffer for a row
        std::vector<VAL> m_writeBuffer;

        // The hint size of a block (in bytes).
        simba_uint32 m_hintBlockSize;

        // whether caller that writes data to the rowlist maintains the data buffer for all the columns in the  
        // current row before writing the next row
        bool m_callerKeepRowBuffer;

        // buffer for the row being written (if the m_callerKeepRowBuffer is false)
        std::vector<simba_byte> m_rowBuffer;

        // the (column number, position) pair in m_rowBuffer for each column (used only when m_callerKeepRowBuffer is false)
        std::vector<std::pair<simba_uint32, simba_int32> > m_colPositions;

        // tracks the number of rows that has been written to the rowlist
        simba_uint64 m_rowCount;
    };
}
}

#endif
