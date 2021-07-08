// =================================================================================================
///  @file OCISqlDataFactory.cpp
///
///  Implementation of the class OCISqlDataFactory.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISqlDataFactory.h"

#include "OCICustomNumeric.h"
#include "OCICustomTimestamp.h"
#include "SqlData.h"
#include "SqlTypeMetadata.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlDataFactory::OCISqlDataFactory()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISqlDataFactory::~OCISqlDataFactory()
{
    ; // Do nothing.
}

// Protected =======================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
SqlData* OCISqlDataFactory::CreateNewCustomSqlData(SqlTypeMetadata* in_metadata)
{
    assert(in_metadata);

    switch (in_metadata->GetUserDataType())
    {
        case SQLT_NUM:
        {
            return new OCICustomNumeric(in_metadata);
        }

        case SQLT_DATE:
        case SQLT_TIMESTAMP:
        case SQLT_TIMESTAMP_TZ:
        case SQLT_TIMESTAMP_LTZ:
        {
            return new OCICustomTimestamp(in_metadata);
        }

        default:
        {
            return NULL;
        }
    }
}
