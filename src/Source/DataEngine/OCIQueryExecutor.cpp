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
#include "SqlDataTypeUtilities.h"

#include <time.h>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Helpers ========================================================================================
namespace
{
    // Maps standard SQL type to OCI SQL type.
    typedef std::map<simba_int16, ub2> OdbcSqlTypeToOciSqlTypeMap;

    // @brief Creates the map for mapping standard SQL type to OCI SQL type.
    //
    // @return The map that maps standard SQL type to OCI SQL type.
    static inline OdbcSqlTypeToOciSqlTypeMap CreateOdbcSqlTypeToOciSqlTypeMap()
    {
        OdbcSqlTypeToOciSqlTypeMap theMap;
        theMap[SQL_BIGINT] = SQLT_VNU;

        theMap[SQL_REAL] = SQLT_FLT;
        theMap[SQL_FLOAT] = SQLT_FLT;
        theMap[SQL_DOUBLE] = SQLT_BDOUBLE;

        theMap[SQL_CHAR] = SQLT_LNG;
        theMap[SQL_VARCHAR] = SQLT_LNG;
        theMap[SQL_LONGVARCHAR] = SQLT_LNG;
        theMap[SQL_WCHAR] = SQLT_LNG;
        theMap[SQL_WVARCHAR] = SQLT_LNG;
        theMap[SQL_WLONGVARCHAR] = SQLT_LNG;
        theMap[SQL_DECIMAL] = SQLT_LNG;
        theMap[SQL_NUMERIC] = SQLT_LNG;
        theMap[SQL_INTERVAL_YEAR] = SQLT_LNG;
        theMap[SQL_INTERVAL_MONTH] = SQLT_LNG;
        theMap[SQL_INTERVAL_DAY] = SQLT_LNG;
        theMap[SQL_INTERVAL_HOUR] = SQLT_LNG;
        theMap[SQL_INTERVAL_MINUTE] = SQLT_LNG;
        theMap[SQL_INTERVAL_YEAR_TO_MONTH] = SQLT_LNG;
        theMap[SQL_INTERVAL_DAY_TO_HOUR] = SQLT_LNG;
        theMap[SQL_INTERVAL_DAY_TO_MINUTE] = SQLT_LNG;
        theMap[SQL_INTERVAL_DAY_TO_SECOND] = SQLT_LNG;
        theMap[SQL_INTERVAL_HOUR_TO_MINUTE] = SQLT_LNG;
        theMap[SQL_INTERVAL_HOUR_TO_SECOND] = SQLT_LNG;
        theMap[SQL_INTERVAL_MINUTE_TO_SECOND] = SQLT_LNG;

        theMap[SQL_BINARY] = SQLT_LBI;
        theMap[SQL_VARBINARY] = SQLT_LBI;
        theMap[SQL_LONGVARBINARY] = SQLT_LBI;
    
        theMap[SQL_TYPE_DATE] = SQLT_TIMESTAMP;
        theMap[SQL_TYPE_TIME] = SQLT_TIMESTAMP;
        theMap[SQL_TYPE_TIMESTAMP] = SQLT_TIMESTAMP;

        return theMap;
    }

    // The map that maps standard SQL type to OCI SQL type.
    static const OdbcSqlTypeToOciSqlTypeMap ODBC_TO_OCI_SQL_TYPE_MAP = 
        CreateOdbcSqlTypeToOciSqlTypeMap();
    // The end of the map that maps standard SQL type to OCI SQL type.
    static const OdbcSqlTypeToOciSqlTypeMap::const_iterator ODBC_TO_OCI_SQL_TYPE_MAP_END = 
        ODBC_TO_OCI_SQL_TYPE_MAP.end();

    // @brief Gets the corresponding OCI SQL type for the parameter.
    //
    // @param in_paramSrc                   The param source.
    //
    // @return The OCI SQL type.
    static inline ub2 GetOciSqlType(IParameterSource& in_paramSrc)
    {
        const simba_int16 sqlType = in_paramSrc.GetSqlType();

        const OdbcSqlTypeToOciSqlTypeMap::const_iterator ociSqlType = 
            ODBC_TO_OCI_SQL_TYPE_MAP.find(sqlType);
        if (ODBC_TO_OCI_SQL_TYPE_MAP_END != ociSqlType)
        {
            return ociSqlType->second;
        }

        if ((SQL_BIT == sqlType) || 
            (SQL_TINYINT == sqlType) || 
            (SQL_SMALLINT == sqlType) || 
            (SQL_INTEGER == sqlType))
        {
            return in_paramSrc.IsUnsigned() ? SQLT_UIN : SQLT_INT;
        }
    
        OCITHROWGEN("SqlTypeNotSupported");
    }

    // Converts a one based index to a zero based index.
    #define TO_ONE_BASED_IDX(in_zeroBasedIdx) (in_zeroBasedIdx + 1)

