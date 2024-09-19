// =================================================================================================
///  @file OCISchemaOnlyMetadataSource.cpp
///
///  Implementation of the class OCISchemaOnlyMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCISchemaOnlyMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCISchemaOnlyMetadataSource::OCISchemaOnlyMetadataSource(
    DSIMetadataRestrictions& in_restrictions,
    OCIContext* in_context,
    const OCISettings& in_settings,
    ILogger* in_logger) :
        OCIMetadataSource(in_restrictions, in_context, in_settings, in_logger),
        m_schemaName(in_context)
{
    m_query = SQLSCHEMASONLY_QUERY;
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCISchemaOnlyMetadataSource::~OCISchemaOnlyMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCISchemaOnlyMetadataSource::GetMetadata(
    DSIOutputMetadataColumnTag in_columnTag, 
    SqlData* in_data, 
    simba_signed_native in_offset, 
    simba_signed_native in_maxSize)
{
    switch (in_columnTag)
    {
        case DSI_SCHEMA_NAME_COLUMN_TAG:
        {
            return CopyCharData(m_schemaName, in_data, in_offset, in_maxSize);
        }

        default:
        {
            OCITHROWGEN("OCIMetadataColumnNotFound");
        }
    }
}

// Private =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCISchemaOnlyMetadataSource::InitializeData()
{
    // Describe the schemas in the database.
    PrepareAndBind();

    m_schemaName.Set(1);

    ExecQuery();
}
