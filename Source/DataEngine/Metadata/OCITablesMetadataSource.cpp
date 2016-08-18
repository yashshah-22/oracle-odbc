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
        
// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCITablesMetadataSource::OCITablesMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context) :    
        OCIMetadataSource(in_restrictions, in_context),
        m_schemaName(in_context),
        m_tableName(in_context)
{
    GenerateQuery(in_restrictions);  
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
    bool typeFlags[2];

    // By default, select all table types
    typeFlags[TABLE] = typeFlags[VIEW] = true;


    DSIMetadataRestrictions::const_iterator itr = in_restrictions.find(DSI_TABLE_TYPE_COLUMN_TAG);
    if (itr != in_restrictions.end())
    {
        // We need to search the message in upper case in order to match correctly with the 
        // TABLE_TYPE constants
        simba_wstring tableTypeList = itr->second;
        tableTypeList.ToUpper();

        // Search for SQL_ALL_TABLE_TYPES.
        if (tableTypeList.Find(SQL_ALL_TABLE_TYPES) != SIMBA_NPOS) {
            typeFlags[TABLE] = TRUE;
            typeFlags[VIEW] = TRUE;
        }
        else {
            // Search for the "TABLE" string.
            typeFlags[TABLE] = (tableTypeList.Find(TABLE_TYPE_TABLE) != SIMBA_NPOS);

            // Search for the "VIEW" string.
            typeFlags[VIEW] = (tableTypeList.Find(TABLE_TYPE_VIEW) != SIMBA_NPOS);
        }

        // Make sure that some table type is true, because if this restriction exists then the 
        // TABLE_TYPE field was not empty.
        if ((typeFlags + sizeof(typeFlags)) == std::find(typeFlags, typeFlags + sizeof(typeFlags), true))
        {
            // If there is no true value in the type flags, then the user entered some unsupported 
            // type and we should throw an error.
            OCITHROWGEN1("OCIInvalidTableType", tableTypeList);
        }
    }

    // Append the schema restriction if it's present.
    simba_wstring whereClause;
    itr = in_restrictions.find(DSI_SCHEMA_NAME_COLUMN_TAG);
    if (itr != in_restrictions.end())
    {
        if (!itr->second.IsEmpty())
        {
            whereClause += L"OWNER LIKE '";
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

            whereClause += L"TABLE_NAME LIKE '";
            simba_wstring table = itr->second;
            table.Replace("'", "''");
            whereClause += table;
            whereClause += "'";
        }
    }

    // If the where clause is not empty, add WHERE to the beginning.
    if (!whereClause.IsEmpty())
    {
        whereClause = "WHERE " + whereClause;
    }

    // Now we construct the query.
    m_query = SQLTABLES_BEGINQUERY;

    // Add the SELECT - FROM ALL_TABLES clause.
    if (typeFlags[TABLE])
    {
        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_TABLES;
        m_query += whereClause;
    }

    // Add the SELECT - FROM ALL_VIEWS clause.
    if (typeFlags[VIEW])
    {
        // Add a UNION clause if this isn't the first case.
        if (typeFlags[TABLE])
        {
            m_query += " UNION ";
        }

        // Add the main select statement and where clause.
        m_query += SQLTABLES_QUERY_ALL_VIEWS;
        m_query += whereClause.Replace(L"TABLE_NAME", "VIEW_NAME");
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
