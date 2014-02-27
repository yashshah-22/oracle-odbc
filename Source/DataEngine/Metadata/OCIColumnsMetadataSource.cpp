// =================================================================================================
///  @file OCIColumnsMetadataSource.cpp
///
///  Implementation of the class OCIColumnsMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIColumnsMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "OCIDataTypes.h"
#include "SqlData.h"
#include "SqlDataTypeUtilities.h"
#include "TypeDefines.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIColumnsMetadataSource::OCIColumnsMetadataSource(
    DSIMetadataRestrictions& in_restrictions,
    OCIContext* in_context) :
        OCIAbstractColumnMetadataSource(in_restrictions, in_context),
        m_schemaName(in_context),
        m_tableName(in_context),
        m_columnName(in_context),
        m_isNullable(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIColumnsMetadataSource::~OCIColumnsMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIColumnsMetadataSource::GetMetadata(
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

        case DSI_COLUMN_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_columnName, in_data, in_offset, in_maxSize);
        }

        case DSI_DATA_TYPE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = m_dataType;
            return false;
        }

        case DSI_DATA_TYPE_NAME_COLUMN_TAG:
        {
            return ConvertASCIIToUnicode(m_dataTypeName, in_maxSize, in_data);
        }

        case DSI_COLUMN_SIZE_COLUMN_TAG:
        {
            simba_int32 columnSize = 0;

            if ((SQL_DOUBLE == m_dataType) || (SQL_FLOAT == m_dataType))
            {
                columnSize = 15;
            }
            else if (SQL_REAL == m_dataType)
            {
                columnSize = 7;
            }
            else if (m_isTypeFlags[EXACT_NUMERIC_TF])
            {
                columnSize = IsNull(m_dataPrecision) ? 38 : m_dataPrecision.first;
            }
            else if (m_isTypeFlags[CHARACTER_OR_BINARY_TF])
            {
                if (m_isTypeFlags[LOB_TF])
                {
                    columnSize = SIMBA_INT32_MAX;
                }
                else if (!IsNull(m_charLength) && (0 != m_charLength.first))
                {
                    columnSize = m_charLength.first;
                }
                else
                {
                    columnSize = m_dataLength.first;
                }
            }
            else if (OCI_IS_TIMESTAMP(m_dataType))
            {
                if (IsNull(m_dataScale) || (0 == m_dataScale.first))
                {
                    columnSize = TIMESTAMP_NO_FRAC_PREC_DISPLAY_SIZE;
                }
                else
                {
                    columnSize = TIMESTAMP_WITH_FRAC_PREC_DISPLAY_SIZE;
                }
            }
            else if (SQL_INTERVAL_YEAR_TO_MONTH == m_dataType)
            {
                columnSize = 3;

                // Add day year precision.
                if (IsNull(m_dataPrecision))
                {
                    columnSize += 2;
                }
                else
                {
                    columnSize += m_dataPrecision.first;
                }
            }
            else if (SQL_INTERVAL_DAY_TO_SECOND == m_dataType)
            {
                columnSize = 9;

                // Add day precision.
                if (IsNull(m_dataPrecision))
                {
                    columnSize += 2;
                }
                else
                {
                    columnSize += m_dataPrecision.first;
                }

                // Add fractional second precision.
                if (IsNull(m_dataScale))
                {
                    columnSize += 6;
                }
                else
                {
                    columnSize += m_dataScale.first;
                }
            }
            else
            {
                in_data->SetNull(true);
                return false;
            }

            *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = columnSize;
            return false;
        }

        case DSI_BUFFER_LENGTH_COLUMN_TAG:
        {
            simba_int32 bufferLen = 0;

            if ((SQL_DOUBLE == m_dataType) || (SQL_FLOAT == m_dataType))
            {
                bufferLen = 8;
            }
            else if (SQL_REAL == m_dataType)
            {
                bufferLen = 4;
            }
            else if (m_isTypeFlags[EXACT_NUMERIC_TF])
            {
                bufferLen = (IsNull(m_dataPrecision) ? 38 : m_dataPrecision.first);
                bufferLen += 2;
            }
            else if (m_isTypeFlags[CHARACTER_OR_BINARY_TF])
            {
                if (m_isTypeFlags[LOB_TF])
                {
                    bufferLen = SIMBA_INT32_MAX;
                }
                else if (!IsNull(m_charLength) && (0 != m_charLength.first))
                {
                    bufferLen = m_charLength.first;
                    if (m_isTypeFlags[WIDE_CHARACTER_TF])
                    {
                        bufferLen *= m_targetCodeUnitSize;

                        if (m_dataType == SQL_WCHAR)
                        {
                            // NCHAR has max size of 2000.
                            bufferLen = simba_min(bufferLen, 2000);
                        }
                        else if (m_dataType == SQL_WVARCHAR)
                        {
                            // NVARCHAR2 has max size of 4000.
                            bufferLen = simba_min(bufferLen, 4000);
                        }
                    }
                }
                else
                {
                    bufferLen = m_dataLength.first;
                }
            }
            else if (OCI_IS_TIMESTAMP(m_dataType))
            {
                bufferLen = 16;
            }
            else if ((SQL_INTERVAL_YEAR_TO_MONTH == m_dataType) || 
                (SQL_INTERVAL_DAY_TO_SECOND == m_dataType))
            {
                bufferLen = 34;
            }
            else
            {
                in_data->SetNull(true);
                return false;
            }

            *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = bufferLen;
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

        case DSI_NUM_PREC_RADIX_COLUMN_TAG:
        {
            if (m_isTypeFlags[EXACT_NUMERIC_TF] || 
                m_isTypeFlags[APPROX_NUMERIC_TF] || 
                SQL_TYPE_TIMESTAMP == m_dataType)
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = 10;
            }
            else
            {
                in_data->SetNull(true);
            }

            return false;
        }

        case DSI_NULLABLE_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_nullable, in_data);
            return false;
        }

        case DSI_REMARKS_COLUMN_TAG:
        {
            in_data->SetNull(true);

            return false;
        }

        case DSI_COLUMN_DEF_COLUMN_TAG:
        {
            in_data->SetNull(true);

            return false;
        }

        case DSI_SQL_DATA_TYPE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = 
                m_dataTypeUtilities->GetVerboseTypeFromConciseType(m_dataType);

            return false;
        }

        case DSI_SQL_DATETIME_SUB_COLUMN_TAG:
        {
            if (SQL_TYPE_TIMESTAMP == m_dataType)
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_CODE_TIMESTAMP;
            }
            else if (SQL_INTERVAL_YEAR_TO_MONTH == m_dataType)
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_CODE_YEAR_TO_MONTH;
            }
            else if (SQL_INTERVAL_DAY_TO_SECOND == m_dataType)
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_CODE_DAY_TO_SECOND;
            }
            else
            {
                in_data->SetNull(true);
            }

            return false;
        }

        case DSI_CHAR_OCTET_LENGTH_COLUMN_TAG:
        {
            simba_int32 charOctetLen = 0;

            if (m_isTypeFlags[CHARACTER_OR_BINARY_TF])
            {
                if (m_isTypeFlags[LOB_TF])
                {
                    charOctetLen = SIMBA_INT32_MAX;
                }
                else if (IsNull(m_charLength))
                {
                    // RAW type.
                    charOctetLen = m_dataLength.first;
                }
                else if (m_isTypeFlags[WIDE_CHARACTER_TF])
                {
                    charOctetLen = m_charLength.first * m_targetCodeUnitSize;

                    if (m_dataType == SQL_WCHAR)
                    {
                        // NCHAR has max size of 2000.
                        charOctetLen = simba_min(charOctetLen, 2000);
                    }
                    else if (m_dataType == SQL_WVARCHAR)
                    {
                        // NVARCHAR2 has max size of 4000.
                        charOctetLen = simba_min(charOctetLen, 4000);
                    }
                }
                else
                {
                    charOctetLen = m_charLength.first;
                }
            }
            else
            {
                in_data->SetNull(true);
                return false;
            }

            *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = charOctetLen;
            return false;
        }

        case DSI_ORDINAL_POSITION_COLUMN_TAG:
        {
            ConvertIntTo<simba_int32>(m_columnID, in_data);
            return false;
        }

        case DSI_IS_NULLABLE_COLUMN_TAG:
        {
            return CopyCharData(m_isNullable, in_data, in_offset, in_maxSize);
        }

        case DSI_USER_DATA_TYPE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = m_userDataType;
            return false;
        }

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }

    return false;
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIColumnsMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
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
                    whereClause += L"OWNER LIKE '";
                    whereClause += iter->second;
                    whereClause += L"' ESCAPE '\\'";
                    
                    break;
                }
                
                case DSI_TABLE_NAME_COLUMN_TAG: 
                {
                    whereClause += L"TABLE_NAME LIKE '";
                    whereClause += iter->second;
                    whereClause += L"' ESCAPE '\\'";
                    
                    break;
                }
                
                case DSI_COLUMN_NAME_COLUMN_TAG: 
                {
                    whereClause += L"COLUMN_NAME LIKE '";
                    whereClause += iter->second;
                    whereClause += L"' ESCAPE '\\'";
                    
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
    
    m_query = SQLCOLUMNS_QUERY1;
    m_query += whereClause;
    m_query += SQLCOLUMNS_QUERY2;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIColumnsMetadataSource::InitializeData()
{
    ExecDirectQuery();

    // Result set is:
    // OWNER: VARCHAR2(30)
    // TABLE_NAME: VARCHAR2(30)
    // COLUMN_NAME: VARCHAR2(30)
    // DATA_TYPE: VARCHAR2(106)
    // CHAR_LENGTH: NUMBER
    // DATA_LENGTH: NUMBER
    // DATA_PRECISION: NUMBER
    // DATA_SCALE: NUMBER
    // NULLABLE: VARCHAR2(1)
    // COLUMN_ID: NUMBER
    // CHAR_LENGTH: NUMBER

    m_schemaName.Set(1);
    m_tableName.Set(2);
    m_columnName.Set(3);
    m_dataTypeCell.Set(4);
    BindIntColumn(m_charLength, 5);
    BindIntColumn(m_dataLength, 6);
    BindIntColumn(m_dataPrecision, 7);
    BindIntColumn(m_dataScale, 8);
    BindIntColumn(m_nullable, 9);
    m_isNullable.Set(10);
    BindIntColumn(m_columnID, 11);
}
