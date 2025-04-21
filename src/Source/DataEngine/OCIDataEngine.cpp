// =================================================================================================
///  @file OCIDataEngine.cpp
///
///  Implementation of the class OCIDataEngine.
///
///  Copyright (C) 2008-2018 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIDataEngine.h"

#include "OracleOCI.h"
#include "DSIColumnMetadata.h"
#include "DSIEmptyMetadataSource.h"
#include "DSIException.h"
#include "DSIResults.h"
#include "DSIResultSetColumn.h"
#include "DSIResultSetColumns.h"
#include "DSISimpleRowCountResult.h"
#include "DSITableTypeOnlyMetadataSource.h"
#include "ILogger.h"
#include "NumberConverter.h"
#include "OCIColumnsMetadataSource.h"
#include "OCIColumnPrivilegesMetadataSource.h"
#include "OCIConnection.h"
#include "OCIDataEngineUtilities.h"
#include "OCIEnvironment.h"
#include "OCIForeignKeysMetadataSource.h"
#include "OCIProcedureColumnsMetadataSource.h"
#include "OCIProceduresMetadataSource.h"
#include "OCIPrimaryKeysMetadataSource.h"
#include "OCIQueryExecutor.h"
#include "OCISchemaOnlyMetadataSource.h"
#include "OCISimpleResultSet.h"
#include "OCISpecialColumnsMetadataSource.h"
#include "OCIStatement.h"
#include "OCIStatisticsMetadataSource.h"
#include "OCITablePrivilegesMetadataSource.h"
#include "OCITablesMetadataSource.h"
#include "OCITypeInfoMetadataSource.h"
#include "SqlData.h"
#include "SqlTypeMetadataFactory.h"
#include "TypeDefines.h"
#include <algorithm>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;
using namespace Simba::Support;
using namespace Simba::DSI;

// Helpers =========================================================================================
namespace
{
    /// @brief  Returns true if c is an alpha numeric character.
    ///
    /// @param  c   The character to test.
    ///
    /// @return True if c is an alphanumeric character. False Otherwise.
    inline bool IsAlphaNumeric(simba_char c)
    {
        return 
            (('0' <= c) && ('9' >= c)) ||
            (('A' <= c) && ('Z' >= c)) ||
            (('a' <= c) && ('a' >= c));
    }

