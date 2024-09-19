// =================================================================================================
///  @file OCICustomNumeric.h
///
///  Definition of the Class OCICustomNumeric
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCICUSTOMNUMERIC_H_
#define _SIMBA_ORACLEOCI_OCICUSTOMNUMERIC_H_

#include "OracleOCI.h"

#include "OCINumericBuffer.h"
#include "SqlData.h"

namespace Simba
{
namespace OracleOCI
{
    /// @brief Encapsulates the SQL_NUMERIC type for Oracle.
    class OCICustomNumeric : public SqlData
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        ///
        /// @param in_metadata      The metadata for this type. (NOT OWN)
        OCICustomNumeric(SqlTypeMetadata* in_metadata);

        /// @brief Destructor.
        virtual ~OCICustomNumeric();

        /// @brief Returns the attached buffer.
        ///
        /// @return The attached data buffer. (NOT OWN)
        virtual void* GetBuffer();

        /// @brief Get the OCI internal data buffer for this SqlData object.
        ///
        /// @return The OCI internal data buffer for this object. (NOT OWN)
        const simba_byte* GetInternalBuffer()
        {
            // Note: This method is only to be called by converter classes. If it does get called
            // by a converter class, there must be new data in this SqlData, meaning that the
            // SEN buffer is now out-of-date so this is no longer "initialized".
            return m_buffer->GetBuffer();
        }

        /// @brief Set the OCI internal data buffer for this SqlData object.
        ///
        /// @param in_buffer        The OCI internal data buffer to set. (NOT OWN)
        void SetInternalBuffer(OCINumericBuffer* in_buffer)
        {
            m_buffer = in_buffer;
           
            m_isInitialized = false;
            // NULL values should be detected before this point.
            assert(0xFF != *m_buffer->GetBuffer());
        }

    // Private =====================================================================================
    private:
        // The OCI internal type buffer. (NOT OWN)
        OCINumericBuffer* m_buffer;

        // The SDK numeric data buffer.
        TDWExactNumericType m_numericBuffer;

        // Flag indicating if m_numericBuffer is initialized.
        bool m_isInitialized;
    };
}
}

#endif
