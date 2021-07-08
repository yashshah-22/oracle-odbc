// =================================================================================================
///  @file OCIStringColun.h
///
///  Definition of the class OCIStringColun.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISTRINGCOLUMN_H_
#define _SIMBA_ORACLEOCI_OCISTRINGCOLUMN_H_

#include "OracleOCI.h"
#include "OCIContext.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Helper class for binding columns as ASCII.
    struct OCIStringColumn
    {
        /// @brief Constructor.
        ///
        /// @param in_context           The context to make OCI calls on. (NOT OWN)
        OCIStringColumn(OCIContext* in_context);

        /// @brief Get the NUL-terminated string for the cell.
        ///
        /// @return The NUL-terminated string for the cell. (NOT OWN)
        simba_char* GetString()
        {
            return reinterpret_cast<simba_char*>(OCIStringPtr(m_context->m_envHandle, m_cell));
        }

        /// @brief Set the column to bind to for the cell.
        ///
        /// @param in_colNumber         The 1-based column number to bind to.
        void Set(ub4 in_colNumber);

        // The OCI context for this cell. (NOT OWN)
        OCIContext* m_context;

        // Cell binding. (NOT OWN)
        OCIString* m_cell;

        // Cell indicator, for checking NULL-ness.
        sb2 m_cellIndicator;
    };
}
}

#endif
