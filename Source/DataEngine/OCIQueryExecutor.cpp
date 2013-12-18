// =================================================================================================
///  @file OCIQueryExecutor.cpp
///
///  Implementation of the class OCIQueryExecutor.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIQueryExecutor.h"

#include "AutoArrayPtr.h"
#include "CriticalSectionLock.h"
#include "DSIEnvironment.h"
#include "DSISimpleRowCountResult.h"
#include "DSIResults.h"
#include "ILogger.h"
#include "IParameterManager.h"
#include "IParameterSet.h"
#include "IParameterSetIter.h"
#include "IParameterSetStatusSet.h"
#include "IParameterSource.h"
#include "OCITimestampBuffer.h"
#include "OCIConnection.h"
#include "OCIContext.h"
#include "OCISimpleResultSet.h"
#include "OCIStatement.h"
#include "SqlTypeMetadataFactory.h"

#include <time.h>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Helpers ========================================================================================
namespace
{
    /// @brief  Copy SqlData to an OCIIOV.
    ///
    /// @param  in_srcBuffer    The source buffer. (NOT OWN).
    /// @param  in_length       The length of the source buffer.
    /// @param  in_target       The OCIIOV to write to.
    void CopyToOCIIOV(const simba_byte* in_srcBuffer, simba_uint32 in_length, OCIIOV& in_target)
    {
        in_target.bfp = new simba_byte[in_length];
        memcpy(in_target.bfp, in_srcBuffer, in_length);
    }

    /// @brief  Convert a 64-bit integer to an OCI Number so that it can be bound.
    ///
    /// @param  in_srcBuffer    The source buffer. (NOT OWN).
    /// @param  in_isSigned     Indicates if the integer pointed to by in_srcBuffer is signed.
    /// @param  in_target       The OCIIOV to write to.
    /// @param  in_context      The context to make OCI calls on. (NOT OWN).
    void Copy64BitIntToOCIIOV(
        const simba_byte* in_srcBuffer, 
        bool in_isSigned, 
        OCIIOV& in_target,
        OCIContext* in_context)
    {
        in_target.bfl = sizeof(OCINumber);
        in_target.bfp = new simba_byte[sizeof(OCINumber)];

        sword errCode = OCINumberFromInt(
            in_context->m_errorHandle,
            in_srcBuffer,
            sizeof(simba_int64),
            in_isSigned ? OCI_NUMBER_SIGNED : OCI_NUMBER_UNSIGNED,
            reinterpret_cast<OCINumber*>(in_target.bfp));
        CHK_OCI_SUCCESS(in_context->m_errorHandle, errCode);
    }

