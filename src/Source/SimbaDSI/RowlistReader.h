// =================================================================================================
///  @file RowlistReader.h
///
///  Definition of the Class RowlistReader
///
///  Copyright (C) 2019 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_DSI_ROWLISTREADER_H_
#define _SIMBA_DSI_ROWLISTREADER_H_

#include "Simba.h"
#include "tools.h"
#include "simba_optional.h"

namespace Simba
{
    namespace DSI
    {
        typedef SimbaThirdParty::optional<std::pair<simba_int64, simba_int64> > OptionalRowRange;

        /// @brief This class is a helper class to read information from a RowList.
        ///        A block refers to a view stored in the rowlist.
        class RowlistReader
        {
            // Public ==========================================================================================
        public:
            /// @brief Constructor.  
            /// 
            /// @param in_rowlist    The rowlist.
            /// @param in_rowform    The rowform.
            RowlistReader(RowList& in_rowlist, RowForm& in_rowform);

            /// @brief Destructor.
            ~RowlistReader() {};

            /// @brief Get the total number of rows in the rowlist.  
            /// 
            /// @return the number of rows.
            simba_uint64 GetRowCount() const;

            /// @brief Get the total number of blocks in the rowlist.  
            /// 
            /// @return the number of blocks.
            simba_uint64 GetBlockCount() const;

            /// @brief Get the total number of nonempty blocks in the rowlist.  
            /// 
            /// @return the number of nonempty blocks.
            simba_uint64 GetNonEmptyBlockCount() const;

            /// @brief Move to a specific (absolute) row.  
            ///        If the row to move is in the given range, then nothing needs to be done. Otherwise the rowlist
            ///        needs to switch to the corresponding block.
            ///        If the switch is successful to an non-empty block, the row number for the lowest and 
            ///        highest row in the same block are updated in the output parameters
            /// 
            /// @param in_rowNumber         The row number.
            ///
            /// @return true if move succeeds, false otherwise.
            bool MoveToRow(simba_uint64 in_rowNumber);

            /// @brief Retrieve the column data for the current row.  
            /// 
            /// @param in_column       The column number.
            /// @return the value for the column. 
            const VAL& RetrieveData(simba_uint16 in_column) const { return m_readBuffers[m_rowNumberInBlock *  m_columnCount + in_column]; }

            /// @brief Move to the specified block and return number of rows in that block
            ///        
            /// @param in_blockNumber   The block number to move to.
            ///
            /// @return  The number of rows in the block (-1 for invalid block number).
            simba_int32 MoveToBlock(simba_uint64 in_blockNumber);

            /// @brief Move to the row in the current block
            ///        Caller should ensure the row number is a valid row in the current block.
            ///        Otherwise we need to maintain the number of rows in the block for the validity
            ///        check which seems to be redundant (with m_lowRowInBlock/m_highRowInBlock tracked
            ///        already, but actually they are used for a different use case: moving to an absolute
            ///        row number).
            ///        
            /// @param in_rowNumberInBlock  The row number to move to.
            void MoveToRowInBlock(simba_uint64 in_rowNumberInBlock)
            {
                assert(in_rowNumberInBlock < m_rowlist.Rows());
                m_rowNumberInBlock = in_rowNumberInBlock;
            }

            /// @brief Clear the rowlist.
            void Clear();

            // Private =========================================================================================
        private:
            /// @brief Map the rowform into individual columns for all rows in the current block
            ///        
            /// @param in_rowsInBlock number of rows in the block
            void MapAllRows(simba_uint64 in_rowsInBlock);          

            // the rowlist holding all the rows
            RowList& m_rowlist;

            // the rowform for each row
            RowForm& m_rowform;

            // the number of columns (stored for performance of RetrieveData() call)
            simba_uint32 m_columnCount;

            // the read buffer for the current block
            std::vector<VAL>  m_readBuffers;

            // the current row number in the rowlist view to read
            simba_uint64 m_rowNumberInBlock;

            // the absolute start row number in the current block 
            simba_int64 m_lowRowInBlock;

            // the absolute highest row number in the current block
            simba_int64 m_highRowInBlock;
        };
    }
}

#endif
