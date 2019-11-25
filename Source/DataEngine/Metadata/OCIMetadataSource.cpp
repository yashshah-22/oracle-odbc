// =================================================================================================
///  @file OCIMetadataSource.cpp
///
///  Implementation of the class OCIMetadataSource.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIMetadataSource.h"

#include "AttributeData.h"
#include "DSIDirection.h"
#include "DSIDriverProperties.h"
#include "DSIDriverSingleton.h"
#include "IDriver.h"
#include "OCIConnection.h"
using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIMetadataSource::OCIMetadataSource(
    DSIMetadataRestrictions& in_restrictions,
    OCIContext* in_context,
    const OCISettings& in_settings,
    ILogger* in_logger) :
    DSIMetadataSource(in_restrictions),
    m_context(in_context),
    m_restrictionCount(0),
    m_restrictionsMap(NULL),
    m_wStringCvt(Platform::GetPlatform()->GetWStringConverter()),
    m_isUserFiltrationEnabled(in_settings.m_isUserFiltrationEnabled)
{
    ENTRANCE_LOG(in_logger, LOG_NAMESPACE, "OCIMetadataSource", "OCIMetadataSource");
    assert(in_context);
    m_log = in_logger;
    const AttributeData* dsiWideEncodingAttr = DSIDriverSingleton::GetDSIDriver()->GetProperty(
        DSI_DRIVER_WIDE_STRING_DATA_ENCODING);

    m_targetEncoding = static_cast<EncodingType>(dsiWideEncodingAttr->GetInt16Value());
    m_targetCodeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(m_targetEncoding);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIMetadataSource::~OCIMetadataSource()
{
    ;// do nothing 
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMetadataSource::CloseCursor()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIMetadataSource", "CloseCursor");
    sword err = OCIStmtFetch2(
        m_context->m_stmtHandle,
        m_context->m_errorHandle,
        0,
        OCI_FETCH_NEXT,
        0,
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIMetadataSource::Move(DSIDirection in_direction, simba_signed_native in_offset)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIMetadataSource", "Move");
    UNUSED(in_offset);
    assert(DSI_DIR_NEXT == in_direction);

    // Fetch the next row.
    sword errCode;

     errCode = OCIStmtFetch2(
        m_context->m_stmtHandle, 
        m_context->m_errorHandle, 
        1, 
        OCI_FETCH_NEXT,
        0, 
        OCI_DEFAULT);
    if (OCI_NO_DATA == errCode)
        {
            return false;
        }

    CheckStmtExecute(m_context->m_errorHandle, errCode);

    return true;
}

// Protected =======================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMetadataSource::BindIntColumn(IntCell& in_number, ub4 in_colNumber)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIMetadataSource", "BindIntColumn");
    OCIDefine* def = NULL;
    sword errCode = OCIDefineByPos(
        m_context->m_stmtHandle, 
        &def, 
        m_context->m_errorHandle, 
        in_colNumber, 
        &in_number.first, 
        sizeof(simba_int32), 
        SQLT_INT, 
        &in_number.second, 
        0, 
        0, 
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
}
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_wstring OCIMetadataSource::Restriction(simba_wstring value, ub4 sqlType)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIMetadataSource", "Restriction");
    std::pair<simba_string, ub4> restrictionInfo;
    restrictionInfo.first = value.GetAsUTF8().c_str();
    restrictionInfo.second = sqlType;
    m_restrictionsMap.push_back(restrictionInfo);

    m_restrictionCount++;
    return L":" + NumberConverter::ConvertUInt16ToWString(m_restrictionCount)+L" ";
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMetadataSource::PrepareAndBind()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIMetadataSource", "PrepareAndBind");
    // At this point, m_query should have been initialized already.
    assert(m_query.GetLength() > 0);
    sword errCode;
    simba_string query(m_query.GetAsPlatformString());
    OCIBind* bindHandle = (OCIBind  *)NULL;

    if (m_context->m_stmtHandle != NULL)
    {// should usually never reach here. 
        errCode = OCIStmtRelease(m_context->m_stmtHandle, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        m_context->m_stmtHandle = NULL;
    }

    errCode = OCIStmtPrepare2(
        m_context->m_svcHandle,
        &m_context->m_stmtHandle,
        m_context->m_errorHandle,
        reinterpret_cast<const text*>(query.c_str()),
        static_cast<ub4>(query.size()),
        NULL,
        0,
        OCI_NTV_SYNTAX,
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    // Hardcoded to 512K for now, should be able to read from registry.
    // Set the prefetch buffer to maximum 512K.
    ub4 stmtPrefetchMemory = 512000;
    errCode = OCIAttrSet(
        m_context->m_stmtHandle, 
        OCI_HTYPE_STMT, 
        &stmtPrefetchMemory, 
       sizeof(ub4),
       OCI_ATTR_PREFETCH_MEMORY, 
       m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
    
    // Set the prefetch row count.
    ub4 stmtPrefetchRows = 100000;
    errCode = OCIAttrSet(
        m_context->m_stmtHandle, 
        OCI_HTYPE_STMT, 
        &stmtPrefetchRows, 
        sizeof(ub4),
        OCI_ATTR_PREFETCH_ROWS, 
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    ub4 pos = 1;
    std::vector<std::pair<simba_string, ub4> >::iterator restrictionEnd = m_restrictionsMap.end();

    for (std::vector<std::pair<simba_string, ub4> >::iterator iter = m_restrictionsMap.begin(); 
        (iter != restrictionEnd && pos<= m_restrictionCount);
        iter++,pos++)
        {
            errCode = OCIBindByPos(
                m_context->m_stmtHandle,
                &bindHandle,
                m_context->m_errorHandle,
                (ub4)pos,
                (dvoid *)iter->first.c_str(),
                (iter->first.length() + 1),
                iter->second,
                (dvoid *)0,
                (ub2 *)0,
                (ub2 *)0,
                (ub4)0,
                (ub4 *)0,
                OCI_DEFAULT);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        }

    // describe the statement.
    errCode = OCIStmtExecute(
        m_context->m_svcHandle,
        m_context->m_stmtHandle,
        m_context->m_errorHandle,
        0,
        0,
        NULL,
        NULL,
        OCI_DESCRIBE_ONLY);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    //Check if server status is set correctly (0- for down, 1- for up)
    ub4 serverStatus = 2;
    errCode = OCIAttrGet(
        (dvoid *)m_context->m_ociServerHandle,
        OCI_HTYPE_SERVER,
        (dvoid *)&serverStatus,
        (ub4 *)0,
        OCI_ATTR_SERVER_STATUS,
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    if (serverStatus == OCI_SERVER_NOT_CONNECTED)
    {
        OCITHROWGEN("OCITimeoutLostConnection");
    }
 }

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMetadataSource::ExecQuery()
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIMetadataSource", "ExecQuery");
    m_log->LogInfo(LOG_NAMESPACE, "OCIMetadataSource", "ExecQuery", "Query statement: %s", m_query.GetAsUTF8().c_str());
    sword errCode;
    // Execute the query.
    errCode = OCIStmtExecute(
        m_context->m_svcHandle,
        m_context->m_stmtHandle,
        m_context->m_errorHandle,
        0,
        0,
        NULL,
        NULL,
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    //Check if server status is set correctly (0- for down, 1- for up)
    ub4 serverStatus = 2;
    errCode = OCIAttrGet(
        (dvoid *)m_context->m_ociServerHandle,
        OCI_HTYPE_SERVER,
        (dvoid *)&serverStatus,
        (ub4 *)0,
        OCI_ATTR_SERVER_STATUS,
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    if (serverStatus == OCI_SERVER_NOT_CONNECTED)
    {
        OCITHROWGEN("OCITimeoutLostConnection");
    }

}