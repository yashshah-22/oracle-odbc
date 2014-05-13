// =================================================================================================
///  @file OCICLOBBuffer.h
///
///  Definition of the Class OCICLOBBuffer
///
///  Copyright (C) 2009-2012 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCICLOBBUFFER_H_
#define _SIMBA_ORACLEOCI_OCICLOBBUFFER_H_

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
}
}

namespace Simba
{
namespace OracleOCI
{
    /// @brief Encapsulates Oracle CLOB type buffers
    class OCICLOBBuffer : public OCIInternalBuffer
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_context       The OCI Context to create the LOB on. (NOT OWN)
        /// @param in_rowSize       The number of rows to be fetched from the Oracle database. Default value is 1.
        OCICLOBBuffer(OCIContext* in_context, simba_uint16 in_rowSize = 1);

        /// @brief Destructor.
        virtual ~OCICLOBBuffer();

        /// @brief Convert an Oracle CLOB to SQL_LONGVARCHAR.
        ///
        /// @param io_data          The target SqlData object. (NOT OWN)
        /// @param in_offset        Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize       Maximum number of bytes of data to returning in in_data.
        ///
        /// @return True if there is more data; false otherwise.
        bool ConvertToLongVarchar(
            SqlData* io_data, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

        /// @brief Convert an Oracle NCLOB to SQL_WLONGVARCHAR.
        ///
        /// @param io_data          The target SqlData object. (NOT OWN)
        /// @param in_offset        Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize       Maximum number of bytes of data to returning in in_data.
        ///
        /// @return True if there is more data; false otherwise.
        bool ConvertToWLongVarchar(
            SqlData* io_data, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

        /// @brief Moves the current row position pointer forward in the buffer.
        void MoveToNextRow();

    // Private =====================================================================================
    private:
        // The context for the object. (NOT OWN)
        OCIContext* m_context;

        // The total number of characters available to retrieve for the current cell.
        oraub8 m_totalNumCharsAvailable;

        // The number of characters retrieved so far for the current cell.
        oraub8 m_numCharsFetched;
    };
}
}

#endif
