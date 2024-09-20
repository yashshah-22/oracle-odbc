// =================================================================================================
///  @file OpenSslAes256BlockEncryption.h
///
///  Definition of the Class OpenSslAes256BlockEncryption.
///
///  Copyright (C) 2016-2020 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_SUPPORT_OPENSSLAES256BLOCKENCRYPTION_H_
#define _SIMBA_SUPPORT_OPENSSLAES256BLOCKENCRYPTION_H_

#include "Simba.h"

#include "IBlockEncryption.h"
#include "OpenSslWrapper.h"

namespace Simba
{
namespace Support
{
    class ILogger;
}
}

namespace Simba
{
namespace Support
{
    /// @brief Class implementing the IBlockEncryption interface with the use of AES 256 CBC mode
    /// without padding implementation of OpenSSL.
    class OpenSslAes256BlockEncryption : public IBlockEncryption
    {
    // Public ======================================================================================
    public:

        /// @brief Class defining an AES 256 bits key with a value randomly generated at creation 
        /// using OpenSSL.
        class Aes256Key
        {
        // Public ==================================================================================
        public:
            /// @brief Constructor.
            /// @param in_openSsl       OpenSSL wrapper used to initialize the key value.
            /// @param in_logger        The logger to use. Optional. (NOT OWN)
            Aes256Key(const OpenSslWrapper& in_openSsl, ILogger* in_logger = NULL);

            /// @brief Destructor.
            ~Aes256Key();

            /// @brief Get the size of the key.
            /// @return The size of the key in bytes.
            simba_unsigned_native GetSize() const
            {
                return sizeof(m_value);
            }

            /// @brief Get a pointer to the key value.
            /// @return Pointer to the key value.
            simba_byte* Get()
            {
                return m_value;
            }

        // Private =================================================================================
        private:
            // Reference to the OpenSSL wrapper.
            const OpenSslWrapper& m_openSsl;

            // Value of the key. AES 256 CBC mode => 256 bits key (32 bytes).
            simba_byte m_value[32];

            // (NOT OWN)
            ILogger* m_logger;
        };

        /// @brief Constructor.
        ///
        /// @param in_logger        The logger to use. Optional. (NOT OWN)
        OpenSslAes256BlockEncryption(ILogger* in_logger = NULL);

        /// @brief Destructor.
        virtual ~OpenSslAes256BlockEncryption() {};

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
        // Assignment operator (avoid warning).
        OpenSslAes256BlockEncryption& operator=(const OpenSslAes256BlockEncryption&);

        // Reference to the OpenSSL wrapper singleton (NOT OWN).
        // 
        // NOTE:
        // The reference to the OpenSSL wrapper MUST always be defined before the other member 
        // variables as it is used in the initialization of some of them.
        const SharedPtr<const OpenSslWrapper> m_openSsl;

        // Buffer containing the randomly generated key used for encryption/decryption.
        Aes256Key m_key;

        // (NOT OWN)
        ILogger* m_logger;
    };
}
}

#endif