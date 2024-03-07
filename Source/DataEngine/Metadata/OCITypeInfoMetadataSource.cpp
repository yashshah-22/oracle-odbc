// =================================================================================================
///  @file OCITypeInfoMetadataSource.cpp
///
///  Implementation of the class OCITypeInfoMetadataSource.
///
///  Copyright (C) 2008-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCITypeInfoMetadataSource.h"

#include "DSITypeUtilities.h"
#include "NumberConverter.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"
#include "SqlDataTypeUtilities.h"
#include "TypeDefines.h"

#include <algorithm>

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
bool DataTypeSort(const OracleDataType& in_lhs, const OracleDataType& in_rhs)
{
    return in_lhs.m_sqlType < in_rhs.m_sqlType;
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCITypeInfoMetadataSource::OCITypeInfoMetadataSource(
    DSIMetadataRestrictions& in_restrictions,
    OCIContext* in_context,
    const OCISettings& in_settings,
    ILogger* in_logger) :
        OCIMetadataSource(in_restrictions, in_context, in_settings, in_logger),
        m_hasStartedFetch(false)
{
    // Only initialize SQL data type values if there is a restriction specified.
    DSIMetadataRestrictions::iterator restrictionIterator = 
        in_restrictions.find(DSI_DATA_TYPE_COLUMN_TAG);
    if (restrictionIterator != in_restrictions.end())
    {
        // Convert restriction filter from simba_wstring to simba_int16.
        m_sqlTypeRestriction = NumberConverter::ConvertWStringToInt16(restrictionIterator->second);
    }
    else
    {
        m_sqlTypeRestriction = SQL_ALL_TYPES;
    }

    InitializeTypeOrder();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCITypeInfoMetadataSource::~OCITypeInfoMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITypeInfoMetadataSource::CloseCursor()
{
    // Move iterator to the end of the data types vector.
    m_curDataTypeItr = m_dataTypes.end();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCITypeInfoMetadataSource::GetMetadata(
    DSIOutputMetadataColumnTag in_columnTag, 
    SqlData* in_data, 
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    switch (in_columnTag)
    {
        case DSI_DATA_TYPE_NAME_COLUMN_TAG:
        {
            return ConvertASCIIToUnicode(
                m_curDataTypeItr->m_typeName.c_str() + in_offset,
                in_maxSize,
                in_data);
        }

        case DSI_DATA_TYPE_COLUMN_TAG:
        {
            memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_sqlType, sizeof(simba_int16));
            return false;
        }

        case DSI_COLUMN_SIZE_COLUMN_TAG:
        {
            memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_columnSize, sizeof(simba_int32));
            return false;
        }

        case DSI_LITERAL_PREFIX_COLUMN_TAG:
        {
            return DSITypeUtilities::OutputWVarCharStringData(
                m_curDataTypeItr->m_literalPrefix,
                in_data,
                in_offset,
                in_maxSize);
        }

        case DSI_LITERAL_SUFFIX_COLUMN_TAG:
        {
            return DSITypeUtilities::OutputWVarCharStringData(
                m_curDataTypeItr->m_literalSuffix,
                in_data,
                in_offset,
                in_maxSize);
        }

        case DSI_CREATE_PARAM_COLUMN_TAG:
        {
            return DSITypeUtilities::OutputWVarCharStringData(
                m_curDataTypeItr->m_createParams,
                in_data,
                in_offset,
                in_maxSize);
        }

        case DSI_NULLABLE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = 
                static_cast<simba_int16>(m_curDataTypeItr->m_nullable);
            return false;
        }

        case DSI_CASE_SENSITIVE_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();
            simba_int16 caseSensitive = SQL_FALSE;

            if (dataTypeUtilities->IsCharacterType(m_curDataTypeItr->m_sqlType) ||
                dataTypeUtilities->IsWideCharacterType(m_curDataTypeItr->m_sqlType))
            {
                if (m_curDataTypeItr->m_isCaseSensitive)
                {
                    caseSensitive = SQL_TRUE;
                }
            }

            memcpy(in_data->GetBuffer(), &caseSensitive, sizeof(simba_int16));
            return false;
        }

        case DSI_SEARCHABLE_COLUMN_TAG:
        {
            *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) =
                static_cast<simba_int16>(m_curDataTypeItr->m_searchable);
            return false;
        }

        case DSI_UNSIGNED_ATTRIBUTE_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();

            if (!dataTypeUtilities->IsApproximateNumericType(m_curDataTypeItr->m_sqlType) &&
                !dataTypeUtilities->IsExactNumericType(m_curDataTypeItr->m_sqlType) &&
                !dataTypeUtilities->IsIntegerType(m_curDataTypeItr->m_sqlType))
            {
                in_data->SetNull(true);
            }
            else
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = 
                    static_cast<simba_int16>(m_curDataTypeItr->m_isUnsigned);
            }

            return false;
        }

        case DSI_FIXED_PREC_SCALE_COLUMN_TAG:
        {
            if (m_curDataTypeItr->m_hasFixedPrecionAndScale)
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_TRUE;
            }
            else
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = SQL_FALSE;
            }

            return false;
        }

        case DSI_AUTO_UNIQUE_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();

            if (!dataTypeUtilities->IsNumericType(m_curDataTypeItr->m_sqlType) ||
                (SQL_NULL_DATA == m_curDataTypeItr->m_isAutoUnique))
            {
                in_data->SetNull(true);
            }
            else
            {
                memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_isAutoUnique, sizeof(simba_int16));
            }

            return false;
        }

        case DSI_LOCAL_TYPE_NAME_COLUMN_TAG:
        {
            return ConvertASCIIToUnicode(
                m_curDataTypeItr->m_localizedTypeName.c_str() + in_offset,
                in_maxSize,
                in_data);
        }

        case DSI_MINIMUM_SCALE_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();

            if (dataTypeUtilities->IsExactNumericType(m_curDataTypeItr->m_sqlType) ||
                dataTypeUtilities->IsIntegerType(m_curDataTypeItr->m_sqlType) ||
                (SQL_BIT == m_curDataTypeItr->m_sqlType))
            {
                memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_minScale, sizeof(simba_int16));
            }
            else if ((SQL_TYPE_TIME == m_curDataTypeItr->m_sqlType) ||
                     (SQL_TYPE_TIMESTAMP == m_curDataTypeItr->m_sqlType) ||
                     (SQL_TIME == m_curDataTypeItr->m_sqlType) ||
                     (SQL_TIMESTAMP == m_curDataTypeItr->m_sqlType))
            {
                // The datetime types except DATE can have scales for their fractional components.
                memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_minScale, sizeof(simba_int16));
            }
            else
            {
                in_data->SetNull(true);
            }

            return false;
        }

        case DSI_MAXIMUM_SCALE_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();

            if (dataTypeUtilities->IsExactNumericType(m_curDataTypeItr->m_sqlType) ||
                dataTypeUtilities->IsIntegerType(m_curDataTypeItr->m_sqlType) ||
                (SQL_BIT == m_curDataTypeItr->m_sqlType))
            {
                memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_maxScale, sizeof(simba_int16));
            }
            else if ((SQL_TYPE_TIME == m_curDataTypeItr->m_sqlType) ||
                     (SQL_TYPE_TIMESTAMP == m_curDataTypeItr->m_sqlType) ||
                     (SQL_TIME == m_curDataTypeItr->m_sqlType) ||
                     (SQL_TIMESTAMP == m_curDataTypeItr->m_sqlType))
            {
                // The datetime types except DATE can have scales for their fractional components.
                memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_maxScale, sizeof(simba_int16));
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
                SqlDataTypeUtilitiesSingleton::GetInstance()->GetVerboseTypeFromConciseType(
                    m_curDataTypeItr->m_sqlType);
            return false;
        }

        case DSI_SQL_DATETIME_SUB_COLUMN_TAG:
        {
            simba_int16 subType = 
                SqlDataTypeUtilitiesSingleton::GetInstance()->GetIntervalCodeFromConciseType(
                    m_curDataTypeItr->m_sqlType);

            if (0 == subType)
            {
                in_data->SetNull(true);
            }
            else
            {
                memcpy(in_data->GetBuffer(), &subType, sizeof(simba_int16));
            }

            return false;
        }

        case DSI_NUM_PREC_RADIX_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();

            // See http://msdn.microsoft.com/en-us/library/ms714632%28d=lightweight,v=VS.85%29.aspx
            if (dataTypeUtilities->IsApproximateNumericType(m_curDataTypeItr->m_sqlType) ||
                dataTypeUtilities->IsIntegerType(m_curDataTypeItr->m_sqlType) ||
                dataTypeUtilities->IsExactNumericType(m_curDataTypeItr->m_sqlType))
            {
                // Return 10 since COLUMN_SIZE returns the number of digits.
                // Approximate numeric types could return 2 if COLUMN_SIZE returned the number of 
                // bits.
                *reinterpret_cast<simba_int32*>(in_data->GetBuffer()) = 10;
            }
            else
            {
                in_data->SetNull(true);
            }

            return false;
        }

        case DSI_INTERVAL_PRECISION_COLUMN_TAG:
        {
            SqlDataTypeUtilities* dataTypeUtilities = SqlDataTypeUtilitiesSingleton::GetInstance();
            if (dataTypeUtilities->IsIntervalType(m_curDataTypeItr->m_sqlType))
            {
                *reinterpret_cast<simba_int16*>(in_data->GetBuffer()) = 
                    m_curDataTypeItr->m_intervalPrecision;
            }
            else
            {
                in_data->SetNull(true);
            }

            return false;
        }

        case DSI_USER_DATA_TYPE_COLUMN_TAG:
        {
            // Get the user data type.
            memcpy(in_data->GetBuffer(), &m_curDataTypeItr->m_userDataType, sizeof(simba_uint16));

            return false;
        }

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCITypeInfoMetadataSource::Move(DSIDirection in_direction, simba_signed_native in_offset)
{
    UNUSED(in_offset);
    assert(DSI_DIR_NEXT == in_direction);

    if (!m_hasStartedFetch)
    {
        m_curDataTypeItr = m_dataTypes.begin();
        m_hasStartedFetch = true;

        assert(!m_dataTypes.empty());

        // If there is no SQL type information, then there are no filters or restrictions 
        // and the result set will continue as long as there is a row.
        if ((SQL_ALL_TYPES == m_sqlTypeRestriction) || 
            (m_curDataTypeItr->m_sqlType == m_sqlTypeRestriction))
        {
            return true;
        }
    }

    if (SQL_ALL_TYPES == m_sqlTypeRestriction)
    {
        return (++m_curDataTypeItr != m_dataTypes.end());
    }

    // If there is SQL type information, then the iterator will find data type elements that satisfy
    // the filter and continue until all of them are found or no more rows are left to be added to 
    // the result set.
    while (++m_curDataTypeItr != m_dataTypes.end())
    {
        if (m_curDataTypeItr->m_sqlType == m_sqlTypeRestriction)
        {
            return true;
        }
    }

    return false;
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCITypeInfoMetadataSource::InitializeTypeOrder()
{
    OracleDataTypes* dataTypes = OCIDataTypesSingleton::GetInstance()->GetDataTypes();
    assert(dataTypes);

    // Data types should be ordered according to their SQL type, not their type name, so create that
    // ordering here. First just insert all the types.
    m_dataTypes.reserve(dataTypes->size());
    for (OracleDataTypes::const_iterator itr = dataTypes->begin(); itr != dataTypes->end(); ++itr)
    {
        m_dataTypes.push_back(itr->second);
    }

    // Now sort the vector according to SQL type.
    std::sort(m_dataTypes.begin(), m_dataTypes.end(), DataTypeSort);
}
