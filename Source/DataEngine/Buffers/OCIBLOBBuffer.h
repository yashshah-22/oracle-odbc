// =================================================================================================
///  @file OCIBLOBBuffer.h
///
///  Definition of the Class OCIBLOBBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIBaLOBBUFFER_H_
#define _SIMBA_ORACLEOCI_OCIBaLOBBUFFER_H_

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
    /// @brief Encapsulates Oracle BLOB type buffers
    class OCIBLOBBuffer : public OCIInternalBuffer
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_metadata
        /// @param in_context       The OCI Context to create the LOB on. (NOT OWN)
        /// @param in_rowSize       The number of rows to be fetched from the Oracle database. Default value is 1.
        OCIBLOBBuffer(
            SqlTypeMetadata* in_metadata, 
            OCIContext* in_context, 
            simba_uint16 in_rowSize = 1);

        /// @brief Destructor.
        virtual ~OCIBLOBBuffer();

        /// @brief Convert an Oracle BFILE to SQL_LONGVARBINARY.
        ///
        /// @param io_data          The target SqlData object. (NOT OWN)
        /// @param in_offset        Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize       Maximum number of bytes of data to returning in in_data.
        ///
        /// @return True if there is more data; false otherwise.
        bool ConvertBFileToLongVarbinary(
            SqlData* io_data, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

        /// @brief Convert an Oracle BLOB/BFILE to SQL_LONGVARBINARY.
        ///
        /// @param io_data          The target SqlData object. (NOT OWN)
        /// @param in_offset        Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize       Maximum number of bytes of data to returning in in_data.
        ///
        /// @return True if there is more data; false otherwise.
        bool ConvertToLongVarbinary(
            SqlData* io_data, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

        /// @brief Moves the current row position pointer forward in the buffer.
        void MoveToNextRow();

    // Private =====================================================================================
    private:
        // The context for the object. (NOT OWN)
        OCIContext* m_context;
    };
}
}

#endif
