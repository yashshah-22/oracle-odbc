// =================================================================================================
///  @file OCITablesMetadataSource.cpp
///
///  Implementation of the class OCITablesMetadataSource.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCITablesMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

#include <algorithm>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Table types
static const simba_int32 TABLE = 0;
static const simba_int32 VIEW = 1;
static const simba_int32 SYNONYM = 2;
static const simba_int32 SYSTEM = 3;
static const simba_int32 TEMPORARY = 4;
static const simba_int32 TYPE_COUNT = 5;
        
// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCITablesMetadataSource::OCITablesMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context,
    bool in_isTableTypeEnabled) :    
        OCIMetadataSource(in_restrictions, in_context),
        m_schemaName(in_context),
        m_tableName(in_context)
{
    if (in_isTableTypeEnabled)
    {
        GenerateQueryWithTableTypeEnabled(in_restrictions);
    }
    else
    {
        GenerateQuery(in_restrictions);  
    }
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCITablesMetadataSource::~OCITablesMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCITablesMetadataSource::GetMetadata(
    DSIOutputMetadataColumnTag in_columnTag, 
    SqlData* in_data, 
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    switch (in_columnTag)
    {
        case DSI_CATALOG_NAME_COLUMN_TAG:
        {
            in_data->SetNull(true);
            return false;
        }

        case DSI_SCHEMA_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_schemaName, in_data, in_offset, in_maxSize);
        }

        case DSI_TABLE_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_tableName, in_data, in_offset, in_maxSize);
        }

        case DSI_TABLE_TYPE_COLUMN_TAG:
        {
            assert(!IsNull(m_tableType));
            switch (m_tableType.first)
            {
                case TABLE:
                {
                    return DSITypeUtilities::OutputWVarCharStringData(
                        &TABLE_TYPE_TABLE,
                        in_data,
                        in_offset,
                        in_maxSize);
                }   
                
                case VIEW:
                {
                    return DSITypeUtilities::OutputWVarCharStringData(
                        &TABLE_TYPE_VIEW,
                        in_data,
                        in_offset,
                        in_maxSize);
                }
                
                case SYNONYM:
                {
                    return DSITypeUtilities::OutputWVarCharStringData(
                        &TABLE_TYPE_SYNONYM,
                        in_data,
                        in_offset,
                        in_maxSize);
                }

                case SYSTEM:
                {
                    return DSITypeUtilities::OutputWVarCharStringData(
                        &TABLE_TYPE_SYSTEM,
                        in_data,
                        in_offset,
                        in_maxSize);
                }

                case TEMPORARY:
                {
                    return DSITypeUtilities::OutputWVarCharStringData(
                        &TABLE_TYPE_TEMP,
                        in_data,
                        in_offset,
                        in_maxSize);
                }

                default:
                {
                    in_data->SetNull(true);
                    return false;
                }
            }
        }

        case DSI_REMARKS_COLUMN_TAG:
        {
            in_data->SetNull(true);
            return false;
        }

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITablesMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
{	
    // The typeflags tell us what types of table have been requested
    // TABLE = 0
    // VIEW = 1

    // This array should be the size of the # of table types supported by the driver (currently 2)
    bool typeFlags[3];

    // By default, select all table types
    typeFlags[TABLE] = typeFlags[VIEW] = typeFlags[SYNONYM] = true;

    DSIMetadataRestrictions::const_iterator itr = in_restrictions.find(DSI_TABLE_TYPE_COLUMN_TAG);
    if ((itr != in_restrictions.end()) && (!itr->second.IsEmpty()))
    {
        //clear type flags to set them according to user input
        typeFlags[TABLE] = typeFlags[VIEW] = typeFlags[SYNONYM] = false;

        // We need to search the message in upper case in order to match correctly with the 
        // TABLE_TYPE constants
        simba_wstring tableTypeList = itr->second;

        simba_int32 pos = 0;
        simba_wstring token;

        while (pos != SIMBA_NPOS)
        {
            token = tableTypeList.Tokenize(pos, L",");
            token.Trim();
            //remove '' from beginning and end
            simba_int32 length = token.GetLength();
            if ((length >= 2) && (token.CharAt(0) == '\'') && (token.CharAt(length - 1)) == '\'')
            {
                token = token.Substr(1, length - 2);
            }

            // Search for SQL_ALL_TABLE_TYPES.
            if (token.IsEqual(SQL_ALL_TABLE_TYPES))
            {
                typeFlags[TABLE] = TRUE;
                typeFlags[VIEW] = TRUE;
                typeFlags[SYNONYM] = TRUE;
                break;
            }
            else if (token.IsEqual(TABLE_TYPE_TABLE, false))
            {
                typeFlags[TABLE] = TRUE;
            }
            else if (token.IsEqual(TABLE_TYPE_VIEW, false))
            {
                typeFlags[VIEW] = TRUE;
            }
            else if (token.IsEqual(TABLE_TYPE_SYNONYM, false))
            {
                typeFlags[SYNONYM] = TRUE;
            }
        }
    }

    // Append the schema restriction if it's present.
    simba_wstring whereClause;
    itr = in_restrictions.find(DSI_SCHEMA_NAME_COLUMN_TAG);
    if (itr != in_restrictions.end())
    {
        if (!itr->second.IsEmpty())
        {
            whereClause += L"AND ALL_TABLES.OWNER LIKE '";
            simba_wstring schema = itr->second;
            schema.Replace("'", "''");
            whereClause += schema;
            whereClause += "'";
        }
    }

    // Append the table restriction if it's present.
    itr = in_restrictions.find(DSI_TABLE_NAME_COLUMN_TAG);
    if (itr != in_restrictions.end())
    {
        if (!itr->second.IsEmpty())
        {
            whereClause += L"AND ALL_TABLES.TABLE_NAME LIKE '";
            simba_wstring table = itr->second;
            table.Replace("'", "''");
            whereClause += table;
            whereClause += "'";
        }
    }

    //keep the original value for multiple replacements
    simba_wstring originalWhereClause = whereClause;

    // Now we construct the query.
    m_query = SQLTABLES_BEGINQUERY;

    bool hasFlagSet = false;

    // Add the SELECT - FROM ALL_TABLES clause.
    if (typeFlags[TABLE])
    {
        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_TABLES;
        m_query += whereClause;
        hasFlagSet = true;
    }

    // Add the SELECT - FROM ALL_VIEWS clause.
    if (typeFlags[VIEW])
    {
        // Add a UNION clause if this isn't the first case.
        if (hasFlagSet)
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_VIEWS;
        whereClause.Replace(L"ALL_TABLES", L"ALL_VIEWS");
        whereClause.Replace(L"TABLE_NAME", L"VIEW_NAME");
        m_query += whereClause;
        hasFlagSet = true;
    }

    // Add the SELECT - FROM ALL_SYNONYMS clause.
    if (typeFlags[SYNONYM])
    {
        // Add a UNION clause if this isn't the first case.
        if (hasFlagSet)
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause for table synonyms.
        m_query += SQLTABLES_QUERY_ALL_TABLE_SYNONYMS;
        whereClause = originalWhereClause;
        whereClause.Replace(L"ALL_TABLES", L"ALL_SYNONYMS");
        whereClause.Replace(L"TABLE_NAME", L"SYNONYM_NAME");
        m_query += whereClause;

        m_query += " UNION ";

        // Add the main select statement and where clause for view synonyms.
        m_query += SQLTABLES_QUERY_ALL_VIEW_SYNONYMS;
        m_query += whereClause;
        hasFlagSet = true;
    }

    //If no valid table type is set, use query for unknown type to generate empty result
    if (!hasFlagSet)
    {
        m_query += SQLTABLES_QUERY_UNKNOWN_TYPE;
    }

    m_query += SQLTABLES_ENDQUERY;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITablesMetadataSource::GenerateQueryWithTableTypeEnabled(DSIMetadataRestrictions& in_restrictions)
{
    // The typeflags tell us what types of table have been requested
    // TABLE = 0
    // VIEW = 1

    // This array should be the size of the # of table types supported by the driver (currently 2)
    bool typeFlags[TYPE_COUNT];

    // By default, select all table types
    simba_memset(typeFlags, true, sizeof(typeFlags));

    DSIMetadataRestrictions::const_iterator itr = in_restrictions.find(DSI_TABLE_TYPE_COLUMN_TAG);
    if ((itr != in_restrictions.end()) && (!itr->second.IsEmpty()))
    {
        //clear type flags to set them according to user input
        simba_memset(typeFlags, false, sizeof(typeFlags));

        // We need to search the message in upper case in order to match correctly with the 
        // TABLE_TYPE constants
        simba_wstring tableTypeList = itr->second;

        simba_int32 pos = 0;
        simba_wstring token;

        while (pos != SIMBA_NPOS)
        {
            token = tableTypeList.Tokenize(pos, L",");
            token.Trim();
            //remove '' from beginning and end
            simba_int32 length = token.GetLength();
            if ((length >= 2) && (token.CharAt(0) == '\'') && (token.CharAt(length - 1)) == '\'')
            {
                token = token.Substr(1, length - 2);
            }

            // Search for SQL_ALL_TABLE_TYPES.
            if (token.IsEqual(SQL_ALL_TABLE_TYPES))
            {
                simba_memset(typeFlags, true, sizeof(typeFlags));
                break;
            }
            else if (token.IsEqual(TABLE_TYPE_TABLE, false))
            {
                typeFlags[TABLE] = TRUE;
            }
            else if (token.IsEqual(TABLE_TYPE_VIEW, false))
            {
                typeFlags[VIEW] = TRUE;
            }
            else if (token.IsEqual(TABLE_TYPE_SYNONYM, false))
            {
                typeFlags[SYNONYM] = TRUE;
            }
            else if (token.IsEqual(TABLE_TYPE_SYSTEM, false))
            {
                typeFlags[SYSTEM] = TRUE;
            }
            else if (token.IsEqual(TABLE_TYPE_TEMP, false))
            {
                typeFlags[TEMPORARY] = TRUE;
            }
        }
    }

    // Append the schema restriction if it's present.
    simba_wstring whereClause;
    itr = in_restrictions.find(DSI_SCHEMA_NAME_COLUMN_TAG);
    if (itr != in_restrictions.end())
    {
        if (!itr->second.IsEmpty())
        {
            whereClause += L"ALL_TABLES.OWNER LIKE '";
            simba_wstring schema = itr->second;
            schema.Replace("'", "''");
            whereClause += schema;
            whereClause += "'";
        }
    }

    // Append the table restriction if it's present.
    itr = in_restrictions.find(DSI_TABLE_NAME_COLUMN_TAG);
    if (itr != in_restrictions.end())
    {
        if (!itr->second.IsEmpty())
        {
            if (!whereClause.IsEmpty())
            {
                // Append an AND to join to the previous condition.
                whereClause += L" AND ";
            }

            whereClause += L"ALL_TABLES.TABLE_NAME LIKE '";
            simba_wstring table = itr->second;
            table.Replace("'", "''");
            whereClause += table;
            whereClause += "'";
        }
    }

    //keep the original value for multiple replacements
    simba_wstring originalWhereClause = whereClause;

    // Now we construct the query.
    m_query = SQLTABLES_BEGINQUERY;

    bool hasFlagSet = false;

    // Add the SELECT for TABLE type.
    if (typeFlags[TABLE])
    {
        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_TABLES_TABLE_TYPE;
        m_query += whereClause;
        hasFlagSet = true;
    }

    // Add the SELECT for SYSTEM TABLE type.
    if (typeFlags[SYSTEM])
    {
        // Add a UNION clause if this isn't the first case.
        if (hasFlagSet)
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_TABLES_SYSTEM_TYPE;
        m_query += whereClause;
        hasFlagSet = true;
    }

    // Add the SELECT for GLOBAL TEMPORARY type.
    if (typeFlags[TEMPORARY])
    {
        // Add a UNION clause if this isn't the first case.
        if (hasFlagSet)
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_TABLES_TEMPORARY_TYPE;
        m_query += whereClause;
        hasFlagSet = true;
    }

    // Add the SELECT - FROM ALL_VIEWS clause.
    if (typeFlags[VIEW])
    {
        // Add a UNION clause if this isn't the first case.
        if (hasFlagSet)
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_VIEWS;
        whereClause.Replace(L"ALL_TABLES", L"ALL_VIEWS");
        whereClause.Replace(L"TABLE_NAME", L"VIEW_NAME");
        m_query += whereClause;
        hasFlagSet = true;
    }

    // Add the SELECT - FROM ALL_SYNONYMS clause.
    if (typeFlags[SYNONYM])
    {
        // Add a UNION clause if this isn't the first case.
        if (hasFlagSet)
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause for table synonyms.
        m_query += SQLTABLES_QUERY_ALL_TABLE_SYNONYMS;
        whereClause = originalWhereClause;
        whereClause.Replace(L"ALL_TABLES", L"ALL_SYNONYMS");
        whereClause.Replace(L"TABLE_NAME", L"SYNONYM_NAME");
        m_query += whereClause;

        m_query += " UNION ";

        // Add the main select statement and where clause for view synonyms.
        m_query += SQLTABLES_QUERY_ALL_VIEW_SYNONYMS;
        m_query += whereClause;
        hasFlagSet = true;
    }

    //If no valid table type is set, use query for unknown type to generate empty result
    if (!hasFlagSet)
    {
        m_query += SQLTABLES_QUERY_UNKNOWN_TYPE;
    }

    m_query += SQLTABLES_ENDQUERY;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITablesMetadataSource::InitializeData()
{
    ExecDirectQuery();

    m_schemaName.Set(1);
    m_tableName.Set(2);
    BindIntColumn(m_tableType, 3);
}
