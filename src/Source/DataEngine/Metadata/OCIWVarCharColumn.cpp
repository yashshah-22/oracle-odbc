// =================================================================================================
///  @file OCIWVarCharColumn.cpp
///
///  Implementation of the class OCIWVarCharColumn.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#include "OCIWVarCharColumn.h"

#include "EncodingInfo.h"

using namespace Simba::OracleOCI;

// Helpers =========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Helper function to bind a string column as unicode to make it easier to output as 
/// SQL_WCHAR/WVARCHAR/WLONGVARCHAR.
///
/// @param in_columnBinding     The OCI column binding. (NOT OWN)
/// @param in_context           The context to call on. (NOT OWN)
////////////////////////////////////////////////////////////////////////////////////////////////////
inline void BindOCIColumnAsUnicode(OCIDefine* in_columnBinding, OCIContext* in_context)
{
    assert(in_columnBinding);
    assert(in_context);

    ub2 csid = OCI_UTF16ID;
    sword errCode = OCIAttrSet(
        in_columnBinding,
        OCI_HTYPE_DEFINE,
        &csid,
        0,
        OCI_ATTR_CHARSET_ID,
        in_context->m_errorHandle);
    CHK_OCI_SUCCESS(in_context->m_errorHandle, errCode);

    ub1 cform = SQLCS_NCHAR;
    errCode = OCIAttrSet(
        in_columnBinding,
        static_cast<ub4>(OCI_HTYPE_DEFINE),
        &cform,
        0,
        OCI_ATTR_CHARSET_FORM,
        in_context->m_errorHandle);
    CHK_OCI_SUCCESS(in_context->m_errorHandle, errCode);
}

// Public ==========================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////
OCIWVarCharColumn::OCIWVarCharColumn(OCIContext* in_context) :
    m_context(in_context),
    m_cellBinding(NULL),
    m_cellIndicator(0),
    m_cellLength(0)
{
    assert(m_context);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
void OCIWVarCharColumn::Set(ub4 in_colNumber)
{
    OCIParam* columnHandle = NULL;

    // Get a handle to the column.
    sword errCode = OCIParamGet(
        m_context->m_stmtHandle, 
        OCI_HTYPE_STMT, 
        m_context->m_errorHandle, 
        reinterpret_cast<void**>(&columnHandle), 
        in_colNumber);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    // Get the max length of the column.
    sb4 bufferLength = 0;
    errCode = OCIAttrGet(
        columnHandle, 
        OCI_DTYPE_PARAM, 
        &bufferLength, 
        NULL, 
        OCI_ATTR_CHAR_SIZE, 
        m_context->m_errorHandle);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    // Adjust the char length for the size.
    bufferLength = (bufferLength + 1) * OCI_MAX_NUM_BYTES_PER_CHAR;

    // Allocate memory for the cell.
    m_cellBinding = new simba_byte[bufferLength];

    // Bind the data.
    OCIDefine* def = NULL;
    errCode = OCIDefineByPos(
        m_context->m_stmtHandle, 
        &def, 
        m_context->m_errorHandle, 
        in_colNumber,
        m_cellBinding,
        bufferLength,
        SQLT_STR,
        &m_cellIndicator, 
        &m_cellLength, 
        0, 
        OCI_DEFAULT);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

    // Get it as unicode.
    BindOCIColumnAsUnicode(def, m_context);

    // Free the column parameter.
    errCode = OCIDescriptorFree(columnHandle, OCI_DTYPE_PARAM);
    CHK_OCI_SUCCESS(m_context->m_errorHandle, errCode);

}
