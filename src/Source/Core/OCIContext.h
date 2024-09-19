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

        // The OCI Server handle. (NOT OWN)
        OCIServer *m_ociServerHandle;

        // The OCI Environment handle. (NOT OWN)
        OCIEnv* m_envHandle;

        // The OCI Error handle. (NOT OWN)
        OCIError* m_errorHandle;

        // The OCI Statement handle. (NOT OWN)
        OCIStmt* m_stmtHandle;

        // The OCI Statement Tag.
        simba_string  m_stmtTag;

        // @brief Constructor.
        // [ORCL-850] : replacing NUll with nullptr for Sonar fix
        OCIContext() :
            m_svcHandle(nullptr),
            m_ociServerHandle(nullptr),
            m_envHandle(nullptr),
            m_errorHandle(nullptr),
            m_stmtHandle(nullptr)
        {
            ; // Do nothing.
        }
    };
}
}

#endif
