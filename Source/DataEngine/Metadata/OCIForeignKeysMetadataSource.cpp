// =================================================================================================
///  @file OCIForeignKeysMetadataSource.cpp
///
///  Implementation of the class OCIForeignKeysMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIForeignKeysMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIForeignKeysMetadataSource::OCIForeignKeysMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context,
    ILogger* in_logger):
        OCIMetadataSource(in_restrictions, in_context, in_logger),
        m_pkOwner(in_context),
        m_pkTable(in_context),
        m_pkColName(in_context),
        m_pkName(in_context),
        m_fkOwner(in_context),
        m_fkTable(in_context),
        m_fkColName(in_context),
        m_fkName(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIForeignKeysMetadataSource::~OCIForeignKeysMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIForeignKeysMetadataSource::GetMetadata(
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

        case DSI_FOREIGN_KEY_CATALOG_NAME_COLUMN_TAG:
        {
            // Catalog name is not supported in Oracle.
            in_data->SetNull(true);
            return false;
        }

        case DSI_FOREIGN_KEY_SCHEMA_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_fkOwner, in_data, in_offset, in_maxSize);
        }

        case DSI_FOREIGN_KEY_TABLE_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_fkTable, in_data, in_offset, in_maxSize);
        }

        case DSI_FOREIGN_KEY_COLUMN_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_fkColName, in_data, in_offset, in_maxSize);
        }

        case DSI_KEY_SEQ_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_position, in_data);
            return false;
        }

        case DSI_FOREIGN_KEY_UPDATE_RULE_COLUMN_TAG:
        {
            // Update rule is not supported in Oracle.
            in_data->SetNull(true);
            return false;
        }

        case DSI_FOREIGN_KEY_DELETE_RULE_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_deleteRule, in_data);
            return false;
        }

        case DSI_FOREIGN_KEY_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_fkName, in_data, in_offset, in_maxSize);
        }

        case DSI_PRIMARY_KEY_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_pkName, in_data, in_offset, in_maxSize);
        }

        case DSI_DEFERRABILITY_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_deferrable, in_data);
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
void OCIForeignKeysMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
{
    simba_wstring key1(L"");
    simba_wstring key2(L"");
    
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
                    key1 += simba_wstring(L" AND OWNER='");
                    key1 += iter->second;
                    key1 += simba_wstring(L"'");
                    
                    break;
                }
                
                case DSI_PRIMARY_KEY_TABLE_NAME_COLUMN_TAG: 
                {
                    key1 += simba_wstring(L" AND TABLE_NAME='");
                    key1 += iter->second;
                    key1 += simba_wstring(L"'");
                    
                    break;
                }
                
                case DSI_FOREIGN_KEY_SCHEMA_NAME_COLUMN_TAG: 
                {
                    key2 += simba_wstring(L" AND A.OWNER='");
                    key2 += iter->second;
                    key2 += simba_wstring(L"'");
                    
                    break;
                }
                
                case DSI_FOREIGN_KEY_TABLE_NAME_COLUMN_TAG: 
                {
                    key2 += simba_wstring(L" AND A.TABLE_NAME='");
                    key2 += iter->second;
                    key2 += simba_wstring(L"'");
                    
                    break;
                }
                
                default:
                {
                    break;
                }
            }
        }
    }
    
    m_query = SQLFOREIGNKEYS_QUERY1;
    m_query += key1;
    m_query += SQLFOREIGNKEYS_QUERY2;
    m_query += key2;
    m_query += SQLFOREIGNKEYS_QUERY3;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIForeignKeysMetadataSource::InitializeData()
{
    ExecDirectQuery();

    m_pkOwner.Set(1);
    m_pkTable.Set(2);
    m_fkOwner.Set(3);
    m_fkTable.Set(4);
    BindIntColumn(m_deleteRule, 5);
    m_fkName.Set(6);
    m_pkName.Set(7);
    BindIntColumn(m_deferrable, 8);
    m_pkColName.Set(9);
    m_fkColName.Set(10);
    BindIntColumn(m_position, 11);
}
