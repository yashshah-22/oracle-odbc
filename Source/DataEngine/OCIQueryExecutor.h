// =================================================================================================
///  @file OCIQueryExecutor.h
///
///  Definition of the class OCIQueryExecutor.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIQUERYEXECUTOR_H_
#define _SIMBA_ORACLEOCI_OCIQUERYEXECUTOR_H_

#include "IQueryExecutor.h"
#include "IAutoCommitChangedListener.h"

#include "OracleOCI.h"
#include "CriticalSection.h"
#include "AutoPtr.h"
#include "AutoVector.h"
#include "OCITimestampBuffer.h"
#include "IResults.h"

#include "IParameterMetadata.h" // For DSIParameterType.

namespace Simba
{
namespace OracleOCI
{
    struct OCIContext;
    class OCIStatement;
}
namespace Support
{
    class SqlDataTypeUtilities;
}
}

namespace Simba
{
namespace OracleOCI
{
#define OCI_STMT_EXPLAINPLAN 15

    struct OCIParamArray
    {
    public:
        OCIParamArray(
            ub2 in_ociSqlType, 
            simba_unsigned_native in_numParamSets, 
            simba_uint32 in_maxValueSize) :
                m_numParamSets(in_numParamSets),
                m_maxValueSize(in_maxValueSize),
                m_ociSqlType(in_ociSqlType), 
                m_isBound(false)
        {
            m_nullIndicators.resize(in_numParamSets, OCI_IND_NULL);
            m_valueLens.resize(in_numParamSets, 0);
            m_valueBuffOffsets.resize(in_numParamSets);

            m_dataBuff.resize(in_numParamSets * in_maxValueSize);

            InitValueBuffOffsets();
        }

        void Reset(simba_unsigned_native in_numParamSets, simba_uint32 in_maxValueSize)
        {
            if (m_dataBuff.size() < (in_numParamSets * in_maxValueSize))
            {
                m_dataBuff.resize(in_numParamSets * in_maxValueSize);
                m_isBound = false;
            }

            if (m_numParamSets <in_numParamSets)
            {
                m_valueLens.resize(in_numParamSets);
                m_nullIndicators.resize(in_numParamSets);
                m_valueBuffOffsets.resize(in_numParamSets);
                m_isBound = false;
            }

            std::fill(m_valueLens.begin(), m_valueLens.end(), 0);
            std::fill(m_nullIndicators.begin(), m_nullIndicators.end(), OCI_IND_NULL);

            const bool isUpdateValueBuffOffsets = 
                (m_numParamSets < in_numParamSets) || 
                (m_maxValueSize != in_maxValueSize);

            m_numParamSets = in_numParamSets;
            m_maxValueSize = in_maxValueSize;

            if (isUpdateValueBuffOffsets)
            {
                InitValueBuffOffsets();
            }
        }

        simba_byte* GetValueBuff(simba_unsigned_native in_zeroBasedParamSetNum)
        {
            return GetBufferOf<std::vector<simba_byte>, simba_byte>(m_dataBuff) + 
                m_valueBuffOffsets[in_zeroBasedParamSetNum];
        }

        sb4 GetMaxDataSize()
        {
            return m_maxValueSize;
        }

        sb2 GetNullIndicator(simba_unsigned_native in_zeroBasedParamSetNum)
        {
            return m_nullIndicators[in_zeroBasedParamSetNum];
        }

        std::vector<sb2>& GetNullIndicators()
        {
            return m_nullIndicators;
        }

        ub2 GetOciSqlType()
        {
            return m_ociSqlType;
        }

        ub2 GetValueLen(simba_unsigned_native in_zeroBasedParamSetNum)
        {
            return m_valueLens[in_zeroBasedParamSetNum];
        }

        std::vector<ub2>& GetValueLens()
        {
            return m_valueLens;
        }

        void InitValueBuffOffsets()
        {
            m_valueBuffOffsets[0] = 0;
            for (simba_unsigned_native i = 1; i < m_numParamSets; ++i)
            {
                m_valueBuffOffsets[i] = m_valueBuffOffsets[i - 1] + m_maxValueSize;
            }
        }

        void InsertValue(
            const simba_byte* in_data, 
            simba_size_t in_size, 
            simba_unsigned_native in_zeroBasedParamSetNum)
        {
            assert(m_maxValueSize >= in_size);

            memcpy(
                GetBufferOf<std::vector<simba_byte>, simba_byte>(m_dataBuff) + 
                    m_valueBuffOffsets[in_zeroBasedParamSetNum], 
                in_data, 
                in_size);

            m_valueLens[in_zeroBasedParamSetNum] = in_size;
        }

