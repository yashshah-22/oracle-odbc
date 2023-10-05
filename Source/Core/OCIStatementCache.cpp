// =================================================================================================
///  @file OCIStatementCache.cpp
///
///  OracleOCI Driver OCIStatementCache implementation.
///
///  Copyright (C) 2008-2018 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIStatementCache.h"
#include "OCIConnection.h"
#include "OCIDataEngine.h"
#include "OCIEnvironment.h"
#include "OracleOCI.h"
#include "MurmurHashUtility.h"
#include "ILogger.h"
#include "NumberConverter.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::DriverSupport;
using namespace Simba::Support;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatementCache::OCIStatementCache(ILogger* in_log, simba_uint32 in_seed) :
    m_log(in_log),
    m_seed(in_seed)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIStatementCache", "OCIStatement");
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatementCache::~OCIStatementCache()
{
    // do nothing
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStatementCache::CacheLookupPrepare(OCIContext* io_context, const simba_string& in_parsedQuery)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIStatementCache", "CacheCheckLookUp");
    sword errCode;

    if (in_parsedQuery.empty())
    {
        throw ErrorException(
            DIAG_INVALID_STR_OR_BUFFER_LENGTH,
            ORACLEOCI_ERROR,
            L"OCIInvalidStrOrBuffLen"
        );
    }
    simba_string logString = in_parsedQuery.c_str();

    io_context->m_stmtTag = Hash((unsigned char*)in_parsedQuery.c_str(), in_parsedQuery.length());

    if (io_context->m_stmtHandle != NULL)
    {// check if any m_stmtHandle existis
        errCode = OCIStmtRelease(io_context->m_stmtHandle, io_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
        CHK_OCI_SUCCESS(io_context->m_errorHandle, errCode);
        io_context->m_stmtHandle = NULL;
    }
    // [ORCL-850] : Replacing Null with Nullptr for Sonar fix
    errCode = OCIStmtPrepare2(
        io_context->m_svcHandle,
        &io_context->m_stmtHandle,
        io_context->m_errorHandle,
        nullptr,
        0,
        reinterpret_cast<const text*>(io_context->m_stmtTag.c_str()),
        static_cast<sb4>(io_context->m_stmtTag.length()),
        OCI_NTV_SYNTAX,
        OCI_PREP2_CACHE_SEARCHONLY);

    if (io_context->m_stmtHandle == NULL)
    {
        errCode = OCIStmtPrepare2(
            io_context->m_svcHandle,
            &io_context->m_stmtHandle,
            io_context->m_errorHandle,
            reinterpret_cast<const text*>(in_parsedQuery.c_str()),
            static_cast<ub4>(in_parsedQuery.length()),
            NULL,
            0,
            OCI_NTV_SYNTAX,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(io_context->m_errorHandle, errCode);

        logString.append(" is not in cache");

        TRACE_LOG(
            m_log,
            "Simba::ODBC",
            "StatementState",
            "InternalPrepare",
            "Preparing query: %s",
            logString.c_str());
    }
    else
    {// only go here to log cache hit

        logString.append("is in cache");
        TRACE_LOG(
            m_log,
            "Simba::ODBC",
            "StatementState",
            "InternalPrepare",
            "Preparing query: %s",
            logString.c_str());
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStatementCache::CacheUpdate(OCIContext* in_context)
{
    ENTRANCE_LOG(m_log, LOG_NAMESPACE, "OCIStatementCache", "CacheRef");
    sword errCode;
    // push statement into oci cache and realease 
    if (in_context->m_stmtHandle != NULL) {
        errCode = OCIStmtRelease(in_context->m_stmtHandle,
            in_context->m_errorHandle,
            reinterpret_cast<const text*>(in_context->m_stmtTag.c_str()),
            static_cast<sb4>(in_context->m_stmtTag.length()),
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(in_context->m_errorHandle, errCode);
        in_context->m_stmtHandle = NULL;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_string OCIStatementCache::Hash(const simba_byte* in_buffer, simba_uint32 in_length)
{
    return NumberConverter::ConvertToString(MurmurHashUtility::Hash(in_buffer, in_length, 0));
}

////////////////////////////////////////////////////////////////////////////////////////////////////