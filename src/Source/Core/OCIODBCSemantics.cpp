//==========================================================================================================================
///  @file OCIODBCSemantics.cpp
///
///  Implementation of the Class OCIODBCSemantics
///
///  Copyright: Copyright (C) 2024 Simba Technologies Incorporated
//==========================================================================================================================

#include "OCIODBCSemantics.h"
#include "IStatement.h"


using namespace Simba;
using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public //================================================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
OCIODBCSemantics::OCIODBCSemantics(ILogger* in_logger) :
    ODBCSemantics(),
    m_log(in_logger)
{
    // Do Nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
OracleOCI::OCIODBCSemantics::~OCIODBCSemantics()
{
    ; // Do nothing
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIODBCSemantics::SqlBindParameterPreHook(
    Simba::DSI::IStatement& in_statement,
    SQLUSMALLINT& in_parameterNumber,
    SQLSMALLINT& in_inputOutputType,
    SQLSMALLINT& in_valueType,
    SQLSMALLINT& in_parameterType,
    SQLULEN& in_columnSize,
    SQLSMALLINT& in_decimalDigits,
    SQLPOINTER& in_parameterValuePtr,
    SQLLEN& in_outBufferLength,
    SQLLEN*& in_strLen_or_IndPtr)
{
    UNUSED(in_statement);
    UNUSED(in_parameterNumber);
    UNUSED(in_inputOutputType);
    UNUSED(in_decimalDigits);
    UNUSED(in_parameterValuePtr);
    UNUSED(in_outBufferLength);
    UNUSED(in_strLen_or_IndPtr);

    TRACE_LOG(
        m_log,
        "Simba::OracleOCI",
        "OCIODBCSemantics",
        "SqlBindParameterPreHook",
        "in_valueType = %d, in_parameterType = %d", in_valueType, in_parameterType);
    

    // can refer case ORCL-895, needed to set the parameter type to Date or timestamp if value type is date or timestamp

    switch (in_valueType)
    {
        case SQL_TYPE_DATE:
            if (in_parameterType == SQL_VARCHAR)
            {
                in_parameterType = SQL_TYPE_DATE;
            }
            break;
        case SQL_TYPE_TIMESTAMP:
            if (in_parameterType == SQL_VARCHAR)
            {
                in_parameterType = SQL_TYPE_TIMESTAMP;
            }
            break;

        default:
            // Handle any other value types here
            break;
    }
}
