// =================================================================================================
///  @file OCIProcedureColumnsMetadataSource.cpp
///
///  Implementation of the class OCIProcedureColumnsMetadataSource.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIProcedureColumnsMetadataSource.h"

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
OCIProcedureColumnsMetadataSource::OCIProcedureColumnsMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context,
    bool in_isODBC3x,
    const OCISettings& in_settings,
    ILogger* in_logger) :
        OCIAbstractColumnMetadataSource(in_restrictions, in_context, in_isODBC3x, in_settings, in_logger),
        m_schemaName(in_context),
        m_procedureName(in_context),
        m_argumentName(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIProcedureColumnsMetadataSource::~OCIProcedureColumnsMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIProcedureColumnsMetadataSource::GetMetadata(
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

        case DSI_PROCEDURE_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_procedureName, in_data, in_offset, in_maxSize);
        }

        case DSI_COLUMN_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_argumentName, in_data, in_offset, in_maxSize);
        }

        case DSI_PROCEDURE_COLUMN_TYPE_COLUMN_TAG:
        {
            assert(!IsNull(m_position));
            if (0 == m_position.first)
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_RETURN_VALUE;
            }
            else 
            {
                ConvertIntTo<simba_int16>(m_inOut, in_data);
            }

            return false;
        }

        case DSI_DATA_TYPE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = m_dataType;
            return false;
        }

        case DSI_DATA_TYPE_NAME_COLUMN_TAG:
        {
            return CopyVarLenData(m_dataTypeName.c_str(), m_dataTypeName.size(), *in_data, in_offset, in_maxSize);
        }

        case DSI_COLUMN_SIZE_COLUMN_TAG:
        {
            simba_int32 columnSize = 0;

            if ((SQL_DOUBLE == m_dataType) || (SQL_FLOAT == m_dataType))
            {
                columnSize = DOUBLE_FLOAT_PRECISION;
            }
            else if (SQL_REAL == m_dataType)
            {
                columnSize = REAL_PRECISION;
            }
            else if (m_isTypeFlags[EXACT_NUMERIC_TF])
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
                    // The default fractional precision is 6.
                    columnSize += 6;
                }
                else if (0 != m_dataScale.first)
                {
                    // Add the fractional separator plus the fractional precision.
                    columnSize += 1 + m_dataScale.first;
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
                if (IsNull(m_dataLength))
                {
                    in_data->SetNull(true);
                    return false;
                }

                bufferLen = m_dataLength.first;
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
            if (m_isTypeFlags[APPROX_NUMERIC_TF])
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = NUMPREC_BITS;
            }
            else if (m_isTypeFlags[EXACT_NUMERIC_TF] ||
                     SqlDataTypeUtilitiesSingleton::GetInstance()->IsIntegerType(m_dataType))
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = NUMPREC_EXACT;
            }
            else
            {
                in_data->SetNull(true);
            }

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
            // Oracle only supports YTM and DTS interval types.
            else if (SQL_INTERVAL_YEAR_TO_MONTH == m_dataType) 
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_CODE_YEAR_TO_MONTH;
            }
            else if (SQL_INTERVAL_DAY_TO_SECOND)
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
            if (m_isTypeFlags[CHARACTER_OR_BINARY_TF])
            {
                if (m_isTypeFlags[LOB_TF])
                {
                    *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = SIMBA_INT32_MAX;
                }
                else if (m_isTypeFlags[WIDE_CHARACTER_TF])
                {
                    if (m_isTypeFlags[LOB_TF])
                    {
                        *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = SIMBA_INT32_MAX;
                    }
                    else
                    {
                        *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = m_dataLength.first;
                    }
                }
                else
                {
                    *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) =
                        m_dataLength.first;
                }
            }
            else
            {
                in_data->SetNull(true);
            }

            return false;
        }

        case DSI_ORDINAL_POSITION_COLUMN_TAG:
        {
            ConvertIntTo<simba_int32>(m_position, in_data);
            return false;
        }

        case DSI_IS_NULLABLE_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);

            return false;
        }

        case DSI_IS_RESULT_SET_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);

            return false;
        }
        case DSI_USER_DATA_TYPE_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);

            return false;
        }

        case DSI_NULLABLE_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);

            return false;
        }

        case DSI_REMARKS_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);

            return false;
        }

        case DSI_COLUMN_DEF_COLUMN_TAG:
        {
            // Not Supported.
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
void OCIProcedureColumnsMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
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
                whereClause += L" AND OWNER LIKE ";
                whereClause += Restriction(iter->second, SQLT_STR);
                whereClause += ESCAPE_CLAUSE;

                break;
            }

            case DSI_PROCEDURE_NAME_COLUMN_TAG:
            {
                whereClause += L"AND OBJECT_NAME LIKE ";
                whereClause += Restriction(iter->second, SQLT_STR);
                whereClause += ESCAPE_CLAUSE;

                break;
            }

            case DSI_COLUMN_NAME_COLUMN_TAG:
            {
                whereClause += L" AND ARGUMENT_NAME LIKE ";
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

    if (USER_DEFINED_TABLES == m_catalogDetails)
    {
        whereClause += SQLTABLES_QUERY_USER_OBJECTS;
    }

    m_query = SQLPROCEDURECOLUMNS_QUERY1;
    m_query += whereClause;
    m_query += SQLPROCEDURECOLUMNS_QUERY2;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIProcedureColumnsMetadataSource::InitializeData()
{
    PrepareAndBind();

    BindIntColumn(m_position, 3);
    BindIntColumn(m_inOut, 5);
    BindIntColumn(m_dataLength, 7);
    BindIntColumn(m_dataPrecision, 8);
    BindIntColumn(m_dataScale, 9);
    m_schemaName.Set(1);
    m_procedureName.Set(2);
    m_dataTypeCell.Set(4);
    m_argumentName.Set(6);

    ExecQuery();
}
