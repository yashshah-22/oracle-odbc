// =================================================================================================
///  @file OCIWVarCharColumn.h
///
///  Definition of the class OCIWVarCharColumn.
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIWVARCHARCOLUMN_H_
#define _SIMBA_ORACLEOCI_OCIWVARCHARCOLUMN_H_

#include "OracleOCI.h"

#include "AutoPtr.h"
#include "OCIContext.h"
#include "OCIVarLengthBuffer.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Helper class used to simplify binding of columns as unicode.
    struct OCIWVarCharColumn
    {
        /// @brief Constructor.
        ///
        /// @param in_context       The context to make OCI calls on. (NOT OWN)
        OCIWVarCharColumn(OCIContext* in_context);

        /// @brief Set the column to bind to for the cell.
        ///
        /// @param in_colNumber         The 1-based column number to bind to.
        void Set(ub4 in_colNumber);

        // The OCI context for this cell. (NOT OWN)
        OCIContext* m_context;

        // The data bound. (OWN)
        simba_byte* m_cellBinding;

        // Cell indicator, for checking NULL-ness.
        sb2 m_cellIndicator;

        // The length of the cell. Populated on fetch, not during construction!
        ub2 m_cellLength;
    };
}
}

#endif
