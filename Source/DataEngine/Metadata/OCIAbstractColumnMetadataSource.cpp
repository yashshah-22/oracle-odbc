// =================================================================================================
///  @file OCIAbstractColumnMetadataSource.cpp
///
///  Implementation of the class OCIAbstractColumnMetadataSource.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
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
    OCIContext* in_context) :
        OCIMetadataSource(in_restrictions, in_context),
        m_dataTypeCell(in_context),
        m_dataTypeUtilities(SqlDataTypeUtilitiesSingleton::GetInstance())
{
    InitializeTypeFlags();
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
        m_dataTypeName = m_dataTypeCell.GetString();

        OracleDataTypesItr dataTypes = OCIDataTypesSingleton::GetInstance()->GetTypeInfo(m_dataTypeName);
        m_dataType = dataTypes->second.m_sqlType;
        m_userDataType = dataTypes->second.m_userDataType;

        InitializeTypeFlags();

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

        return true;
    }

    return false;
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIAbstractColumnMetadataSource::InitializeTypeFlags()
{
    memset(&m_isTypeFlags[0], 0, NUM_TYPE_FLAGS); 
}