    /// @brief  Convert an OCINumber to a 64-bit integer.
    ///
    /// @param  in_src      The source OCINumber. (NOT OWN).
    /// @param  out_target  The target 64-bit integer. (NOT OWN).
    /// @param  in_isSigned The signedness of the target.
    /// @param  in_context  The context to make OCI calls on. (NOT OWN).
    void CopyOCIOVTo64BitInt(
        OCINumber* in_src, 
        void* out_target, 
        bool in_isSigned,
        OCIContext* in_context)
    {
        sword errCode = OCINumberToInt(
            in_context->m_errorHandle,
            in_src,
            sizeof(simba_int64),
            in_isSigned ? OCI_NUMBER_SIGNED : OCI_NUMBER_UNSIGNED,
            out_target);
        CHK_OCI_SUCCESS(in_context->m_errorHandle, errCode);
    }
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIQueryExecutor::OCIQueryExecutor(
    OCIStatement* in_statement, 
    OCIContext* in_context,
    IResults* in_results, 
    const simba_string& in_query,
    ub4 in_stmtType,
    simba_uint16 in_numParams):
        m_log(in_statement->GetLog()),
        m_statement(in_statement),
        m_context(in_context),
        m_results(in_results),
        m_numParams(in_numParams), 
        m_query(in_query),
        m_indicators(in_numParams, -1),
        m_outParamLengths(in_numParams, 0),
        m_bindings(in_numParams, NULL),
        m_executeMode(OCI_DEFAULT),
        m_stmtType(in_stmtType)
{
    OCIConnection* parentConnection = 
        reinterpret_cast<OCIConnection*> (in_statement->GetParentConnection());

    if (parentConnection->IsAutoCommitEnabled())
    {
        m_executeMode |= OCI_COMMIT_ON_SUCCESS;
    }

    parentConnection->RegisterAutoCommitListener(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIQueryExecutor::~OCIQueryExecutor()
{          
    reinterpret_cast<OCIConnection*> (m_statement->GetParentConnection())->
        UnregisterAutoCommitListener(this);

    CleanupParameters();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CancelExecute()
{
    try
    {
        sword errCode = OCIBreak(m_context->m_svcHandle, m_context->m_errorHandle);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
    }
    catch (...)
    {
        CleanupParameters();
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::ClearCancel()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::PopulateParameters(IParameterManager* in_paramManager)
{
    assert(in_paramManager);

    for (simba_uint32 paramNumber = 1; m_numParams >= paramNumber; ++paramNumber)
    {
        // Populate with a dummy VARCHAR(999) to match the Instant Client behavior.
        IParameterSource* paramSource = in_paramManager->RegisterParameter(paramNumber);
        assert(paramSource);

        paramSource->SetSQLType(SQL_VARCHAR);
        paramSource->SetParameterType(DSI_PARAM_INPUT);
        paramSource->SetEncoding(simba_wstring::GetAppCharEncoding());
        paramSource->SetLength(999);
    }

}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::PushParamData(
    simba_unsigned_native in_paramSet, 
    IParameterSource* in_paramSrc)
{
    CriticalSectionLock lock(m_paramLock);

    // Note: in_paramSet and IParameterSource->GetParameterNumber() are both 1-based indices.
    simba_uint16 zeroBasedParamNumber = in_paramSrc->GetParameterNumber() - 1;
    simba_uint16 index = (in_paramSet-1) * m_numParams + zeroBasedParamNumber;

    // If the index is greater than the size of the data array, this is a new parameter set.
    if (m_pushedDataArray.size() <= index)
    {
        m_pushedDataArray.resize(m_pushedDataArray.size() + m_numParams);
    }

    ParamData paramData;

    const void* data = in_paramSrc->GetInputData(paramData.m_length);

    if (NULL != data)
    {
        paramData.m_data = new simba_byte[paramData.m_length];
        memcpy(paramData.m_data, data, paramData.m_length);
        
        m_pushedDataArray[index].push_back(paramData);
        m_indicators[zeroBasedParamNumber] = 0;
    }
    else
    {
        m_indicators[zeroBasedParamNumber] = -1;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::FinalizePushedParamData()
{
    CriticalSectionLock lock(m_paramLock);

    if (m_paramArray.size() < m_pushedDataArray.size())
    {
        m_paramArray.resize(m_pushedDataArray.size());
    }

    for (simba_uint32 paramPosition = 0; m_pushedDataArray.size() > paramPosition; ++paramPosition)
    {
        std::vector<ParamData>& pushedValues = m_pushedDataArray[paramPosition];
        std::vector<ParamData>::iterator paramValIter;

        // First loop through to see the total length of the parameter.
        for (paramValIter = pushedValues.begin(); pushedValues.end() != paramValIter; ++ paramValIter)
        {
            m_paramArray[paramPosition].bfl += paramValIter->m_length;
        }

        m_paramArray[paramPosition].bfp = new simba_byte[m_paramArray[paramPosition].bfl];

        // Loop through again to copy data.
        simba_uint32 offset = 0;
        if (m_paramArray[paramPosition].bfl)
        {
            for (paramValIter = pushedValues.begin(); 
                 pushedValues.end() != paramValIter; 
                 ++paramValIter)
            {
                simba_byte* destPtr = reinterpret_cast<simba_byte*> 
                    (m_paramArray[paramPosition].bfp) + offset;

                memcpy(
                    destPtr,
                    paramValIter->m_data, 
                    paramValIter->m_length);
                
                offset += paramValIter->m_length;
            }
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::Execute(
    IWarningListener* in_warningListener, 
    IParameterSetIter* in_inputParamSetIter, 
    IParameterSetIter* in_outputParamSetIter,
    IParameterSetStatusSet* in_paramSetStatusSet)
{
    // Reset the result iterator to the first result set.
    // This is to handle the Prepare, Execute, Close Cursor, More Results, Execute code sequence.
    m_results->Reset();

    // Bypass locking, parameter iteration, and any parameter-related checks or operations if 
    // there are no parameters.
    if (!m_numParams)
    {
        // The application can still use multiple parameter sets, even if they don't have
        // parameters in the query. In this case, just call Execute for each parameter set.
        while (in_inputParamSetIter->Next())
        {
            in_paramSetStatusSet->SetStatus(in_inputParamSetIter->GetParameterSetIndex() - 1, DSI_PARAMSET_SUCCESS);
            ExecuteQuery();
        }
    }
    else
    {
        // Get the total number of parameter sets.
        simba_unsigned_native numParamSet = in_inputParamSetIter->GetParameterSetCount();

        CriticalSectionLock lock(m_paramLock);

        IParameterSet* inputParamSet = in_inputParamSetIter->GetParameterSet();
        IParamSourceVector inputParamSources; 

        IParameterSet* outputParamSet = in_outputParamSetIter->GetParameterSet();
        IParamSourceVector outputParamSources;

        m_paramArray.resize(numParamSet * m_numParams);

        // We assume there are the same number of input and output parameter sets.
        while (in_inputParamSetIter->Next())
        {
            in_outputParamSetIter->Next();

            assert(in_inputParamSetIter->GetParameterSetIndex() == in_outputParamSetIter->GetParameterSetIndex());
            simba_unsigned_native zeroBasedParamSetIndex = 
                in_inputParamSetIter->GetParameterSetIndex() - 1;

            inputParamSet->GetParamSources(inputParamSources);
            IParamSourceVector::const_iterator paramSrcItr;
            for (paramSrcItr = inputParamSources.begin(); 
                 paramSrcItr != inputParamSources.end(); 
                 ++paramSrcItr) 
            { 
                IParameterSource* inputSrc = *paramSrcItr;            
                ub4 paramNum = inputSrc->GetParameterNumber() - 1;
                
                if (!inputSrc->IsPushedValue())
                {
                    CopyInputParamToOCIBuffer(inputSrc, zeroBasedParamSetIndex, paramNum);
                }
                    
                BindOCIParameters(
                    inputSrc, 
                    zeroBasedParamSetIndex, 
                    paramNum);          
            }

            outputParamSet->GetParamSources(outputParamSources);
            for (paramSrcItr = outputParamSources.begin(); 
                 paramSrcItr != outputParamSources.end(); 
                 ++paramSrcItr) 
            { 
                IParameterSource* outputSrc = *paramSrcItr;
                ub4 paramNum = outputSrc->GetParameterNumber() - 1;

                // Allocate OCI buffers for output parameters. Note that for Input/Output
                // parameters, this should be skipped because the buffers were already allocated
                // while evaluating the parameter as an input source.
                if (outputSrc->GetParameterType() == DSI_PARAM_OUTPUT)
                {
                    CreateOutputParamOCIBuffer(outputSrc, zeroBasedParamSetIndex, paramNum);                    
                    BindOCIParameters(outputSrc, zeroBasedParamSetIndex, paramNum);
                }
            }
            
            in_paramSetStatusSet->SetStatus(zeroBasedParamSetIndex + 1, DSI_PARAMSET_SUCCESS);
            ExecuteQuery();

            // Copy output parameters.
            for (paramSrcItr = outputParamSources.begin(); 
                paramSrcItr != outputParamSources.end(); 
                ++paramSrcItr) 
            {
                IParameterSource* outputSrc = *paramSrcItr;
                ub4 paramNum = outputSrc->GetParameterNumber() - 1;

                CopyOCIOutputDataToSqlData(outputSrc, zeroBasedParamSetIndex, paramNum);
            }
        }

        // There is one extra Next() call required on OutputParamSetIter to push the last
        // parameter set to the APD.
        in_outputParamSetIter->Next();

        CleanupParameters();
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
IResults* OCIQueryExecutor::GetResults()
{
    assert(!m_results.IsNull());
    return m_results.Get();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint16 OCIQueryExecutor::GetNumParams()
{
    return m_numParams;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::NotifyAutoCommitChanged(bool in_isAutoCommitEnabled)
{
    if (in_isAutoCommitEnabled)
    {
        m_executeMode = OCI_DEFAULT | OCI_COMMIT_ON_SUCCESS;
    }
    else
    {
        m_executeMode = OCI_DEFAULT;
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::ExecuteQuery()
{
    // Logging the query.
    m_log->LogInfo("Simba::OracleOCI", "OCIQueryExecutor", "ExecuteQuery", m_query.c_str());

    switch (m_stmtType)
    {
        case OCI_STMT_SELECT:
        {
            // Execute the query.
            sword err = OCIStmtExecute(
                m_context->m_svcHandle, 
                m_context->m_stmtHandle, 
                m_context->m_errorHandle, 
                0, 
                0, 
                NULL, 
                NULL, 
                m_executeMode);
            CheckStmtExecute(m_context->m_errorHandle, err, m_statement->GetWarningListener());

            // Check number of fetched rows to make sure that the query returns successfully.
            simba_int32 fetched = 0;

            err = OCIAttrGet (
                m_context->m_stmtHandle, 
                OCI_HTYPE_STMT, 
                (void*)&fetched, 
                NULL, 
                OCI_ATTR_ROWS_FETCHED, 
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);


            break;
        }

        case OCI_STMT_BEGIN:
        case OCI_STMT_DECLARE:
        case OCI_STMT_CREATE:
        case OCI_STMT_DROP:
        case OCI_STMT_ALTER:
        case OCI_STMT_CALL:
        {
            // Don't need to set the row count here, since it's already set during Prepare.
            //
            // Also, stored procedures are always row counts. Oracle doesn't really allow for
            // returning result sets -- instead you can have an output CURSOR parameter.
            sword err = OCIStmtExecute(
                m_context->m_svcHandle, 
                m_context->m_stmtHandle, 
                m_context->m_errorHandle, 
                1, 
                0, 
                NULL, 
                NULL, 
                m_executeMode);
            CheckStmtExecute(m_context->m_errorHandle, err, m_statement->GetWarningListener());

            break;
        }

        case OCI_STMT_UPDATE:
        case OCI_STMT_DELETE:
        case OCI_STMT_INSERT:
        {
            sword err = OCIStmtExecute(
                m_context->m_svcHandle, 
                m_context->m_stmtHandle, 
                m_context->m_errorHandle, 
                1, 
                0, 
                NULL, 
                NULL, 
                m_executeMode);
            CheckStmtExecute(m_context->m_errorHandle, err, m_statement->GetWarningListener());

            simba_int32 numAffectedRows = 0;

            // Get affected row count.
            err = OCIAttrGet (
                m_context->m_stmtHandle, 
                OCI_HTYPE_STMT, 
                static_cast<dvoid*>(&numAffectedRows), 
                NULL, 
                OCI_ATTR_ROW_COUNT, 
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

            assert(ROW_COUNT == m_results->GetCurrentResult()->GetResultType());
            reinterpret_cast<DSISimpleRowCountResult*>(m_results->GetCurrentResult())->SetRowCount(
                numAffectedRows);

            break;
        }

        default:
        {
            OCITHROWGEN("OCISQLStmtNotSupported");
        }
    } 
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::BindOCIParameters(
    IParameterSource* in_paramIter, 
    simba_unsigned_native in_paramSetIndex, 
    simba_uint16 in_paramNum, 
    ub4 in_mode)
{
    OCIIOV& element = m_paramArray[in_paramSetIndex * m_numParams + in_paramNum];
    ub2 ociType;

    switch (in_paramIter->GetSqlType())
    {
        case SQL_BIT:
        case SQL_TINYINT:
        case SQL_SMALLINT:
        case SQL_INTEGER:
        {
            ociType = in_paramIter->IsUnsigned() ? SQLT_UIN : SQLT_INT;
            break;
        }

        case SQL_BIGINT:
        {
            ociType = SQLT_VNU;            
            break;
        }

        case SQL_REAL:
        case SQL_FLOAT:
        case SQL_DOUBLE:
        {
            ociType = SQLT_FLT;
            break;
        }

        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
        case SQL_DECIMAL:
        case SQL_NUMERIC:
        case SQL_INTERVAL_YEAR:
        case SQL_INTERVAL_MONTH:
        case SQL_INTERVAL_DAY:
        case SQL_INTERVAL_HOUR:
        case SQL_INTERVAL_MINUTE:
        case SQL_INTERVAL_SECOND:
        case SQL_INTERVAL_YEAR_TO_MONTH:
        case SQL_INTERVAL_DAY_TO_HOUR:
        case SQL_INTERVAL_DAY_TO_MINUTE:
        case SQL_INTERVAL_DAY_TO_SECOND:
        case SQL_INTERVAL_HOUR_TO_MINUTE:
        case SQL_INTERVAL_HOUR_TO_SECOND:
        case SQL_INTERVAL_MINUTE_TO_SECOND:
        {   
            ociType = SQLT_LNG;
            break;
        }

        case SQL_BINARY:
        case SQL_VARBINARY:
        case SQL_LONGVARBINARY:
        {
            ociType = SQLT_LBI;       
            break;
        }

        case SQL_TYPE_DATE:
        case SQL_TYPE_TIME:
        case SQL_TYPE_TIMESTAMP:
        {
            ociType = SQLT_TIMESTAMP;
            break;
        }

        case SQL_UNKNOWN_TYPE:
        default:
        {
            OCITHROWGEN("SqlTypeNotSupported");
                
            break;
        }            
    }          

    sword err = OCIBindByPos(
        m_context->m_stmtHandle, 
        &m_bindings[in_paramNum], 
        m_context->m_errorHandle,
        in_paramNum + 1, 
        element.bfp,
        element.bfl,
        ociType,
        &(m_indicators[in_paramNum]),
        &(m_outParamLengths[in_paramNum]),
        0, 
        0, 
        0,   
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CopyInputParamToOCIBuffer(
    IParameterSource* in_paramSrc, 
    simba_unsigned_native in_paramSetIndex, 
    simba_uint16 in_paramNum)
{    
    OCIIOV& element = m_paramArray[in_paramSetIndex * m_numParams + in_paramNum];
    element.bfp = NULL;
    element.bfl = 0;

    const simba_byte* tempData = 
        reinterpret_cast<const simba_byte*>(in_paramSrc->GetInputData(element.bfl));

    if (NULL != tempData)
    {
        switch (in_paramSrc->GetSqlType())
        {
            case SQL_DECIMAL:
            case SQL_NUMERIC:
            {
                simba_size_t length;
                simba_char* numericStr = 
                    reinterpret_cast<const TDWExactNumericType*>(tempData)->ToCharArray(length);

                AutoArrayPtr<simba_char> numericStrSafe(numericStr, length);

                element.bfl = length;
                element.bfp = new simba_byte[element.bfl];
                memcpy(element.bfp, numericStr, length);
                break;
            }

            case SQL_TYPE_TIME:
            {
                const TDWTime& value = *(reinterpret_cast<const TDWTime*>(tempData));

                TDWTimestamp valAsTimestamp;

                // Get the current date.
                time_t currentTime = time(NULL);
                tm* localTime = localtime(&currentTime);
                valAsTimestamp.Month = localTime->tm_mon + 1;
                valAsTimestamp.Day = localTime->tm_mday;
                valAsTimestamp.Year = localTime->tm_year + 1900;

                // Convert the SQL_TYPE_TIME value to the timestamp.
                valAsTimestamp.Fraction = 0;
                valAsTimestamp.Hour = value.Hour;
                valAsTimestamp.Minute = value.Minute;
                valAsTimestamp.Second = value.Second;

                AutoPtr<OCITimestampBuffer> ociDate(new OCITimestampBuffer(m_context));
                ociDate->ConvertFromTimestamp(valAsTimestamp);

                element.bfl = sizeof(OCIDateTime*);
                element.bfp = new simba_byte[element.bfl];
                memcpy(element.bfp, ociDate->GetBuffer(), element.bfl);

                m_dateTimes.push_back(ociDate.Detach());
                break;
            }

            case SQL_TYPE_DATE:
            {
                const TDWDate& value = *(reinterpret_cast<const TDWDate*>(tempData));

                TDWTimestamp valAsTimestamp;

                valAsTimestamp.Month = value.Month;
                valAsTimestamp.Day = value.Day;
                valAsTimestamp.Year = value.Year;

                // Convert the SQL_TYPE_DATE value to the timestamp.
                valAsTimestamp.Fraction = 0;
                valAsTimestamp.Hour = 0;
                valAsTimestamp.Minute = 0;
                valAsTimestamp.Second = 0;

                AutoPtr<OCITimestampBuffer> ociDate(new OCITimestampBuffer(m_context));
                ociDate->ConvertFromTimestamp(valAsTimestamp);

                element.bfl = sizeof(OCIDateTime*);
                element.bfp = new simba_byte[element.bfl];
                memcpy(element.bfp, ociDate->GetBuffer(), element.bfl);

                m_dateTimes.push_back(ociDate.Detach());
                break;
            }

            case SQL_TYPE_TIMESTAMP:
            {
                AutoPtr<OCITimestampBuffer> ociDate(new OCITimestampBuffer(m_context));
                ociDate->ConvertFromTimestamp(*reinterpret_cast<const TDWTimestamp*>(tempData));

                element.bfl = sizeof(OCIDateTime*);
                element.bfp = new simba_byte[element.bfl];
                memcpy(element.bfp, ociDate->GetBuffer(), element.bfl);

                m_dateTimes.push_back(ociDate.Detach());
                break;
            }

            case SQL_INTERVAL_YEAR:
            case SQL_INTERVAL_MONTH:
            case SQL_INTERVAL_DAY:
            case SQL_INTERVAL_HOUR:
            case SQL_INTERVAL_MINUTE:
            case SQL_INTERVAL_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWSingleFieldInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_YEAR_TO_MONTH:
            {
                simba_string intervalStr(reinterpret_cast<const TDWYearMonthInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_DAY_TO_HOUR:
            {
                simba_string intervalStr(reinterpret_cast<const TDWDayHourInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_DAY_TO_MINUTE:
            {
                simba_string intervalStr(reinterpret_cast<const TDWDayMinuteInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_DAY_TO_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWDaySecondInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_HOUR_TO_MINUTE:
            {
                simba_string intervalStr(reinterpret_cast<const TDWHourMinuteInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_HOUR_TO_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWHourSecondInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }

            case SQL_INTERVAL_MINUTE_TO_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWMinuteSecondInterval*>
                    (tempData)->ToString());

                CopyToOCIIOV(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()),
                    intervalStr.length(),
                    element);

                break;
            }
            
            case SQL_BIGINT:
            {
                // Convert to OCI numeric - 64-bit integers do not have an equivalent
                // type in OCI.
                Copy64BitIntToOCIIOV(
                    tempData, 
                    !in_paramSrc->IsUnsigned(), 
                    element, 
                    m_context);

                break;
            }

            default:
            {
                CopyToOCIIOV(tempData, element.bfl, element);
            }
        }

        m_indicators[in_paramNum] = 0;
        m_outParamLengths[in_paramNum] = element.bfl;
    }
    else
    {
        m_indicators[in_paramNum] = -1;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CreateOutputParamOCIBuffer(
    IParameterSource* in_paramSrc, 
    simba_unsigned_native in_paramSetIndex, 
    simba_uint16 in_paramNum)
{
    OCIIOV& element = m_paramArray[in_paramSetIndex * m_numParams + in_paramNum];
    element.bfp = NULL;
    element.bfl = 0;

    switch (in_paramSrc->GetSqlType())
    {
        case SQL_DECIMAL:
        case SQL_NUMERIC:
        case SQL_INTERVAL_YEAR:
        case SQL_INTERVAL_MONTH:
        case SQL_INTERVAL_DAY:
        case SQL_INTERVAL_HOUR:
        case SQL_INTERVAL_MINUTE:
        case SQL_INTERVAL_SECOND:
        case SQL_INTERVAL_YEAR_TO_MONTH:
        case SQL_INTERVAL_DAY_TO_HOUR:
        case SQL_INTERVAL_DAY_TO_MINUTE:
        case SQL_INTERVAL_DAY_TO_SECOND:
        case SQL_INTERVAL_HOUR_TO_MINUTE:
        case SQL_INTERVAL_HOUR_TO_SECOND:
        case SQL_INTERVAL_MINUTE_TO_SECOND:
        {
            // These fixed-length types are bound as strings. Allocate an arbitrarily large buffer.
            element.bfl = 256;
            element.bfp = new simba_byte[256];
            break;
        }

        case SQL_TYPE_DATE:
        case SQL_TYPE_TIME:
        case SQL_TYPE_TIMESTAMP:
        {
            // These types are bound as OCIDateTime*.
            AutoPtr<OCITimestampBuffer> ociDate(new OCITimestampBuffer(m_context));

            element.bfl = sizeof(OCIDateTime*);
            element.bfp = new simba_byte[element.bfl];
            memcpy(element.bfp, ociDate->GetBuffer(), element.bfl);

            m_dateTimes.push_back(ociDate.Detach());
            break;
        }

        case SQL_BIGINT:
        {
            // This type is bound as an OCINumber.
            element.bfl = sizeof(OCINumber);
            element.bfp = new simba_byte[sizeof(OCINumber)];
            break;
        }

        default:
        {
            // All other types have the same as OCI data type as SQL type.
            SqlData* destData = in_paramSrc->GetSqlDataForOutput();

            if (destData->GetMetadata()->IsCharacterOrBinaryType())
            {
                // The length needs to be set to what was used for the column size in
                // SQLBindParameter.
                destData->SetLength(destData->GetMetadata()->GetLengthOrIntervalPrecision());
            }
            element.bfl = destData->GetLength();
            element.bfp = new simba_byte[element.bfl];
        }
    }

}
    
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CopyOCIOutputDataToSqlData(
    IParameterSource* in_paramSrc, 
    simba_unsigned_native in_paramSetIndex, 
    simba_uint16 in_paramNum)
{
    SqlData* outputData = in_paramSrc->GetSqlDataForOutput();
    simba_char* paramData = reinterpret_cast<simba_char*>(
        m_paramArray[in_paramSetIndex * m_numParams + in_paramNum].bfp);

    if (-1 == m_indicators[in_paramNum])
    {
        outputData->SetNull(true);
    }
    else
    {
        outputData->SetNull(false);

        switch (outputData->GetMetadata()->GetSqlType())
        {
            case SQL_DECIMAL:
            case SQL_NUMERIC:
            {
                reinterpret_cast<TDWExactNumericType*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));
             
                break;
            }

            case SQL_INTERVAL_YEAR:
            case SQL_INTERVAL_MONTH:
            case SQL_INTERVAL_DAY:
            case SQL_INTERVAL_HOUR:
            case SQL_INTERVAL_MINUTE:
            case SQL_INTERVAL_SECOND:
            {
                reinterpret_cast<TDWSingleFieldInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_YEAR_TO_MONTH:
            {
                reinterpret_cast<TDWYearMonthInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_DAY_TO_HOUR:
            {
                reinterpret_cast<TDWDayHourInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_DAY_TO_MINUTE:
            {
                reinterpret_cast<TDWDayMinuteInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_DAY_TO_SECOND:
            {
                reinterpret_cast<TDWDaySecondInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_HOUR_TO_MINUTE:
            {
                reinterpret_cast<TDWHourMinuteInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_HOUR_TO_SECOND:
            {
                reinterpret_cast<TDWHourSecondInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_INTERVAL_MINUTE_TO_SECOND:
            {
                reinterpret_cast<TDWMinuteSecondInterval*>(outputData->GetBuffer())->
                    Set(reinterpret_cast<simba_char*>(paramData));

                break;
            }

            case SQL_TYPE_DATE:
            {
                TDWTimestamp ts;
                OCITimestampBuffer::ConvertToTimestamp(
                    m_context,
                    *reinterpret_cast<OCIDateTime**>(paramData),
                    &ts);

                TDWDate& date = *reinterpret_cast<TDWDate*>(outputData->GetBuffer());
                date.Day = ts.Day;
                date.Year = ts.Year;
                date.Month = ts.Month;

                break;
            }

            case SQL_TYPE_TIME:
            {
                TDWTimestamp ts;
                OCITimestampBuffer::ConvertToTimestamp(
                    m_context,
                    *reinterpret_cast<OCIDateTime**>(paramData),
                    &ts);

                TDWTime& time = *reinterpret_cast<TDWTime*>(outputData->GetBuffer());
                time.Hour = ts.Hour;
                time.Minute = ts.Minute;
                time.Second = ts.Second;

                break;
            }

            case SQL_TYPE_TIMESTAMP:
            {
                OCITimestampBuffer::ConvertToTimestamp(
                    m_context,
                    *reinterpret_cast<OCIDateTime**>(paramData),
                    reinterpret_cast<TDWTimestamp*>(outputData->GetBuffer()));

                break;
            }

            case SQL_BIGINT:
            {
                CopyOCIOVTo64BitInt(
                    reinterpret_cast<OCINumber*>(paramData), 
                    outputData->GetBuffer(),
                    !outputData->GetMetadata()->IsUnsigned(),
                    m_context);
            }

            // No conversion between OCI and SqlData required for remaining types.
            default:
            {
                if (outputData->GetMetadata()->IsCharacterOrBinaryType())
                {
                    outputData->SetLength(m_outParamLengths[in_paramNum]);
                }

                memcpy(
                    outputData->GetBuffer(), 
                    paramData,
                    outputData->GetLength());
            }
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CleanupParameters()
{
    CriticalSectionLock lock(m_paramLock);

    for (std::vector<OCIIOV>::iterator iter = m_paramArray.begin();
         m_paramArray.end() != iter; 
         ++iter)
    {
        delete[] static_cast<simba_byte*> (iter->bfp);
    }

    m_paramArray.clear();
    m_dateTimes.DeleteClear();

    for (std::vector<std::vector<ParamData> >::iterator it = m_pushedDataArray.begin();
         m_pushedDataArray.end() != it;
         ++it)
    {
        for (std::vector<ParamData>::iterator pushedIt = it->begin();
             it->end() != pushedIt;
             ++pushedIt)
        {
            delete[] pushedIt->m_data;
        }
    }
    m_pushedDataArray.clear();
}