    // @brief Checks to see if the column data type is NVARCHAR2, NCHAR or NCLOB.
    //
    // @param in_ociCtx                     The OCI context. (NOT OWN)
    // @param in_columnHdl                  The column handle. (NOT OWN)
    //
    // @return True if the column data type is NVARCHAR2, NCHAR or NCLOB, false otherwise.
    inline bool IsNCharColumn(OCIContext* in_ociCtx, OCIParam* in_columnHdl)
    {
        ub1 charSetForm = SQLCS_IMPLICIT;
        sword errCode = OCIAttrGet(
            in_columnHdl,
            OCI_DTYPE_PARAM,
            &charSetForm,
            NULL,
            OCI_ATTR_CHARSET_FORM,
            in_ociCtx->m_errorHandle);
        return SQLCS_NCHAR == charSetForm;
    }
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDataEngine::OCIDataEngine(IStatement* in_statement, OCIContext* in_context):
    DSIDataEngine(in_statement),
    m_context(in_context),
    m_settings(reinterpret_cast<OCIConnection*>(in_statement->GetParentConnection())->GetSettings())
{
    m_connection = reinterpret_cast<OCIConnection*>(in_statement->GetParentConnection());
  //  m_cache = reinterpret_cast<OCIConnection>(in_statement)->m_cache;

   ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIDataEngine", "OCIDataEngine");
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIDataEngine::~OCIDataEngine() 
{   // This section of code is not called during disconnect.
    // Results in criver cache object holding value but
    // OCI cache doesn't hold statemnt 
    if (m_settings.m_isStmtCacheEnabled) {
        m_connection->UpdateCacheAndRelease(m_context);
    }
    else
    {
        if (m_context->m_stmtHandle != NULL) {
            sword errCode = OCIStmtRelease(m_context->m_stmtHandle, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
            m_context->m_stmtHandle = NULL;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
DSIMetadataSource* OCIDataEngine::MakeNewMetadataTable(
    DSIMetadataTableID in_metadataTableID, 
    DSIMetadataRestrictions& in_restrictions,
    const std::vector<Simba::DSI::DSIMetadataFilter*>& in_filters,
    const simba_wstring& in_escapeChar,
    const simba_wstring& in_identifierQuoteChar,
    bool in_filterAsIdentifier)
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIDataEngine", "MakeNewMetadataTable");
#pragma message (__FILE__ "(" MACRO_TO_STRING(__LINE__) ") : ToDo: Use new arguments to optimize table creation")

    switch (in_metadataTableID)
    {
        case DSI_TABLES_METADATA:
        {
            return new OCITablesMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_CATALOGONLY_METADATA:
        {
            DSITHROW(DIAG_OPTL_FEAT_NOT_IMPLD, L"FuncNotSupported");
        }

        case DSI_SCHEMAONLY_METADATA:
        {
            return new OCISchemaOnlyMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_TABLETYPEONLY_METADATA:
        {
            std::vector<simba_wstring> tableTypes;
            tableTypes.push_back(TABLE_TYPE_TABLE);
            tableTypes.push_back(TABLE_TYPE_VIEW);
            tableTypes.push_back(TABLE_TYPE_SYNONYM);
            if (m_settings.m_isTableTypeEnabled)
            {
                tableTypes.push_back(TABLE_TYPE_SYSTEM);
                tableTypes.push_back(TABLE_TYPE_TEMP);
            }
            return new DSITableTypeOnlyMetadataSource(in_restrictions, tableTypes);
        }

        case DSI_COLUMNS_METADATA:
        {
            return new OCIColumnsMetadataSource(in_restrictions, m_context, IsODBCVersion3(), m_settings, GetLog());
        }

        case DSI_COLUMN_PRIVILEGES_METADATA:
        {
            return new OCIColumnPrivilegesMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_PROCEDURES_METADATA:
        {
            return new OCIProceduresMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_PROCEDURES_COLUMNS_METADATA:
        {
            return new OCIProcedureColumnsMetadataSource(in_restrictions, m_context, IsODBCVersion3(), m_settings, GetLog());
        }

        case DSI_PRIMARY_KEYS_METADATA:
        {
            return new OCIPrimaryKeysMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_FOREIGN_KEYS_METADATA:
        {
            return new OCIForeignKeysMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_STATISTICS_METADATA:
        {
            return new OCIStatisticsMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_TABLE_PRIVILEGES_METADATA:
        {
            return new OCITablePrivilegesMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_TYPE_INFO_METADATA:
        {
            return new OCITypeInfoMetadataSource(in_restrictions, m_context, m_settings, GetLog());
        }

        case DSI_SPECIAL_COLUMNS_METADATA:
        {
            return new OCISpecialColumnsMetadataSource(in_restrictions, m_context, IsODBCVersion3(), m_settings, GetLog());
        }

        default:
        {
            return NULL;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//Add for auto IPD support. find the keywords "insert into <table name> values (...)" in order.
//Then we can match the "?" in bracket with columns in target table and get the metadata by sending
//a select query.
#define CHECK_KEYWORD()                                                                                 \
    if (i == keywordStartPos)                                                                           \
    {                                                                                                   \
        keywordStartPos++;                                                                              \
        if (!whereOrCaseFound)                                                                          \
        {                                                                                               \
            if (withFound)                                                                              \
            {                                                                                           \
                withQuery += sqlQuery[i];                                                               \
            }                                                                                           \
            else if (fromFound && (sqlQuery[i] != ')' || IniBracketSelectDeep <= bracketDeep))          \
            {                                                                                           \
                selectEndQuery += sqlQuery[i];                                                          \
            }                                                                                           \
       }                                                                                                \
    }                                                                                                   \
    else                                                                                                \
    {                                                                                                   \
        if (!insertFound)                                                                               \
        {                                                                                               \
            if (simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "insert", 6) == 0)                   \
            {                                                                                           \
                insertFound = true;                                                                     \
            }                                                                                           \
            else                                                                                        \
            {                                                                                           \
                if(!withFound)                                                                          \
                {                                                                                       \
                    if (i - keywordStartPos == 4 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "with", 4) == 0) \
                    {                                                                                   \
                        withFound = true;                                                               \
                    }                                                                                   \
                }                                                                                       \
                else if(!withAsFound)                                                                   \
                {                                                                                       \
                    if(i - keywordStartPos == 2 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "as", 2) == 0) \
                    {                                                                                   \
                        withAsFound = true;                                                             \
                    }                                                                                   \
                }                                                                                       \
                if(!whereOrCaseFound)                                                                   \
                {                                                                                       \
                    if((i - keywordStartPos == 5 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "where", 5) == 0) \
                        || (i - keywordStartPos == 4 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "case", 4) == 0)) \
                    {                                                                                   \
                        whereOrCaseFound = true;                                                        \
                        whereOrCaseBracketDeep = bracketDeep;                                           \
                    }                                                                                   \
                }                                                                                       \
                if(!selectFound)                                                                        \
                {                                                                                       \
                    if (i - keywordStartPos == 6 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "select", 6) == 0 && !withAsFound) \
                    {                                                                                   \
                        selectFound = true;                                                             \
                        withFound = false;                                                              \
                    }                                                                                   \
                }                                                                                       \
                else if(!fromFound)                                                                     \
                {                                                                                       \
                    if (i-keywordStartPos == 4 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "from", 4) == 0) \
                    {                                                                                   \
                        fromFound = true;                                                               \
                    }                                                                                   \
                    else if(!asFound)                                                                   \
                    {                                                                                   \
                        if (i - keywordStartPos == 2 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "as", 2) == 0) \
                        {                                                                               \
                            asFound = true;                                                             \
                        }                                                                               \
                    }                                                                                   \
                    else                                                                                \
                    {                                                                                   \
                        simba_string columnName = previousKeyword;                                      \
                        simba_string alias = sqlQuery.substr(keywordStartPos, i - keywordStartPos);     \
                        if('\"' == columnName[0])                                                       \
                        {                                                                               \
                            columnName = columnName.substr(1,columnName.length() - 2);                  \
                        }                                                                               \
                        else                                                                            \
                        {                                                                               \
                            StrToUpper(columnName);                                                     \
                        }                                                                               \
                        if('\"' == alias[0])                                                            \
                        {                                                                               \
                            alias = alias.substr(1,alias.length() - 2);                                 \
                        }                                                                               \
                        else                                                                            \
                        {                                                                               \
                            StrToUpper(alias);                                                          \
                        }                                                                               \
                        selectColumnNamesAlias[alias] = columnName;                                     \
                        asFound = false;                                                                \
                    }                                                                                   \
                }                                                                                       \
                else if(!whereOrCaseFound)                                                              \
                {                                                                                       \
                    if(sqlQuery[i] != ')' || IniBracketSelectDeep <= bracketDeep)                       \
                        selectEndQuery += sqlQuery.substr(keywordStartPos, i - keywordStartPos + 1);    \
                    else                                                                                \
                        selectEndQuery += sqlQuery.substr(keywordStartPos, i - keywordStartPos);        \
                }                                                                                       \
                if(withFound && !whereOrCaseFound)                                                      \
                {                                                                                       \
                    withQuery += sqlQuery.substr(keywordStartPos, i - keywordStartPos + 1);             \
                }                                                                                       \
                if(!isComplexQuery)                                                                     \
                {                                                                                       \
                    if (i-keywordStartPos == 3 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "all", 3) == 0) \
                    {                                                                                   \
                        if(simba_stricmp(previousKeyword.c_str(),"union") == 0)                         \
                        {                                                                               \
                            isComplexQuery = true;                                                      \
                        }                                                                               \
                    }                                                                                   \
                }                                                                                       \
            }                                                                                           \
        }                                                                                               \
        else if (!intoFound)                                                                            \
        {                                                                                               \
            if (simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "into", 4) == 0)                     \
            {                                                                                           \
                intoFound = true;                                                                       \
            }                                                                                           \
        }                                                                                               \
        else if (insertTableName.empty() || insertDotFound)                                             \
        {                                                                                               \
            insertDotFound = false;                                                                     \
            if (sqlQuery[keywordStartPos] == '\"')                                                      \
            {                                                                                           \
                int end = sqlQuery.find_first_of('\"', keywordStartPos + 1);                            \
                insertTableName.append(sqlQuery.substr(keywordStartPos, end - keywordStartPos + 1 ));   \
                keywordStartPos = end + 1;                                                              \
                if (simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "values", 6) == 0)               \
                {                                                                                       \
                    valuesFound = true;                                                                 \
                }                                                                                       \
            }                                                                                           \
            else                                                                                        \
            {                                                                                           \
                insertTableName.append(sqlQuery.substr(keywordStartPos, i - keywordStartPos));          \
            }                                                                                           \
        }                                                                                               \
        else if (!valuesFound)                                                                          \
        {                                                                                               \
            if (i-keywordStartPos == 6 && simba_strnicmp(sqlQuery.c_str() + keywordStartPos, "values", 6) == 0) \
            {                                                                                           \
                valuesFound = true;                                                                     \
            }                                                                                           \
        }                                                                                               \
        if(!asFound)                                                                                    \
        {                                                                                               \
            previousKeyword = sqlQuery.substr(keywordStartPos, i - keywordStartPos);                    \
        }                                                                                               \
        keywordStartPos = i + 1;                                                                        \
    }

AutoPtr<IQueryExecutor>OCIDataEngine::Prepare(const simba_wstring& in_sqlQuery,bool in_willCallPopulateParams)
{
    ENTRANCE_LOG(GetLog(), LOG_NAMESPACE, "OCIDataEngine", "Prepare");

    simba_string sqlQuery(in_sqlQuery.GetAsUTF8());
    simba_uint16 paramCount = 0;

    // If the application uses both ODBC and OCI parameter syntax in the same query, OCI parameters
    // will be named :np<namedParamNumber>. Parameter markers will be named :paramCount.
    // The reason a named parameter is not simply passed down as is is because its name might
    // conflict with a generated ODBC parameter.
    // eg the query INSERT INTO test values(?, :1) will not behave as expected because Prepare
    // will generate the parameter name :1 for the parameter marker. Renaming named parameters
    // will pass this query down as INSERT INTO test values(:1, :np1).
    simba_uint16 namedParamNumber = 0;

    // Map of named parameters in the original query to names generated by prepare.
    // Parameter consistency needs to be preserved. The query
    // INSERT INTO test values(:param1, :param1) should only have one parameter that gets mapped
    // to two columns. (At least this is the behavior of the Instant Client).
    std::map<simba_string, simba_string> namedParamMap;

    // This will hold the query in UTF-8 form an with ODBC parameter markers replaced with
    // OCI named parameters.
    simba_string modifiedQuery;
    modifiedQuery.reserve(sqlQuery.size() * 2);

    // Note: Oracle single quote characters can be escaped by writing a preceding single quote in
    // literals: http://docs.oracle.com/cd/B28359_01/appdev.111/b28370/literal.htm
    
    // For info on the below parser logic refer: http://confluence.simba.ad:8090/display/DrvrT/Oracle+Parser+Logic
    simba_size_t len = sqlQuery.length();
    bool inSingleQuotes = false;
    bool inDoubleQuotes = false;
    simba_size_t keywordStartPos = 0;
    bool insertFound = false;
    bool intoFound = false;
    bool selectFound = false;
    bool fromFound = false;
    bool asFound = false;
    bool withFound = false;
    bool withAsFound = false;
    bool whereOrCaseFound = false;
    bool valuesFound = false;
    bool insertDotFound = false;
    bool startColumnCounting = false;
    bool columnCountDone = false;
    bool startInsertColumnName = false;
    bool isComplexQuery = false;
    simba_uint16 bracketDeep = 0;
    simba_uint16 IniBracketSelectDeep = 0;
    simba_uint16 whereOrCaseBracketDeep = 0;    
    simba_string insertTableName = "";
    simba_string insertColumnName;
    simba_string previousKeyword;
    std::map<simba_uint16,simba_uint16> insertParamColumn;
    std::map<simba_string, simba_string> selectColumnNamesAlias;
    simba_int16 columnCounter = 0;
    simba_string selectQuery;
    simba_string withQuery = "";
    simba_string selectEndQuery = "";
    AutoPtr<DSIResultSetColumns> insertTableColumns;
    ub4 stmtType = 0;
    sword errCode;
    simba_size_t i;
        for (i = 0; i < len; ++i)
        {
            simba_char curChar = sqlQuery[i];
            switch (curChar)
            {
            case '\'':
            {
                if (!inDoubleQuotes)
                {
                    if (!inSingleQuotes)
                    {
                        inSingleQuotes = true;
                    }
                    else
                    {
                        // This complicated condition is to handle the special case where two 
                        // single-quote characters appear in a literal. Oracle allows this syntax 
                        // to escape a single-quote character. We advance the parser to the first
                        // non-quote character and count how many quote characters appeared.
                        // If it's an even number, each quote
                        simba_size_t nextNonQuotePos = sqlQuery.find_first_not_of('\'', i);
                        if (simba_string::npos == nextNonQuotePos)
                        {
                            nextNonQuotePos = sqlQuery.length();
                        }

                        simba_size_t numConsecutiveQuotes = nextNonQuotePos - i;
                        inSingleQuotes = (numConsecutiveQuotes % 2) == 0;
                        i += numConsecutiveQuotes - 1;
                        modifiedQuery.append(numConsecutiveQuotes, '\'');
                        continue;
                    }
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                modifiedQuery.append(1, '\'');
                break;
            }
            //[ORCL-850] : Removing \ to fix sonar bug
            case '.':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    CHECK_KEYWORD();
                    if (!valuesFound && !insertTableName.empty())
                    {
                        insertDotFound = true;
                        insertTableName.append(1, '.');
                    }

                }

                modifiedQuery.append(1, '.');
                //[ORCL-854] Fix for Altryx Insert Query issue for OracleODBC_2.0.7.1007
                if (startInsertColumnName)
                {
                    insertColumnName.append(1, '.');
                }

                break;
            }

            case '"':
            {
                if (!inSingleQuotes)
                {
                    inDoubleQuotes = !inDoubleQuotes;
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                modifiedQuery.append(1, '"');
                break;
            }

            // Handle ODBC parameter markers.
            case '?':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    modifiedQuery.append(":" + NumberConverter::ConvertUInt16ToString(++paramCount));
                    if (startColumnCounting && (1 == bracketDeep))
                    {
                        insertParamColumn[paramCount] = columnCounter;
                    }
                }
                else
                {
                    modifiedQuery.append(1, '?');
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                break;
            }

            // Handle OCI named parameters too.
            case ':':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    // MAINTENANCE NOTE:
                    // This code uses the syntax &(sqlQuery.c_str()[...] instead of just
                    // &sqlQuery[...] intentionally. If you use sqlQuery[i] and i is the length of
                    // the string, you'll get a crash instead of safely accessing the
                    // NUL-terminator.

                    // If the next character is an equal sign, this is a value assignment in Oracle
                    // PL/SQL (The syntax is ":="). This is not a parameter, so ignore.
                    if ('=' == sqlQuery.c_str()[i + 1])
                    {
                        modifiedQuery.append(1, ':');
                        continue;
                    }

                    // The documentation isn't very clear on what are valid named parameters,
                    // but they appear to be alphanumeric identifiers. Symbols such as @, or &
                    // get rejected by the Instant Client.
                    simba_string originalParamName;

                    // Otherwise, extract the parameter name and map it if necessary.
                    const simba_char* sqlQueryPtr = &(sqlQuery.c_str()[i + 1]);
                    while (IsAlphaNumeric(*sqlQueryPtr))
                    {
                        originalParamName.append(1, *sqlQueryPtr);
                        ++i;
                        ++sqlQueryPtr;
                    }

                    // An empty parameter name indicates that the query terminated with ":".
                    // This is invalid SQL so stop.
                    if (originalParamName.empty())
                    {
                        // TODO: Throw an exception here instead of just breaking the loop.
                        i += len;
                    }

                    // Check if this named parameter has been mapped already.
                    std::map<simba_string, simba_string>::iterator namedParamMapIter =
                        namedParamMap.find(originalParamName);

                    if (namedParamMapIter != namedParamMap.end())
                    {
                        // Use the existing name.
                        modifiedQuery.append(namedParamMapIter->second);
                    }
                    else
                    {
                        // Generate a new entry in the named parameter map and note that there
                        // is a distinctly new parameter.
                        simba_string mappedParamName(":np" + NumberConverter::ConvertUInt16ToString(++namedParamNumber));
                        namedParamMap.insert(std::pair<simba_string, simba_string>(originalParamName, mappedParamName));

                        ++paramCount;
                        modifiedQuery.append(mappedParamName);

                    }
                }
                else
                {
                    modifiedQuery.append(1, ':');
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                break;
            }

            case '{':
            {
                if (!inSingleQuotes && !inDoubleQuotes && i + 1 < len)
                {
                    // Handle ODBC escape sequences. No other way the '{' character can be used outside of quotes.
                    simba_size_t startOfSequence = sqlQuery.find_first_not_of(' ', i + 1);
                    if (simba_string::npos == startOfSequence)
                    {
                        break;
                    }

                    simba_size_t startOfData = sqlQuery.find(' ', startOfSequence);
                    if (simba_string::npos == startOfData)
                    {
                        break;
                    }

                    simba_size_t endOfSequence = sqlQuery.find('}', startOfData);
                    if (simba_string::npos == endOfSequence)
                    {
                        break;
                    }

                    // Now that we have the full sequence, we can copy that substring then advance the position.
                    // endOfSequence - 2 is used to trim off the trailing '}'.
                    modifiedQuery.append(sqlQuery.begin() + startOfData, sqlQuery.begin() + endOfSequence);
                    i = endOfSequence;
                }
                else
                {
                    modifiedQuery.append(1, curChar);
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                break;
            }

            case '/':
            {
                if (!inSingleQuotes && !inDoubleQuotes && i + 1 < len && '*' == sqlQuery[i + 1])
                {
                    //Ingore multiple line comment between /* and */
                    simba_size_t EndofComment = sqlQuery.find("*/", i + 2);
                    if (simba_string::npos == EndofComment)
                    {
                        modifiedQuery.append(sqlQuery, i, len - i);
                        i = len;                        
                    }
                    else
                    {
                        modifiedQuery.append(sqlQuery, i, EndofComment + 2 - i);
                        i = EndofComment + 1;                        
                    }
                }
                else
                {
                    modifiedQuery.append(1, curChar);
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }
                break;
            }

            case '-':
            {
                if (!inSingleQuotes && !inDoubleQuotes && i + 1 < len && '-' == sqlQuery[i + 1])
                {
                    //Ignore one line comment till the end of current line
                    simba_size_t EndofComment = sqlQuery.find_first_of("\r\n", i + 2);
                    if (simba_string::npos == EndofComment)
                    {
                        modifiedQuery.append(sqlQuery, i, len - i);
                        i = len;                        
                    }
                    else
                    {
                        modifiedQuery.append(sqlQuery, i,EndofComment + 2 - i);
                        i = EndofComment + 1;                        
                    }
                }
                else
                {
                    modifiedQuery.append(1, curChar);
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }
                break;
            }

            case ';':
            case '\t':
            case '\f':
            case '\v':
            case '\n':
            case '\r':
            case ' ':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    CHECK_KEYWORD();
                }

                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }
                modifiedQuery.append(1, curChar);
                break;
            }

            case '(':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    CHECK_KEYWORD();

                    if (!insertTableName.empty() && !valuesFound)
                    {
                        startInsertColumnName = true;
                    }

                    if (valuesFound && !columnCountDone && (0 == bracketDeep))
                    {
                        startColumnCounting = true;
                    }
                    bracketDeep++;

                    if (!selectFound && withQuery.empty())
                        IniBracketSelectDeep = bracketDeep;
                }
                else if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }
                modifiedQuery.append(1, curChar);
                break;
            }

