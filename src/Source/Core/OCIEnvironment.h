// =================================================================================================
///  @file OCIEnvironment.h
///
///  OracleOCI Driver DSIEnvironment implementation.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIENVIRONMENT_H_
#define _SIMBA_ORACLEOCI_OCIENVIRONMENT_H_

#include "DSIEnvironment.h"

#include "OracleOCI.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief OCIEnvironment implementation class.
    ///
    /// This class creates and initializes an OCI environment which is used in its child 
    /// OCIConnections.  An OCI error handle is also created and used by its child OCIConnections.
    class OCIEnvironment : public Simba::DSI::DSIEnvironment
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_driver    parent driver
        OCIEnvironment(Simba::DSI::IDriver* in_driver);

        /// @brief Destructor.
        virtual ~OCIEnvironment();

        /// @brief Creates and returns a new IConnection instance.
        ///
        /// @return New IConnection instance. (OWN)
        virtual Simba::DSI::IConnection* CreateConnection();

        /// @brief Retrieve the OCIEnv handle.
        ///
        /// @return The OCIEnv handle. (NOT OWN)
        OCIEnv* GetOciEnvHandle() const
        {
            return m_ociEnv;
        }

        /// @brief Retrieve the OCIError handle.
        ///
        /// @return The OCIError handle. (NOT OWN)
        OCIError* GetOciErrorHandle() const
        {
            return m_ociError;
        }

    // Private =====================================================================================
    private:
        /// @brief Creates and initializes the Oracle OCI environment and OCI error handle.
        void CreateOracleOCIEnv();

        // OCI environment handle. (OWN)
        OCIEnv* m_ociEnv;

        // OCI error handle. (OWN)
        OCIError* m_ociError;

        // The connection id used for the next connection to be created.
        simba_uint32 m_connectionID;
    };
}
}

#endif
