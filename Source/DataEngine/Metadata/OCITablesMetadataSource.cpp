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
    simba_wstring whereClause(L"");
    
    for (DSIMetadataRestrictions::iterator iter = in_restrictions.begin(); 
         iter != in_restrictions.end(); 
         ++iter)
    {
        if (0 != iter->second.GetLength())
        {
            if( 0 != whereClause.GetLength())
            {
                whereClause += L" AND ";
            }
            
            switch (iter->first)
            {
                case DSI_SCHEMA_NAME_COLUMN_TAG: 
                {
                    whereClause += L" OWNER LIKE '";
                    whereClause += iter->second;
                    whereClause += L"'";
                    
                    break;
                }
                
                case DSI_TABLE_NAME_COLUMN_TAG: 
                {
                    whereClause += L" TABLE_NAME LIKE '";
                    whereClause += iter->second;
                    whereClause += L"'";
                    
                    break;
                }
                
                default:
                {
                    break;
                }
            }
        }
    }
    
    if (0 != whereClause.GetLength())
    {
        // Pre-pend WHERE keyword.
        whereClause = L"WHERE " + whereClause;
    }
    
    m_query = SQLTABLES_QUERY1;
    m_query += whereClause;
    m_query += SQLTABLES_QUERY2;
    m_query += whereClause.Replace(L"TABLE_NAME", "VIEW_NAME");
    m_query += SQLTABLES_QUERY3;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITablesMetadataSource::InitializeData()
{
    ExecDirectQuery();

    m_schemaName.Set(1);
    m_tableName.Set(2);
    BindIntColumn(m_tableType, 3);
}
