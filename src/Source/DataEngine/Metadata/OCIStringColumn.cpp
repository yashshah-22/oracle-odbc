// =================================================================================================
///  @file OCIStringColumn.cpp
///
///  Implementation of the class OCIStringColumn.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIStringColumn.h"

using namespace Simba::OracleOCI;

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIStringColumn::OCIStringColumn(OCIContext* in_context) :
    m_context(in_context),
    m_cell(NULL),
    m_cellIndicator(0)
{
    assert(m_context);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIStringColumn::Set(ub4 in_colNumber)
{
    OCIParam* columnHandle = NULL;

    sword errCode = OCIParamGet(
        m_context->m_stmtHandle, 
        OCI_HTYPE_STMT, 
        m_context->m_errorHandle, 
        reinterpret_cast<void**>(&columnHandle), 
        in_colNumber);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    sb4 bufferLength = 0;
    errCode = OCIAttrGet(
        columnHandle, 
        OCI_DTYPE_PARAM, 
        &bufferLength, 
        NULL, 
        OCI_ATTR_CHAR_SIZE, 
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    errCode = OCIStringResize(
        m_context->m_envHandle, 
        m_context->m_errorHandle, 
        bufferLength + 1, 
        &m_cell);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    OCIDefine* def = NULL;
    errCode = OCIDefineByPos(
        m_context->m_stmtHandle, 
        &def, 
        m_context->m_errorHandle, 
        in_colNumber, 
        &m_cell, 
        bufferLength, 
        SQLT_VST, 
        &m_cellIndicator, 
        0, 
        0, 
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);


    // Free the column parameter.
    errCode = OCIDescriptorFree(columnHandle, OCI_DTYPE_PARAM);

    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

}
