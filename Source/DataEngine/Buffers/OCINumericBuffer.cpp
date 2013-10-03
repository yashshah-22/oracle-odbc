// =================================================================================================
///  @file OCINumericBuffer.cpp
///
///  Implementation of the Class OCINumericBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#include "OCINumericBuffer.h"

#include "SqlData.h"
#include "SqlTypeMetadata.h"
#include "TDWExactNumericType.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCINumericBuffer::OCINumericBuffer(OCIContext* in_context, SqlTypeMetadata* in_metadata, simba_uint16 in_rowSize) : 
    OCIInternalBuffer(),
    m_context(in_context)
{
    m_length = in_metadata->GetPrecision() + 50;
    m_ociDataType = SQLT_VNU;
    m_dataBuffer = new simba_byte[(m_length * in_rowSize)];
    m_bufferAtRow = m_dataBuffer;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
OCINumericBuffer::~OCINumericBuffer()
{
    ; // Do nothing.
}
////////////////////////////////////////////////////////////////////////////////////////////////////
void OCINumericBuffer::MoveToNextRow()
{
    m_bufferAtRow = m_bufferAtRow + m_length;
}