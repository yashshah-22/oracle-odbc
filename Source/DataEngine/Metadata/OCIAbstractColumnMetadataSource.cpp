// =================================================================================================
///  @file OCIAbstractColumnMetadataSource.cpp
///
///  Implementation of the class OCIAbstractColumnMetadataSource.
///
///  Copyright (C) 2012-2014 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIAbstractColumnMetadataSource.h"

#include "OCIContext.h"
#include "OCIDataTypes.h"
#include "SqlDataTypeUtilities.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIAbstractColumnMetadataSource::OCIAbstractColumnMetadataSource(
    DSIMetadataRestrictions& in_restrictions,
    OCIContext* in_context,
    bool in_isODBC3x,
    const OCISettings& in_settings,
    ILogger* in_logger) :
        OCIMetadataSource(in_restrictions, in_context, in_settings, in_logger),
        m_dataTypeCell(in_context),
        m_dataTypeUtilities(SqlDataTypeUtilitiesSingleton::GetInstance()),
        m_isODBC3x(in_isODBC3x)
{
    memset(&m_isTypeFlags[0], 0, NUM_TYPE_FLAGS);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIAbstractColumnMetadataSource::~OCIAbstractColumnMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIAbstractColumnMetadataSource::Move(
    DSIDirection in_direction, 
    simba_signed_native in_offset)
{
    // Delegate to parent to fetch the next row first.
    if (OCIMetadataSource::Move(in_direction, in_offset))
    {
        // Now convert the data type name to the corresponding SQL type id and cache it.
        simba_string dataTypeName = m_dataTypeCell.GetString();
        OracleDataTypesItr dataTypeItr = 
            OCIDataTypesSingleton::GetInstance()->GetTypeInfo(dataTypeName);
        m_dataType = dataTypeItr->second.m_sqlType;
        m_userDataType = dataTypeItr->second.m_userDataType;

        // Modify the type names to remove the precision.
        if ((SQL_TYPE_TIMESTAMP == m_dataType) && 
            (0 == dataTypeName.find(OCI_TN_TIMESTAMP)))
        {
            if (simba_string::npos != dataTypeName.find("WITH TIME ZONE"))
            {
                dataTypeName = OCI_TN_TIMESTAMP_WTZ;
            }
            else if (simba_string::npos != dataTypeName.find("WITH LOCAL TIME ZONE"))
            {
                dataTypeName = OCI_TN_TIMESTAMP_WLTZ;
            }
            else
            {
                dataTypeName = OCI_TN_TIMESTAMP;
            }
        }
        else if (SQL_INTERVAL_YEAR_TO_MONTH == m_dataType)
        {
            assert(0 == dataTypeName.find(OCI_TN_INTERVALYEAR));
            dataTypeName = OCI_TN_INTERVALYEAR;
        }
        else if (SQL_INTERVAL_DAY_TO_SECOND == m_dataType)
        {
            assert(0 == dataTypeName.find(OCI_TN_INTERVALDAY));
            dataTypeName = OCI_TN_INTERVALDAY;
        }

        m_dataTypeName = ConvertASCIIToTargetEncoding(dataTypeName.c_str());

        memset(&m_isTypeFlags[0], 0, NUM_TYPE_FLAGS);

        // Populate the m_isTypeFlags array.
        if (m_dataTypeUtilities->IsCharacterOrBinaryType(m_dataType))
        {
            m_isTypeFlags[CHARACTER_OR_BINARY_TF] = true;

            // Wide character types fall under IsCharacterOrBinaryType().
            m_isTypeFlags[WIDE_CHARACTER_TF] = m_dataTypeUtilities->IsWideCharacterType(m_dataType);

            m_isTypeFlags[LOB_TF] = m_dataTypeUtilities->IsLOBType(m_dataType);
        }
        else if (m_dataTypeUtilities->IsExactNumericType(m_dataType))
        {
            m_isTypeFlags[EXACT_NUMERIC_TF] = true;
        }
        else if (m_dataTypeUtilities->IsApproximateNumericType(m_dataType))
        {
            m_isTypeFlags[APPROX_NUMERIC_TF] = true;
        }
        else if (m_dataTypeUtilities->IsIntervalType(m_dataType))
        {
            m_isTypeFlags[INTERVAL_TF] = true;
        }

        if (!m_isODBC3x &&
            m_dataTypeUtilities->IsDatetimeType(m_dataType))
        {
            if (SQL_TYPE_DATE == m_dataType)
            {
                m_dataType = SQL_DATE;
            }
            else if (SQL_TYPE_TIME == m_dataType)
            {
                m_dataType = SQL_TIME;
            }
            else if (SQL_TYPE_TIMESTAMP == m_dataType)
            {
                m_dataType = SQL_TIMESTAMP;
            }
        }

        return true;
    }

    return false;
}
