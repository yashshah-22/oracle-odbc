// =================================================================================================
///  @file OCIStatisticsMetadataSource.cpp
///
///  Implementation of the class OCIStatisticsMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIStatisticsMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatisticsMetadataSource::OCIStatisticsMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context,
    ILogger* in_logger) :
        OCIMetadataSource(in_restrictions, in_context, in_logger),
        m_tableOwner(in_context),
        m_tableName(in_context),
        m_indexName(in_context),
        m_columnName(in_context),
        m_descend(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStatisticsMetadataSource::~OCIStatisticsMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIStatisticsMetadataSource::GetMetadata(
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
            return CopyCharData(m_tableOwner, in_data, in_offset, in_maxSize);
        }

        case DSI_TABLE_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_tableName, in_data, in_offset, in_maxSize);
        }

        case DSI_NON_UNIQUE_INDEX_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_uniqueness, in_data);
            return false;
        }

        case DSI_INDEX_QUALIFIER_COLUMN_TAG:
        {
            // Index qualifier is not supported in Oracle.
            in_data->SetNull(true);
            return false;
        }

        case DSI_INDEX_NAME_COLUMN_TAG:
        {
            if (STATISTICS_INDEXNAME == m_indexName.GetString())
            {
                //TYPE is SQL_TABLE_STAT, set to NULL
                in_data->SetNull(true);
                return false;
            }

            return ConvertASCIIToUnicode(m_indexName, in_maxSize, in_data);
        }

        case DSI_INDEX_TYPE_COLUMN_TAG:
        {
            if (STATISTICS_INDEXNAME == m_indexName.GetString())
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_TABLE_STAT;
            }
            else
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_INDEX_OTHER;
            }

            return false;
        }

        case DSI_ORDINAL_POSITION_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_position, in_data);
            return false;
        }

        case DSI_COLUMN_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_columnName, in_data, in_offset, in_maxSize);
        }

        case DSI_INDEX_SORT_SEQUENCE_COLUMN_TAG:
        {
            return CopyCharData(m_descend, in_data, in_offset, in_maxSize);
        }

        case DSI_INDEX_CARDINALITY_COLUMN_TAG:
        {
            ConvertIntTo<simba_int32>(m_distinctKeys, in_data);
            return false;
        }

        case DSI_INDEX_PAGES_COLUMN_TAG:
        {
            ConvertIntTo<simba_int32>(m_numPages, in_data);
            return false;
        }

        case DSI_INDEX_FILTER_CONDITION_COLUMN_TAG:
        {
            // Filter condition is not supported in Oracle.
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
void OCIStatisticsMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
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
                case DSI_SCHEMA_NAME_COLUMN_TAG: 
                {
                    if( 0 != key1.GetLength())
                    {
                        key1 += L" AND ";
                    }
            
                    key1 += L" OWNER='";
                    key1 += iter->second;
                    key1 += L"'";
                    
                    key2 += L" AND A.TABLE_OWNER='";
                    key2 += iter->second;
                    key2 += L"'";
                    
                    break;
                }
                
                case DSI_TABLE_NAME_COLUMN_TAG: 
                {
                    if( 0 != key1.GetLength())
                    {
                        key1 += L" AND ";
                    }
                    
                    key1 += L" TABLE_NAME='";
                    key1 += iter->second;
                    key1 += L"'";
                    
                    key2 += L" AND A.TABLE_NAME='";
                    key2 += iter->second;
                    key2 += L"'";
                    
                    break;
                }
                
                case DSI_UNIQUE_TAG: 
                {
                    if (iter->second == L"0")
                    {
                        key2 += L" AND A.UNIQUENESS='UNIQUE'";
                    }
                    
                    break;
                }
                
                default:
                {
                    break;
                }
            }
        }
    }
    
    if (0 != key1.GetLength())
    {
        // Pre-pend WHERE keyword.
        key1 = L"WHERE " + key1;
    }
    
    m_query = SQLSTATISTICS_QUERY1;
    m_query += key1;
    m_query += SQLSTATISTICS_QUERY2;
    m_query += key2;
    m_query += SQLSTATISTICS_QUERY3;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStatisticsMetadataSource::InitializeData()
{
    ExecDirectQuery();

    m_tableOwner.Set(1);
    m_tableName.Set(2);
    BindIntColumn(m_uniqueness, 3);
    m_indexName.Set(4);
    BindIntColumn(m_numPages, 5);
    m_columnName.Set(6);
    BindIntColumn(m_position, 7);
    m_descend.Set(8);
    BindIntColumn(m_distinctKeys, 9);
}