    // Converts a zero based index to one based index.
    #define TO_ZERO_BASED_IDX(in_oneBasedIdx) (in_oneBasedIdx - 1)
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIQueryExecutor::OCIQueryExecutor(
    OCIStatement* in_statement, 
    OCIContext* in_context,
    IResults* in_results, 
    const simba_string& in_query,
    ub4 in_stmtType,
    simba_uint16 in_numParams,
    std::map<simba_uint16,simba_uint16>& in_paramColumnMap,
    AutoPtr<DSIResultSetColumns>& in_insertTableColumns,
    bool in_useDynamicBindBuffer):
        m_log(in_statement->GetLog()),
        m_statement(in_statement),
        m_context(in_context),
        m_results(in_results),
        m_numParams(in_numParams), 
        m_query(in_query),
        m_bindings(in_numParams, NULL),
        m_executeMode(OCI_DEFAULT),
        m_stmtType(in_stmtType),
        m_paramColumnMap(in_paramColumnMap),
        m_insertTableColumns(in_insertTableColumns),
        m_useDynamicBindBuffer(in_useDynamicBindBuffer)
{
    OCIConnection* parentConnection = 
        reinterpret_cast<OCIConnection*> (in_statement->GetParentConnection());

    if (parentConnection->IsAutoCommitEnabled())
    {
        m_executeMode |= OCI_COMMIT_ON_SUCCESS;
    }

    parentConnection->RegisterAutoCommitListener(this);

    m_paramSets.resize(in_numParams);
    m_pushedParamSets.m_paramArrays.resize(in_numParams);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIQueryExecutor::~OCIQueryExecutor()
{
    reinterpret_cast<OCIConnection*> (m_statement->GetParentConnection())->
        UnregisterAutoCommitListener(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CancelExecute()
{
    // Do nothing.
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
        // FIXME: Instant client version 11.2.3.0 appears to return the right metadata for
        // SQLDescribeParam. See if there is a way to retrieve param metadata from OCI. 
        IParameterSource* paramSource = in_paramManager->RegisterParameter(paramNumber);
        assert(paramSource);

        std::map<simba_uint16, simba_uint16>::const_iterator itr;

        if (!m_paramColumnMap.empty() && ((itr = m_paramColumnMap.find(paramNumber)) != m_paramColumnMap.end()) 
            && (itr->second < m_insertTableColumns->GetColumnCount()))
        {
            IColumn* column = m_insertTableColumns->GetColumn(itr->second);
            AutoPtr<SqlTypeMetadata> typeMeta;
            simba_size_t length = typeMeta->GetLength();

            //SqlTypeMetadata* metadata = column->GetMetadata();
            paramSource->SetSQLType(typeMeta->GetSqlType());
            /*paramSource->SetSQLType(metadata->GetSqlType());*/
            paramSource->SetParameterType(DSI_PARAM_INPUT);
            paramSource->SetEncoding(typeMeta->GetEncoding());
            if (typeMeta->IsIntervalType())
            {
                paramSource->SetIntervalPrecision(typeMeta->GetLength());
            }
            else
            {
                /*paramSource->SetLength(column->GetColumnSize());*/
                paramSource->SetLength(length);
            }
            paramSource->SetPrecision(typeMeta->GetPrecision());
            paramSource->SetScale(typeMeta->GetScale());
            paramSource->SetUnsigned(typeMeta->IsUnsigned());
            paramSource->SetNullable(column->IsNullable());
            paramSource->SetUnnamed(column->IsUnnamed());
        }
        else
        {
            paramSource->SetSQLType(SQL_VARCHAR);
            paramSource->SetParameterType(DSI_PARAM_INPUT);
            paramSource->SetEncoding(simba_wstring::GetAppCharEncoding());
            paramSource->SetLength(999);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::PushParamData(
    simba_unsigned_native in_paramSet, 
    IParameterSource* in_paramSrc)
{
    CriticalSectionLock lock(m_paramLock);

    // Note: in_paramSet and IParameterSource->GetParameterNumber() are both 1-based indices.
    simba_uint16 zeroBasedParamNumber = TO_ZERO_BASED_IDX(in_paramSrc->GetParameterNumber());
    simba_unsigned_native zeroBaseParamSetIdx = TO_ZERO_BASED_IDX(in_paramSet);

    m_pushedParamSets.m_numParamSets = simba_max(m_pushedParamSets.m_numParamSets, in_paramSet);
    if (m_pushedParamSets.m_paramArrays.empty())
    {
        m_pushedParamSets.m_paramArrays.resize(m_numParams);
    }
    OCIPushedParamArray*& pushedParamArray = m_pushedParamSets.m_paramArrays[zeroBasedParamNumber];

    if (NULL == pushedParamArray)
    {
        pushedParamArray = new OCIPushedParamArray(
            GetOciSqlType(*in_paramSrc), 
            in_paramSrc->GetSqlType(),
            in_paramSrc->IsUnsigned());
    }

    simba_uint32 paramDataLen = 0;
    const void* data = in_paramSrc->GetInputData(paramDataLen);

    // Create a new OCIPushedParamValue if we move on to a new parameter set.
    OCIPushedParamValue* paramValue = NULL;
    if (pushedParamArray->m_paramValues.size() < in_paramSet)
    {
        paramValue = new OCIPushedParamValue(NULL == data);
        pushedParamArray->m_paramValues.push_back(paramValue);
    }
    else
    {
        paramValue = pushedParamArray->m_paramValues[zeroBaseParamSetIdx];
    }

    // If not NULL data then copy the piece of pushed param data into the buffer.
    if (NULL != data)
    {
        AutoPtr<OCIPushedParamValuePiece> paramValuePiece(new OCIPushedParamValuePiece());
        paramValuePiece->m_data = new simba_byte[paramDataLen];
        memcpy(paramValuePiece->m_data, data, paramDataLen);
        paramValuePiece->m_length = paramDataLen;
        paramValue->m_totalLen += paramDataLen;
        pushedParamArray->m_maxLen = simba_max(paramValue->m_totalLen, pushedParamArray->m_maxLen);
        paramValue->m_paramValuePieces.push_back(paramValuePiece.Detach());
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::FinalizePushedParamData()
{
    CriticalSectionLock lock(m_paramLock);
    simba_uint16 currZeroBasedParamNum = 0;

    // Iterate through the parameter array for each pushed parameters.
    for (AutoVector<OCIPushedParamArray>::iterator pushedParamArrayIter = 
            m_pushedParamSets.m_paramArrays.begin();
        m_pushedParamSets.m_paramArrays.end() != pushedParamArrayIter;
        ++pushedParamArrayIter, ++currZeroBasedParamNum)
    {
        // Only pushed parameters have non-NULL OCIPushedParamArray.
        if (NULL != *pushedParamArrayIter)
        {
            // Start copying pushed parameter data into the parameter array buffer that can be
            // bound with OCI.
            OCIParamArray*& paramArray = m_paramSets[currZeroBasedParamNum];
            if (NULL == paramArray)
            {
                paramArray = new OCIParamArray(
                    (*pushedParamArrayIter)->m_ociSqlType, 
                    m_pushedParamSets.m_numParamSets, 
                    (*pushedParamArrayIter)->m_maxLen,
                    false);
            }
            else
            {
                paramArray->Reset(m_pushedParamSets.m_numParamSets, (*pushedParamArrayIter)->m_maxLen, false);
            }
            
            // CheckOciSqlTypeMismatch() fuction is called to check if there is Mismatch in the
            // OCI SQL Type with the bound OCI SQL Type
            if (paramArray->CheckOciSqlTypeMismatch((*pushedParamArrayIter)->m_ociSqlType))
            {
                paramArray->SetOciSqlType((*pushedParamArrayIter)->m_ociSqlType);
            }

            // Go through each pushed parameter values for the current parameter and copy them into
            // the parameter array buffer while stitching the pieces of pushed parameter values back
            // together. 
            simba_unsigned_native zeroBasedParamSetIdx = 0;
            for (AutoVector<OCIPushedParamValue>::iterator pushedParamValIter = 
                    (*pushedParamArrayIter)->m_paramValues.begin();
                (*pushedParamArrayIter)->m_paramValues.end() != pushedParamValIter;
                ++pushedParamValIter, ++zeroBasedParamSetIdx)
            {
                if ((*pushedParamValIter)->m_isNull || 
                    (1 == (*pushedParamValIter)->m_paramValuePieces.size()))
                {
                    // If the pushed parameter value is NULL or if there is only one piece of the
                    // pushed parameter value then we can reuse the same logic for copying 
                    // non-pushed parameter value into the parameter array buffer to copy the pushed
                    // parameter value into the parameter array buffer.
                    const simba_byte* data = NULL;
                    simba_uint32 dataLen = 0;

                    if (!(*pushedParamValIter)->m_isNull)
                    {
                        data = (*pushedParamValIter)->m_paramValuePieces[0]->m_data;
                        dataLen = (*pushedParamValIter)->m_paramValuePieces[0]->m_length;
                    }

                    CopyInputParamToParamArrayBuffer(
                        (*pushedParamArrayIter)->m_sqlType, 
                        zeroBasedParamSetIdx, 
                        currZeroBasedParamNum, 
                        data, 
                        dataLen, 
                        *paramArray, 
                        (*pushedParamArrayIter)->m_isUnsigned,
                        0);
                }
                else
                {
                    // The only case where a pushed parameter value comes in more than one piece is
                    // when the data is of character or binary type, in which case no data
                    // is required an we only need to stitch the pieces together.
                    simba_byte* targetBuff = paramArray->GetValueBuff(zeroBasedParamSetIdx);
                    for (AutoVector<OCIPushedParamValuePiece>::iterator pushedParamValPieceIter = 
                            (*pushedParamValIter)->m_paramValuePieces.begin();
                        (*pushedParamValIter)->m_paramValuePieces.end() != pushedParamValPieceIter;
                        ++pushedParamValPieceIter)
                    {
                        memcpy(
                            targetBuff, 
                            (*pushedParamValPieceIter)->m_data, 
                            (*pushedParamValPieceIter)->m_length);
                        targetBuff += (*pushedParamValPieceIter)->m_length;
                    }

                    paramArray->SetValueLen(
                        zeroBasedParamSetIdx, 
                        (*pushedParamValIter)->m_totalLen);

                    paramArray->SetNotNull(zeroBasedParamSetIdx);
                }
            }
        }
    }
    // Now that all the pushed parameter values have been copied into the parameter array buffer we
    // can delete the old buffers.s
    m_pushedParamSets.m_paramArrays.DeleteClear();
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

    // Get the total number of parameter sets.
    simba_unsigned_native numParamSets = (in_inputParamSetIter) ?
        in_inputParamSetIter->GetParameterSetCount() :
        0u;

    // Bypass locking, parameter iteration, and any parameter-related checks or operations if 
    // there are no parameters.
    if (!m_numParams)
    {
        if (!in_inputParamSetIter)
        {
            ExecuteQuery(0);
        }
        else
        {
            // The application can still use multiple parameter sets, even if they don't have
            // parameters in the query. In this case, just call Execute for each parameter set.
            while (in_inputParamSetIter->Next())
            {
                in_paramSetStatusSet->SetStatus(
                    (in_inputParamSetIter->GetParameterSetIndex()),
                    DSI_PARAMSET_SUCCESS);
                ExecuteQuery(numParamSets);
            }
        }
    }
    else
    {
        CriticalSectionLock lock(m_paramLock);

        IParameterSet* inputParamSet = in_inputParamSetIter->GetParameterSet();
        IParamSourceVector inputParamSources; 

        IParameterSet* outputParamSet = in_outputParamSetIter->GetParameterSet();
        IParamSourceVector outputParamSources;
        bool hasOutputParam = false;

        // We assume there are the same number of input and output parameter sets.
        while (in_inputParamSetIter->Next())
        {
            in_outputParamSetIter->Next();

            assert(in_inputParamSetIter->GetParameterSetIndex() == 
                in_outputParamSetIter->GetParameterSetIndex());
            simba_unsigned_native zeroBasedParamSetIndex = 
                TO_ZERO_BASED_IDX(in_inputParamSetIter->GetParameterSetIndex());

            inputParamSet->GetParamSources(inputParamSources);
            IParamSourceVector::const_iterator paramSrcItr;
            for (paramSrcItr = inputParamSources.begin(); 
                 paramSrcItr != inputParamSources.end(); 
                 ++paramSrcItr) 
            {
                IParameterSource* inputSrc = *paramSrcItr;            
                simba_uint16 zeroBasedParamNum = TO_ZERO_BASED_IDX(inputSrc->GetParameterNumber());
                if (!inputSrc->IsPushedValue())
                {
                    simba_uint32 dataLen = 0;
                    const simba_byte* data = reinterpret_cast<const simba_byte*>(
                        inputSrc->GetInputData(dataLen));
                    SqlData* srcData = &inputSrc->GetInputSqlData();

                    if (0 == zeroBasedParamSetIndex)
                    {
                        // Only need to setup the parameter array buffer once, the rest of the
                        // parameter sets use the same buffer.
                        SetupParamArray(*inputSrc, numParamSets, zeroBasedParamNum, dataLen, m_useDynamicBindBuffer);
                    }

                    if (m_paramSets[zeroBasedParamNum]->IsCharBinary() && m_useDynamicBindBuffer)
                    {
                        m_paramSets[zeroBasedParamNum]->InsertCharBinaryValue(
                            data,
                            dataLen,
                            zeroBasedParamSetIndex
                        );
                    }
                    else
                    {
                        CopyInputParamToParamArrayBuffer(
                            inputSrc->GetSqlType(),
                            zeroBasedParamSetIndex,
                            numParamSets,
                            data,
                            dataLen,
                            *m_paramSets[zeroBasedParamNum],
                            inputSrc->IsUnsigned(),
                            srcData->GetMetadata()->GetPrecision());
                    }
                }
            }

            outputParamSet->GetParamSources(outputParamSources);
            for (paramSrcItr = outputParamSources.begin(); 
                 paramSrcItr != outputParamSources.end(); 
                 ++paramSrcItr) 
            { 
                IParameterSource* outputSrc = *paramSrcItr;
                simba_uint16 zeroBasedParamNum = TO_ZERO_BASED_IDX(outputSrc->GetParameterNumber());

                // Allocate OCI buffers for output parameters. Note that for Input/Output
                // parameters, this should be skipped because the buffers were already allocated
                // while evaluating the parameter as an input source.
                if (outputSrc->GetParameterType() == DSI_PARAM_OUTPUT)
                {
                    hasOutputParam = true;

                    if (0 == zeroBasedParamSetIndex)
                    {
                        // Output buffer cannot be set dynamically.
                        SetupParamArray(*outputSrc, numParamSets, zeroBasedParamNum, 0, false);
                    }

                    SqlData* destData = &outputSrc->GetSqlDataForOutput();
                    if (destData->GetMetadata()->IsCharacterOrBinaryType())
                    {
                        // The length needs to be set to what was used for the column size in
                        // SQLBindParameter.
                        destData->SetLength(destData->GetMetadata()->GetLength());
                    }
                }
                else if ((0 == zeroBasedParamSetIndex) && 
                         (outputSrc->GetParameterType() == DSI_PARAM_INPUT_OUTPUT))
                {
                    hasOutputParam = true;
                }
            }
            
            if (hasOutputParam)
            {
                // If there is an output parameter then fall back to the behavior where we do one
                // query execution per parameter set from the driver side. The reason for this is
                // because we can only iterate over the output parameter sources once but in order
                // to bind and retrieve data using an array of parameter buffers we need to be able
                // to iterate over the output parameter twice: once for allocating buffers and bind
                // to OCI and once to copy the arrays of output parameter values to the output
                // parameter sources.
                for (simba_uint16 i = 0; m_numParams > i; ++i)
                {
                    BindOneParamSet(i, zeroBasedParamSetIndex);

                    in_paramSetStatusSet->SetStatus(
                        TO_ONE_BASED_IDX(zeroBasedParamSetIndex),
                        DSI_PARAMSET_SUCCESS);
                }

                ExecuteQuery(1);

                // Copy output parameters.
                for (paramSrcItr = outputParamSources.begin(); 
                     paramSrcItr != outputParamSources.end(); 
                     ++paramSrcItr) 
                {
                    IParameterSource* outputSrc = *paramSrcItr;
                    ub4 zeroBasedParamNum = TO_ZERO_BASED_IDX(outputSrc->GetParameterNumber());

                    CopyOCIOutputDataToSqlData(
                        outputSrc, 
                        zeroBasedParamSetIndex, 
                        zeroBasedParamNum);
                }
            }
        }

        // Insert char/binary param values in m_paramSets
        for (int paramsetIndex = 0; paramsetIndex < m_paramSets.size(); paramsetIndex++)
        {
            if (m_paramSets[paramsetIndex]->IsCharBinary() && m_useDynamicBindBuffer)
            {
                m_paramSets[paramsetIndex]->InitValueBuffOffsets();

                std::vector< std::vector<simba_byte> > charBinaryData =  m_paramSets[paramsetIndex]->GetCharBinaryDataBuffer();
                for (int charBinaryDataIndex = 0; charBinaryDataIndex < charBinaryData.size(); charBinaryDataIndex++)
                {
                    CopyInputParamToParamArrayBuffer(
                        SQL_CHAR,                                   // Any char/binary type will do
                        charBinaryDataIndex,
                        numParamSets,
                        charBinaryData[charBinaryDataIndex].data(),
                        charBinaryData[charBinaryDataIndex].size(),
                        *m_paramSets[paramsetIndex],
                        0,                                          // Not applicable
                        0);                                         // Not applicable
                }
            }
        }

        if (hasOutputParam)
        {
            // There is one extra Next() call required on OutputParamSetIter to push the last
            // parameter set to the APD.
            in_outputParamSetIter->Next();
        }
        else
        {
            // If there is no output parameters on the other hand then we can bind the entire array
            // of parameter values for each parameter to OCI and only need to make one call into
            // OCI to execute the query for all the parameter sets at once.
            for (simba_uint16 i = 0; m_numParams > i; ++i)
            {
                BindAllParamSets(i);
            }

            for (simba_unsigned_native i = 0; numParamSets > i; i++)
            {
                in_paramSetStatusSet->SetStatus(TO_ONE_BASED_IDX(i), DSI_PARAMSET_SUCCESS);
            }

            ExecuteQuery(numParamSets);
        }
    }

    // Clear the datetime buffers as all of the data has been sent to server.
    m_dateTimes.DeleteClear();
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
void OCIQueryExecutor::ExecuteQuery(simba_unsigned_native in_numParamSets)
{
    // Logging the query.
    m_log->LogInfo(LOG_NAMESPACE, "OCIQueryExecutor", "ExecuteQuery", "Query statement: %s", m_query.c_str());

    switch (m_stmtType)
    {
        case OCI_STMT_SELECT:
        {
            if (in_numParamSets > 1)
            {
                //[ORCL-837]Throw Exception when Select has Array as binding parameter
                OCITHROWGEN("OCIBindParamsError");
            }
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

            //Check if server status is set correctly (0- for down, 1- for up)
            ub4 serverStatus = 2;
            err = OCIAttrGet(
                (void *)m_context->m_ociServerHandle,
                OCI_HTYPE_SERVER,
                (void *)&serverStatus,
                (ub4 *)0,
                OCI_ATTR_SERVER_STATUS,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

            if (serverStatus == OCI_SERVER_NOT_CONNECTED)
            {
                OCITHROWGEN("OCITimeoutLostConnection");
            }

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
        case OCI_STMT_EXPLAINPLAN:
        case OCI_STMT_UNKNOWN:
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

            //Check if server status is set correctly (0- for down, 1- for up)
            ub4 serverStatus = 2;
            err = OCIAttrGet(
                (void *)m_context->m_ociServerHandle,
                OCI_HTYPE_SERVER,
                (void *)&serverStatus,
                (ub4 *)0,
                OCI_ATTR_SERVER_STATUS,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

            if (serverStatus == OCI_SERVER_NOT_CONNECTED)
            {
                OCITHROWGEN("OCITimeoutLostConnection");
            }

            break;
        }

        case OCI_STMT_MERGE:
        {
            // Don't need to set the row count here, since it's already set during Prepare.
            // 
            // Return row count as ROW_COUNT_UNKNOWN for MERGE statments as the native 
            // driver does the same.
            sword err = OCIStmtExecute(
                m_context->m_svcHandle,
                m_context->m_stmtHandle,
                m_context->m_errorHandle,
                in_numParamSets,
                0,
                NULL,
                NULL,
                m_executeMode);
            CheckStmtExecute(m_context->m_errorHandle, err, m_statement->GetWarningListener());

            //Check if server status is set correctly (0- for down, 1- for up)
            ub4 serverStatus = 2;
            err = OCIAttrGet(
                (void *)m_context->m_ociServerHandle,
                OCI_HTYPE_SERVER,
                (void *)&serverStatus,
                (ub4 *)0,
                OCI_ATTR_SERVER_STATUS,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

            if (serverStatus == OCI_SERVER_NOT_CONNECTED)
            {
                OCITHROWGEN("OCITimeoutLostConnection");
            }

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
                in_numParamSets, 
                0, 
                NULL, 
                NULL, 
                m_executeMode);
            CheckStmtExecute(m_context->m_errorHandle, err, m_statement->GetWarningListener());

            //Check if server status is set correctly (0- for down, 1- for up)
            ub4 serverStatus = 2;
            err = OCIAttrGet(
                (void *)m_context->m_ociServerHandle,
                OCI_HTYPE_SERVER,
                (void *)&serverStatus,
                (ub4 *)0,
                OCI_ATTR_SERVER_STATUS,
                m_context->m_errorHandle);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

            if (serverStatus == OCI_SERVER_NOT_CONNECTED)
            {
                OCITHROWGEN("OCITimeoutLostConnection");
            }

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
            OCITHROWGEN1(
                "OCISQLStmtNotSupported",
                NumberConverter::ConvertUInt32ToWString(m_stmtType));
        }
    } 
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::BindAllParamSets(simba_uint16 in_zeroBasedParamNum)
{
    OCIParamArray& paramArray = *m_paramSets[in_zeroBasedParamNum];

    // If the m_maxValueSize exceeds MAX_UB2 then the m_valueLens might overflow.
    if (paramArray.GetMaxDataSize() > MAX_UB2)
    {
        sword err = OCIBindByPos(
            m_context->m_stmtHandle,
            &m_bindings[in_zeroBasedParamNum],
            m_context->m_errorHandle,
            TO_ONE_BASED_IDX(in_zeroBasedParamNum),
            paramArray.GetValueBuff(0),
            paramArray.GetMaxDataSize(),
            paramArray.GetOciSqlType(),
            GetBufferOf<std::vector<sb2>, sb2>(paramArray.GetNullIndicators()),
            0,
            0,
            0,
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
        paramArray.SetUnBound();
    }
    else if (!paramArray.IsBound())
    {
        sword err = OCIBindByPos(
            m_context->m_stmtHandle,
            &m_bindings[in_zeroBasedParamNum],
            m_context->m_errorHandle,
            TO_ONE_BASED_IDX(in_zeroBasedParamNum),
            paramArray.GetValueBuff(0),
            paramArray.GetMaxDataSize(),
            paramArray.GetOciSqlType(),
            GetBufferOf<std::vector<sb2>, sb2>(paramArray.GetNullIndicators()),
            GetBufferOf<std::vector<ub2>, ub2>(paramArray.GetValueLens()),
            0,
            0,
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, err);

        // We will have to re-bind the next data if the current data is NULL.
        if (paramArray.GetValueBuff(0) != NULL)
        {
            paramArray.SetBound();
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::BindOneParamSet(
    simba_uint16 in_zeroBasedParamNum, 
    simba_unsigned_native in_zeroBasedParamSetIdx)
{
    OCIParamArray& paramArray = *m_paramSets[in_zeroBasedParamNum];

    // If the m_maxValueSize exceeds MAX_UB2 then the m_valueLens might overflow.
    if (paramArray.GetMaxDataSize() > MAX_UB2)
    {
        sword err = OCIBindByPos(
            m_context->m_stmtHandle,
            &m_bindings[in_zeroBasedParamNum],
            m_context->m_errorHandle,
            TO_ONE_BASED_IDX(in_zeroBasedParamNum),
            paramArray.GetValueBuff(in_zeroBasedParamSetIdx),
            paramArray.GetMaxDataSize(),
            paramArray.GetOciSqlType(),
            GetBufferOf<std::vector<sb2>, sb2>(paramArray.GetNullIndicators(), in_zeroBasedParamSetIdx),
            0,
            0,
            0,
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
    }
    else
    {
        sword err = OCIBindByPos(
            m_context->m_stmtHandle,
            &m_bindings[in_zeroBasedParamNum],
            m_context->m_errorHandle,
            TO_ONE_BASED_IDX(in_zeroBasedParamNum),
            paramArray.GetValueBuff(in_zeroBasedParamSetIdx),
            paramArray.GetMaxDataSize(),
            paramArray.GetOciSqlType(),
            GetBufferOf<std::vector<sb2>, sb2>(paramArray.GetNullIndicators(), in_zeroBasedParamSetIdx),
            GetBufferOf<std::vector<ub2>, ub2>(paramArray.GetValueLens(), in_zeroBasedParamSetIdx),
            0,
            0,
            0,
            OCI_DEFAULT);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, err);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CopyInputParamToParamArrayBuffer(
    simba_int16 in_sqlType,
    simba_unsigned_native in_zeroBasedParamSetIndex, 
    simba_unsigned_native in_numParamSets,
    const simba_byte* in_data,
    simba_uint32 in_dataLen,
    OCIParamArray& in_paramArray,
    bool in_isUnsigned,
    simba_uint16 in_precision)
{   
    if (NULL != in_data && in_dataLen > 0)
    {
        in_paramArray.SetNotNull(in_zeroBasedParamSetIndex);

        switch (in_sqlType)
        {
            case SQL_DECIMAL:
            case SQL_NUMERIC:
            {
                simba_size_t length;
                simba_char* numericStr = 
                    reinterpret_cast<const TDWExactNumericType*>(in_data)->ToCharArray(length);

                AutoArrayPtr<simba_char> numericStrSafe(numericStr, length);

                in_paramArray.InsertValue(
                    reinterpret_cast<simba_byte*>(numericStr), 
                    length, 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);
                break;
            }

            case SQL_TIME:
            case SQL_TYPE_TIME:
            {
                const TDWTime& value = *(reinterpret_cast<const TDWTime*>(in_data));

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

                in_paramArray.InsertValue(
                    reinterpret_cast<simba_byte*>(ociDate->GetBuffer()), 
                    sizeof(OCIDateTime*), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                m_dateTimes.push_back(ociDate.Detach());
                break;
            }

            case SQL_DATE:
            case SQL_TYPE_DATE:
            {
                const TDWDate& value = *(reinterpret_cast<const TDWDate*>(in_data));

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

                in_paramArray.InsertValue(
                    reinterpret_cast<simba_byte*>(ociDate->GetBuffer()), 
                    sizeof(OCIDateTime*), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                m_dateTimes.push_back(ociDate.Detach());
                break;
            }

            case SQL_TIMESTAMP:
            case SQL_TYPE_TIMESTAMP:
            {
                AutoPtr<OCITimestampBuffer> ociDate(new OCITimestampBuffer(m_context));
                ociDate->ConvertFromTimestamp(*reinterpret_cast<const TDWTimestamp*>(in_data));

                in_paramArray.InsertValue(
                    reinterpret_cast<simba_byte*>(ociDate->GetBuffer()), 
                    sizeof(OCIDateTime*), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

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
                    (in_data)->ToString());
                
                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_YEAR_TO_MONTH:
            {
                simba_string intervalStr(reinterpret_cast<const TDWYearMonthInterval*>
                    (in_data)->ToString());

                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_DAY_TO_HOUR:
            {
                simba_string intervalStr(reinterpret_cast<const TDWDayHourInterval*>
                    (in_data)->ToString());

                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_DAY_TO_MINUTE:
            {
                simba_string intervalStr(reinterpret_cast<const TDWDayMinuteInterval*>
                    (in_data)->ToString());

                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_DAY_TO_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWDaySecondInterval*>
                    (in_data)->ToString(in_precision));

                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_HOUR_TO_MINUTE:
            {
                simba_string intervalStr(reinterpret_cast<const TDWHourMinuteInterval*>
                    (in_data)->ToString());

                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_HOUR_TO_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWHourSecondInterval*>
                    (in_data)->ToString());

                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            case SQL_INTERVAL_MINUTE_TO_SECOND:
            {
                simba_string intervalStr(reinterpret_cast<const TDWMinuteSecondInterval*>
                    (in_data)->ToString());
                
                in_paramArray.InsertValue(
                    reinterpret_cast<const simba_byte*>(intervalStr.c_str()), 
                    intervalStr.length(), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }
            
            case SQL_BIGINT:
            {
                // Convert to OCI numeric - 64-bit integers do not have an equivalent
                // type in OCI.
                OCINumber ociNumber;
                sword errCode = OCINumberFromInt(
                    m_context->m_errorHandle,
                    in_data,
                    sizeof(simba_int64),
                    in_isUnsigned ? OCI_NUMBER_UNSIGNED : OCI_NUMBER_SIGNED,
                    &ociNumber);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
                
                in_paramArray.InsertValue(
                    reinterpret_cast<simba_byte*>(&ociNumber), 
                    sizeof(OCINumber), 
                    in_zeroBasedParamSetIndex,
                    in_numParamSets);

                break;
            }

            default:
            {
                in_paramArray.InsertValue(in_data, in_dataLen, in_zeroBasedParamSetIndex, in_numParamSets);
                break;
            }
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::SetupParamArray(
    IParameterSource& in_paramSrc, 
    simba_unsigned_native in_numParamSets,
    simba_uint16 in_zeroBasedParamNum,
    simba_uint32 in_dataLen,
    bool in_useDynamicBindBuffer)
{
    simba_uint32 maxValueSize = 0;

    switch (in_paramSrc.GetSqlType())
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
            maxValueSize = 1000;
            break;
        }

        case SQL_TYPE_DATE:
        case SQL_TYPE_TIME:
        case SQL_TYPE_TIMESTAMP:
        {
            // These types are bound as OCIDateTime*.
            maxValueSize = sizeof(OCIDateTime*);
            break;
        }

        case SQL_BIGINT:
        {
            maxValueSize = sizeof(OCINumber);
            break;
        }

        case SQL_INTEGER:
        {
            maxValueSize = sizeof(simba_uint32);
            break;
        }

        case SQL_REAL:
        {
            maxValueSize = sizeof(simba_double32);
            break;
        }

        case SQL_FLOAT:
        case SQL_DOUBLE:
        {
            maxValueSize = sizeof(simba_double64);
            break;
        }

        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
        case SQL_BINARY:
        case SQL_VARBINARY:
        case SQL_LONGVARBINARY:
        {
            if (in_useDynamicBindBuffer)
                maxValueSize = in_dataLen;
            else
                maxValueSize = in_paramSrc.GetLength() * OCI_MAX_NUM_BYTES_PER_CHAR;
            break;
        }

        // This should be for variable length data types.
        default:
        {
            maxValueSize = in_paramSrc.GetLength();
            break;
        }
    }

    OCIParamArray*& paramArray = m_paramSets[in_zeroBasedParamNum];

    if (NULL == paramArray)
    {
        paramArray = new OCIParamArray(GetOciSqlType(in_paramSrc), in_numParamSets, maxValueSize, (in_paramSrc.GetMetadata().IsAnyCharacterType() && in_useDynamicBindBuffer));
    }
    else
    {
        paramArray->Reset(in_numParamSets, maxValueSize, (in_paramSrc.GetMetadata().IsAnyCharacterType() && in_useDynamicBindBuffer));
    }

    // CheckOciSqlTypeMismatch() fuction is called to check if there is Mismatch in the
    // OCI SQL Type with the bound OCI SQL Type
    if (paramArray->CheckOciSqlTypeMismatch(GetOciSqlType(in_paramSrc)))
    {
        paramArray->SetOciSqlType(GetOciSqlType(in_paramSrc));
    }

}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIQueryExecutor::CopyOCIOutputDataToSqlData(
    IParameterSource* in_paramSrc, 
    simba_unsigned_native in_zeroBasedParamSetIndex, 
    simba_uint16 in_zeroBasedParamNum)
{
    SqlData* outputData = &in_paramSrc->GetSqlDataForOutput();
    OCIParamArray& paramArray = *m_paramSets[in_zeroBasedParamNum];

    if (OCI_IND_NULL == paramArray.GetNullIndicator(in_zeroBasedParamSetIndex))
    {
        outputData->SetNull(true);
    }
    else
    {
        assert(!outputData->IsNull());
        simba_byte* paramData = paramArray.GetValueBuff(in_zeroBasedParamSetIndex);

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
                sword errCode = OCINumberToInt(
                    m_context->m_errorHandle,
                    reinterpret_cast<OCINumber*>(paramData),
                    sizeof(simba_int64),
                    outputData->GetMetadata()->IsUnsigned() ? OCI_NUMBER_UNSIGNED : OCI_NUMBER_SIGNED,
                    outputData->GetBuffer());
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

                break;
            }

            // No conversion between OCI and SqlData required for remaining types.
            default:
            {
                if (outputData->GetMetadata()->IsCharacterOrBinaryType())
                {
                    outputData->SetLength(paramArray.GetValueLen(in_zeroBasedParamSetIndex));
                }

                memcpy(outputData->GetBuffer(), paramData, outputData->GetLength());
                break;
            }
        }
    }
}
