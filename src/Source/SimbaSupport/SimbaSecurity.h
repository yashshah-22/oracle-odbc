// ==========================================================================================================================
///  @file SimbaSecurity.h
///
///  Singleton entry point to the Simba Kerberos Implementation.
///
///  Copyright (C) 2013 2022 Simba Technologies Incorporated.
// ==========================================================================================================================

#ifndef __SIMBA_SUPPORT_SIMBASECURITY_H__
#define __SIMBA_SUPPORT_SIMBASECURITY_H__

#include "Simba.h"
#include "SingletonWrapperT.h"
#include "AutoPtr.h"
#include "ICredentialFactory.h"
#include "CriticalSection.h"

namespace Simba
{
namespace ODBC
{
    class Driver;
}
namespace OLEDB
{
    class DataSourceImpl;
}
namespace Server
{
    class SimbaServerSingleton;
}
namespace DSI
{
    class SharedSingletonManager;
}

namespace Support
{
    class ILogger;

    // Forward declaration and typedef of the API wrapper depends on the platform.
#if defined(WIN32) || defined(_WIN64)
    class SSPIWrapper;
    typedef SSPIWrapper SimbaSecurityAPI;
#else
    class GSSAPIWrapper;
    typedef GSSAPIWrapper SimbaSecurityAPI;
#endif
}
}

namespace Simba
{
namespace Support
{
    ///  @brief Class for singleton entry point to the Simba Kerberos Implementation.
    class SimbaSecurity  
    {
    // Public ===============================================================================================================
    public:
        // This singleton may only be initialized by these classes:
        friend class Simba::DSI::SharedSingletonManager;

        // Friend classes with access to AddRefAPI/ReleaseRefAPI.
        friend class Simba::ODBC::Driver;
        friend class Simba::Server::SimbaServerSingleton;
        friend class Simba::OLEDB::DataSourceImpl;

        SIMBA_SAFE_CLASS(SimbaSecurity);
        
        /// @brief Destructor.
        ~SimbaSecurity();

        /// @brief Constructs a credential factory.
        /// 
        /// @param in_log       (NOT OWN)
        /// 
        /// @return New ICrentialFactory instance. (OWN)
        AutoPtr<ICredentialFactory> CreateCredentialFactory(ILogger* in_log);
        
    // Private ==============================================================================================================
    private:
        /// @brief Constructor.
        SimbaSecurity();

        // API Wrapper to be used by each credential factory. (OWN)
        const AutoPtr<SimbaSecurityAPI> m_api;
    };

    /// Singleton instance of SimbaSecurity.
    typedef SingletonWrapperT<SimbaSecurity> SimbaSecuritySingleton;
}
}

#endif
