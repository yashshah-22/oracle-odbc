// =================================================================================================
///  @file OCISqlTypeMetadata.h
///
///  Definition of the class OCISqlTypeMetadata
///
///  Copyright (C) 2012-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCISQLTYPEMETADATA_H_
#define _SIMBA_ORACLEOCI_OCISQLTYPEMETADATA_H_

#include "OracleOCI.h"
#include "SqlTypeMetadata.h"

namespace Simba
{
namespace OracleOCI
    {
        /// @brief Provides access to type metadata information for SQL types.
        class OCISqlTypeMetadata : public SqlTypeMetadata
        {
            // Public ======================================================================================
        public:
            /// @brief Constructor.
            /// @param in_parentFactory  Object of type SqlTypeMetadataFactory must be passed 
            ///                          for SEN 10.1 to instanciate SQLTypeMetadata object.
            OCISqlTypeMetadata(SqlTypeMetadataFactory* in_parentFactory);

            /// @brief Destructor.
            virtual ~OCISqlTypeMetadata();

            /// @brief Returns the column size.
            /// 
            /// Column size is:
            ///     - for numeric types, the maximum number of digits (precision).
            ///     - for character types, the length in characters, of the data (in_charOrBinarySize)
            ///     - for binary types, the length, in bytes of the data (in_charOrBinarySize)
            ///     - for date, time, timestamp, interval types, the number of characters in the
            ///       character representation of the data.
            /// 
            /// Reference: http://msdn.microsoft.com/en-gb/library/ms711786(VS.85).aspx
            ///
            /// @param in_charOrBinarySize  Only applies if this type is a character, wide character,
            ///                             or binary type.
            ///
            /// @return The column size.
            virtual simba_uint32 GetColumnSize(simba_uint32 in_charOrBinarySize);

            /// @brief Returns the display size for this type.
            /// 
            /// @param in_columnSize        The width of the column in number of elements.  Only used
            ///                             for variable length types.
            ///
            /// @return The display size for this type.
            virtual simba_uint32 GetDisplaySize(simba_uint32 in_columnSize);
        };
    }
}

#endif
