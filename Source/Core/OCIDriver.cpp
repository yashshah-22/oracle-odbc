// =================================================================================================
///  @file OCIDriver.cpp
///
///  OCIDriver implementation.
///
///  Copyright (C) 2008-2019 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIDriver.h"

#include "DSProductHelper.h"
#include "OCIDataTypes.h"
#include "OCIEnvironment.h"
#include "OCISqlDataFactory.h"
#include "OCIUtilityFactory.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::DriverSupport;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDriver::OCIDriver() :
    DSCommonDriver(),
    m_driverLog(GetDriverLogPrefix() + DSProductHelper::GetStandardizedDriverLogFileName())
{
    ENTRANCE_LOG(&m_driverLog, LOG_NAMESPACE, "OCIDriver", "OCIDriver");

    // Register the OCIMessages.xml error messages file for handling by DSIMessageSource.
    m_msgSrc->RegisterMessages(ERROR_MESSAGES_FILE, ORACLEOCI_ERROR);
    m_msgSrc->RegisterMessages(DS_ERROR_MESSAGES_FILE, DS_ERROR);
    m_msgSrc->SetVendorName(DSProductHelper::GetVendorName());

    SetProperty(DSI_DRIVER_ACTIVE_ENVIRONMENTS, AttributeData::MakeNewUInt16AttributeData(1));
    SetProperty(
        DSI_DRIVER_DRIVER_NAME, 
        AttributeData::MakeNewWStringAttributeData(DSProductHelper::GetDriverName()));
    SetProperty(
        DSI_DRIVER_STANDARD_CLI_CONFORMANCE,
        AttributeData::MakeNewUInt32AttributeData(
            DSI_SCC_XOPEN_CLI_VERSION1 |
            DSI_SCC_ISO92_CLI));
    SetProperty(
        DSI_RETRIEVE_DATA_ORDER_RESTRICTION,
        AttributeData::MakeNewInt16AttributeData(DSI_RETRIEVE_DATA_ANY_ORDER));

    SetProperty(
        DSI_DRIVER_VER, 
        AttributeData::MakeNewWStringAttributeData(DSProductHelper::GetVersionNumber()));

    SetProperty(
        DSI_DRIVER_STRING_DATA_ENCODING,
        AttributeData::MakeNewInt16AttributeData(OCI_CHAR_ENCODING));

    // Optimize for UTF-16. This driver will primarily be used on Windows and unixODBC.
    SetProperty(
        DSI_DRIVER_WIDE_STRING_DATA_ENCODING, 
        AttributeData::MakeNewInt16AttributeData(
#if PLATFORM_IS_LITTLE_ENDIAN
            ENC_UTF16_LE
#else
            ENC_UTF16_BE
#endif
            )); 

    // Turn off DSI metadata source filtering since we pass the queries with the appropriate
    // restrictions to Oracle.
    SetProperty(
        DSI_FILTER_METADATA_SOURCE,
        AttributeData::MakeNewUInt32AttributeData(DSI_FMS_FALSE));

    // Enable conversion to NativeSQL, as OCI doesn't support ODBC stored procedure syntax.
    SetProperty(
        DSI_DRIVER_NATIVE_SQL_BEFORE_PREPARE,
        AttributeData::MakeNewInt32AttributeData(DSI_PROP_TRUE));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDriver::~OCIDriver()
{
    OCIDataTypesSingleton::DestroyInstance();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IEnvironment* OCIDriver::CreateEnvironment()
{
    ENTRANCE_LOG(&m_driverLog, LOG_NAMESPACE, "OCIDriver", "CreateEnvironment");
    return new OCIEnvironment(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
AutoPtr<UtilityFactory> OCIDriver::CreateUtilityFactory()
{
    ENTRANCE_LOG(&m_driverLog, LOG_NAMESPACE, "OCIDriver", "CreateUtilityFactory");
    return AutoPtr<UtilityFactory>(new OCIUtilityFactory());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
ILogger* OCIDriver::GetDriverLog()
{
    return &m_driverLog;
}
