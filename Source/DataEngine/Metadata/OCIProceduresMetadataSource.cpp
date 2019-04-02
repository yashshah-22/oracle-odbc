// =================================================================================================
///  @file OCIProceduresMetadataSource.cpp
///
///  Implementation of the class OCIProceduresMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIProceduresMetadataSource.h"

#include "DSITypeUtilities.h"
#include "OCIContext.h"
#include "OCIDataEngineUtilities.h"
#include "SqlData.h"

using namespace Simba::OracleOCI;
using namespace Simba::DSI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIProceduresMetadataSource::OCIProceduresMetadataSource(
    DSIMetadataRestrictions& in_restrictions, 
    OCIContext* in_context,
    ILogger* in_logger) :
        OCIMetadataSource(in_restrictions, in_context, in_logger),
        m_schemaName(in_context), 
        m_procedureName(in_context)
{
    GenerateQuery(in_restrictions);
    InitializeData();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCIProceduresMetadataSource::~OCIProceduresMetadataSource()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
bool OCIProceduresMetadataSource::GetMetadata(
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

        case DSI_NUM_INPUT_PARAMS_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);
            return false;
        }

        case DSI_NUM_OUTPUT_PARAMS_COLUMN_TAG:
        {
            // Not Supported.
            in_data->SetNull(true);
            return false;
        }

        case DSI_NUM_RESULT_SETS_COLUMN_TAG:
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

        case DSI_PROCEDURE_TYPE_COLUMN_TAG:
        {
            ConvertIntTo<simba_int16>(m_procedureType, in_data);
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
void OCIProceduresMetadataSource::GenerateQuery(DSIMetadataRestrictions& in_restrictions)
{
    simba_wstring whereClause(L"");
    
    for (DSIMetadataRestrictions::iterator iter = in_restrictions.begin(); 
         iter != in_restrictions.end(); 
         ++iter)
    {
        if (0 != iter->second.GetLength())
        {
            if (0 != whereClause.GetLength())
            {
                whereClause += L" AND ";
            }
            
            switch (iter->first)
            {
                case DSI_SCHEMA_NAME_COLUMN_TAG: 
                {
                    whereClause += L" OWNER LIKE ";
                    whereClause += Restriction(iter->second, SQLT_STR);
                    whereClause += ESCAPE_CLAUSE;

                    break;
                }
                
                case DSI_PROCEDURE_NAME_COLUMN_TAG: 
                {
                    whereClause += L" (PROCEDURE_NAME LIKE ";
                    whereClause += Restriction(iter->second, SQLT_STR);
                    whereClause += ESCAPE_CLAUSE;
                    whereClause += L" OR OBJECT_NAME LIKE ";
                    whereClause += Restriction(iter->second, SQLT_STR);
                    whereClause += ESCAPE_CLAUSE;
                    whereClause += L" )";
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

    m_query = SQLPROCEDURES_QUERY1;
    m_query += whereClause;
    m_query += SQLPROCEDURES_QUERY2;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIProceduresMetadataSource::InitializeData()
{
    PrepareAndBind();

    BindIntColumn(m_procedureType, 3);
    m_schemaName.Set(1);
    m_procedureName.Set(2);

    ExecQuery();

}
