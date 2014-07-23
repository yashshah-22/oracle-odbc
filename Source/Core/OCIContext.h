// =================================================================================================
///  @file OCIContext.h
///
///  Definition of the struct OCIContext.
///
///  Copyright (C) 2012-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCICONTEXT_H_
#define _SIMBA_ORACLEOCI_OCICONTEXT_H_

#include "OracleOCI.h"

namespace Simba
{
namespace OracleOCI
{
    struct OCIContext
    {
        // The OCI Service handle. (NOT OWN)
        OCISvcCtx* m_svcHandle;

        // The OCI Environment handle. (NOT OWN)
        OCIEnv* m_envHandle;

        // The OCI Error handle. (NOT OWN)
        OCIError* m_errorHandle;

        // The OCI Statement handle. (NOT OWN)
        OCIStmt* m_stmtHandle;

        // The NLS character set for the database.
        ub2 m_charSet;

        // @brief Constructor.
        OCIContext() : 
            m_svcHandle(NULL), 
            m_envHandle(NULL), 
            m_errorHandle(NULL), 
            m_stmtHandle(NULL),
            m_charSet(OCI_AL32UTF8)
        {
            ; // Do nothing.
        }
    };
}
}

#endif
