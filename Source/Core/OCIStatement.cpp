// =================================================================================================
///  @file OCIStatement.cpp
///
///  OracleOCI Driver DSIStatement implementation.
///
///  Copyright (C) 2008-2017 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIStatement.h"

#include "ILogger.h"
#include "OCIConnection.h"
#include "OCIDataEngine.h"
#include "OCIEnvironment.h"
#include "OracleOCI.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::DriverSupport;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatement::OCIStatement(OCIConnection* in_connection) : 
    DSIStatement(in_connection),
    m_ociArrayFetchRows(5333)
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIStatement", "OCIStatement");

    SetProperty(DSI_STMT_MAX_LENGTH_MAX_LIMIT, AttributeData::MakeNewUIntNativeAttributeData(1024));

    OCIEnvironment* ociEnv = in_connection->GetParentOciEnvironment();
    sword errCode = OCIHandleAlloc(
        ociEnv->GetOciEnvHandle(), 
        reinterpret_cast<void**>(&(m_context.m_stmtHandle)), 
        OCI_HTYPE_STMT, 
        0, 
        0);
    if (OCI_INVALID_HANDLE == errCode)
    {
        OCITHROWGEN("OCIMemAllocErr");
    }

    // Initialize OCIContext.
    m_context.m_svcHandle = in_connection->GetOciServerContextHandle();
    m_context.m_envHandle = ociEnv->GetOciEnvHandle();
    m_context.m_errorHandle = ociEnv->GetOciErrorHandle();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatement::~OCIStatement()
{
    sword errcode = OCIHandleFree(m_context.m_stmtHandle, OCI_HTYPE_STMT);
    if (0 != errcode)
    {
        GetLog()->LogError(
            LOG_NAMESPACE, 
            "OCIStatement", 
            "~OCIStatement", 
            ErrorException(DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, L"OCIMemMgmtErr"));
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IDataEngine* OCIStatement::CreateDataEngine()
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIStatement", "CreateDataEngine");

    DSLockableConnection::CheckDriverLocking();

    m_ociArrayFetchRows = 5333;
    return new OCIDataEngine(this, &m_context);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint16 OCIStatement::GetArrayFetchRows()
{
    return m_ociArrayFetchRows;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStatement::SetArrayFetchRows(simba_uint16 in_arrayFetchRows)
{
    m_ociArrayFetchRows = in_arrayFetchRows;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStatement::OnCancel()
{
    try
    {
        sword errCode = OCIBreak(m_context.m_svcHandle, m_context.m_errorHandle);
        CHK_OCI_SUCCESS(m_context.m_errorHandle, errCode);
    }
    catch (...)
    {
        // Do nothing.
    }
}

