// =================================================================================================
///  @file OCIPrimaryKeysMetadataSource.cpp
///
///  Implementation of the class OCIPrimaryKeysMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIPrimaryKeysMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIPrimaryKeysMetadataSource::OCIPrimaryKeysMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context) :
        OCIMetadataSource(in_restrictions, in_context),
        m_pkOwner(in_context),
        m_pkTable(in_context),
        m_pkName(in_context),
        m_pkColName(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIPrimaryKeysMetadataSource::~OCIPrimaryKeysMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIPrimaryKeysMetadataSource::GetMetadata(
	DSIOutputMetadataColumnTag in_columnTag, 
	SqlData* in_data, 
	simba_signed_native in_offset, 
	simba_signed_native in_maxSize)
{
    switch (in_columnTag)
    {
        case DSI_PRIMARY_KEY_CATALOG_NAME_COLUMN_TAG:
        {
            // Catalog name is not supported in Oracle.
            in_data->SetNull(true);
            return false;
        }

        case DSI_PRIMARY_KEY_SCHEMA_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_pkOwner, in_data, in_offset, in_maxSize);
        }

        case DSI_PRIMARY_KEY_TABLE_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_pkTable, in_data, in_offset, in_maxSize);
        }

        case DSI_PRIMARY_KEY_COLUMN_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_pkColName, in_data, in_offset, in_maxSize);
        }

        case DSI_KEY_SEQ_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_position, in_data);
            return false;
        }

        case DSI_PRIMARY_KEY_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_pkName, in_data, in_offset, in_maxSize);
        }

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIPrimaryKeysMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
{
    simba_wstring whereClause(L"");
    
    for (DSIMetadataRestrictions::iterator iter = in_restrictions.begin(); 
         iter != in_restrictions.end(); 
         ++iter)
    {
        if (0 != iter->second.GetLength())
        {
            switch (iter->first)
            {
                case DSI_PRIMARY_KEY_SCHEMA_NAME_COLUMN_TAG: 
                {
                    if (0 != whereClause.GetLength())
                    {
                        whereClause += L" AND";
                    }

                    whereClause += L" A.OWNER='";
                    whereClause += iter->second;
                    whereClause += L"'";
                    
                    break;
                }
                
                case DSI_PRIMARY_KEY_TABLE_NAME_COLUMN_TAG: 
                {
                    if (0 != whereClause.GetLength())
                    {
                        whereClause += L" AND";
                    }

                    whereClause += L" A.TABLE_NAME='";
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
    
    m_query = SQLPRIMARYKEYS_QUERY1;
    m_query += whereClause;
    m_query += SQLPRIMARYKEYS_QUERY2;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIPrimaryKeysMetadataSource::InitializeData()
{
    ExecDirectQuery();

    m_pkOwner.Set(1);
    m_pkName.Set(2);
    m_pkTable.Set(3);
    m_pkColName.Set(4);
    BindIntColumn(m_position, 5);
}
