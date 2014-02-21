// =================================================================================================
///  @file OCITablesMetadataSource.cpp
///
///  Implementation of the class OCITablesMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCITablesMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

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
            assert(-1 != m_tableType.second);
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
    
    // first loop through the restrictions to see if DSI_TABLE_TYPE has been specified
    // if we find there is, then set the type flags so we know what to do later
    for(DSIMetadataRestrictions::iterator iter = in_restrictions.begin();
        iter != in_restrictions.end();
        ++iter)
    {
        if(iter->first == DSI_TABLE_TYPE_COLUMN_TAG)
        {
            // we need to search the message in upper case in order to match correctly with the TABLE_TYPE constants
            simba_wstring secondAsUpper = iter->second.ToUpper();

            // we know that the user specified something, so reset the flags
            typeFlags[TABLE] = typeFlags[VIEW] = false;

            // search for the "TABLE" string
            if(secondAsUpper.Find(TABLE_TYPE_TABLE) != SIMBA_NPOS)
            {
                typeFlags[TABLE] = true;
            }

            // search for the "VIEW" string
            if(secondAsUpper.Find(TABLE_TYPE_VIEW) != SIMBA_NPOS)
            {
                typeFlags[VIEW] = true;
            }

            // Make sure that some table type is true, because if this restriction exists then the TABLE_TYPE field was not empty			
            bool hasType = false;
            for(int i = 0; i < sizeof(typeFlags); i++)
            {
                
                if(typeFlags[i] == true)
                {
                    hasType = true;
                }			
            }

            // if there is no true value in the type flags, then the user entered some unsupported type and we should throw an error
            if(!hasType)
            {
                OCITHROWGEN("OCIInvalidTableType");
            }
        }
    }

    simba_wstring ownerClause(L"");
    simba_wstring tableNameClause(L"");
    simba_wstring whereClause(L"");

    // Create the where clause by looping through the other restrictions
    for(DSIMetadataRestrictions::iterator iter = in_restrictions.begin();
        iter != in_restrictions.end();
        ++iter)
    {
        switch (iter->first)
        {
            case DSI_SCHEMA_NAME_COLUMN_TAG: 
            {
                // if the where clause exists from a previous loop iteration, we need to add an AND to it
                if(0 != whereClause.GetLength())
                {
                    whereClause += L" AND ";
                }

                // now we can add the owner clause if its not empty
                if (0 != iter->second.GetLength())
                {
                    ownerClause += L"OWNER LIKE '";
                    ownerClause += iter->second;
                    ownerClause += "'";
                    whereClause += ownerClause;
                }
                    
                break;
            }
                
            case DSI_TABLE_NAME_COLUMN_TAG: 
            {
                // if the where clause exists from a previous loop iteration, we need to add an AND to it
                if(0 != whereClause.GetLength())
                {
                    whereClause += L" AND ";
                }

                // now we can add the owner clause if its not empty
                if (0 != iter->second.GetLength())
                {
                    tableNameClause += L"TABLE_NAME LIKE '";
                    tableNameClause += iter->second;
                    tableNameClause += "'";
                    whereClause += tableNameClause;
                }
                    
                break;
            }
                
            default:
            {
                break;
            }
        }
    }

    // if the where clause is not empty, add WHERE to the beginning
    if(0 != whereClause.GetLength())
    {
        whereClause = "WHERE " + whereClause;
    }

    // now we construct the query

    m_query = SQLTABLES_BEGINQUERY;

    // keep a count of how many clauses have been added. If its more than 0, we need to add a UNION clause
    bool firstClause = true;

    // try to add the SELECT - FROM ALL_TABLES clause 
    if(typeFlags[TABLE])
    {
        // add the main select statement and where clause
        m_query += SQLTABLES_QUERY_ALL_TABLES;
        m_query += whereClause;

        firstClause = false;
    }

    // try to add the SELECT - FROM ALL_VIEWS clause
    if(typeFlags[VIEW])
    {
        // add a UNION clause if this isn't the first case
        if(!firstClause)
        {
            m_query += " UNION ";
        }

        // add the main select statement and where clause
        m_query += SQLTABLES_QUERY_ALL_VIEWS;
        m_query += whereClause.Replace(L"TABLE_NAME", "VIEW_NAME");

        firstClause = false;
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
