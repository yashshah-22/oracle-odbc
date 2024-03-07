// =================================================================================================
///  @file OCIAbstractColumnMetadataSource.h
///
///  Definition of the class OCIAbstractColumnMetadataSource.
///
///  Copyright (C) 2012-2014 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIABSTRACTCOLUMNMETADATASOURCE_H_
#define _SIMBA_ORACLEOCI_OCIABSTRACTCOLUMNMETADATASOURCE_H_

#include "OCIMetadataSource.h"

namespace Simba
{
namespace Support
{
    class SqlDataTypeUtilities;
}
}

namespace Simba
{
namespace OracleOCI
{
    // @brief Enum for indexing into an array of type flags.
    enum TYPE_FLAG
    {
        EXACT_NUMERIC_TF = 0,
        CHARACTER_OR_BINARY_TF = 1,
        APPROX_NUMERIC_TF = 2,
        INTERVAL_TF = 3,
        WIDE_CHARACTER_TF = 4,
        LOB_TF = 5
    };

    // The number of type flags.
    static const simba_uint32 NUM_TYPE_FLAGS = 6;

    /// @brief Base metadata source class for OCI metadata source implementations for 'column'
    /// metadata sources.
    /// 
    /// SQLColumns
    /// SQLProcedureColumns
    /// SQLSpecialColumns
    /// 
    /// These metadata sources have type information for each row (which corresponds to the 
    /// metadata for 1 column in the data source). Data type information comes from the Oracle 
    /// database as a string data type name. This base class converts this type name into the 
    /// corresponding SQL type id and caches it, so that it need not be re-interpreted for each cell
    /// in a given row.
    class OCIAbstractColumnMetadataSource : public OCIMetadataSource
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_restrictions      Restrictions that may be applied to the metadata table
        /// @param in_context           The OCI context. (NOT OWN)
        /// @param in_isODBC3x          Flag indicating the driver is in ODBC 3x mode or not.
        /// @param in_settings          The settings for the connection to use.
        /// @param in_logger            The Logger. (NOT OWN)
        OCIAbstractColumnMetadataSource(
            Simba::DSI::DSIMetadataRestrictions& in_restrictions,
            OCIContext* in_context,
            bool in_isODBC3x,
            const OCISettings& in_settings,
            ILogger* in_logger);

        /// @brief Destructor.
        virtual ~OCIAbstractColumnMetadataSource();

        /// @brief Traverses the result set, moving on to the next row.
        ///
        /// @param in_direction         Direction to traverse through a result set.
        /// @param in_offset            Number of bytes in the data to skip.
        ///
        /// @return True if there are more rows to traverse; false if there are no more rows left.
        virtual bool Move(Simba::DSI::DSIDirection in_direction, simba_signed_native in_offset);

    // Protected ===================================================================================
    protected:

        // The buffer for the data type name.
        // It is the responsibility of the subclass to bind this buffer to the appropriate column.
        OCIStringColumn m_dataTypeCell;

        // Cache the data type name (Already converted to the target encoding)
        simba_string m_dataTypeName;

        // Cache the data type.
        simba_int16 m_dataType;

        // Cache the user data type.
        simba_uint16 m_userDataType;

        // Cache the pointer to the SqlDataTypeUtilities instance. (NOT OWN)
        SqlDataTypeUtilities* m_dataTypeUtilities;

        // Cache whether the current data type is an exact numeric, character or binary, or an
        // approximate numeric type. Intentionally using bools to avoid bit-shifting operations.
        // Format: m_isTypeFlags[0]: Is exact numeric?
        //         m_isTypeFlags[1]: Is character or binary?
        //         m_isTypeFlags[2]: Is approximate numeric?
        //         m_isTypeFlags[3]: Is interval type?
        //         m_isTypeFlags[4]: Is wide character type?
        //         m_isTypeFlags[5]: Is LOB type?
        bool m_isTypeFlags[NUM_TYPE_FLAGS];

        // Flag indicating if the driver is in a 3x mode or not.
        bool m_isODBC3x;
    };
}
}

#endif
