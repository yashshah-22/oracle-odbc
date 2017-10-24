// =================================================================================================
///  @file OCIEnvironment.cpp
///
///  DSIEnvironment implementation.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIEnvironment.h"

#include "IDriver.h"
#include "ILogger.h"
#include "OCIConnection.h"
#include "OracleOCI.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIEnvironment::OCIEnvironment(IDriver* in_driver) :
    DSIEnvironment(in_driver), 
    m_ociEnv(NULL), 
    m_ociError(NULL)
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIConnection", "OCIEnvironment");
    CreateOracleOCIEnv();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIEnvironment::~OCIEnvironment()
{
    sword errcode = OCIHandleFree(m_ociError, OCI_HTYPE_ERROR);
    if (0 != errcode)
    {
        GetLog()->LogError(
            LOG_NAMESPACE, 
            "OCIEnvironment", 
            "~OCIEnvironment", 
            ErrorException(DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, L"OCIMemMgmtErr"));
    }

    errcode = OCIHandleFree(m_ociEnv, OCI_HTYPE_ENV);
    if (0 != errcode)
    {
        GetLog()->LogError(
            LOG_NAMESPACE, 
            "OCIEnvironment", 
            "~OCIEnvironment", 
            ErrorException(DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, L"OCIMemMgmtErr"));
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IConnection* OCIEnvironment::CreateConnection()
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIConnection", "CreateConnection");
    return new OCIConnection(this);
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIEnvironment::CreateOracleOCIEnv()
{
    // Allocate the environment handle for OCI.
    sword errcode = OCIEnvNlsCreate(
        &m_ociEnv, 
        OCI_THREADED | OCI_OBJECT, 
        0, 
        0, 
        0, 
        0, 
        0, 
        0, 
        OCI_UTF8ID,     // UTF8 for char charset.
        OCI_UTF16ID);   // UTF16 for nchar charset.
    if (0 != errcode)
    {
        OCITHROWGEN("OCIMemAllocErr");
    }

    // Allocate the error handle handle for the environment.
    errcode = OCIHandleAlloc(
        m_ociEnv, 
        reinterpret_cast<void**>(&m_ociError), 
        OCI_HTYPE_ERROR, 
        0, 
        0);
    if (OCI_INVALID_HANDLE == errcode)
    {
        OCITHROWGEN("OCIMemAllocErr");
    }
}
