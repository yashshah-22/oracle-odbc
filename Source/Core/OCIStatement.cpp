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

    m_context.m_svcHandle = in_connection->GetOciServiceContextHandle();
    m_context.m_ociServerHandle = in_connection->GetOciServerContextHandle();
    m_context.m_envHandle = ociEnv->GetOciEnvHandle();
    m_context.m_errorHandle = ociEnv->GetOciErrorHandle();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatement::~OCIStatement()
{
     if (m_context.m_stmtHandle != NULL)
     {
         sword errCode = OCIStmtRelease(m_context.m_stmtHandle, m_context.m_errorHandle, NULL, 0, OCI_DEFAULT);
         CHK_OCI_SUCCESS(m_context.m_errorHandle, errCode);
         m_context.m_stmtHandle = NULL;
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
simba_uint32 OCIStatement::GetArrayFetchRows()
{
    return m_ociArrayFetchRows;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStatement::SetArrayFetchRows(simba_uint32 in_arrayFetchRows)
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

