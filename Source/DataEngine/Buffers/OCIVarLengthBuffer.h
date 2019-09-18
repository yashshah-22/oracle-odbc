// =================================================================================================
///  @file OCIVarLenghType.h
///
///  Definition of the Class OCIVarLengthBuffer
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIVARLENGTHTYPE_H_
#define _SIMBA_ORACLEOCI_OCIVARLENGTHTYPE_H_

#include "OCIInternalBuffer.h"

namespace Simba
{
namespace Support
{
    class SqlTypeMetadata;
}
}

namespace Simba
{
namespace OracleOCI
{
    /// @brief Encapsulates Oracle string type buffers.
    class OCIVarLengthBuffer : public OCIInternalBuffer
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_sqlMeta       The SQL metadata for the buffer. (NOT OWN)
        /// @param in_columnSize    The column size for the data type for the buffer.
        /// @param in_rowSize       The number of rows to be stored in the buffer per fetch.
        OCIVarLengthBuffer(
            SqlTypeMetadata* in_sqlMeta, 
            simba_uint32 in_columnSize, 
            simba_uint32 in_rowSize = 1);

        /// @brief Destructor.
        ~OCIVarLengthBuffer();
    };
}
}

#endif
