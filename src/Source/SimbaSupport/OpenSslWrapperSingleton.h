// ==========================================================================================================================
/// @file OpenSslWrapperSingleton.h
///
/// OpenSslWrapperSingleton class header.
///
/// Copyright (C) 2020 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef _SIMBA_SUPPORT_OPENSSLWRAPPERSINGLETON_H_
#define _SIMBA_SUPPORT_OPENSSLWRAPPERSINGLETON_H_

#include "ThreadSafeLazy.h"
#include "OpenSslWrapper.h"
#include "Platform.h"

namespace Simba
{
namespace Support
{
    /// @brief Starting point for OpenSslWrapperSingleton.
    class OpenSslWrapperSingleton :
        public ThreadSafeLazy<
            const OpenSslWrapper,
            OpenSslWrapperSingleton,
            OpenSslWrapperDeleter,
            Platform::OpenSSLWrapperFactory>
    {
        friend class ThreadSafeLazy<
            const OpenSslWrapper,
            OpenSslWrapperSingleton,
            OpenSslWrapperDeleter,
            Platform::OpenSSLWrapperFactory>;

    // Public ===============================================================================================================
    public:
        /// @brief Get the OpenSslWrapper instance.
        /// 
        /// @param in_openSSLWrapperFactory        The factory to create the instance. (NOT OWN)
        ///
        /// @return The instance. (OWN)      
        const OpenSslWrapper& GetOpenSslWrapper(const Platform::OpenSSLWrapperFactory*  in_openSSLWrapperFactory)
        {
            return GetInstance(in_openSSLWrapperFactory);
        }

        /// @brief Take the OpenSslWrapper instance.
        ///
        /// @return The instance. (OWN)      
        AutoPtr<const OpenSslWrapper, OpenSslWrapperDeleter> TakeOpenSslWrapper()
        {           
            return TakeInstance();
        }

    // Private ==============================================================================================================
    private:
        /// @brief Create an instance of OpenSslWrapper.
        ///
        /// @return The instance. (OWN)
        const OpenSslWrapper* DoCreateInstance(const Platform::OpenSSLWrapperFactory*  in_openSSLWrapperFactory)
        {
            SIMBASSERT(in_openSSLWrapperFactory);
            return in_openSSLWrapperFactory->Create();
        }
    };
}
}

#endif
