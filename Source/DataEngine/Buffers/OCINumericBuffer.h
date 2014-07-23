// =================================================================================================
///  @file OCINumericBuffer.h
///
///  Definition of the Class OCINumericBuffer
///
///  Copyright (C) 2009-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCINUMERICBUFFER_H_
#define _SIMBA_ORACLEOCI_OCINUMERICBUFFER_H_

#include "OCIInternalBuffer.h"

namespace Simba
{
namespace OracleOCI
{
    struct OCIContext;
}
namespace Support
{
    class SqlData;
    class SqlTypeMetadata;
}
}

namespace Simba
{
namespace OracleOCI
{
    /// @brief Encapsulates Oracle Number type buffers.
    class OCINumericBuffer : public OCIInternalBuffer
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_metadata      The type metadata for the value. (NOT OWN)
        /// @param in_rowSize       The number of rows to be stored in the buffer per fetch.
        OCINumericBuffer(
            SqlTypeMetadata* in_metadata, 
            simba_uint16 in_rowSize = 1);

        /// @brief Destructor.
        virtual ~OCINumericBuffer();
    };
}
}

#endif
