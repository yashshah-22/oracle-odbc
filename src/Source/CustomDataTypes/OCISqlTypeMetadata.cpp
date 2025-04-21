// =================================================================================================
///  @file OCISqlTypeMetadata.cpp
///
///  Implementation of the class OCISqlTypeMetadata.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISqlTypeMetadata.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlTypeMetadata::OCISqlTypeMetadata(SqlTypeMetadataFactory* in_parentFactory) :
    SqlTypeMetadata(*in_parentFactory)
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlTypeMetadata::~OCISqlTypeMetadata()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint32 OCISqlTypeMetadata::GetColumnSize(simba_uint32 in_charOrBinarySize)
{
    if (SQLT_TIMESTAMP_TZ == GetUserDataType())
    {
        // Account for the timezone.
        //return SqlTypeMetadata::GetColumnSize(in_charOrBinarySize) + 7;
        return SqlTypeMetadata::GetColumnSize() + 7;
    }
    //return SqlTypeMetadata::GetColumnSize(in_charOrBinarySize);
    return SqlTypeMetadata::GetColumnSize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
simba_uint32 OCISqlTypeMetadata::GetDisplaySize(simba_uint32 in_columnSize)
{
    if (SQLT_TIMESTAMP_TZ == GetUserDataType())
    {
        // Account for the timezone.
        //return SqlTypeMetadata::GetDisplaySize(in_columnSize) + 6;
        return SqlTypeMetadata::GetDisplaySize() + 6;
    }
    return SqlTypeMetadata::GetDisplaySize();
    //return SqlTypeMetadata::GetDisplaySize();
}
