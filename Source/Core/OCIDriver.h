// =================================================================================================
///  @file OCIDriver.h
///
///  OracleOCI Driver DSIDriver implementation.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIDRIVER_H_
#define _SIMBA_ORACLEOCI_OCIDRIVER_H_

#include "OracleOCI.h"

#include "DSCommonDriver.h"
#include "DSIFileLogger.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief OCIDriver implementation class.
    class OCIDriver : public Simba::DriverSupport::DSCommonDriver
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        OCIDriver();

        /// @brief Destructor.
        virtual ~OCIDriver();

        /// @brief Factory method for creating IEnvironments.
        ///
        /// @return New IEnvironment instance. (OWN)
        virtual Simba::DSI::IEnvironment* CreateEnvironment();

        /// @brief Creates the UtilityFactory.
        /// 
        /// The DSII must override DSIDriver::CreateUtilityFactory() to return their own
        /// UtilityFactory class if custom data types or data type behaviour is to be supported.
        /// 
        /// @return A new UtilityFactory. (OWN)
        virtual AutoPtr<UtilityFactory> CreateUtilityFactory();

        /// @brief Gets the driver-wide logging interface.
        ///
        /// @return The driver-wide logging interface. (NOT OWN)
        virtual ILogger* GetDriverLog();

        /// @brief Create a ServerSemantics object to customize this driver's behaviour.
        virtual AutoPtr<Simba::DSI::ServerSemantics> CreateServerSemantics();

        /// @brief Create an ODBCSemantics object to customize this driver's behaviour.
        virtual AutoPtr<Simba::DSI::ODBCSemantics> CreateODBCSemantics();

    // Private =====================================================================================
    private:
        // Driver-wide ILogger.
        Simba::DSI::DSIFileLogger m_driverLog;
    };
}
}

#endif
