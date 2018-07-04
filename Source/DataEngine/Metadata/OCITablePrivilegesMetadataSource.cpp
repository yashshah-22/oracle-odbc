// =================================================================================================
///  @file OCITablePrivilegesMetadataSource.cpp
///
///  Implementation of the class OCITablePrivilegesMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCITablePrivilegesMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCITablePrivilegesMetadataSource::OCITablePrivilegesMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context,
    ILogger* in_logger) :
        OCIMetadataSource(in_restrictions, in_context, in_logger),
        m_schemaName(in_context), 
        m_tableName(in_context),
        m_grantor(in_context),
        m_grantee(in_context),
        m_privilege(in_context),
        m_grantable(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCITablePrivilegesMetadataSource::~OCITablePrivilegesMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCITablePrivilegesMetadataSource::GetMetadata(
    DSIOutputMetadataColumnTag in_columnTag, 
    SqlData* in_data, 
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    switch (in_columnTag)
    {
        case DSI_CATALOG_NAME_COLUMN_TAG:
        {
            // Catalog name is not supported in Oracle.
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

        case DSI_GRANTOR_COLUMN_TAG:
        {
            return CopyCharData(m_grantor, in_data, in_offset, in_maxSize);
        }

        case DSI_GRANTEE_COLUMN_TAG:
        {
            return CopyCharData(m_grantee, in_data, in_offset, in_maxSize);
        }

        case DSI_PRIVILEGE_COLUMN_TAG:
        {
            return CopyCharData(m_privilege, in_data, in_offset, in_maxSize);
        }

        case DSI_ISGRANTABLE_COLUMN_TAG:
        {
            return CopyCharData(m_grantable, in_data, in_offset, in_maxSize);
        }

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITablePrivilegesMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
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
                    whereClause += L" TABLE_SCHEMA LIKE ";
                    whereClause += Restriction(iter->second, SQLT_STR);
                    whereClause += ESCAPE_CLAUSE;

                    break;
                }
                
                case DSI_TABLE_NAME_COLUMN_TAG: 
                {
                    whereClause += L" TABLE_NAME LIKE ";
                    whereClause += Restriction(iter->second, SQLT_STR);
                    whereClause += ESCAPE_CLAUSE;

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
    
    m_query = SQLTABLEPRIVILEGES_QUERY1;
    m_query += whereClause;
    m_query += SQLTABLEPRIVILEGES_QUERY2;
}


////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITablePrivilegesMetadataSource::InitializeData()
{
    PrepareAndBind();

    m_grantor.Set(1);
    m_grantee.Set(2);
    m_schemaName.Set(3);
    m_tableName.Set(4);
    m_privilege.Set(5);
    m_grantable.Set(6);

    ExecQuery();
}
