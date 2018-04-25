// =================================================================================================
///  @file OCIStatementCache.h
///
///  OracleOCI Driver OCIStatementCache implementation.
///
///  Copyright (C) 2008-2018 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTATEMENTCACHE_H_
#define _SIMBA_ORACLEOCI_OCISTATEMENTCACHE_H_ 

#include "OracleOCI.h"
#include "OCIContext.h"
#include "OCIEnvironment.h"
#include "OracleOCI.h"
#include "DSIDataEngine.h"
#include "ILogger.h"

namespace Simba
{
    namespace OracleOCI
    {
        struct OCIContext;
        class OCIConnection;
    }
}

namespace Simba
{
    namespace OracleOCI
    {
        /// @brief OCIStatementCache implementation class.
        class OCIStatementCache 
        {
            // Public ======================================================================================
        public:

            /// @brief Constructor.
            ///
            /// @param in_log           Logging handle used for all logging activity
            /// @param in_connection    Input connection parameter for getting connection handles
            /// @param in_seed          Seed Value that needs to be set for better hash
            /// @param in_cachesize     Cache size defined by the user at time of connetion
            /// 
            OCIStatementCache(ILogger* in_log, simba_uint32 in_seed);

            /// @brief Destructor.
            ~OCIStatementCache();

            /// @brief  Check if statement was in OCI cache by doing prepare with tag first.
            /// in case chace hit then statement handle returned si not NULL
            /// if Statement handle is null, then prepare normally using string querry
            ///
            /// @param io_context        Input/output context(NOT OWN)
            /// @param in_parsedQuery    Input querry in raw string format
            ///
            void CacheLookupPrepare(OCIContext* io_context, const simba_string& in_parsedQuery);
        
            /// @brief  Simply release the statement with the ocistmtrelease
            /// and pass the context hash tag inot the function at time of release to cache
            /// 
            /// @param in_context        Input context(NOT OWN)
            void CacheUpdate(OCIContext* in_context);

            // Private =====================================================================================
        private:


            /// @brief Get the hash code for the given data.
            /// 
            /// @param in_buffer        The data buffer. (NOT OWN)
            /// @param in_length        The length of data buffer.
            /// 
            /// @return A hash code for the given data.
            simba_string Hash(const simba_byte* in_buffer,simba_uint32 in_length);

            // The driver-wide logger. (NOT OWN)
            ILogger* m_log;

            // The random seed to use.
            simba_uint32 m_seed;

        };
    }
}

#endif