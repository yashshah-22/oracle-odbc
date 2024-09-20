// ==========================================================================================================================
///  @file EncryptedBlockIOSingleCache.h
///
///  EncryptedBlockIOSingleCache class header.
///
///  Copyright (C) 2016-2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_ENCRYPTEDBLOCKIOSINGLECACHE_H_
#define _SIMBA_SUPPORT_ENCRYPTEDBLOCKIOSINGLECACHE_H_

#include "IEncryptedBlockInputOutput.h"
#include "AutoArrayPtr.h"

namespace Simba
{
namespace Support
{
    class IFile;
    class IBlockEncryption;
}
}

namespace Simba
{
namespace Support
{
    /// @brief Class implementing the services that needs to be supported by the low level access
    /// to encrypted random access files based on a single cache buffer.
    class EncryptedBlockIOSingleCache : public IEncryptedBlockInputOutput
    {
    // Public ===============================================================================================================
    public:
        /// @brief Constructor.
        ///
        /// IMPORTANT NOTES:
        /// - The given file object MUST support random access.
        /// - The encrypted blocks returned by the given encryption object MUST have the same size
        ///   as the input block.
        /// 
        /// @param in_file              Random access file.
        /// @param in_encryption        Encryption object.
        EncryptedBlockIOSingleCache(IFile& in_file, IBlockEncryption& in_encryption);

        /// @brief Get the size of the block used to manage the underlying file.
        /// 
        /// The block size must remain constant as long as the object exists.
        /// 
        /// @return The size of the block in bytes (negative value should be considered as error).
        virtual simba_int64 GetBlockSize();

        /// @brief Encrypt and write a block.
        ///
        /// @param in_blockIndex        Index of the block where to start writing.
        /// @param in_blockData         Input block data.
        /// @param in_cacheBlock        In case the underlying implementation supports caching of blocks,
        ///                             provide an hint if it makes sense to cache the block or not so
        ///                             it can be read back with more efficiency.
        /// 
        /// @exception ErrorException in case of error.
        virtual void WriteBlock(simba_int64 in_blockIndex, const void* in_blockData, bool in_cacheBlock);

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
            simba_int64 in_size);

        /// @brief Decrypt and read a block.
        ///
        /// @param in_blockIndex        Index of the block where to start writing.
        /// @param in_blockData         Buffer where the block data is copied in clear. MUST be large
        ///                             enough to contain a full block.
        /// 
        /// @exception ErrorException in case of error.
        virtual void ReadBlock(simba_int64 in_blockIndex, void* out_blockData);

        /// @brief Flush any pending block write as well as the underlying file.
        /// 
        /// @exception ErrorException in case of error.
        virtual void Flush();

        /// @brief Clear any pending block write and clear the underlying file.
        /// 
        /// @exception ErrorException in case of error.
        virtual void Clear();

    // Private ==============================================================================================================
    private:

        // @brief Class implementing a single buffer cache.
        class SingleBufferCache
        {
        // Public ===========================================================================================================
        public:
            // @brief Constructor.
            // @param in_blockSize          Size in bytes of the cache buffer.
            SingleBufferCache(simba_int64 in_blockSize) :
                m_blockSize(in_blockSize),
                m_blockIndex(-1),
                m_isModified(false),
                m_buffer(in_blockSize)
            {
                SIMBASSERT(0 <= m_blockSize);
            }

            // @brief Destructor.
            ~SingleBufferCache() { }

            // @brief Write the given data into the cache.
            // @param in_blockIndex         Index of the block to cache.
            // @param in_buffer             Data to put in the cache.
            void Write(simba_int64 in_blockIndex, const void* in_buffer)
            {
                simba_memcpy(&m_buffer[0], m_blockSize, in_buffer, m_blockSize);
                m_blockIndex = in_blockIndex;
                m_isModified = true;
            }

            // @brief Read data from the cache if the requested block is currently in the cache.
            // @param in_blockIndex         Index of the block to cache.
            // @param out_buffer            Buffer to fill with the cache content.
            // @return True if the block is in the cache, else false.
            bool Read(simba_int64 in_blockIndex, void* out_buffer) const
            {
                if (in_blockIndex == m_blockIndex)
                {
                    simba_memcpy(out_buffer, m_blockSize, &m_buffer[0], m_blockSize);
                    return true;
                }
                else
                {
                    return false;
                }
            }

            // @brief Clear the content of the cache.
            void Clear()
            {
                if (0 <= m_blockIndex)
                {
                    m_blockIndex = -1;
                    m_isModified = false;
                }
            }

            // @brief Get the index of the block currently in the cache.
            // @return The block index if 0 or a positive number is returned. No block is in the 
            // cache if a negative number is returned.
            simba_int64 GetBlockIndex() const
            {
                return m_blockIndex;
            }

            // @brief Set the index of the block currently in the cache (set the modified flag too).
            // @param  The block index if 0 or a positive number is returned. No block is in the 
            // cache if a negative number is returned.
            void SetBlockIndex(simba_int64 in_blockIndex)
            {
                SIMBASSERT(0 <= in_blockIndex);
                m_blockIndex = in_blockIndex;
                m_isModified = true;
            }

            // @brief Get the buffer of the cache.
            void* Get() const
            {
                return &m_buffer[0];
            }

            // @brief Check if the cache is in a modified state.
            // @return True if it is in a modified state, else false.
            bool IsModified() const
            { 
                return m_isModified;
            }

            // @brief Clear the modified cache state.
            void ClearIsModified()
            {
                m_isModified = false;
            }

            // @brief Set the modified cache state.
            void SetIsModified()
            {
                m_isModified = true;
            }

        // Private ==========================================================================================================
        private:
            // Block size in bytes.
            const simba_int64 m_blockSize;

            // Index of the block currently in the cache (-1 if no block is cached).
            simba_int64 m_blockIndex;

            // Modified state.
            bool m_isModified;

            // Cache buffer.
            AutoArrayPtr<simba_byte> m_buffer;
        };

        // @brief Encrypt and write one block of data into the file.
        //
        // @param in_blockIndex     Index of the block to write.
        // @param in_blockData      Data in clear of the block.
        void DoWriteBlock(simba_int64 in_blockIndex, const void* in_blockData);

        // @brief Read and decrypt one block of data from the file.
        //
        // @param in_blockIndex     Index of the block to read.
        // @param in_blockData      Buffer in which to copy the data in clear of the block.
        void DoReadBlock(simba_int64 in_blockIndex, void* out_blockData);

        // Random access file object.
        IFile& m_file;

        // Block file encryption.
        IBlockEncryption& m_encryption;

        // Single buffer cache.
        SingleBufferCache m_cache;

        // temporary buffer used for encrypting/decrypting data (creating it here avoid 
        // allocation/deallocation for each operation).
        AutoArrayPtr<simba_byte> m_tempBuffer;
    };
}
}

#endif