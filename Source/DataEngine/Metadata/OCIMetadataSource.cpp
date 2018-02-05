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
    ILogger* in_logger) :
        DSIMetadataSource(in_restrictions),
        m_context(in_context),
        m_wStringCvt(Platform::GetPlatform()->GetWStringConverter())
{
    assert(in_context);
    m_stmtRelErrlog = in_logger;
    const AttributeData* dsiWideEncodingAttr = DSIDriverSingleton::GetDSIDriver()->GetProperty(
        DSI_DRIVER_WIDE_STRING_DATA_ENCODING);

    m_targetEncoding = static_cast<EncodingType>(dsiWideEncodingAttr->GetInt16Value());
    m_targetCodeUnitSize = EncodingInfo::GetNumBytesInCodeUnit(m_targetEncoding);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIMetadataSource::~OCIMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIMetadataSource::CloseCursor()
{
    ; // TODO: Implement.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIMetadataSource::Move(DSIDirection in_direction, simba_signed_native in_offset)
{
    UNUSED(in_offset);
    assert(DSI_DIR_NEXT == in_direction);

    // Fetch the next row.
    sword errCode = OCIStmtFetch2(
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
void OCIMetadataSource::ExecDirectQuery()
{
    // At this point, m_query should have been initialized already.
    assert(m_query.GetLength() > 0);
    sword errCode;
    simba_string query(m_query.GetAsPlatformString());
     if (m_context->m_stmtHandle != NULL)
    {// should usually never reach here. 
        errCode = OCIStmtRelease(m_context->m_stmtHandle, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
        if (0 != errCode)
        {
            m_stmtRelErrlog->LogError(
                LOG_NAMESPACE,
                "OCIStatement",
                "~OCIStatement",
                ErrorException(DIAG_GENERAL_ERROR, ORACLEOCI_ERROR, L"OCIMemMgmtErr"));
        }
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

    // Execute the query.
    errCode = OCIStmtExecute(
        m_context->m_svcHandle, 
        m_context->m_stmtHandle, 
        m_context->m_errorHandle, 
        0, 
        0, 
        0, 
        0, 
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
}