            case ')':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    CHECK_KEYWORD();
                    if (0 == --bracketDeep && withAsFound)
                    {
                        withAsFound = false;
                    }

                    if (whereOrCaseFound && whereOrCaseBracketDeep > bracketDeep)
                    {
                        whereOrCaseFound = false;
                    }

                    if (startColumnCounting && !columnCountDone && (0 == bracketDeep))
                    {
                        startColumnCounting = false;
                        columnCountDone = true;
                    }

                    if (startInsertColumnName)
                    {
                        startInsertColumnName = false;
                    }
                }
                else if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                modifiedQuery.append(1, curChar);
                break;
            }

            case ',':
            {
                if (!inSingleQuotes && !inDoubleQuotes)
                {
                    CHECK_KEYWORD();
                    if(startColumnCounting && (1 == bracketDeep))
                        columnCounter++;
                }
                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }

                modifiedQuery.append(1, curChar);
                break;
            }

            default:
            {
                if (startInsertColumnName)
                {
                    insertColumnName.append(1, curChar);
                }
                modifiedQuery.append(1, curChar);
                break;
            }
            }
        }

        // If query end with table name, selectTableName will not be populated and hence call CHECK_KEYWORD
        CHECK_KEYWORD();

        // Remove trailing semi-colons for non-DECLARE and non-BEGIN statements. Note that the query should already
        // have been left-trimmed by ToNativeSQL.
        // (Does this apply to other statements?)
        bool isNotBeginOrDeclare = (simba_strnicmp(modifiedQuery.c_str(), "BEGIN", 5) != 0) &&
            (simba_strnicmp(modifiedQuery.c_str(), "DECLARE", 7) != 0);
        if (isNotBeginOrDeclare)
        {
            // This is invalid syntax for OCIStmtExecute() 
            // (returns ORA-00911: invalid character). Erase trailing white space as well.
            size_t lastValidChar = modifiedQuery.find_last_not_of("; \t\f\v\n\r");
            if (simba_string::npos == lastValidChar)
            {
                modifiedQuery.clear();
            }
            else
            {
                modifiedQuery.erase(lastValidChar + 1);
            }
        }

        if (m_settings.m_isStmtCacheEnabled)
        {
            m_connection->SetToCache(m_context, modifiedQuery);
        }
        else {
            errCode = OCIStmtPrepare2(
                m_context->m_svcHandle,
                &m_context->m_stmtHandle,
                m_context->m_errorHandle,
                reinterpret_cast<const text*>(modifiedQuery.c_str()),
                static_cast<ub4>(modifiedQuery.length()),
                NULL,
                0,
                OCI_NTV_SYNTAX,
                OCI_DEFAULT);
            CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        }

    // Get statement type to determine the type of result set.
    errCode = OCIAttrGet(
        m_context->m_stmtHandle,
        OCI_HTYPE_STMT,
        &stmtType,
        0,
        OCI_ATTR_STMT_TYPE,
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    AutoPtr<DSIResults> results(new DSIResults());
    switch (stmtType)
    {
    case OCI_STMT_INSERT:
    {
        // Get metadata of insert table only if there are parameters within values
        if (!insertParamColumn.empty())
        {
            // If columns names not specified explicitly in query then get all columns.
            selectQuery = "select " + (insertColumnName.empty() ? "*" : insertColumnName) + " from " + insertTableName;
            if (m_settings.m_isStmtCacheEnabled)
            {
                m_connection->UpdateCacheAndRelease(m_context);

                //prepare select query to get the metadata of the table
                errCode = OCIStmtPrepare2(
                    m_context->m_svcHandle,
                    &m_context->m_stmtHandle,
                    m_context->m_errorHandle,
                    reinterpret_cast<const text*>(selectQuery.c_str()),
                    static_cast<ub4>(selectQuery.length()),
                    NULL,
                    0,
                    OCI_NTV_SYNTAX,
                    OCI_DEFAULT);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

                insertTableColumns = MakeSelectListMDColumns();

                // Release the Select stmt handle
                errCode = OCIStmtRelease(m_context->m_stmtHandle, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
                m_context->m_stmtHandle = NULL;

                //prepare the insert query again with new stmthandle to continue the process
                m_connection->SetToCache(m_context, modifiedQuery);

            }
            else
            {
                errCode = OCIStmtRelease(m_context->m_stmtHandle, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
                m_context->m_stmtHandle = NULL;

                //prepare select query to get the metadata of the table
                errCode = OCIStmtPrepare2(
                    m_context->m_svcHandle,
                    &m_context->m_stmtHandle,
                    m_context->m_errorHandle,
                    reinterpret_cast<const text*>(selectQuery.c_str()),
                    static_cast<ub4>(selectQuery.length()),
                    NULL,
                    0,
                    OCI_NTV_SYNTAX,
                    OCI_DEFAULT);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

                insertTableColumns = MakeSelectListMDColumns();

                // Release the Select stmt handle
                errCode = OCIStmtRelease(m_context->m_stmtHandle, m_context->m_errorHandle, NULL, 0, OCI_DEFAULT);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
                m_context->m_stmtHandle = NULL;

                //prepare the insert query again with new stmthandle to continue the process
                errCode = OCIStmtPrepare2(
                    m_context->m_svcHandle,
                    &m_context->m_stmtHandle,
                    m_context->m_errorHandle,
                    reinterpret_cast<const text*>(modifiedQuery.c_str()),
                    static_cast<ub4>(modifiedQuery.length()),
                    NULL,
                    0,
                    OCI_NTV_SYNTAX,
                    OCI_DEFAULT);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
            }

        }

        results->AddResult(new DSISimpleRowCountResult(ROW_COUNT_UNKNOWN));

        
        break;

    }
    
    case OCI_STMT_SELECT:
    {
        DSIResultSetColumns* columns = MakeSelectListMDColumns();
        const simba_uint16 columnCount = columns->GetColumnCount();

        OCIStatement* statement = reinterpret_cast<OCIStatement*>(m_statement);
        
        // Calculate size of 1 row, excluding lob columns.
        //[ORCL-850] : Initializing the timestampFlag to fix Sonar bugs
        bool timestampFlag = false;
        const simba_uint32 rowSize = GetRowSize(columns, timestampFlag);

        results->AddResult(new OCISimpleResultSet(
            GetLog(),
            columns,
            m_context,
            rowSize,
            m_settings.m_bufferMemoryLimit != 0 ? m_settings.m_bufferMemoryLimit : DEFAULT_MEM_LIMIT,
            withQuery,
            selectEndQuery,
            selectColumnNamesAlias,
            timestampFlag,
            isComplexQuery,
            statement));

        break;
    }
        case OCI_STMT_UPDATE:
        case OCI_STMT_DELETE:
        case OCI_STMT_MERGE:
        case OCI_STMT_CREATE:
        case OCI_STMT_DROP:
        case OCI_STMT_ALTER:
        case OCI_STMT_BEGIN:
        case OCI_STMT_DECLARE:
        case OCI_STMT_EXPLAINPLAN:
        case OCI_STMT_UNKNOWN:
        {
            results->AddResult(new DSISimpleRowCountResult(ROW_COUNT_UNKNOWN));
            break;
        }

        case OCI_STMT_CALL:
        {
            // The row count is always 1 for stored procedures. Regardless of the number of rows 
            // that actually get modified, OCI always returns 0 for the OCI_ATTR_ROW_COUNT 
            // attribute for stored procedures and the InstantClient always returns 1. 
            // We return 0 to match the InstantClient behavior.
            //
            // Also, stored procedures are always row counts. Oracle doesn't really allow for
            // returning result sets -- instead you can have an output CURSOR parameter.
            results->AddResult(new DSISimpleRowCountResult(1));
            break;
        }

        default:
        {
            OCITHROWGEN1(
                "OCISQLStmtNotSupported", 
                NumberConverter::ConvertUInt32ToWString(stmtType));
        }
    }

    
    return AutoPtr<IQueryExecutor>(new OCIQueryExecutor(
        static_cast<OCIStatement*>(m_statement),
        m_context,
        results.Detach(), 
        sqlQuery,
        stmtType,
        paramCount,
        insertParamColumn,
        insertTableColumns,
        m_settings.m_useDynamicBindBuffer));
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint32 OCIDataEngine::GetRowSize(DSIResultSetColumns* in_columns, bool &out_timestampFlag) const
{
    const simba_uint16 columnCount = in_columns->GetColumnCount();
    simba_uint32 rowSize = 0;

    for (simba_uint16 i = 0; i < columnCount; ++i)
    {
        const SqlTypeMetadata& metadata = in_columns->GetColumn(i)->GetMetadata();
        IColumn* column = in_columns->GetColumn(i);
        /*SqlTypeMetadata* metadata = column->GetMetadata();*/
        //AutoPtr < SqlTypeMetadata>metadata;
        out_timestampFlag = false;

        switch (metadata.GetUserDataType())
        {
            case SQLT_NUM:
            {
                rowSize += (metadata.GetPrecision() + 50);
                break;
            }
            case SQLT_TIMESTAMP:
            case SQLT_DATE:
            case SQLT_TIMESTAMP_TZ:
            case SQLT_TIMESTAMP_LTZ:
            {
                //Multiplier is used inorder to accomodate the 
                //descriptors which are used to store the data
                rowSize += sizeof(OCIDateTime**) * OCI_DESCRIPTOR_ALLOCATOR;
                out_timestampFlag = true;
                break;
            }

            case SQLT_INTERVAL_DS:
            case SQLT_INTERVAL_YM:
            {
                rowSize += GetVarLengthBufferCellSize(metadata.GetSqlType(), 50);
                break;
            }

            default:
            {
                // Lob size is calculated during fetch
                if (!metadata.IsLOBType())
                {
                    rowSize += GetVarLengthBufferCellSize(
                        metadata.GetSqlType(),
                        /*column->GetColumnSize()*/
                        metadata.GetColumnSize());
                }
                break;
            }
        }
    }

    return rowSize;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_int16 OCIDataEngine::GetVarLengthBufferCellSize(
    simba_int16 in_sqlType, 
    simba_uint32 in_columnSize) const
{
    switch (in_sqlType)
    {
        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
        {
            return (in_columnSize + 1);
        }
        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
        {
            return (in_columnSize + 1) * OCI_MAX_NUM_BYTES_PER_CHAR;
        }

        case SQL_REAL:
        {
            return sizeof(simba_double32);
        }

        case SQL_FLOAT:
        case SQL_DOUBLE:
        {
            return sizeof(simba_double64);
        }

        default:
        {
            // Miscellaneous types. It's possible to bind non-character and binary types as strings.
            // Intervals are an example.
            return in_columnSize;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
SqlTypeMetadata* OCIDataEngine::GetTypeMetadata(simba_uint16 in_type, OCIParam* in_columnHdl)
{
    // Oracle OCI data types are defined in the OCI Header ocidfn.h
    switch (in_type)
    {
        case OCI_T_AFC:          /* ansi fixed char */
        {
            // create metadata with type SQL_WCHAR if it is NCharColumn or force SQL_WCHAR support is enabled
            // https://docs.oracle.com/en/database/oracle/oracle-database/23/adfns/odbc-driver.html#GUID-567FA71B-6DD8-434D-BEFC-B75ADB04411A
            if (IsNCharColumn(m_context, in_columnHdl) || (m_settings.m_isForcedSqlWcharSupportEnabled))
            {
                SqlTypeMetadata* metadata = 
                    SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                        SQL_WCHAR,
                        true,
                        TDW_BUFFER_ATTACHED);

                metadata->SetTypeName(OCI_TN_NCHAR);
                metadata->SetEncoding(OCI_WCHAR_ENCODING);
                return metadata;
            }

            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_CHAR,
                    true,
                    TDW_BUFFER_ATTACHED);

            metadata->SetTypeName(OCI_TN_CHAR);
            metadata->SetEncoding(OCI_CHAR_ENCODING);
            return metadata;
        }

        case OCI_T_NUM:          /* oracle numeric */
        case OCI_T_VNU:          /* NUM with preceding length byte */
        {
            // ToDo: review type here
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_NUM);
        }

        case OCI_T_INT:          /* integer */
        {
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                SQL_INTEGER);
        }

        case OCI_T_CLOB:         /* character lob */
        {
            if (IsNCharColumn(m_context, in_columnHdl))
            {
                SqlTypeMetadata* metadata = 
                    SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                        SQL_WLONGVARCHAR,
                        true,
                        TDW_BUFFER_OWNED);

                metadata->SetUserDataType(SQLT_CLOB);
                metadata->SetTypeName(OCI_TN_NCLOB);
                metadata->SetEncoding(OCI_WCHAR_ENCODING);

                return metadata;
            }

            // ToDo: review type here
            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    OCI_T_CLOB,
                    true,
                    TDW_BUFFER_OWNED);
            
            metadata->SetUserDataType(SQLT_CLOB);
            metadata->SetEncoding(OCI_CHAR_ENCODING);
            
            return metadata;
        }

        case OCI_T_LNG:          /* long */
        case OCI_T_LVC:          /* longer long (char) */
        {
            // create metadata with type SQL_WCHAR if it is NCharColumn or force SQL_WCHAR support is enabled
            // https://docs.oracle.com/en/database/oracle/oracle-database/23/adfns/odbc-driver.html#GUID-567FA71B-6DD8-434D-BEFC-B75ADB04411A
            if (IsNCharColumn(m_context, in_columnHdl) || (m_settings.m_isForcedSqlWcharSupportEnabled))
            {
                SqlTypeMetadata* metadata =
                    SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_WLONGVARCHAR,
                    true,
                    TDW_BUFFER_ATTACHED);

                metadata->SetUserDataType(SQLT_LNG);
                metadata->SetTypeName(OCI_TN_LONG);
                metadata->SetEncoding(OCI_WCHAR_ENCODING);

                return metadata;
            }
            else
            {
                // ToDo: review type here
                SqlTypeMetadata* metadata =
                    SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    OCI_T_LNG,
                    true,
                    TDW_BUFFER_ATTACHED);

                metadata->SetEncoding(OCI_CHAR_ENCODING);

                return metadata;
            }			
        }

        case OCI_T_CHR:          /* character string */
        case OCI_T_VCS:          /* variable character string */
        case OCI_T_AVC:          /* ansi variable char */
        {
            // create metadata with type SQL_WCHAR if it is NCharColumn or force SQL_WCHAR support is enabled
            // https://docs.oracle.com/en/database/oracle/oracle-database/23/adfns/odbc-driver.html#GUID-567FA71B-6DD8-434D-BEFC-B75ADB04411A
            if (IsNCharColumn(m_context, in_columnHdl) || (m_settings.m_isForcedSqlWcharSupportEnabled))
            {
                SqlTypeMetadata* metadata = 
                    SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                        SQL_WVARCHAR,
                        true,
                        TDW_BUFFER_ATTACHED);

                metadata->SetTypeName(OCI_TN_NVARCHAR2);
                metadata->SetEncoding(OCI_WCHAR_ENCODING);
                return metadata;
            }

            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_VARCHAR,
                    true,
                    TDW_BUFFER_ATTACHED);

            metadata->SetTypeName(OCI_TN_VARCHAR2);
            metadata->SetEncoding(OCI_CHAR_ENCODING);
            return metadata;
        }

        case OCI_T_DAT:          /* date in oracle format */
        case OCI_T_DATE:         /* ANSI date */
        {
            // ToDo: review type here
            SqlTypeMetadata* typeMeta = SqlTypeMetadataFactorySingleton::GetInstance()->
                CreateNewSqlTypeMetadata(OCI_T_TIMESTAMP);
            typeMeta->SetTypeName(OCI_TN_DATE);
            typeMeta->SetLocalTypeName(OCI_TN_DATE);

            return typeMeta;
        }

        case OCI_T_ODT:          /* OCIDate type */
        case OCI_T_TIME:         /* Time */
        case OCI_T_TIME_TZ:      /* Time with time zone */
        case OCI_T_TIMESTAMP:    /* Timestamp */
        {
            // ToDo: review type here
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_TIMESTAMP);
        }

        case OCI_T_TIMESTAMP_LTZ:/* Timestamp with local time zone */
        {
            // ToDo: review type here
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_TIMESTAMP_LTZ);
        }

        case OCI_T_TIMESTAMP_TZ: /* Timestamp with time zone */
        {
            // ToDo: review type here
           return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_TIMESTAMP_TZ);
        }

        case OCI_T_INTERVAL_YM:  /* interval year to month */
        {
            // ToDo: review type here
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_INTERVAL_YM);
        }

        case OCI_T_INTERVAL_DS:  /* interval day to second */
        {
            // ToDo: review type here
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_INTERVAL_DS);
        }

        case OCI_T_UIN:  		/* unsigned integer */
        {
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                SQL_INTEGER,
                true);
        }

        case OCI_T_IBFLOAT:      /* binary float canonical */
        {
            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_REAL);
            metadata->SetTypeName(OCI_TN_BINARYFLOAT);
            metadata->SetColumnSize(REAL_PRECISION);
            return metadata;
        }

        case OCI_T_BFLOAT:       /* native binary float */
        {
            SqlTypeMetadata* metadata =
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_REAL);
            metadata->SetColumnSize(REAL_PRECISION);
            return metadata;
        }

        case OCI_T_IBDOUBLE:     /* binary double canonical */
        case OCI_T_BDOUBLE:      /* native binary double */
        case OCI_T_FLT:          /* floating point number */
        {
            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_DOUBLE);
            metadata->SetTypeName(OCI_TN_BINARYDOUBLE);
            metadata->SetColumnSize(DOUBLE_FLOAT_PRECISION);
            return metadata;
        }
            
        case OCI_T_BIN:          /* binary data */
        {
            // Note that although OCI_T_BIN is technically fixed length binary, OCI returns this data
            // type for RAW, which is a variable length type.
            SqlTypeMetadata* metadata = SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                SQL_VARBINARY,
                true,
                TDW_BUFFER_ATTACHED);
            metadata->SetTypeName(OCI_TN_RAW);
            metadata->SetUserDataType(SQLT_BIN);

            return metadata;
        }

        case OCI_T_VBI:          /* binary in VCS format */
        {
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                SQL_VARBINARY,
                true,
                TDW_BUFFER_ATTACHED);
        }

        case OCI_T_BFILEE:       /* binary file lob */
        {
            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_LONGVARBINARY,
                    true,
                    TDW_BUFFER_OWNED);
            metadata->SetUserDataType(SQLT_BFILEE);
            return metadata;
        }

        case OCI_T_BLOB:         /* Binary lob */
        {
            SqlTypeMetadata* metadata = 
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_LONGVARBINARY,
                    true,
                    TDW_BUFFER_OWNED);
            metadata->SetUserDataType(SQLT_BLOB);
            metadata->SetTypeName(OCI_TN_BLOB);
            return metadata;
        }

        case OCI_T_LBI:          /* long binary */
        case OCI_T_LVB:          /* longer long binary */
        {
            SqlTypeMetadata* metadata =
                SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                    SQL_LONGVARBINARY,
                    true,
                    TDW_BUFFER_ATTACHED);
            metadata->SetUserDataType(SQLT_LBI);
            metadata->SetTypeName(OCI_TN_LONGRAW);
            return metadata;
        }

        case OCI_T_RDD:          /* rowid descriptor */
        case OCI_T_RID:          /* rowid descriptor */
        {
            // ToDo: review type here
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                OCI_T_RDD,
                true,
                TDW_BUFFER_ATTACHED);
        }

        case OCI_T_NTY:          /* named object */
        {
            // Report this type as binary, but we won't return anything properly.
            return SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                SQL_LONGVARBINARY,
                true,
                TDW_BUFFER_ATTACHED);
        }

        case OCI_T_CFILEE:       /* character file lob */
        case OCI_T_STR:          /* zero terminated string */
        case OCI_T_VST:          /* OCIString type */
        case OCI_T_PDN:          /* Packed decimal numeric */
        case OCI_T_NON:          /* Null/empty PCC Descriptor entry */
        case OCI_T_SLS:          /* display sign leading separate */        
        case OCI_T_CUR:          /* cursor */
        case OCI_T_LAB:          /* label */
        case OCI_T_OSL:          /* os label */
        case OCI_T_REF:          /* ref */
        case OCI_T_RSET:         /* result set */
        case OCI_T_NCO:          /* named collection (varray or nested table) */
        case OCI_T_PNTY:         /* pl/sql representation of named types */
        default:
        {
            OCITHROWGEN1("OCISQLDataTypeNotSupported", NumberConverter::ConvertToWString(in_type));
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
DSIResultSetColumns* OCIDataEngine::MakeSelectListMDColumns()
{
    AutoPtr<DSIResultSetColumns> columns(new DSIResultSetColumns());

    // Describe the query.
    sword errCode = OCIStmtExecute(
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

    // Get the number of columns in the query.
    ub4 numCols = 0;
    errCode = OCIAttrGet(
        m_context->m_stmtHandle, 
        OCI_HTYPE_STMT, 
        &numCols, 
        NULL, 
        OCI_ATTR_PARAM_COUNT, 
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    // Retrieve the metadata for each column.
    for (ub4 i = 1; i <= numCols; ++i)
    {
        // Initialize the table columns.
        AutoPtr<DSIColumnMetadata> colMeta(new DSIColumnMetadata());
        colMeta->m_unnamed = false;

        // Get the parameter for column i.
        OCIParam* columnHandle = NULL;
        errCode = OCIParamGet(
            m_context->m_stmtHandle, 
            OCI_HTYPE_STMT, 
            m_context->m_errorHandle, 
            reinterpret_cast<void**>(&columnHandle), 
            i);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        // Get data type for the i'th column.
        ub2 dataType = 0;
        errCode = OCIAttrGet(
            columnHandle, 
            OCI_DTYPE_PARAM, 
            &dataType, 
            NULL, 
            OCI_ATTR_DATA_TYPE, 
            m_context->m_errorHandle);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        // Check if length is in terms of chars or in bytes.
        ub4 charSemantics = 0;
        errCode = OCIAttrGet(
            columnHandle, 
            OCI_DTYPE_PARAM, 
            &charSemantics, 
            NULL, 
            OCI_ATTR_CHAR_USED, 
            m_context->m_errorHandle);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        //if (charSemantics)
        //{
        //   ;
        //    // Length is in terms of characters.
        //    errCode = OCIAttrGet(
        //        columnHandle, 
        //        OCI_DTYPE_PARAM, 
        //        &(colMeta->m_charOrBinarySize),
        //        NULL, 
        //        OCI_ATTR_CHAR_SIZE, 
        //        m_context->m_errorHandle);
        //    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        //}
        //else
        //{
        //    // Length is in terms of bytes.
        //    errCode = OCIAttrGet(
        //        columnHandle, 
        //        OCI_DTYPE_PARAM, 
        //        &(colMeta->m_charOrBinarySize), 
        //        NULL, 
        //        OCI_ATTR_DATA_SIZE, 
        //        m_context->m_errorHandle);
        //    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        //}

        // Get the name of the column.
        text* columnName = NULL;
        ub4 columnNameLen = 0;
        errCode = OCIAttrGet(
            columnHandle, 
            OCI_DTYPE_PARAM, 
            &columnName, 
            &columnNameLen, 
            OCI_ATTR_NAME, 
            m_context->m_errorHandle);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        simba_wstring colNameW(
            reinterpret_cast<const simba_byte*>(columnName), 
            columnNameLen, 
            OCI_CHAR_ENCODING);

        colMeta->m_name.Swap(colNameW);

        colMeta->m_label = colMeta->m_name;
       
        // Get the schema name of the column.
        text* schemaName = NULL;
        ub4 schemaNameLen = 0;
        errCode = OCIAttrGet(
            columnHandle, 
            OCI_DTYPE_PARAM, 
            &schemaName, 
            &schemaNameLen, 
            OCI_ATTR_SCHEMA_NAME, 
            m_context->m_errorHandle);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        simba_wstring schemaNameW(
            reinterpret_cast<const simba_byte*>(schemaName), 
            schemaNameLen, 
            OCI_CHAR_ENCODING);

        colMeta->m_schemaName.Swap(schemaNameW);

        // Get the nullability of the column.
        ub1 isNullable = 0;
        errCode = OCIAttrGet(
            columnHandle, 
            OCI_DTYPE_PARAM, 
            &isNullable, 
            NULL, 
            OCI_ATTR_IS_NULL, 
            m_context->m_errorHandle);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        if (isNullable)
        {
            colMeta->m_nullable = DSI_NULLABLE;
        }
        else
        {
            colMeta->m_nullable = DSI_NO_NULLS;
        }

        // Adjust from SQLT to OCI_T
        dataType += OCI_T_SHIFT_FACTOR;

        // Create the SQLTypeMetadata object.
        AutoPtr<SqlTypeMetadata> typeMeta(GetTypeMetadata(dataType, columnHandle));

        // Populate type-specific fields.
        switch (dataType)
        {
            case OCI_T_NUM:
            {
                // Get the precision and scale of number types.
                sb1 scale;
                ub2 precision;

                errCode = OCIAttrGet(
                    columnHandle,
                    OCI_DTYPE_PARAM,
                    &scale,
                    NULL,
                    OCI_ATTR_SCALE,
                    m_context->m_errorHandle);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);
        
                errCode = OCIAttrGet(
                    columnHandle,
                    OCI_DTYPE_PARAM,
                    &precision,
                    NULL,
                    OCI_ATTR_PRECISION,
                    m_context->m_errorHandle);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);


                if (-127 == scale || 0 == precision)
                {
                    // precision = 0 from Oracle indicate that it is a NUMBER 
                    // column defined with out p and s which is mapped to FLOAT type.
                    // scale = -127 and precision != 0 indicate that the column is a FLOAT type.
                    // In that case we map it to SQL_DOUBLE.
                    typeMeta.Attach(NULL);
                    typeMeta.Attach(
                        SqlTypeMetadataFactorySingleton::GetInstance()->CreateNewSqlTypeMetadata(
                            SQL_FLOAT));
                    typeMeta->SetTypeName(OCI_TN_FLOAT);
                    typeMeta->SetColumnSize(DOUBLE_FLOAT_PRECISION);
                    break;
                }
                else if ((38 != precision) &&
                         (scale > precision))
                {
                    typeMeta->SetScale(precision);
                }
                else
                {
                    typeMeta->SetScale(scale);
                }


                if (0 == precision)
                {
                    // Use the default max precision if set to 0.
                    typeMeta->SetPrecision(DECIMAL_PRECISION);
                }
                else
                {
                    typeMeta->SetPrecision(static_cast<simba_int16>(precision));
                }

                typeMeta->SetTypeName(OCI_TN_NUMBER);
                break;
            }

            case OCI_T_DAT:
            {
                // Dates have no fractional seconds.
                typeMeta->SetPrecision(0);
                break;
            }

            case OCI_T_TIMESTAMP:
            case OCI_T_TIMESTAMP_TZ:
            case OCI_T_TIMESTAMP_LTZ:
            {
                // Get the scale of timestamp types.
                sb1 scale;

                errCode = OCIAttrGet(
                    columnHandle,
                    OCI_DTYPE_PARAM,
                    &scale,
                    NULL,
                    OCI_ATTR_SCALE,
                    m_context->m_errorHandle);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

                // Scale for Oracle is used as precision for the timestamp type.
                typeMeta->SetPrecision(static_cast<simba_int16>(scale));
                break;
            }

            case OCI_T_INTERVAL_YM:
            case OCI_T_INTERVAL_DS:
            {
                ub1 leadingPrecision;
                ub1 fractionalSecondsPrecision;

                errCode = OCIAttrGet(
                    columnHandle,
                    OCI_DTYPE_PARAM,
                    &leadingPrecision,
                    NULL,
                    OCI_ATTR_LFPRECISION,
                    m_context->m_errorHandle);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

                errCode = OCIAttrGet(
                    columnHandle,
                    OCI_DTYPE_PARAM,
                    &fractionalSecondsPrecision,
                    NULL,
                    OCI_ATTR_FSPRECISION,
                    m_context->m_errorHandle);
                CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

                typeMeta->SetPrecision(fractionalSecondsPrecision);
                typeMeta->SetLength(leadingPrecision);
                break;
            }

            case OCI_T_RDD:
            {
                // The length is not the same as the reported size since it's converted to char.
                assert(SIMBA_UINT32_MAX >= typeMeta->GetLength());
                /*colMeta->m_charOrBinarySize = 
                    static_cast<simba_uint32>(typeMeta->GetLengthOrIntervalPrecision());*/
                break;
            }
            case OCI_T_LBI:
            case OCI_T_LNG:
            case OCI_T_LVC:
            case OCI_T_LVB:
            case OCI_T_BLOB:
            case OCI_T_CLOB:
            case OCI_T_BFILEE:
            case OCI_T_CFILEE:
            {
                simba_uint32 octetLength = SIMBA_INT32_MAX;
                if (typeMeta->IsWideCharacterType())
                {
                    octetLength /= EncodingInfo::GetNumBytesInCodeUnit(typeMeta->GetEncoding());
                }
                /*colMeta->m_charOrBinarySize = octetLength;*/
                typeMeta->SetLength(octetLength);
                break;
            }

            default:
            {
                break; // Do nothing.
            }
        }

        // Free the column parameter.
        errCode = OCIDescriptorFree(columnHandle, OCI_DTYPE_PARAM);
        CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

        //columns->AddColumn(new DSIResultSetColumn(typeMeta.Detach(), colMeta.Detach()));
        columns->AddColumn(new DSIResultSetColumn(typeMeta, colMeta));
    }

    return columns.Detach();
}