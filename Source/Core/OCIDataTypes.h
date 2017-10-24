// =================================================================================================
///  @file OCIDataTypes.h
///
///  Definition of the class OCIDataTypes.
///
///  Copyright (C) 2008-2013 Simba Technologies Incorporated.
// =================================================================================================

#ifndef _SIMBA_ORACLEOCI_OCIDATATYPES_H_
#define _SIMBA_ORACLEOCI_OCIDATATYPES_H_

#include "OracleOCI.h"

#include "IColumn.h"         // For DSINullable.
#include "SqlTypeMetadata.h" // For UDT_STANDARD_SQL_TYPE
#include "SingletonT.h"

#include <map>

namespace Simba
{
namespace OracleOCI
{
    // Struct used for specifying A struct defines metadata information of oracle data types. Refer to
    // http://msdn.microsoft.com/en-us/library/ms714632(VS.85).aspx SQLGetTypeInfo Function.
    typedef struct OracleDataType
    {
        // The SQL data type.
        simba_int16 m_sqlType;

        // The user data type.
        simba_uint16 m_userDataType;

        // The data-source dependent name of the SQL type.
        simba_string m_typeName;

        // The localized name of the SQL type, used for display purposes only.
        simba_string m_localizedTypeName;

        // The maximum column size that the data source supports for this type. 
        // For numeric data, this is the maximum precision. For string data, this is the length in 
        // characters. For datetime data types, this is the length in characters of the string
        // representation (assuming the maximum allowed precision of the fractional seconds 
        // component). If not applicable for the current type, it should be left as is.
        simba_int32 m_columnSize;

        // The prefix to use for the type when used as a literal. If not applicable for the current 
        // type, it should be left as is.
        simba_wstring m_literalPrefix;

        // The suffix to use for the type when used as a literal. If not applicable for the current 
        // type, it should be left as is.
        simba_wstring m_literalSuffix;

        // The parameters to use when creating a column of this type. If not applicable for the 
        // current type, it should be left as is.
        simba_wstring m_createParams;

        // The nullable-ness of the current type.
        Simba::DSI::DSINullable m_nullable;

        // True if the type is case sensitive; false otherwise. Note this only applies to character
        // data types.
        bool m_isCaseSensitive;

        // The searchable-ness of the current type.
        Simba::DSI::DSIColumnSearchable m_searchable;

        // True if the type is unsigned; false otherwise. Note that this only applies to integer
        // types.
        bool m_isUnsigned;

        // True if the type has a fixed precision and scale; false otherwise.
        bool m_hasFixedPrecionAndScale;

        // SQL_TRUE if the type is auto-incrementing; SQL_FALSE if the type is not 
        // auto-incrementing, SQL_NULL_DATA if not applicable for the current data type.
        simba_int16 m_isAutoUnique;

        // The minimum scale for the current data type. If not applicable for the current type, 
        // it should be left as is.
        simba_int16 m_minScale;

        // The maximum scale for the current data type. If not applicable for the current type, it 
        // should be left as is.
        simba_int16 m_maxScale;

        // If the current data type is an interval type, then this is the interval leading 
        // precision. If not applicable for the current type, it should be left as is.
        simba_int16 m_intervalPrecision;

        /// @brief Constructor.
        OracleDataType() :
            m_sqlType(SQL_CHAR),
            m_userDataType(UDT_STANDARD_SQL_TYPE),
            m_columnSize(0),
            m_nullable(Simba::DSI::DSI_NULLABLE),
            m_isCaseSensitive(false),
            m_searchable(Simba::DSI::DSI_SEARCHABLE),
            m_isUnsigned(false),
            m_hasFixedPrecionAndScale(false),
            m_isAutoUnique(SQL_NULL_DATA),
            m_minScale(0),
            m_maxScale(0),
            m_intervalPrecision(SQL_NULL_DATA)
        {
            ; // Do nothing.
        }
    } OracleDataType;

    // Typedef for the map from the name of the data type to the corresponding OracleDataType
    // structure.
    typedef std::map<simba_string, OracleDataType> OracleDataTypes;
    typedef OracleDataTypes::iterator OracleDataTypesItr;

    /// @brief Exposes utilities to deal with data type buffers.
    /// 
    /// NOTE: The data types are hard-coded as there doesn't appear to be a reliable query that
    /// can return all supported data types from an Oracle database.
    class OCIDataTypes
    {
    // Public ======================================================================================
    public:
        /// @brief Constructor
        OCIDataTypes();

        /// @brief Initialize data type metadata.
        ///
        /// @return The map of supported data types.
        OracleDataTypes* GetDataTypes();

        /// @brief Get the SQL type for the given Oracle data type name.
        /// 
        /// @param in_dataTypeName  The data type name.
        /// 
        /// @return The SQL type id for the given Oracle data type name.
        OracleDataTypesItr GetTypeInfo(const simba_string& in_dataTypeName);

    // Private =====================================================================================
    private:
        // The map from data type name to OracleDataType struct. 
        // MAINTENANCE NOTE: Oracle only stores the string name of the data type in its
        // ALL_TAB_COLUMNS view.
        OracleDataTypes m_dataTypes;
    };

    // @brief Typedef for the template class. Users of this class must access the instance via
    // OCIDataTypesSingleton::GetInstance().
    typedef SingletonT<OCIDataTypes> OCIDataTypesSingleton;
}
}

#endif
