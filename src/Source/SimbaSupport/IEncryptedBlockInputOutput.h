// =================================================================================================
///  @file IEncryptedBlockInputOutput.h
///
///  IEncryptedBlockInputOutput interface.
///
///  Copyright (C) 2016 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_IENCRYPTEDBLOCKINPUTOUTPUT_H_
#define _SIMBA_SUPPORT_IENCRYPTEDBLOCKINPUTOUTPUT_H_

#include "Simba.h"

namespace Simba
{
namespace Support
{
    /// @brief Interface defining the services that needs to be supported by the low level access
    /// to encrypted random access files.
    class IEncryptedBlockInputOutput
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        virtual ~IEncryptedBlockInputOutput() {}

        /// @brief Get the size of the block used to manage the underlying file.
        /// 
        /// The block size must remain constant as long as the object exists.
        /// 
        /// @return The size of the block in bytes (negative value should be considered as error).
        virtual simba_int64 GetBlockSize() = 0;

        /// @brief Encrypt and write a block.
        ///
        /// @param in_blockIndex        Index of the block where to start writing.
        /// @param in_blockData         Input block data.
        /// @param in_cacheBlock        In case the underlying implementation supports caching of blocks,
        ///                             provide an hint if it makes sense to cache the block or not so
        ///                             it can be read back with more efficiency.
        /// 
        /// @exception ErrorException in case of error.
        virtual void WriteBlock(simba_int64 in_blockIndex, const void* in_blockData, bool in_cacheBlock) = 0;

        /// @brief Update some bytes in an existing block.
        ///
        /// This function can only be used to update a bytes in a single block. It cannot be used
        /// to update past the boundary of one block.
        /// 
        /// @param in_blockIndex        Index of the block where to start writing.
        /// @param in_blockData         Buffer where the block data is copied in clear. MUST be large
        ///                             enough to contain a full block.
        /// @param in_startOffset       Offset of the first byte to modify in the block.
        /// @param in_size              Number of bytes to update in the block.
        /// 
        /// @exception ErrorException in case of error.
        virtual void UpdateBlock(
            simba_int64 in_blockIndex,
            const void* in_blockData,
            simba_int64 in_startOffset,
            simba_int64 in_size) = 0;

        /// @brief Decrypt and read a block.
        ///
        /// @param in_blockIndex        Index of the block where to start writing.
        /// @param in_blockData         Buffer where the block data is copied in clear. MUST be large
        ///                             enough to contain a full block.
        /// 
        /// @exception ErrorException in case of error.
        virtual void ReadBlock(simba_int64 in_blockIndex, void* out_blockData) = 0;

        /// @brief Flush any pending block write.
        /// 
        /// @exception ErrorException in case of error.
        virtual void Flush() = 0;

        /// @brief Clear any pending block write.
        /// 
        /// @exception ErrorException in case of error.
        virtual void Clear() = 0;

    // Protected ===================================================================================
    protected:
        /// @brief Constructor.
        IEncryptedBlockInputOutput() {}
    };
}
}

#endif