        bool IsBound()
        {
            return m_isBound;
        }

        void SetBoud()
        {
            m_isBound = true;
        }

        void SetNotNull(simba_unsigned_native in_zeroBasedParamSetNum)
        {
            m_nullIndicators[in_zeroBasedParamSetNum] = OCI_IND_NOTNULL;
        }

        void SetValueLen(simba_unsigned_native in_zeroBasedParamSetNum, simba_uint32 in_len)
        {
            m_valueLens[in_zeroBasedParamSetNum] = in_len;
        }

    private:
        OCIParamArray();
        OCIParamArray(const OCIParamArray& in_rhs);
        const OCIParamArray& operator=(const OCIParamArray& in_rhs);

        // Buffer for indicator variables.
        std::vector<sb2> m_nullIndicators;

        // Length of each data value.
        std::vector<ub2> m_valueLens;

        std::vector<simba_uint32> m_valueBuffOffsets;

        std::vector<simba_byte> m_dataBuff;

        simba_unsigned_native m_numParamSets;

        simba_uint32 m_maxValueSize;

        const ub2 m_ociSqlType;

        bool m_isBound;
    };

    

    // Represents a chunk of parameter data being cached until execute.
    struct OCIPushedParamValuePiece
    {
        /// @brief  Constructor.
        OCIPushedParamValuePiece() :
            m_data(NULL),
            m_length(0)
        {
            ; // Do nothing.
        }

        ~OCIPushedParamValuePiece()
        {
            delete [] m_data;
        }

        // The byte data. (OWN). Always allocated with new[].
        simba_byte* m_data;

        // The length of the data.
        simba_uint32 m_length;
    };

    struct OCIPushedParamValue
    {
        OCIPushedParamValue(bool in_isNull) : m_totalLen(0), m_isNull(in_isNull)
        {
            ; // Do nothing.
        }

        AutoVector<OCIPushedParamValuePiece> m_paramValuePieces;
        simba_uint64 m_totalLen;
        const bool m_isNull;
    };

    struct OCIPushedParamArray
    {
        OCIPushedParamArray(
            ub2 in_ociSqlType, 
            simba_int16 in_sqlType,
            bool in_isUnsigned) : 
                m_maxLen(0), 
                m_ociSqlType(in_ociSqlType), 
                m_sqlType(in_sqlType),
                m_isUnsigned(in_isUnsigned)
        {
            ; // Do nothing.
        }

        AutoVector<OCIPushedParamValue> m_paramValues;
        simba_uint64 m_maxLen;
        const ub2 m_ociSqlType;
        const simba_int16 m_sqlType;
        const bool m_isUnsigned;
    };

    struct OCIPushedParamSets
    {
        OCIPushedParamSets() : m_numParamSets(0)
        {
            ; // Do nothing.
        }

        AutoVector<OCIPushedParamArray> m_paramArrays;
        simba_unsigned_native m_numParamSets;
    };

    class OCIQueryExecutor : public Simba::DSI::IQueryExecutor,
                             public IAutoCommitChangedListener
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_statement     (NOT OWN)
        /// @param in_dataEngine    (NOT OWN)
        /// @param in_results       (OWN)
        /// @param in_query
        /// @param in_stmtType
        /// @param in_numParams
        OCIQueryExecutor(
            OCIStatement* in_statement, 
            OCIContext* in_context,
            Simba::DSI::IResults* in_results, 
            const simba_string& in_query,
            ub4 in_stmtType,
            simba_uint16 in_numParams);

        /// @brief Destructor.
        ~OCIQueryExecutor();

        /// @brief Cancels the current execution.
        void CancelExecute();

        /// @brief Clears any cancellation flags set if CancelExecute was called.
        void ClearCancel();

