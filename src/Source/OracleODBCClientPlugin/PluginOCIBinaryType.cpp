// =================================================================================================
///  @file PluginOCIBinaryType.cpp
///
///  Implementation of the class PluginOCIBinaryType.
///
///  Copyright (C) 2020 Simba Technologies Incorporated.
// =================================================================================================

#include "PluginOCIBinaryType.h"
#include "TypedDataWrapperDefns.h"
#include "TypeDefines.h"
#include "OracleOCIDefinitions.h"


///////////////////////////////////////////////////////////////////////////////////////////////////
namespace {
    // Helper function to return Custom Metadata Fields for OCI Binary type
    const ServerDSIIPluginMetadataFields GetCustomMetadataFields()
    {
        const ServerDSIIPluginMetadataFields metadataFields = { NULL,0 };
        return metadataFields;
    }
    // Helper function to return Type ID for OCI Binary type
    const ServerDSIIPluginSqlTypeIDV1 GetOCIBinaryTypeID()
    {
        const ServerDSIIPluginSqlTypeIDV1 typeID = { SQL_VARBINARY, /*int16_t SQLType;*/
            (OCI_T_BIN - OCI_T_SHIFT_FACTOR), /*uint16_t UserDataType;*/
            0, /*int16_t DataSourceType;*/
            1, /*int16_t TypeVersion;*/
            true/*char IsUnsigned;*/
        };
        return typeID;
    }
    // Helper function to return Type Defaults for OCI Binary type
    const ServerDSIIPluginSqlTypeParamsV1 GetOCIBinaryTypeDefaults()
    {
        const ServerDSIIPluginSqlTypeParamsV1 typeDefaults = { "length",/*const char* CreateParams;*/
            "0x",/*const char* LiteralPrefix;*/
            "",/*const char* LiteralSuffix;*/
            "VARBINARY",/*const char* LocalTypeName;*/
            "RAW",/*const char* TypeName;*/
            0,/*intptr_t OctetLength;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            ONE_PRECISION,/*uintptr_t LengthOrIntervalPrecision;*/
            ENC_UTF8,/*int32_t Encoding;*/ // Value from EncodingType enum.
            TDW_SQL_VARBINARY,/*int32_t TDWType;*/ // Value from TDWType enum.
            0/*Possibly corrected from XM*/,/*uint32_t ColumnSize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            0/*Possibly corrected from XM*/,/*uint32_t DisplaySize;*/ // 0 for variable length types, when returned from ServerDSIIPluginSQLTypeV1_VT.GetDefaults()
            SQL_VARBINARY,/*int16_t VerboseType;*/
            0,/*int16_t IntervalCode;*/
            0,/*int16_t Scale;*/
            ONE_PRECISION,/*int16_t Precision;*/
            NUMPREC_NOTAPPLICABLE,/*char NumPrecRadix;*/ // Value from NumericPrecisionRadix enum.
            false,/*char IsApproxNum;*/
            true,/*char IsBinary;*/
            false,/*char IsChar;*/
            false,/*char IsDateTime;*/
            false,/*char IsExactNumeric;*/
            false,/*char IsInteger;*/
            false,/*char IsInterval;*/
            false,/*char IsLOB;*/
            false,/*char IsTime;*/
            false,/*char IsWideChar;*/
            false/*char IsFixedPrecScale; */
        };
        return typeDefaults;
    }
    // Helper function to return Type Descriptor for OCI Binary Type type
    const ServerDSIIPluginTypeDescriptor GetOCIBinaryTypeDescriptor(ServerDSIIPluginField* descriptorFields)
    {
        const ServerDSIIPluginTypeDescriptor typeDescriptor = { 0,/*size_t Size;*/
            0,/*uint8_t Alignment;*/
            descriptorFields,/*const ServerDSIIPluginField* Fields;*/
            1,/*size_t NumFields;*/
            PluginOCIBinaryType::ValidationFn/*const ServerDSIIPluginErrorV1* (SSDP_CALLBACK *ValidationFn)(const struct ServerDSIIPluginSQLTypeV1*, const void* / * in_data * /, size_t / * in_length * /);*/
        };
        return typeDescriptor;
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
PluginOCIBinaryType::PluginOCIBinaryType() :
    m_typeID(GetOCIBinaryTypeID()),
    m_metadataFields(GetCustomMetadataFields()),
    m_typeDefaults(GetOCIBinaryTypeDefaults()),
    m_descriptorFields(),
    m_typeDescriptor(GetOCIBinaryTypeDescriptor(&m_descriptorFields))
{
    VTable = &s_vtable;
    
        m_descriptorFields.Type = SERVER_DSII_PLUGIN_FIELD_VAR_BYTES;
    m_descriptorFields.Offset = 0;
    m_descriptorFields.Size = 1;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSQLTypeV1_VT PluginOCIBinaryType::CreateVTable()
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
const ServerDSIIPluginSqlTypeIDV1* SSDP_CALLBACK PluginOCIBinaryType::GetID(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIBinaryType*>(in_this)->m_typeID;
}

/// @brief Get the custom metadata fields supported for this type. (NOT OWN)
const ServerDSIIPluginMetadataFields* SSDP_CALLBACK PluginOCIBinaryType::GetCustomFields(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIBinaryType*>(in_this)->m_metadataFields;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIBinaryType::SetCustomField(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    ServerDSIIPluginSQLMetadataV1* in_metadata,
    int16_t in_fieldID,
    ServerDSIIAttributeV1 in_value,
    int32_t* out_wasValueChanged)
{
    return NULL; // No custom fields
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginSqlTypeParamsV1* SSDP_CALLBACK PluginOCIBinaryType::GetDefaults(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIBinaryType*>(in_this)->m_typeDefaults;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginTypeDescriptor* SSDP_CALLBACK PluginOCIBinaryType::GetTypeDescriptor(const struct ServerDSIIPluginSQLTypeV1* in_this)
{
    return &static_cast<const PluginOCIBinaryType*>(in_this)->m_typeDescriptor;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIBinaryType::CheckValidity(
    const struct ServerDSIIPluginSQLTypeV1* in_this,
    const ServerDSIIPluginSQLMetadataV1* in_metadata)
{
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
const ServerDSIIPluginErrorV1* SSDP_CALLBACK PluginOCIBinaryType::ValidationFn(const struct ServerDSIIPluginSQLTypeV1*, const void* in_data, size_t in_length)
{
    return NULL;
}

const ServerDSIIPluginSQLTypeV1_VT PluginOCIBinaryType::s_vtable = PluginOCIBinaryType::CreateVTable();