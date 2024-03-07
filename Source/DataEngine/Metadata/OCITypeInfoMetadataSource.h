// =================================================================================================
///  @file OCITypeInfoMetadataSource.h
///
///  Definition of the class OCITypeInfoMetadataSource.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCITYPEINFOMETADATASOURCE_H_
#define _SIMBA_ORACLEOCI_OCITYPEINFOMETADATASOURCE_H_

#include "OCIMetadataSource.h"

#include "OCIDataTypes.h"    // For OracleDataTypes and OracleDataTypesItr typedefs.

namespace Simba
{
namespace OracleOCI
{
    /// @brief Metadata source for data type information about the database.
    class OCITypeInfoMetadataSource : public OCIMetadataSource
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor.
        /// 
        /// @param in_restrictions      Restrictions that may be applied to the metadata table.
        /// @param in_context           The OCIContext. (NOT OWN)
        /// @param in_settings          The settings for the connection to use.
        /// @param in_logger            The Logger. (NOT OWN)
        OCITypeInfoMetadataSource(
            Simba::DSI::DSIMetadataRestrictions& in_restrictions,
            OCIContext* in_context,
            const OCISettings& in_settings,
            ILogger* in_logger);

        /// @brief Destructor.
        ~OCITypeInfoMetadataSource();

        /// @brief Closes the DSI's internal result cursor and clears associated memory.
        virtual void CloseCursor();

        /// @brief Fills in in_data with data for the given column in the current row. 
        /// 
        /// The target column is identified by in_columnTag which can be found in 
        /// DSIMetadataColumnIdentifierDefns.h
        ///
        /// @param in_columnTag         Identifier that identifies a column.
        /// @param in_data              Holds a buffer to store the requested data. (NOT OWN)
        /// @param in_offset            Number of bytes in the data to skip before copying into in_data.
        /// @param in_maxSize           Maximum number of bytes of data to return in in_data.
        /// 
        /// @return True if there is more data; false otherwise.
        virtual bool GetMetadata(
            Simba::DSI::DSIOutputMetadataColumnTag in_columnTag,
            SqlData* in_data, 
            simba_signed_native in_offset,
            simba_signed_native in_maxSize);

        /// @brief Traverses the result set, moving on to the next row.
        ///
        /// @param in_direction         Direction to traverse through a result set
        /// @param in_offset            Number of bytes in the data to skip
        ///
        /// @return True if there are more rows to traverse; false if there are no more rows left.
        virtual bool Move(Simba::DSI::DSIDirection in_direction, simba_signed_native in_offset);

    // Private =====================================================================================
    private:
        /// @brief Initialize the order to navigate through the types.
        void InitializeTypeOrder();

        // Collection of supported Oracle data types, in traversal order.
        std::vector<OracleDataType> m_dataTypes;

        // Iterator to the current data type.
        std::vector<OracleDataType>::const_iterator m_curDataTypeItr;

        // Indicates whether Move() has been called yet.
        bool m_hasStartedFetch;

        // SQL data type in simba_int16 format for data type filter comparisons.
        simba_int16 m_sqlTypeRestriction;
    };
}
}

#endif