        /// @brief Provide the ODBC layer with metadata about parameters found in a query prepared 
        /// using Prepare().
        ///
        /// From the perspective of ODBC, this method implements IPD auto-population during 
        /// a call to SQLPrepare(). This function is called during SQLPrepare() if the statement 
        /// property DSI_CONN_AUTO_IPD is set to DSI_PROP_AUTO_IPD_ON.
        ///
        /// The implementation of this method should register each parameter found in a query
        /// by calling in_parameterManager->RegisterParameter(uint16)
        ///
        /// After registering a parameter, the implementation of this method should set 
        /// metadata information about the parameter using the IParameterSource* returned 
        /// by IParameterManager::RegisterParameter(). IParameterSource*s accessed in this way 
        /// are deleted when PopulateParameters() is finished, so they should not be cached 
        /// and accessed outside of this method.
        ///
        /// An attempt to cache an IParameterManager* and register parameters outside of a call
        /// to SQLPrepare() will throw a CallbackException.
        ///
        /// If parameters are to be registered, they must contain all integers from 1 to the
        /// highest parameter index. For example, if the highest parameter index is 5, the 
        /// parameters {1, 2, 3, 4, 5} must be registered. They can be registered in any order 
        /// and any parameter can be registered multiple times. Parameter index 0 cannot be used.
        /// If the query in question has no parameters, then no parameters should be registered. 
        /// 
        /// IParameterSource->SetSQLType() should be called before setting the precision, length,
        /// interval length, and scale fields. Setting the SQLType implicitly sets those fields 
        /// to default values, so they should only be set afterwards.
        /// 
        /// @param in_paramManager      The parameter manager. (NOT OWN)
        void PopulateParameters(Simba::DSI::IParameterManager* in_paramManager);

        /// @brief Push part of an input parameter value before executing in an IParameterSource*. 
        /// 
        /// This value will be stored for use later during query execution.
        ///
        /// This function will be called, at the most, only once for any parameter set or parameter
        /// combination where the parameter has a non-character or binary data type.
        ///
        /// For parameters with character or binary data types, this method may be called multiple 
        /// times for the same parameter set or parameter combination. The multiple parts should 
        /// be concatenated together to get the complete value.
        ///
        /// Calling SetOutputValue() on in_paramSrc will trigger a BadStateException, even if the 
        /// parameter is an input/output parameter. Output values should only be set during 
        /// IQueryExecutor::Execute().
        ///
        /// This method should throw a BadDefaultParamException if a "default" parameter value is 
        /// passed in for a parameter where "default" has no meaning.
        ///
        /// NOTE: 
        /// For character or binary data types the maximum size of each part is determined by the 
        /// DSI_MAXIMUM_PUSH_PARAM_DATA_CHUNK_SIZE driver property.
        ///
        /// @param  in_paramSet The parameter set or parameter combination to push into the 
        ///                     parameter source.
        /// @param  in_paramSrc The IParameterSource* into which the parameter set or parameter 
        ///                     combination will be pushed.
        void PushParamData(
            simba_unsigned_native in_paramSet,
            Simba::DSI::IParameterSource* in_paramSrc);

        /// @brief Finalize the parameter pushing.
        ///
        /// This informs the query executor that all parameter values have been pushed prior to 
        /// query execution. After the next Execute() call has finished with this data, it may be 
        /// cleared from memory even if the Execute() call results in an exception being thrown. 
        /// The first subsequent call to PushParamData() should behave as if the executor has a 
        /// clear cache of pushed parameter values.
        void FinalizePushedParamData();

