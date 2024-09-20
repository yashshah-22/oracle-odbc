// =================================================================================================
///  @file BCryptAes256BlockEncryption.h
///
///  Definition of the Class OpenSslAes256BlockEncryption.
///
///  Copyright (C) 2016 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_BCRYPTAES256BLOCKENCRYPTION_H_
#define _SIMBA_SUPPORT_BCRYPTAES256BLOCKENCRYPTION_H_

#include "Simba.h"

#include "IBlockEncryption.h"

#include <bcrypt.h>

namespace Simba
{
namespace Support
{
    /// @brief Class implementing the IBlockEncryption interface with the use of AES 256 CBC mode
    /// without padding implementation of OpenSSL.
    class BCryptAes256BlockEncryption : public IBlockEncryption
    {
    // Public ======================================================================================
    public:

        // Constructor.
        BCryptAes256BlockEncryption();

        /// @brief Destructor.
        virtual ~BCryptAes256BlockEncryption();

        /// @brief Compute the size of the encrypted data based on the size of the data in clear.
        /// 
        /// @param in_size      Size of the data in clear (in bytes).
        /// 
        /// @return Size of the encrypted data (in bytes).
        virtual simba_uint64 ComputeEncryptedSize(simba_uint64 in_size);

        /// @brief Encrypt the given data in clear.
        /// 
        /// @param in_blockNumber       Number of the block to encrypt.
        /// @param in_input             Data in clear.
        /// @param in_inputLength       Length of the data in clear (in bytes).
        /// @param out_output           Pointer to where the encrypted data have been stored.
        /// @param out_outputLength     Length of the encrypted data (in bytes).
        virtual simba_uint64 EncryptBlock(
            simba_int64 in_blockPosition,
            const void* in_input,
            simba_uint64 in_inputLength,
            void* in_output,
            simba_uint64 in_outputLength);

        /// @brief Decrypt the given data in clear.
        /// 
        /// @param in_blockNumber       Number of the block to decrypt.
        /// @param in_input             Encrypted data.
        /// @param in_inputLength       Length of the encrypted data (in bytes).
        /// @param out_output           Pointer to where the decrypted data have been stored.
        /// @param out_outputLength     Length of the decrypted data (in bytes).
        virtual simba_uint64 DecryptBlock(
            simba_int64 in_blockPosition,
            const void* in_input,
            simba_uint64 in_inputLength,
            void* in_output,
            simba_uint64 in_outputLength);

    // Private =====================================================================================
    private:
        /// @brief Class defining an AES 256 bits key with a value randomly generated at creation 
        /// using OpenSSL.
        class Aes256Key
        {
        // Public ==================================================================================
        public:
            /// @brief Constructor.
            /// @param in_openSsl       OpenSSL wrapper used to initialize the key value.
            Aes256Key();

            /// @brief Destructor.
            ~Aes256Key();

            /// @brief Get the size of the key.
            /// @return The size of the key in bytes.
            simba_unsigned_native GetSize() const
            {
                return 32;
            }

            /// @brief Return the BCrypt algorithm.
            /// @return Handle to the algorithm.
            BCRYPT_ALG_HANDLE GetAlgoHandle() const
            {
                return m_algoHandle;
            }

            /// @brief Return the BCrypt key object.
            /// @return Handle to the key object.
            BCRYPT_KEY_HANDLE GetKeyHandle() const
            {
                return m_keyHandle;
            }

        // Private =================================================================================
        private:

            // Handle to the underlying encryption algorithm.
            BCRYPT_ALG_HANDLE m_algoHandle;

            // Handle of the underlying key object.
            BCRYPT_KEY_HANDLE m_keyHandle;
        };

        // Copy constructor (avoid warning).
        BCryptAes256BlockEncryption(const BCryptAes256BlockEncryption& in_other);
            
        // Assignment operator (avoid warning).
        BCryptAes256BlockEncryption& operator=(const BCryptAes256BlockEncryption&);

        // Buffer containing the randomly generated key used for encryption/decryption.
        const Aes256Key m_key;
    };
}
}

#endif