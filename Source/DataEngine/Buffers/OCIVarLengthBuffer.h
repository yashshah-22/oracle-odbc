// =================================================================================================
///  @file OCIVarLenghType.h
///
///  Definition of the Class OCIVarLengthBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIVARLENGTHTYPE_H_
#define _SIMBA_ORACLEOCI_OCIVARLENGTHTYPE_H_

#include "OCIInternalBuffer.h"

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
        /// @param in_sqlType
        /// @param in_columnSize
        /// @param in_rowSize       The number of rows to be stored in the buffer per fetch.
        OCIVarLengthBuffer(
            simba_int16 in_sqlType, 
            simba_uint32 in_columnSize, 
            simba_uint16 in_rowSize = 1);

        /// @brief Destructor.
        ~OCIVarLengthBuffer();

        /// @brief Attach an unowned buffer, replacing the owned buffer. 
        ///
        /// This also sets the length. This method has no effect on fixed length types.
        ///
        /// Any buffers allocated via SetLength will be released, and calling SetLength()
        /// with a buffer already attached will detach the buffer and allocate a new
        /// owned buffer. Data will not be copied from attached to owned buffers.
        ///
        /// @param in_buffer        Buffer to attach. May be NULL only for in_length 0. (NOT OWN)
        /// @param in_length        Length of in_buffer.
        void AttachBuffer(simba_byte* in_buffer, simba_uint32 in_length);

        /// @brief Moves the current row position pointer forward in the buffer.
        void MoveToNextRow();
    };
}
}

#endif