        /// @brief Executes the query, using the given input and output IParameterSetIter.
        /// 
        /// Definitions:    IParameterSetIter - A forward-only iterator through an input or 
        ///                                     output parameter set.
        ///                 IParameterSet -     A parameter set.  This can be obtained via the 
        ///                                     IParameterSetIter.
        ///                 IParameterSource -  A single parameter in a parameter set.  This can be 
        ///                                     obtained via the IParameterSet.
        /// 
        /// Rules for using IParameterSetIter:
        /// 1) IParameterSetIter is positioned just before the first parameter set upon 
        ///    construction.
        /// 2) Before operating on the IParameterSetIter, the data source may check the 
        ///    IParameterSetIter to see if it is empty (no parameter sets available).
        /// 3) Next(), which positions the iterator at the first parameter set (if calling Next() 
        ///    for the first time) or at the next parameter set, must be called before using the 
        ///    IParameterSet* obtained through IParameterSetIter.  Otherwise, the IParameterSet* 
        ///    is in an undefined state.
        /// 4) The IParameterSet* obtained from the IParameterSetIter will not change thoughout the 
        ///    lifetime of the IParameterSetIter.  This means that it is sufficient to get the 
        ///    IParameterSet* only once, and asking the IParameterSetIter for the IParameterSet* 
        ///    at any time will give you the same IParameterSet*. There will always be an 
        ///    IParameterSet* associated with an IParameterSetIter.  Please see IParameterSet for 
        ///    more details.
        /// 5) Next() will position the iterator to the next parameter set.  This affects the 
        ///    IParameterSet* obtained through the IParameterSetIter.  The contents and attributes 
        ///    on the IParameterSet* will change upon a call to Next() on the IParameterSetIter.  
        ///    However, the IParameterSet* itself will not change.
        /// 6) For input IParameterSetIter, Next() must be called to position the iterator at the 
        ///    parameter set of interest, before trying to obtain the data buffer to process the 
        ///    inputs.
        /// 7) For output IParameterSetIter, Next() must be called after setting the output value 
        ///    on the IParameterSource*.  Next() will commit the output value set on the 
        ///    IParameterSource* and transfer the output value to the application.  If Next() is 
        ///    not called on an output IParameterSetIter, the output value set on the 
        ///    IParameterSource* will not be committed nor transferred to the application.
        /// 8) The parameter set index maybe obtained from the IParameterSetIter.
        /// 
        /// Rules for using IParameterSet:
        /// 1) The state of the IParameterSet and its contents are dependent on the position of 
        ///    the parent IParameterSetIter.  Please see IParameterSetIter for details.
        /// 2) A list of IParameterSource* can be obtained from the IParameterSet.  The list of 
        ///    IParameterSource* may be empty.  This may happen when: a) no input parameters in 
        ///    the SQL statement for input IParameterSet, or b) no output parameters in the SQL 
        ///    statement for output IParameterSet.
        /// 3) The data source may set the status of the current parameter set execution, whether 
        ///    the execute was successful, if there were warnings (success with info), etc.  
        ///    Setting the status is recommended, and this status information is reflected on 
        ///    the application side.  The status codes can be found in IParameterSet.h.
        /// 4) The parameter set index maybe obtained from the IParameterSet.
        /// 
        /// Rules for using IParameterSource:
        /// 1) Please see IParameterSource.h for details on what methods are allowed during 
        ///    executing.
        /// 2) Data source is only allowed to get the data buffer (thus the input data) for 
        ///    IParameterSource obtained through the input IParameterSetIter and IParameterSet.
        /// 3) Data source is only allowed to set output value on IParameterSource obtained 
        ///    through the output IParameterSetIter and IParameterSet.  If the data source does 
        ///    not set an output value on the IParameterSource, then IParameterSource defaults 
        ///    the output value to null.
        /// 
        /// This method should do the following:
        /// 1) Get the input IParameterSet* from the input IParameterSetIter*.  This can be done 
        ///    at any time.
        ///    Call Next() on the input IParameterSetIter* to position the iterator at the first 
        ///    parameter set (if calling Next() for the first time), or at the next parameter 
        ///    set.  Next() must be called on the input IParameterSetIter* before using the input 
        ///    IParameterSet*.
        ///    Get input data from the list of IParameterSource* (if not empty) obtained from 
        ///    the input IParameterSet*. Input parameters may represent NULL, or default 
        ///    parameters for stored procedures.
        ///    Set the status of the current parameter set.
        /// 2) Process data from the input iterator.
        /// 3) Get the output IParameterSet* from the output IParameterSetIter*.  This can be done 
        ///    at any time.
        ///    Call Next() on the output IParameterSetIter* to position the iterator at the first 
        ///    parameter set (if calling Next() for the first time), or at the next parameter set.
        ///    Next() must be called on the output IParameterSetIter* before using the output 
        ///    IParameterSet*.
        ///    Set output value on the list of IParameterSource* (if not empty) obtained from 
        ///    the output IParameterSet*.  Either a valid buffer with appropriate length or a 
        ///    null buffer is required.  If the contents of the input buffer is longer than the 
        ///    size of the IParameterSource* buffer, the contents will be truncated without 
        ///    throwing any exceptions.
        ///    Set the status of the current parameter set.
        /// 
        /// If there are any warnings that need to be posted for the application, those can be posted 
        /// through the in_warningListener.
        /// 
        /// @param  in_warningListener      Warning listener to post warnings against. (NOT OWN)
        /// @param  in_inputParamSetIter    Iterator over input parameter sets. (NOT OWN)
        /// @param  in_outputParamSetIter   Iterator over output parameter sets. (NOT OWN)
        /// @param  in_paramSetStatusSet    Parameter set status set. (NOT OWN)
        void Execute(
            IWarningListener* in_warningListener, 
            Simba::DSI::IParameterSetIter* in_inputParamSetIter,
            Simba::DSI::IParameterSetIter* in_outputParamSetIter,
            Simba::DSI::IParameterSetStatusSet* in_paramSetStatusSet);

        /// @brief Get a pointer reference to the results of the execution.
        ///
        /// @return The results of the execution. (NOT OWN)
        Simba::DSI::IResults* GetResults();

        /// @brief Get the total number of parameters in all SQL statements.
        ///
        /// Note that the number of parameters should be available even if auto-IPD is disabled.
        /// 
        /// For example, the following SQL statement string would have 2 parameters,
        ///
        ///     SELECT * FROM T WHERE C1 > ? AND SELECT * FROM T WHERE C2 > ?
        /// 
        /// USAGE NOTE:
        /// Do not override this method unless you are absolutely sure.
        ///
        /// @return The total number of parameters in all SQL statements.
        simba_uint16 GetNumParams();        

