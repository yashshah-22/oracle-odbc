// ==========================================================================================================================
///  @file OpenSslWrapper.h
///
///  Definition of the Class OpenSslWrapper.
///
///  Copyright (C) 2016-2022 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_OPENSSLWRAPPER_H_
#define _SIMBA_SUPPORT_OPENSSLWRAPPER_H_

#include "Simba.h"

#include "simba_optional.h"
#include "SharedLibrary.h"
#include "SharedPtr.h"
#include "ThreadSafeSharedObject.h"

// Define which OPENSSL API is being wrapped
#define OPENSSL_API_COMPAT 0x30000000L
#include "openssl/evp.h"

// Size of an OpenSSL error message buffer. Buffer must be at least 120 bytes long (see OpenSSL
// ERR_error_string()).
#define OPENSSL_ERROR_MESSAGE_SIZE 256

#define OPENSSL_WRAPPER_ERROR_TRACE_THROW(cls, func, logger, wrapper_ptr, trace_message,dothrow, call_str)  \
SIMBA_MULTI_LINE_MACRO_BEGIN                                                                                \
        simba_char errBuf[OPENSSL_ERROR_MESSAGE_SIZE];                                                      \
        wrapper_ptr->ERR_error_string_n(wrapper_ptr->ERR_get_error(), errBuf, OPENSSL_ERROR_MESSAGE_SIZE);  \
        ERROR_LOG_SWALLOW_EXCEPTIONS(logger, "Simba::Support", (cls), (func), "OpenSSL related error: '%s' - reason: '%s'", (trace_message), errBuf) \
        if(dothrow){                                                                                        \
            SITHROW_SUPPORT_ERR2(SI_ERR_SWAP_ENCRYPT, simba_wstring(call_str), simba_wstring(errBuf));      \
        }                                                                                                   \
SIMBA_MULTI_LINE_MACRO_END

