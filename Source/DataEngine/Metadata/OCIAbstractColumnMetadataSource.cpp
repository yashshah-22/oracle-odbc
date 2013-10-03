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
    ; // Do nothing.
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

        // Populate the m_isTypeFlags array.
        // 1st index determines if the type is an exact numeric.
        // 2nd index determines if the type is a char or binary.
        // 3rd index determines if the type is an approximate numeric.
        // 4th index determines if the type is an interval type.
        // 5th index determines if the type is a wide character type.
        if (m_dataTypeUtilities->IsCharacterOrBinaryType(m_dataType))
        {
            m_isTypeFlags[1] = true;
            m_isTypeFlags[0] = m_isTypeFlags[2] = m_isTypeFlags[3] = false;

            // Wide character types fall under IsCharacterOrBinaryType().
            m_isTypeFlags[4] = m_dataTypeUtilities->IsWideCharacterType(m_dataType);
        }
        else if (m_dataTypeUtilities->IsExactNumericType(m_dataType))
        {
            m_isTypeFlags[0] = true;
            m_isTypeFlags[1] = m_isTypeFlags[2] = m_isTypeFlags[3] = m_isTypeFlags[4] = false;
        }
        else if (m_dataTypeUtilities->IsApproximateNumericType(m_dataType))
        {
            m_isTypeFlags[2] = true;
            m_isTypeFlags[0] = m_isTypeFlags[1] = m_isTypeFlags[3] = m_isTypeFlags[4] = false;
        }
        else if (m_dataTypeUtilities->IsIntervalType(m_dataType))
        {
            m_isTypeFlags[3] = true;
            m_isTypeFlags[0] = m_isTypeFlags[1] = m_isTypeFlags[2] = m_isTypeFlags[4] = false;
        }

        return true;
    }

    return false;
}

