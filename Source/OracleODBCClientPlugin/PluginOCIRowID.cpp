// =================================================================================================
///  @file PluginOCIRowID.cpp
///
///  Implementation of the class PluginOCIRowID.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCIRowID.h"
#include "TypedDataWrapperDefns.h"
#include "TypeDefines.h"
#include "OracleOCIDefinitions.h"
#include "EncodingInfo.h"


///////////////////////////////////////////////////////////////////////////////////////////////////
namespace {
    // Helper function to return Custom Metadata Fields for OCI RowID type
    const ServerDSIIPluginMetadataFields GetCustomMetadataFields()
    {
        const ServerDSIIPluginMetadataFields metadataFields = { NULL,0 };
        return metadataFields;
    }
    // Helper function to return Type ID for OCI RowID type
    const ServerDSIIPluginSqlTypeIDV1 GetOCIRowIDTypeID()
    {
        const ServerDSIIPluginSqlTypeIDV1 typeID = { SQL_WCHAR, /*int16_t SQLType;*/
            (OCI_T_RDD - OCI_T_SHIFT_FACTOR), /*uint16_t UserDataType;*/
            0, /*int16_t DataSourceType;*/
            1, /*int16_t TypeVersion;*/
            true/*char IsUnsigned;*/
        };
        return typeID;
    }
    // Helper function to return Type Defaults for OCI RowID type
    const ServerDSIIPluginSqlTypeParamsV1 GetOCIRowIDTypeDefaults()
    {
        const ServerDSIIPluginSqlTypeParamsV1 typeDefaults = { "max length",/*const char* CreateParams;*/
            "'",/*const char* LiteralPrefix;*/
            "'",/*const char* LiteralSuffix;*/
            "ROWID",/*const char* LocalTypeName;*/
            "ROWID",/*const char* TypeName;*/
            0,/*intptr_t OctetLength;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            18,/*uintptr_t LengthOrIntervalPrecision;*/
            OCI_WCHAR_ENCODING,/*int32_t Encoding;*/ // Value from EncodingType enum.
            TDW_SQL_WCHAR,/*int32_t TDWType;*/ // Value from TDWType enum.
            0/*Possibly corrected from XM*/,/*uint32_t ColumnSize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            0/*Possibly corrected from XM*/,/*uint32_t DisplaySize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            SQL_WCHAR,/*int16_t VerboseType;*/
            0,/*int16_t IntervalCode;*/
            0,/*int16_t Scale;*/
            ZERO_PRECISION,/*int16_t Precision;*/
            NUMPREC_NOTAPPLICABLE,/*char NumPrecRadix;*/ // Value from NumericPrecisionRadix enum.
            false,/*char IsApproxNum;*/
            false,/*char IsBinary;*/
            false,/*char IsChar;*/
            false,/*char IsDateTime;*/
            false,/*char IsExactNumeric;*/
            false,/*char IsInteger;*/
            false,/*char IsInterval;*/
            false,/*char IsLOB;*/
            false,/*char IsTime;*/
            true,/*char IsWideChar;*/
            false/*char IsFixedPrecScale; */
        };
        return typeDefaults;
    }
    // Helper function to return Type Descriptor for OCI RowID Type type
    const ServerDSIIPluginTypeDescriptor GetOCIRowIDTypeDescriptor(ServerDSIIPluginField* descriptorFields)
    {
        const ServerDSIIPluginTypeDescriptor typeDescriptor = { 0,/*size_t Size;*/
            0,/*uint8_t Alignment;*/
            descriptorFields,/*const ServerDSIIPluginField* Fields;*/
            1,/*size_t NumFields;*/
            PluginOCIRowID::ValidationFn/*const ServerDSIIPluginErrorV1* (SSDP_CALLBACK *ValidationFn)(const struct ServerDSIIPluginSQLTypeV1*, const void* / * in_data * /, size_t / * in_length * /);*/
        };
        return typeDescriptor;
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCIRowID::PluginOCIRowID() :
    m_typeID(GetOCIRowIDTypeID()),
    m_metadataFields(GetCustomMetadataFields()),
    m_typeDefaults(GetOCIRowIDTypeDefaults()),
    m_descriptorFields(),
    m_typeDescriptor(GetOCIRowIDTypeDescriptor(&m_descriptorFields))
{
    VTable = &s_vtable;

    m_descriptorFields.Type = SERVER_DSII_PLUGIN_FIELD_VAR_BYTES;
    m_descriptorFields.Offset = 0;
    m_descriptorFields.Size = 1;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSQLTypeV1_VT PluginOCIRowID::CreateVTable()
{
    ServerDSIIPluginSQLTypeV1_VT result =
    {
        SERVER_DSII_PLUGIN_SQL_TYPE_VERSION,
        &GetID,
        &GetCustomFields,
        &SetCustomField,
        &GetDefaults,
        &GetTypeDescriptor,
        &CheckValidity
    };

    return result;
}

/// @brief Get this type's identifier. (NOT OWN)
const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK PluginOCIRowID::GetID(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIRowID*>(in_this)->m_typeID;
}

/// @brief Get the custom metadata fields supported for this type. (NOT OWN)
const ServerDSIIPluginMetadataFields* SSDP_CALLBACK PluginOCIRowID::GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIRowID*>(in_this)->m_metadataFields;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIRowID::SetCustomField(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    ServerDSIIPluginSQLMetadataV1* in_metadata,
    int16_t in_fieldID,
    ServerDSIIAttributeV1 in_value,
    int32_t* out_wasValueChanged)
{
    return NULL; // No custom fields
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK PluginOCIRowID::GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIRowID*>(in_this)->m_typeDefaults;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK PluginOCIRowID::GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIRowID*>(in_this)->m_typeDescriptor;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIRowID::CheckValidity(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    const ServerDSIIPluginSQLMetadataV1* in_metadata)
{
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIRowID::ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length)
{
    return NULL;
}

const ServerDSIIPluginSQLTypeV1_VT PluginOCIRowID::s_vtable = PluginOCIRowID::CreateVTable();