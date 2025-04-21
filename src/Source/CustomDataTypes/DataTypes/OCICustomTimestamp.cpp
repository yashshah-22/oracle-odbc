// =================================================================================================
///  @file OCICustomTimestamp.cpp
///
///  Implementation of the class OCICustomTimestamp.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCICustomTimestamp.h"

#include "OCITimestampBuffer.h"
#include "SqlTypeMetadata.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCICustomTimestamp::OCICustomTimestamp(SqlTypeMetadata* in_metadata) : 
    SqlData(*in_metadata),
    m_buffer(NULL),
    m_isInitialized(false)
{
    m_length = static_cast<simba_uint32>(sizeof(TDWTimestamp));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCICustomTimestamp::~OCICustomTimestamp()
{
    ; // Do nothing.
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void* OCICustomTimestamp::GetBuffer()
{
    if (IsNull())
    {
        return NULL;
    }

    // Perform the conversion from Oracle TIMESTAMP with timezone to SDK timestamp.
    // NOTE: We assume that if m_buffer is NULL, we're actually getting a buffer for a parameter.
    // otherwise we're doing retrieval from Oracle.
    if (m_buffer && !m_isInitialized)
    {
        m_buffer->ConvertToTimestamp(&m_timestampBuffer);
        m_isInitialized = true;
    }
    
    return &m_timestampBuffer;
}