#define SECURE_OPENSSL_WRAPPER_CALL(wrapper_ptr,open_ssl_call)                                              \
SIMBA_MULTI_LINE_MACRO_BEGIN                                                                                \
    wrapper_ptr->ERR_clear_error();                                                                         \
    if (1 != wrapper_ptr->open_ssl_call)                                                                    \
    {                                                                                                       \
        simba_char errBuf[OPENSSL_ERROR_MESSAGE_SIZE];                                                      \
        wrapper_ptr->ERR_error_string_n(wrapper_ptr->ERR_get_error(), errBuf, OPENSSL_ERROR_MESSAGE_SIZE);  \
        SITHROW_SUPPORT_ERR2(SI_ERR_SWAP_ENCRYPT, simba_wstring(#open_ssl_call), simba_wstring(errBuf));    \
    }                                                                                                       \
SIMBA_MULTI_LINE_MACRO_END

#define OPENSSL_WRAPPER_CALL_TRACE_ERROR(cls, func, logger, wrapper_ptr, open_ssl_call, trace_message)      \
SIMBA_MULTI_LINE_MACRO_BEGIN                                                                                \
    wrapper_ptr->ERR_clear_error();                                                                         \
    if (1 != wrapper_ptr->open_ssl_call)                                                                    \
    {                                                                                                       \
        OPENSSL_WRAPPER_ERROR_TRACE_THROW(cls, func, logger, wrapper_ptr, trace_message, false, #open_ssl_call);\
    }                                                                                                       \
SIMBA_MULTI_LINE_MACRO_END

extern "C"
{
    struct SIMBA_WRAPPED_CS_FOR_OPENSSL;
}

namespace Simba
{
namespace Support
{
    struct OpenSslWrapperDeleter
    {
        static void Free(const OpenSslWrapper* in_toFree);
    };

    /// @brief Class loading OpenSSL dynamic/shared libraries and exposing some functions used by 
    /// the SDK.
    class OpenSslWrapper : public ThreadSafeSharedObject, private SharedLibrary
    {
        SIMBA_SAFE_CLASS(OpenSslWrapper);
        friend class OpenSslWrapperSingleton;
        friend struct OpenSslWrapperDeleter;
    // Public ===============================================================================================================
    public:
        /// @brief Destructor.
        ~OpenSslWrapper();

        /// @brief Get the singleton instance.
        /// 
        /// Note: Platform::InitializePlatform() must have been called more times than Platform::UninitializePlatform() when
        ///       this is called.
        ///
        /// The instance is created lazily when needed, and kept valid until at least the next time the number of calls
        /// to Platform::UninitializePlatform() has equalled the number of calls to Platform::InitializePlatform()
        ///
        /// @param in_logger        The logger to use for any initialization errors/warnings. Optional. (NOT OWN)
        /// 
        /// @return The OpenSslWrapper instance. Will not be NULL.
        static SharedPtr<const OpenSslWrapper> GetInstance(ILogger* in_logger = NULL);

        /// @brief Wrapper for ERR_get_error() function.
        /// @return The OpenSSL error code.
        unsigned long ERR_get_error() const
        {
            return m_errGetFct();
        }

        /// @brief Wrapper for ERR_clear_error() function.
        void ERR_clear_error() const
        {
            return m_errClearFct();
        }

        /// @brief Wrapper for ERR_error_string_n() function.
        /// @param e        OpenSSL error code.
        /// @param buf      Buffer to receive the related error message.
        /// @param len      Length in bytes of the given buffer.
        void ERR_error_string_n(unsigned long e, char* buf, size_t len) const
        {
            return m_errStrFct(e, buf, len);
        }

        /// @brief Wrapper for EVP_CIPHER_CTX_new() function.
        /// @param a        Cipher context.
        /// @return The context if successful, else NULL.
        EVP_CIPHER_CTX* EVP_CIPHER_CTX_new() const
        {
            return m_newFct();
        }

        /// @brief Wrapper for EVP_CIPHER_CTX_free() function.
        /// @param a        Cipher context.
        /// @return 1 if successful.
        void EVP_CIPHER_CTX_free(EVP_CIPHER_CTX* a) const
        {
            m_freeFct(a);
        }

        /// @brief Wrapper for EVP_CIPHER_CTX_set_padding() function.
        /// @param a        Cipher context.
        /// @param padding  Padding value (0 disable padding).
        /// @return 1 if successful.
        int EVP_CIPHER_CTX_set_padding(EVP_CIPHER_CTX* a, int padding) const
        {
            return m_setPadFct(a, padding);
        }

        /// @brief Wrapper for EVP_EncryptInit_ex() function.
        /// @param ctx      Cipher context.
        /// @param type     Cipher type.
        /// @param impl     Cipher implementation.
        /// @param key      Key.
        /// @param iv       Initial value.
        /// @return 1 if successful.
        int EVP_EncryptInit_ex(
            EVP_CIPHER_CTX *ctx,
            const EVP_CIPHER *type,
            ENGINE *impl,
            const unsigned char *key,
            unsigned char *iv) const
        {
            return m_encInitFct(ctx, type, impl, const_cast<unsigned char *>(key), iv);
        }

        /// @brief Wrapper for EVP_EncryptUpdate() function.
        /// @param ctx      Cipher context.
        /// @param out      Output buffer.
        /// @param outl     Output length.
        /// @param in       Input buffer.
        /// @param inl      Input length.
        /// @return 1 if successful.
        int EVP_EncryptUpdate(
            EVP_CIPHER_CTX *ctx,
            unsigned char *out,
            int *outl,
            const unsigned char *in,
            int inl) const
        {
            return m_encUpdFct(ctx, out, outl, const_cast<unsigned char *>(in), inl);
        }

        /// @brief Wrapper for EVP_EncryptFinal_ex() function.
        /// @param ctx      Cipher context.
        /// @param out      Output buffer.
        /// @param outl     Output length.
        /// @param in       Input buffer.
        /// @param inl      Input length.
        /// @return 1 if successful.
        int EVP_EncryptFinal_ex(
            EVP_CIPHER_CTX *ctx,
            unsigned char *out,
            int *outl) const
        {
            return m_encFinalFct(ctx, out, outl);
        }

        /// @brief Wrapper for EVP_DecryptInit_ex() function.
        /// @param ctx      Cipher context.
        /// @param type     Cipher type.
        /// @param impl     Cipher implementation.
        /// @param key      Key.
        /// @param iv       Initial value.
        /// @return 1 if successful.
        int EVP_DecryptInit_ex(
            EVP_CIPHER_CTX *ctx,
            const EVP_CIPHER *type,
            ENGINE *impl,
            const unsigned char *key,
            unsigned char *iv) const
        {
            return m_decInitFct(ctx, type, impl, const_cast<unsigned char *>(key), iv);
        }

        /// @brief Wrapper for EVP_DecryptUpdate() function.
        /// @param ctx      Cipher context.
        /// @param out      Output buffer.
        /// @param outl     Output length.
        /// @param in       Input buffer.
        /// @param inl      Input length.
        /// @return 1 if successful.
        int EVP_DecryptUpdate(
            EVP_CIPHER_CTX *ctx,
            unsigned char *out,
            int *outl,
            const unsigned char *in,
            int inl) const
        {
            return m_decUpdFct(ctx, out, outl, const_cast<unsigned char *>(in), inl);
        }

        /// @brief Wrapper for EVP_DecryptFinal_ex() function.
        /// @param ctx      Cipher context.
        /// @param out      Output buffer.
        /// @param outl     Output length.
        /// @param in       Input buffer.
        /// @param inl      Input length.
        /// @return 1 if successful.
        int EVP_DecryptFinal_ex(
            EVP_CIPHER_CTX *ctx,
            unsigned char *out,
            int *outl) const
        {
            return m_decFinalFct(ctx, out, outl);
        }

        /// @brief Wrapper for EVP_aes_128_cbc() function.
        /// Depending on which OpenSSL library is loaded, this may not use the EVP_aes_128_cbc() algorithm
        /// function directly. When 3.x is loaded it will use EVP_CIPHER_fetch so that FIPS mode
        /// can be respected when set.
        /// As a result, the returned cipher must now be freed by EVP_CIPHER_free afterwards.
        /// @return The cipher function corresponding to the cipher algorithm and mode.
        const EVP_CIPHER* EVP_aes_128_cbc() const;

        /// @brief Wrapper for EVP_aes_256_cbc() function.
        /// Depending on which OpenSSL library is loaded, this may not use the EVP_aes_256_cbc() algorithm
        /// function directly. When 3.x is loaded it will use EVP_CIPHER_fetch so that FIPS mode
        /// can be respected when set.
        /// As a result, the returned cipher must now be freed by EVP_CIPHER_free afterwards.
        /// @return The cipher function corresponding to the cipher algorithm and mode.
        const EVP_CIPHER* EVP_aes_256_cbc() const;

        /// @brief Free a cipher obtained by the above functions.
        /// Note: If not using OpenSSL 3.x, this is a no-op as the above functions use the EVP_algorithm() functions
        /// which don't need a free.
        void EVP_CIPHER_free(const EVP_CIPHER* in_cipher) const;

        /// @brief Wrapper for RAND_bytes() function.
        /// @param buf      Buffer to randomize.
        /// @param num      Number of bytes to randomize.
        /// @return 1 if successful.
        int RAND_bytes(unsigned char* buf, int num) const
        {
            return m_randFct(buf, num);
        }

        /// @brief Securely zero-out len bytes, starting at ptr.
        void OPENSSL_cleanse(void* ptr, size_t len) const
        {
            return m_cleanseFct(ptr, len);
        }

    // Private ==============================================================================================================
    private:
        class LibPred;

        typedef void(*LOCKING_CALLBACK)(int, int, const char*, int);

        struct OpenSSLLockingCallbacks
        {
            OpenSSLLockingCallbacks(const SharedLibrary& in_sharedLib);

            bool AllCallbacksResolved(ILogger* in_logger, const simba_wstring& in_libraryPath) const;

            SharedLibrary::Symbol<int(void)> GetNumLocks;
            SharedLibrary::Symbol<void(LOCKING_CALLBACK)> SetLockingCallback;
            SharedLibrary::Symbol<LOCKING_CALLBACK(void)> GetLockingCallback;
            SharedLibrary::Symbol<void(SIMBA_WRAPPED_CS_FOR_OPENSSL* (*)(const char*, int))> SetCreateDynamicLockCallback;
            SharedLibrary::Symbol<void(void(*)(int, SIMBA_WRAPPED_CS_FOR_OPENSSL*, const char*, int))> SetLockDynamicLockCallback;
            SharedLibrary::Symbol<void(void(*)(SIMBA_WRAPPED_CS_FOR_OPENSSL*, const char*, int))> SetDestroyDynamicLockCallback;
        };

        // Constructor.
        //
        // Note: Reference count is initialized to 1 (for the convenience of Platform)
        OpenSslWrapper(ILogger* in_logger, const LibPred& in_libPred);

        /// Pointer to the ERR_get_error() function of OpenSSL.
        const Symbol<unsigned long ()> m_errGetFct;

        /// Pointer to the ERR_clear_error() function of OpenSSL.
        const Symbol<void ()> m_errClearFct;

        /// Pointer to the ERR_error_string_n() function of OpenSSL.
        const Symbol<void (unsigned long, char*, size_t)> m_errStrFct;

        /// Pointer to the EVP_CIPHER_CTX_new function of OpenSSL.
        const Symbol<EVP_CIPHER_CTX* ()> m_newFct;

        /// Pointer to the EVP_CIPHER_CTX_free function of OpenSSL.
        const Symbol<void (EVP_CIPHER_CTX*)> m_freeFct;

        /// Pointer to the EVP_CIPHER_CTX_set_padding function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, int)> m_setPadFct;

        /// Pointer to the EVP_EncryptInit_ex function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, const EVP_CIPHER*, ENGINE*, unsigned char*, unsigned char*)> m_encInitFct;

        /// Pointer to the EVP_EncryptUpdate function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, unsigned char*, int*, unsigned char*, int)> m_encUpdFct;

        /// Pointer to the EVP_EncryptFinal_ex function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, unsigned char*, int*)> m_encFinalFct;

        /// Pointer to the EVP_DecryptInit_ex function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, const EVP_CIPHER*, ENGINE*, unsigned char*, unsigned char*)> m_decInitFct;

        /// Pointer to the EVP_DecryptUpdate function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, unsigned char*, int*, unsigned char*, int inl)> m_decUpdFct;

        /// Pointer to the EVP_EncryptFinal_ex function of OpenSSL.
        const Symbol<int (EVP_CIPHER_CTX*, unsigned char*, int*)> m_decFinalFct;

        /// Pointer to the EVP_aes_128_cbc function of OpenSSL.
        const Symbol<const EVP_CIPHER* ()> m_cipher128Fct;

        /// Pointer to the EVP_aes_256_cbc function of OpenSSL.
        const Symbol<const EVP_CIPHER* ()> m_cipher256Fct;

        /// Pointer to the RAND_bytes function of OpenSSL.
        const Symbol<int(unsigned char*, int)> m_randFct;

        /// Pointer to the OPENSSL_cleanse function of OpenSSL.
        const Symbol<void(void*, size_t)> m_cleanseFct;

        const Symbol<OSSL_LIB_CTX*()> m_libCtxNew;
        const Symbol<void(OSSL_LIB_CTX*)> m_libCtxFree;

        const Symbol<const EVP_CIPHER* (OSSL_LIB_CTX*, const char*, const char*)> m_cipherFetch;
        const Symbol<void (EVP_CIPHER*)> m_cipherFree;

        const SimbaThirdParty::optional<OpenSSLLockingCallbacks> m_lockingCallbacks;

        OSSL_LIB_CTX* m_osslLibCtx;
    };
}
}

#endif
