// =================================================================================================
///  @file OCISpecialColumnsMetadataSource.cpp
///
///  Implementation of the class OCISpecialColumnsMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISpecialColumnsMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "OCIDataTypes.h"
#include "SqlData.h"
#include "TypeDefines.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISpecialColumnsMetadataSource::OCISpecialColumnsMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context) :
        OCIAbstractColumnMetadataSource(in_restrictions, in_context),
        m_schemaName(in_context),
        m_tableName(in_context),
        m_columnName(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISpecialColumnsMetadataSource::~OCISpecialColumnsMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISpecialColumnsMetadataSource::GetMetadata(
    DSIOutputMetadataColumnTag in_columnTag, 
    SqlData* in_data, 
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    switch (in_columnTag)
    {
        case DSI_SCOPE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_SCOPE_CURROW;
            return false;
        }

        case DSI_COLUMN_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_columnName, in_data, in_offset, in_maxSize);
        }

        case DSI_DATA_TYPE_COLUMN_TAG:
        {
            memcpy(in_data->GetBuffer(), &m_dataType, sizeof(simba_int16));
            return false;
        }

        case DSI_DATA_TYPE_NAME_COLUMN_TAG:
        {
            return ConvertASCIIToUnicode(m_dataTypeName, in_maxSize, in_data);
        }

        case DSI_COLUMN_SIZE_COLUMN_TAG:
        {
            simba_int32 columnSize = 0;

            if (m_isTypeFlags[EXACT_NUMERIC_TF])
            {
                columnSize = (IsNull(m_dataPrecision)) ? 38 : m_dataPrecision.first;
            }
            else if (m_isTypeFlags[CHARACTER_OR_BINARY_TF])
            {
                if (IsNull(m_dataLength))
                {
                    in_data->SetNull(true);
                    return false;
                }

                columnSize = m_dataLength.first;
            }
            else if (SQL_TYPE_TIMESTAMP == m_dataType)
            {
                if (IsNull(m_dataScale) || (0 == m_dataScale.first))
                {
                    columnSize = TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE;
                }
                else
                {
                    columnSize = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE + m_dataScale.first;
                }
            }
            else if (IsNull(m_dataPrecision))
            {
                in_data->SetNull(true);
                return false;
            }

            *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = columnSize;
            return false;
        }

        case DSI_BUFFER_LENGTH_COLUMN_TAG:
        {
            if (m_isTypeFlags[EXACT_NUMERIC_TF])
            {
                *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = 
                    (IsNull(m_dataPrecision)) ? 40 : (m_dataPrecision.first + 2);
            }
            else if (SQL_TYPE_TIMESTAMP == m_dataType)
            {
                *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = 16;
            }
            else if ((SQL_FLOAT == m_dataType) ||
                (SQL_DOUBLE == m_dataType))
            {
                *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = 8;
            }
            else if (SQL_REAL == m_dataType)
            {
                *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = 4;
            }
            else
            {
                if (IsNull(m_dataLength))
                {
                    in_data->SetNull(true);
                    return false;
                }

                *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = m_dataLength.first;
            }

            return false;
        }

        case DSI_DECIMAL_DIGITS_COLUMN_TAG:
        {
            simba_int16 decimalDigits = 0;
            if (OCI_IS_TIMESTAMP(m_dataType) || 
                (m_dataType == SQL_INTERVAL_DAY_TO_SECOND) || 
                m_isTypeFlags[EXACT_NUMERIC_TF])
            {
                if (IsNull(m_dataScale))
                {
                    // Date type.
                    decimalDigits = 0;
                }
                else
                {
                    decimalDigits = m_dataScale.first;

                    if (m_isTypeFlags[EXACT_NUMERIC_TF] && !IsNull(m_dataPrecision))
                    {
                        decimalDigits = simba_min(decimalDigits, m_dataPrecision.first);
                    }
                }
            }
            else if (m_dataType == SQL_INTERVAL_YEAR_TO_MONTH)
            {
                decimalDigits = 0;
            }
            else
            {
                in_data->SetNull(true);
                return false;
            }

            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = decimalDigits;
            return false;
        }

        case DSI_PSEUDO_COLUMN_TAG:
        {
            in_data->SetNull(true);
            return false;
        }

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

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISpecialColumnsMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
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
                case DSI_SCHEMA_NAME_COLUMN_TAG: 
                {
                    if (0 != whereClause.GetLength())
                    {
                        whereClause += L" AND";
                    }

                    whereClause += L" OWNER='";
                    whereClause += iter->second;
                    whereClause += L"'";
                    
                    break;
                }
                
                case DSI_TABLE_NAME_COLUMN_TAG: 
                {
                    if (0 != whereClause.GetLength())
                    {
                        whereClause += L" AND";
                    }

                    whereClause += L" TABLE_NAME='";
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
    
    m_query = SQLSPECIALCOLUMNS_QUERY1;
    m_query += whereClause;
    m_query += SQLSPECIALCOLUMNS_QUERY2;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISpecialColumnsMetadataSource::InitializeData()
{
    ExecDirectQuery();

    m_schemaName.Set(1);
    m_tableName.Set(2);
    m_columnName.Set(3);
    m_dataTypeCell.Set(4);
    BindIntColumn(m_dataLength, 5);
    BindIntColumn(m_dataPrecision, 6);
    BindIntColumn(m_dataScale, 7);
}