        /// @brief Notify the object that the auto-commit mode has been changed.
        ///
        /// @param  in_isAutoCommitEnabled  True if the auto-commit mode is enabled. 
        ///                                 False otherwise.
        virtual void NotifyAutoCommitChanged(bool in_isAutoCommitEnabled);

    // Private =====================================================================================
    private:
        /// @brief  Helper function to bind dynamic parameters to OCI queries.
        /// 
        /// @param  param_Type          Type of the parameter
        /// @param  in_paramIter        Iterator over input parameters. (NOT OWN)
        /// @param  in_paramSetIndex    Index of the current parameter set (0 based).
        /// @param  in_paramNumber      Index of the current parameter (0 based).
        /// @param  in_mode             Bind mode.
        void BindAllParamSets(simba_uint16 in_zeroBasedParamNum);

        // @brief  Helper function to bind dynamic parameters to OCI queries.
        void BindOneParamSet(
            simba_uint16 in_zeroBasedParamNum, 
            simba_unsigned_native in_zeroBasedParamSetIdx);
            
        /// @brief  Helper function to copy data that need to be converted to local buffers.
        ///
        /// @param  in_paramSrc         The IParameterSource* into which the parameter set or parameter 
        ///                             combination will be pushed.
        /// @param  in_paramSetIndex    Index of the current parameter set (0 based).
        /// @param  in_paramNumber      Index of the current parameter (0 based).
        void CopyInputParamToParamArrayBuffer(
            simba_int16 in_sqlType,
            simba_unsigned_native in_zeroBasedParamSetIndex, 
            simba_uint16 in_zeroBasedParamNum,
            const simba_byte* in_data,
            simba_uint32 in_dataLen,
            OCIParamArray& in_paramArray,
            bool in_isUnsigned);

        /// @brief  Helper function to create buffers binding output parameters to OCI.
        ///
        /// @param  in_paramSrc         The IParameterSource* into which the parameter set or parameter 
        ///                             combination will be pushed.
        /// @param  in_paramSetIndex    Index of the current parameter set (0 based).
        /// @param  in_paramNumber      Index of the current parameter (0 based).
        void SetupParamArray(
            Simba::DSI::IParameterSource& in_paramSrc, 
            simba_unsigned_native in_numParamSets,
            simba_uint16 in_zeroBasedParamNum);

        /// @brief  Helper function to copy data from an OCI bound parameter to a SqlData.
        ///
        /// @param  in_paramSrc         The IParameterSource* into which the parameter set or parameter 
        ///                             combination will be pushed.
        /// @param  in_paramSetIndex    Index of the current parameter set (0 based).
        /// @param  in_paramNumber      Index of the current parameter (0 based).
        void CopyOCIOutputDataToSqlData(
            Simba::DSI::IParameterSource* in_paramSrc, 
            simba_unsigned_native in_zeroBasedParamSetIndex, 
            simba_uint16 in_paramNumber);

        /// @brief Helper function to execute the query.
        void ExecuteQuery(simba_unsigned_native in_numParamSets);

        // The parent DSI log. (NOT OWN)
        ILogger* m_log;

        // The parent statement. (NOT OWN)
        OCIStatement* m_statement;

        // The OCIContext. (NOT OWN)
        OCIContext* m_context;

        // The results managed by the executor. (NOT OWN)
        AutoPtr<Simba::DSI::IResults> m_results;

        AutoVector<OCIParamArray> m_paramSets;

        OCIPushedParamSets m_pushedParamSets;

        // Number of dynamic parameters.
        simba_uint16 m_numParams;
        
        // The current query.
        simba_string m_query;
        
        // Temp buffer for indicator variables.
        std::vector<sb2> m_indicators;

        // Temp buffer for output length variables.
        std::vector<ub2> m_outParamLengths;

        // OCI bind variables. (NOT OWN).
        std::vector<OCIBind*> m_bindings;

        // Cache of Oracle DateTimes. (OWN)
        AutoVector<OCITimestampBuffer> m_dateTimes;

        // The mode to execute statements with. Depends on auto-commit behavior.
        ub4 m_executeMode;

        // The type of query this is, according to OCI. Examples are SELECT, INSERT, BEGIN, CALL...
        ub4 m_stmtType;

        // Critical section to protect parameter cleanup.
        CriticalSection m_paramLock;
    };
}
}

#endif
