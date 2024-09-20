// =================================================================================================
///  @file IBlockEncryption.h
///
///  Definition of the Class IBlockEncryption.
///
///  Copyright (C) 2016 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_IBLOCKENCRYPTION_H_
#define _SIMBA_SUPPORT_IBLOCKENCRYPTION_H_

#include "Simba.h"

namespace Simba
{
namespace Support
{
    /// @brief Interface for block encryption.
    class IBlockEncryption
    {
    // Public ======================================================================================
    public:
        /// @brief Destructor.
        virtual ~IBlockEncryption() {}

        /// @brief Compute the size of the encrypted data based on the size of the data in clear.
        /// 
        /// @param in_size      Size of the data in clear (in bytes).
        /// 
        /// @return Size of the encrypted data (in bytes).
        virtual simba_uint64 ComputeEncryptedSize(simba_uint64 in_size) = 0;

        /// @brief Encrypt the given data in clear.
        /// 
        /// @param in_blockNumber       Number of the block to encrypt.
        /// @param in_input             Data in clear.
        /// @param in_inputLength       Length of the data in clear (in bytes).
        /// @param out_output           Pointer to where the encrypted data have been stored.
        /// @param out_outputLength     Length of the encrypted data (in bytes).
        virtual simba_uint64 EncryptBlock(
            simba_int64 in_blockNumber,
            const void* in_input,
            simba_uint64 in_inputLength,
            void* in_output,
            simba_uint64 in_outputLength) = 0;

        /// @brief Decrypt the given data in clear.
        /// 
        /// @param in_blockNumber       Number of the block to decrypt.
        /// @param in_input             Encrypted data.
        /// @param in_inputLength       Length of the encrypted data (in bytes).
        /// @param out_output           Pointer to where the decrypted data have been stored.
        /// @param out_outputLength     Length of the decrypted data (in bytes).
        virtual simba_uint64 DecryptBlock(
            simba_int64 in_blockNumber,
            const void* in_input,
            simba_uint64 in_inputLength,
            void* in_output,
            simba_uint64 in_outputLength) = 0;

    // Protected ===================================================================================
    protected:
        // Constructor.
        IBlockEncryption() {};
    };
}
}

#endif